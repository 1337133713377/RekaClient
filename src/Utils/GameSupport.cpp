#include "GameSupport.hpp"

#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>

#include <Client/GUI/Engine/EngineImGui.hpp>
#include <SDK/SDK.hpp>
#include <Utils/Logger/Logger.hpp>
#include <Utils/Memory/Game/SignatureAndOffsetManager.hpp>
#include <Utils/VersionUtils.hpp>

namespace {
    /// The first frames may show objects that are still being filled in, so a few failures are tolerated.
    constexpr int maxFailedChecks = 300;

    std::atomic<SupportLevel> currentLevel{SupportLevel::Basic};
    std::atomic<bool> layoutsVerified{false};
    std::atomic<int> failedChecks{0};

    struct Section {
        uintptr_t begin = 0;
        uintptr_t end = 0;
    };

    Section findSection(const char* name) noexcept {
        const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        const auto* section = IMAGE_FIRST_SECTION(nt);

        for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
            if (std::strncmp(reinterpret_cast<const char*>(section->Name), name, IMAGE_SIZEOF_SHORT_NAME) != 0) continue;
            const uintptr_t begin = base + section->VirtualAddress;
            return {begin, begin + section->Misc.VirtualSize};
        }
        return {};
    }

    /// Reads the pointer stored at the address, or returns 0 when it is not readable.
    uintptr_t readPointer(uintptr_t address) noexcept {
        uintptr_t value = 0;
        return GameSupport::safeRead(address, value) ? value : 0;
    }

    /// True when the address holds a C++ object of the game: its first field is a table of game functions.
    bool isGameObject(uintptr_t address) noexcept {
        if (address == 0) return false;
        const uintptr_t vtable = readPointer(address);
        return GameSupport::isInGameSection(vtable, ".rdata")
            && GameSupport::isInGameSection(readPointer(vtable), ".text");
    }

    bool isBetween(float value, float low, float high) noexcept {
        return std::isfinite(value) && value >= low && value <= high;
    }

    /// True when the address holds a std::string that could be the name of a screen.
    bool isScreenName(uintptr_t address) noexcept {
        struct RawString {
            char inlineText[16];
            uint64_t size;
            uint64_t capacity;
        } raw{};

        if (!GameSupport::safeRead(address, raw)) return false;
        if (raw.size == 0 || raw.size > 128 || raw.capacity < 15 || raw.capacity < raw.size) return false;

        char text[128];
        if (raw.capacity == 15) {
            if (raw.size > 15) return false;
            std::memcpy(text, raw.inlineText, raw.size);
        } else {
            uintptr_t heapText;
            std::memcpy(&heapText, raw.inlineText, sizeof(heapText));
            if (!GameSupport::safeRead(reinterpret_cast<const void*>(heapText), text, raw.size)) return false;
        }

        return std::all_of(text, text + raw.size, [](char c) { return c >= 0x20 && c < 0x7F; });
    }

    /// Follows the pointers the rest of the client relies on. Returns the first thing that looks wrong.
    const char* findLayoutProblem(uintptr_t screenView, uintptr_t renderContext) noexcept {
        if (!isGameObject(renderContext)) return "render context";

        const uintptr_t client = readPointer(renderContext + GET_OFFSET("MinecraftUIRenderContext::clientInstance"));
        if (!isGameObject(client)) return "client instance";

        const uintptr_t localPlayerGetter =
            readPointer(readPointer(client) + GET_OFFSET("ClientInstance::getLocalPlayer") * sizeof(void*));
        if (!GameSupport::isInGameSection(localPlayerGetter, ".text")) return "local player getter";

        if (!isGameObject(readPointer(client + GET_OFFSET("ClientInstance::minecraftGame")))) return "game object";

        const uintptr_t gui = readPointer(client + GET_OFFSET("ClientInstance::guiData"));
        float width = 0, height = 0, scaledWidth = 0, scale = 0, inverseScale = 0;
        const bool guiReadable = gui != 0
            && GameSupport::safeRead(gui + GET_OFFSET("GuiData::ScreenSize"), width)
            && GameSupport::safeRead(gui + GET_OFFSET("GuiData::ScreenSize") + sizeof(float), height)
            && GameSupport::safeRead(gui + GET_OFFSET("GuiData::ScreenSizeScaled"), scaledWidth)
            && GameSupport::safeRead(gui + GET_OFFSET("GuiData::GuiScale"), scale)
            && GameSupport::safeRead(gui + GET_OFFSET("GuiData::scalingMultiplier"), inverseScale);
        if (!guiReadable) return "interface data";
        if (!isBetween(width, 64, 16384) || !isBetween(height, 64, 16384)) return "screen size";
        if (!isBetween(scale, 0.25f, 32) || !isBetween(inverseScale * scale, 0.98f, 1.02f)) return "interface scale";
        if (!isBetween(scaledWidth * scale, width - 2 * scale, width + 2 * scale)) return "scaled screen size";

        const uintptr_t visualTree = readPointer(screenView + GET_OFFSET("ScreenView::VisualTree"));
        const uintptr_t root = visualTree ? readPointer(visualTree + GET_OFFSET("VisualTree::root")) : 0;
        if (root == 0 || !isScreenName(root + GET_OFFSET("UIControl::LayerName"))) return "screen name";

        return nullptr;
    }
}

