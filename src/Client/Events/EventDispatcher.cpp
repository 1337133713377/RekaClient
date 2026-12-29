#include "EventDispatcher.hpp"

#include <Client/GUI/Engine/EngineImGui.hpp>
#include <Client/Module/Manager.hpp>
#include <Utils/Logger/Logger.hpp>

namespace {
    /// Name of the module behind a listener, or an empty string when it is a service.
    std::string findModuleName(const void* instance) {
        for (const auto& [hash, module] : ModuleManager::moduleMap) {
            if (static_cast<const void*>(module.get()) == instance) return module->name;
        }
        return {};
    }
}

void EventDetail::reportFailure(void* instance, const char* eventName, const std::string& reason, bool cutOff) {
    const std::string module = findModuleName(instance);
    const std::string& owner = module.empty() ? "A background service" : module;

    if (!cutOff) {
        Logger::warn("{} failed while handling {}: {}", owner, eventName, reason);
        return;
    }

    Logger::error("{} keeps failing while handling {} and is ignored from now on: {}", owner, eventName, reason);
    if (!module.empty()) FlarialGUI::Notify(module + " was paused: it does not work with this game version.");
}
