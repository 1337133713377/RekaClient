#include "SetupCameraHook.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <intrin.h>
#include <numbers>

#include "../../../Client.hpp"
#include "../../../Events/Game/CameraEvent.hpp"
#include "../../../Events/Game/FOVEvent.hpp"
#include "../../../../SDK/Client/Actor/VerifiedComponents.hpp"
#include "../../../../Utils/GameSupport.hpp"
#include "../../../../Utils/Memory/Game/SignatureAndOffsetManager.hpp"
#include "../../../../Utils/SehGuard.hpp"

namespace {
    constexpr VerifiedComponents::Layout cameraLayout =
        VerifiedComponents::describe("MinecraftCamera::CameraComponent", 0x128);
    static_assert(cameraLayout.id == 0x4F6047C7);

    /// Vertical field of view of the camera, in radians.
    constexpr std::size_t fovOffset = 0x58;
    // From MinecraftCamera::CameraComponent: a quaternion, a position, the shape of the picture, then the field of view.
    constexpr std::size_t orientationOffset = 0x38;
    constexpr std::size_t positionOffset = 0x48;
    constexpr float pi = std::numbers::pi_v<float>;

    /// The game prepares the camera several times per frame, each time from another place in its code.
    /// The first place that comes back starts a new frame.
    bool startsNewFrame(const void *caller) {
        static std::array<const void *, 4> callers{};
        static std::size_t count = 0;

        const auto end = callers.begin() + count;
        const bool isNew = count == 0 || count == callers.size() || std::find(callers.begin(), end, caller) != end;
        if (isNew) count = 0;
        callers[count++] = caller;
        return isNew;
    }

    float askModules(float fov) {
        auto event = makeEvent<FOVEvent>(fov * 180.0f / pi, true);
        eventMgr.trigger(event);

        float degrees = event->getFOV();
        if (!std::isfinite(degrees)) return fov;
        // Above 180 degrees the image is upside down, which a module relies on. At 0, 180 or 360 it has no size at all.
        degrees = std::clamp(degrees, 1.0f, 359.0f);
        if (std::abs(degrees - 180.0f) < 1.0f) degrees = 179.0f;
        return degrees * pi / 180.0f;
    }
}

/// What the game answers when asked for the camera of the world.
struct SetupCameraHook::ActiveCamera {
    void *entityRegistry;
    const VerifiedComponents::Registry *registry;
    uint32_t entity;
    alignas(8) bool found;
};

struct SetupCameraHook::FovRequest {
    void *levelRendererPlayer;
    float *fov = nullptr;
    std::byte *component = nullptr; ///< When its orientation and its position can be trusted
    std::array<float, 4> orientation{};
    std::array<float, 3> position{};
};

SetupCameraHook::SetupCameraHook()
    : Hook("SetupCameraHook", GET_SIG_ADDRESS("LevelRendererPlayer::setupCamera")) {}

void SetupCameraHook::enableHook() {
    if (address == 0) return;

    // The function that finds the camera is too common to have a signature. This call to it leads there, and also tells
    // where the client instance is:   mov rdx, [rsi + client]   lea rcx, [rsp + result]   call getActiveCamera
    const uintptr_t request = address + 0xA2;
    std::array<uint8_t, 13> code{};
    GameSupport::safeRead(request, code);

    const bool isExpected = code[0] == 0x48 && code[1] == 0x8B && code[2] == 0x96
        && code[7] == 0x48 && code[8] == 0x8D && code[9] == 0x4C && code[10] == 0x24
        && code[12] == 0xE8;
    const uintptr_t target = isExpected ? Memory::offsetFromSig(request, 13) : 0;
    if (!GameSupport::isInGameSection(target, ".text")) {
        Logger::warn("The camera of this version is different: the field of view cannot be changed");
        return;
    }

    std::memcpy(&clientOffset, &code[3], sizeof(clientOffset));
    getActiveCamera = reinterpret_cast<GetActiveCamera>(target);
    this->autoHook((void *) setupCameraCallback, (void **) &setupCameraOriginal);
}

void SetupCameraHook::findFov(void *data) {
    auto &request = *static_cast<FovRequest *>(data);

    // The renderer must belong to the client we know, otherwise this is not the object we expect.
    void *client = *reinterpret_cast<void **>(static_cast<std::byte *>(request.levelRendererPlayer) + clientOffset);
    if (client == nullptr || client != SDK::clientInstance) return;

    ActiveCamera camera{};
    getActiveCamera(&camera, client);
    if (!camera.found) return;

    std::byte *component = VerifiedComponents::find(camera.registry, EntityId(camera.entity), cameraLayout);
    if (component == nullptr) return;

    auto *fov = reinterpret_cast<float *>(component + fovOffset);
    if (*fov > 0.01f && *fov < pi) request.fov = fov;

    // Only a real rotation is lent to the modules
    std::memcpy(request.orientation.data(), component + orientationOffset, sizeof(request.orientation));
    std::memcpy(request.position.data(), component + positionOffset, sizeof(request.position));
    float length = 0;
    for (const float part : request.orientation) length += part * part;
    if (std::isfinite(length) && std::abs(length - 1) < 0.02f && std::ranges::all_of(request.position, [](const float part) { return std::isfinite(part); })) request.component = component;
}

void SetupCameraHook::setupCameraCallback(void *levelRendererPlayer, void *camera, float alpha) {
    FovRequest request{levelRendererPlayer};
    if (!Client::disable && GameSupport::isVerifiedBuild() && (eventMgr.hasListeners<FOVEvent>() || eventMgr.hasListeners<CameraEvent>())) {
        static int faults = 0;
        if (faults < 3 && !SehGuard::run(findFov, &request)) {
            request.fov = nullptr;
            request.component = nullptr;
            if (++faults == 3) Logger::error("The field of view cannot be changed: {}", SehGuard::lastFault());
        }
    }

    // The camera is given back as it was after the call, like the field of view below
    const auto orientation = request.orientation;
    const auto position = request.position;
    if (request.component != nullptr && eventMgr.hasListeners<CameraEvent>()) {
        auto event = makeEvent<CameraEvent>(request.orientation, request.position);
        eventMgr.trigger(event);
    }
    const bool isMoved = request.component != nullptr && (request.orientation != orientation || request.position != position);
    const auto writeCamera = [&](const std::array<float, 4> &newOrientation, const std::array<float, 3> &newPosition) {
        if (!isMoved) return;
        std::memcpy(request.component + orientationOffset, newOrientation.data(), sizeof(newOrientation));
        std::memcpy(request.component + positionOffset, newPosition.data(), sizeof(newPosition));
    };

    if (request.fov == nullptr) {
        writeCamera(request.orientation, request.position);
        setupCameraOriginal(levelRendererPlayer, camera, alpha);
        writeCamera(orientation, position);
        return;
    }

    const float gameFov = *request.fov;
    static float lastGameFov = 0;
    static float lastModuleFov = 0;
    if (startsNewFrame(_ReturnAddress()) || gameFov != lastGameFov) {
        lastGameFov = gameFov;
        lastModuleFov = askModules(gameFov);
    }

    // Lent for the duration of the call only: the game computes its next value from this one.
    *request.fov = lastModuleFov;
    writeCamera(request.orientation, request.position);
    setupCameraOriginal(levelRendererPlayer, camera, alpha);
    writeCamera(orientation, position);
    *request.fov = gameFov;
}
