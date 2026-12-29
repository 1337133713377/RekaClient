#pragma once

#include <cstddef>
#include <mutex>
#include <unordered_map>

#include <kiero/kiero.h>
#include <minhook/MinHook.h>

#include <Utils/Logger/Logger.hpp>

/// One hooked DirectX method that is allowed to move to another address.
///
/// The first address comes from a dummy object created at startup, the next ones from the object the game really uses.
/// They are the same on most computers, but some drivers and overlays replace the methods of single objects.
class MethodHook {
public:
    MethodHook(const char* name, void* callback, void** original)
        : name(name), callback(callback), original(original) {}

    /// Hooks the method at this address and lets go of the previous one: two active hooks sharing one "original"
    /// pointer would call each other for ever. Returns false when the method could not be hooked.
    bool attach(void* newAddress) {
        const std::lock_guard lock(mutex);
        if (!newAddress) return false;
        if (newAddress == address) return true;

        auto known = trampolines.find(newAddress);
        if (known == trampolines.end()) {
            void* trampoline = nullptr;
            const MH_STATUS status = MH_CreateHook(newAddress, callback, &trampoline);
            if (status != MH_OK) {
                Logger::error("[Display] Could not hook {}: {}", name, MH_StatusToString(status));
                return false;
            }
            known = trampolines.emplace(newAddress, trampoline).first;
        }

        // The previous function goes back to normal, but its trampoline stays: a thread may be about to use it.
        if (address) MH_DisableHook(address);

        *original = known->second; // Before enabling the hook, because the callback may run at once
        address = newAddress;

        const MH_STATUS status = MH_EnableHook(newAddress);
        if (status == MH_OK || status == MH_ERROR_ENABLED) return true;

        Logger::error("[Display] Could not enable the hook of {}: {}", name, MH_StatusToString(status));
        return false;
    }

    [[nodiscard]] bool isAttached() const { return address != nullptr; }

    /// Address of a method of a COM object, from its position in the interface.
    [[nodiscard]] static void* methodOf(void* object, const size_t index) {
        return (*static_cast<void***>(object))[index];
    }

    /// Address of a swapchain method found at startup, from its position in IDXGISwapChain3.
    /// Returns nullptr when it is unknown.
    [[nodiscard]] static void* swapchainMethod(const size_t index) {
        const auto* methods = kiero::getMethodsTable();
        if (!methods) return nullptr;

        switch (kiero::getRenderType()) {
            case kiero::RenderType::D3D12: return reinterpret_cast<void*>(methods[132 + index]);
            case kiero::RenderType::D3D11: return reinterpret_cast<void*>(methods[index]);
            case kiero::RenderType::D3D10: return index < 18 ? reinterpret_cast<void*>(methods[index]) : nullptr;
            default: return nullptr;
        }
    }

private:
    const char* name;
    void* callback;
    void** original;

    std::mutex mutex;
    void* address = nullptr;
    std::unordered_map<void*, void*> trampolines;
};
