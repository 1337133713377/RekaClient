#pragma once

#include <atomic>

/**
 * Lightweight module state flags extracted from ModuleManager.
 * Include this instead of Manager.hpp when you only need state flags.
 * This breaks the circular dependency: EventManager -> Manager -> Module -> EventManager
 */
namespace ModuleState {
    inline std::atomic<bool> initialized = false; ///< Events only reach their listeners while this is true
    inline std::atomic<bool> restartModules = false;
    inline std::atomic<bool> cguiRefresh = false;
}