void GameSupport::detect(const std::string& rawVersion) {
    SupportLevel detected = SupportLevel::Basic;
    if (VersionUtils::isSupported(rawVersion)) detected = SupportLevel::Full;
    else if (VersionUtils::checkBetweenOrEqual(26, 70, 26, 79)) detected = SupportLevel::Verified;

    currentLevel = detected;
    Logger::info("Minecraft {}: {} support", rawVersion, levelName());
}

SupportLevel GameSupport::level() noexcept {
    return currentLevel.load(std::memory_order_relaxed);
}

const char* GameSupport::levelName() noexcept {
    switch (level()) {
        case SupportLevel::Full: return "full";
        case SupportLevel::Verified: return "verified";
        default: return "basic";
    }
}

void GameSupport::dropToBasic(const std::string& reason) {
    if (currentLevel.exchange(SupportLevel::Basic) == SupportLevel::Basic) return;

    SDK::resetGamePointers();
    Logger::error("Switched to basic support: {}", reason);
    FlarialGUI::Notify("This Minecraft update changed too much: only the basic modules stay active.");
}

void GameSupport::checkSignatures() {
    if (level() == SupportLevel::Verified && GET_SIG_ADDRESS("ScreenView::setupAndRender") == 0)
        dropToBasic("the function that draws the interface was not found");
}

void GameSupport::checkInterface() {
    if (level() != SupportLevel::Verified || SDK::clientInstance != nullptr) return;

    // The game draws its loading screen for a while before it has an interface
    static const auto start = std::chrono::steady_clock::now();
    if (std::chrono::steady_clock::now() - start > std::chrono::minutes(2))
        dropToBasic("the interface of the game never showed up");
}

bool GameSupport::verifyLayouts(ScreenView* screenView, MinecraftUIRenderContext* renderContext) {
    if (level() == SupportLevel::Basic) return false;
    if (level() == SupportLevel::Full || layoutsVerified.load(std::memory_order_relaxed)) return true;

    const char* problem =
        findLayoutProblem(reinterpret_cast<uintptr_t>(screenView), reinterpret_cast<uintptr_t>(renderContext));
    if (problem == nullptr) {
        Logger::success("Game objects match the table for this version");
        layoutsVerified = true;
        return true;
    }

    if (failedChecks.fetch_add(1) + 1 == maxFailedChecks) dropToBasic(std::string("unexpected ") + problem);
    return false;
}

bool GameSupport::safeRead(const void* source, void* destination, std::size_t size) noexcept {
    SIZE_T copied = 0;
    return source != nullptr
        && ReadProcessMemory(GetCurrentProcess(), source, destination, size, &copied)
        && copied == size;
}

bool GameSupport::isInGameSection(uintptr_t address, const char* sectionName) noexcept {
    static const Section text = findSection(".text");
    static const Section rdata = findSection(".rdata");

    const Section section = std::strcmp(sectionName, ".text") == 0 ? text
        : std::strcmp(sectionName, ".rdata") == 0 ? rdata
        : findSection(sectionName);
    return address >= section.begin && address < section.end;
}
