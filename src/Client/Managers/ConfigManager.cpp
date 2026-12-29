#include "ConfigManager.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include <lib/json/json.hpp>

#include <Client/Client.hpp>
#include <Client/Module/ModuleState.hpp>
#include <Config/Settings.hpp>
#include <Utils/Logger/Logger.hpp>
#include <Utils/Utils.hpp>

ConfigManager& ConfigManager::instance() {
    static ConfigManager instance;
    return instance;
}

std::string ConfigManager::getCurrentConfig() const {
    const auto* setting = Client::settings.getSettingByName<std::string>("currentConfig");
    return setting != nullptr && isValidName(setting->value) ? setting->value : defaultConfig;
}

std::string ConfigManager::getPath(const std::string& name) {
    return Utils::getConfigsPath() + "\\" + name;
}

bool ConfigManager::isValidName(const std::string& name) {
    return name.size() > 5 && name.ends_with(".json") && !name.starts_with('.')
        && name.find_first_of("\\/:*?\"<>|") == std::string::npos;
}

void ConfigManager::select(const std::string& name) {
    Client::settings.setValue("currentConfig", name);
    Client::activeConfig = name;
    Client::SavePrivate();
    reload();
}

void ConfigManager::reload() {
    refresh();
    ModuleState::restartModules = true;
}

bool ConfigManager::createConfig(const std::string& name) {
    if (!isValidName(name)) {
        LOG_ERROR("'{}' cannot be the name of a config", name);
        return false;
    }
    if (!std::ofstream(getPath(name), std::ios::app)) {
        LOG_ERROR("Failed to create the config '{}'", name);
        return false;
    }
    return switchConfig(name);
}

bool ConfigManager::switchConfig(const std::string& name) {
    if (name == getCurrentConfig()) return true;
    if (!isValidName(name) || !std::filesystem::exists(getPath(name))) {
        LOG_ERROR("There is no config named '{}'", name);
        Client::activeConfig = getCurrentConfig(); // Or the menu would try again at each frame
        return false;
    }

    Client::SaveSettings();
    select(name);
    return true;
}

bool ConfigManager::deleteConfig(const std::string& name) {
    if (!isValidName(name) || name == defaultConfig) return false;
    if (name == getCurrentConfig()) select(defaultConfig);

    std::error_code error;
    const bool removed = std::filesystem::remove(getPath(name), error);
    if (error) LOG_ERROR("Failed to delete the config '{}': {}", name, error.message());
    refresh();
    return removed;
}

const std::vector<std::string>& ConfigManager::getConfigs() {
    if (configsChanged.exchange(false)) configs = findConfigs();
    return configs;
}

std::vector<std::string> ConfigManager::findConfigs() const {
    std::vector<std::string> names;

    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(Utils::getConfigsPath(), error)) {
        if (std::string name = entry.path().filename().string(); isValidName(name)) names.push_back(std::move(name));
    }
    if (error) LOG_ERROR("Failed to list the configs: {}", error.message());

    // The current one may not have been saved yet
    if (std::string current = getCurrentConfig(); std::ranges::find(names, current) == names.end()) {
        names.push_back(std::move(current));
    }
    std::ranges::sort(names);
    return names;
}
