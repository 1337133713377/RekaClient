#include "ClientInstance.hpp"
#include "../../SDK.hpp"
#include <libhat/Access.hpp>

#include "Client.hpp"
#include "Utils/GameSupport.hpp"
#include "Utils/PlatformUtils.hpp"
#include "../../../Client/Hook/Hooks/Input/CursorHandler.hpp"

LocalPlayer *ClientInstance::getLocalPlayer()
{
    if (GameSupport::isVerifiedBuild())
    {
        // The game finds the player through its entity registry, which only its own thread may read safely.
        // The other threads get the player that was seen during the last frame.
        if (GetCurrentThreadId() != SDK::gameThreadId) return SDK::localPlayer;
        return Memory::CallVFuncI<LocalPlayer *>(GET_OFFSET("ClientInstance::getLocalPlayer"), this);
    }

    // Resolve vfunc index from signature for getLocalPlayer
    const uintptr_t indexRef = GET_SIG_ADDRESS("ClientInstance::getLocalPlayerIndex");
    if (indexRef == 0) return nullptr;

    const int index = *reinterpret_cast<int *>(indexRef + 9) / 8;
    return Memory::CallVFuncI<LocalPlayer *>(index, this);
}

BlockSource *ClientInstance::getBlockSource()
{
    return Memory::CallVFuncI<BlockSource *>(GET_OFFSET("ClientInstance::getBlockSource"), this);
}

void ClientInstance::grabMouse(int delay)
{
    // The cursor of the recent versions is hidden and shown through CursorHandler.
    if (VersionUtils::checkAboveOrEqual(21, 120))
    {
        CursorHandler::grabCursor();
        return;
    }

    const uintptr_t indexRef = GET_SIG_ADDRESS("ClientInstance::grabMouse");
    if (indexRef == 0) return;

    const int index = *reinterpret_cast<int *>(indexRef + 3) / 8;
    Memory::CallVFuncI<void>(index, this);
}

void ClientInstance::releaseMouse()
{
    if (VersionUtils::checkAboveOrEqual(21, 120))
    {
        CursorHandler::releaseCursor();
        return;
    }

    const uintptr_t indexRef = GET_SIG_ADDRESS("ClientInstance::grabMouse");
    if (indexRef == 0) return;

    const int index = *reinterpret_cast<int *>(indexRef + 3) / 8;
    Memory::CallVFuncI<void>(index + 1, this);
}

const std::string& ClientInstance::getTopScreenName()
{
    return SDK::getCurrentScreen();
}

const std::string& ClientInstance::getScreenName()
{
    return SDK::getCurrentScreen();
}

LevelRender *ClientInstance::getLevelRender()
{
    // Uses vfunc call on newer versions, direct member access on older
    if (VersionUtils::checkAboveOrEqual(21, 120) && !GameSupport::isVerifiedBuild())
        return Memory::CallVFuncI<LevelRender *>(GET_OFFSET("ClientInstance::getLevelRenderer"), this);
    return Memory::getPointer<LevelRender>(this, GET_OFFSET("ClientInstance::levelRenderer"));
}

void ClientInstance::_updateScreenSizeVariables(Vec2<float> *totalScreenSize, Vec2<float> *safeZone,
                                                float forcedGuiScale)
{
    const uintptr_t address = GET_SIG_ADDRESS("ClientInstance::_updateScreenSizeVariables");
    if (address == 0) return;

    auto fn = reinterpret_cast<void(__thiscall *)(ClientInstance *, Vec2<float> *, Vec2<float> *, float)>(address);
    fn(this, totalScreenSize, safeZone, forcedGuiScale);
}
