#pragma once

#include <vector>
#include <queue>
#include <mutex>
#include "Modules/Module.hpp"
#include "ModuleState.hpp"
#include "../Events/Listener.hpp"
#include <Utils/GameSupport.hpp>

// TODO make moduleMap AND modules but use moduleMap for search
namespace ModuleManager {
    extern std::map<size_t, std::shared_ptr<Module>> moduleMap;
    extern std::vector<std::shared_ptr<Listener>> services;

    // Queue for deferred enable/disable to avoid deadlock when called from event callbacks
    struct PendingToggle {
        std::shared_ptr<Module> module;
        bool enable;
    };
    inline std::queue<PendingToggle> pendingToggles;
    inline std::mutex pendingTogglesMutex;

    // Queue a module enable/disable to be processed outside of event callbacks
    inline void queueToggle(std::shared_ptr<Module> mod, bool enable) {
        if (!mod) return; // Ignore null modules
        std::lock_guard<std::mutex> lock(pendingTogglesMutex);
        pendingToggles.push({mod, enable});
    }

    // Process all pending toggles - call this at a safe point (not inside event callbacks)
    inline void processPendingToggles() {
        const EventDetail::Busy busy;
        if (!ModuleState::initialized) return; // The modules are being restarted

        // Take the queue first: onEnable/onDisable must not run while the mutex is held, they may wait on
        // another thread that is itself trying to queue a toggle.
        std::queue<PendingToggle> toggles;
        {
            std::lock_guard<std::mutex> lock(pendingTogglesMutex);
            toggles.swap(pendingToggles);
        }

        for (; !toggles.empty(); toggles.pop()) {
            const auto& [module, enable] = toggles.front();
            if (enable) {
                module->onEnable();
            } else {
                module->onDisable();
            }
            module->setEnabled(enable);
        }
    }

    void initialize();
    void restart();
    void terminate();

    /// Creates and registers a module, unless the running game version is not known well enough for it.
    template<typename T>
    void addModule(SupportLevel requiredLevel = SupportLevel::Full) {
        if (!GameSupport::has(requiredLevel)) return;

        auto modulePtr = std::make_shared<T>();
        modulePtr->requiredLevel = requiredLevel;
        modulePtr->postConstructInitialize();
        moduleMap[std::hash<std::string>{}(modulePtr->name)] = modulePtr;
        ModuleState::cguiRefresh = true;
    }

    /// Registers a listener service that receives events without being a full module.
    template<typename T>
    void addService(SupportLevel requiredLevel = SupportLevel::Full) {
        if (GameSupport::has(requiredLevel)) services.emplace_back(std::make_shared<T>());
    }

    void getModules();

    void syncState();

    /// Checks if any registered module has a setting with the given name.
    bool doesAnyModuleHave(const std::string& settingName);
    void updateModulesVector();
    /// Retrieves a registered module by its display name; returns nullptr if not found.
    std::shared_ptr<Module> getModule(const std::string& name);

    inline std::map<size_t, std::shared_ptr<Module>> moduleMap;
    inline std::vector<std::shared_ptr<Listener>> services;
    inline std::vector<std::shared_ptr<Module>> modulesVector;

    // Aliases to ModuleState for backwards compatibility
    inline std::atomic<bool>& initialized = ModuleState::initialized;
    inline std::atomic<bool>& restartModules = ModuleState::restartModules;
    inline std::atomic<bool>& cguiRefresh = ModuleState::cguiRefresh;
}

