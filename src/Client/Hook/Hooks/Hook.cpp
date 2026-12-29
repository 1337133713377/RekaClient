#include "Hook.hpp"

#include <utility>

#include <Utils/Logger/Logger.hpp>

Hook::Hook(std::string name, uintptr_t address) : address(address), name(std::move(name)) {}

Hook::~Hook() = default;

void Hook::enableHook() {
}

bool Hook::autoHook(void *callbackPtr, void **funcOriginal) {
    if (address == 0) return false;
    return this->manualHook(reinterpret_cast<void *>(address), callbackPtr, funcOriginal);
}

bool Hook::manualHook(void *hookAddr, void *callbackPtr, void **funcOriginal) {
    if (hookAddr == nullptr) {
        Logger::custom(fg(fmt::color::crimson), "Hook", "Failed to find address of {}", this->name);
        return false;
    }

    MH_STATUS status = MH_CreateHook(hookAddr, callbackPtr, funcOriginal);
    if (status == MH_OK) status = MH_QueueEnableHook(hookAddr);

    if (status != MH_OK) {
        Logger::custom(fg(fmt::color::crimson), "Hook", "Failed to hook {}: {}", this->name, MH_StatusToString(status));
        return false;
    }

    Logger::custom(fg(fmt::color::deep_sky_blue), "Hook", "Hooked {}", this->name);
    return true;
}
