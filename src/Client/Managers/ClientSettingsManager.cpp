#include "ClientSettingsManager.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>

#include <lib/json/json.hpp>

#include "ConfigManager.hpp"
#include <Client/Client.hpp>
#include <Client/Module/Manager.hpp>
#include <Config/Settings.hpp>
#include <Scripting/ScriptManager.hpp>
#include <Utils/Logger/Logger.hpp>
#include <Utils/Utils.hpp>

namespace {
    std::string getPrivatePath() { return Utils::getConfigsPath() + "\\PRIVATE"; }

    /// Empty when there is no such file.
    std::string readFile(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        return {std::istreambuf_iterator(file), std::istreambuf_iterator<char>()};
    }

    /// The new content goes to another file first: if the game crashes meanwhile, the old settings are still there.
    void replaceFile(const std::string& path, const std::string& content) {
        const std::string temporary = path + ".tmp";
        {
            std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
            file << content;
            file.close();
            if (!file) {
                LOG_ERROR("Failed to write {}", temporary);
                return;
            }
        }

        std::error_code error;
        std::filesystem::rename(temporary, path, error);
        if (error) LOG_ERROR("Failed to replace {}: {}", path, error.message());
    }
}

ClientSettingsManager& ClientSettingsManager::instance() {
    static ClientSettingsManager instance;
    return instance;
}

void ClientSettingsManager::loadPrivate() {
    const std::lock_guard lock(mutex);

    const std::string content = readFile(getPrivatePath());
    if (content.empty() || content == "null") return; // First start

    try {
        Client::settings.FromJson(content);
    } catch (const std::exception& e) {
        LOG_ERROR("The settings of the client cannot be read: {}", e.what());
    }
}

void ClientSettingsManager::savePrivate() {
    const std::lock_guard lock(mutex);
    try {
        replaceFile(getPrivatePath(), Client::settings.ToJson());
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to save the settings of the client: {}", e.what());
    }
}

void ClientSettingsManager::loadSettings() {
    const std::lock_guard lock(mutex);

    const std::string name = ConfigManager::instance().getCurrentConfig();
    const std::string content = readFile(ConfigManager::getPath(name));

    // A new config is an empty file, or no file at all: the modules then use their default settings
    nlohmann::json config = nlohmann::json::parse(content, nullptr, false);
    if (!config.is_object()) {
        if (!content.empty()) LOG_ERROR("The config {} is damaged, the default settings are used", name);
        config = nlohmann::json::object();
    }

    Client::globalSettings = std::move(config);
    Client::activeConfig = name;
    Logger::info("Config {} loaded", name);
}

void ClientSettingsManager::saveSettings() {
    try {
        const std::lock_guard lock(mutex);

        // Start from what was loaded: a module that this game version does not have must not lose its settings
        nlohmann::json config = Client::globalSettings.is_object() ? Client::globalSettings : nlohmann::json::object();
        for (const auto& [key, module] : ModuleManager::moduleMap) {
            if (module != nullptr) config[module->name] = module->settings.ToJsonObject();
        }

        const std::string name = ConfigManager::instance().getCurrentConfig();
        replaceFile(ConfigManager::getPath(name), config.dump(2, ' ', false, nlohmann::json::error_handler_t::replace));
        Logger::debug("Config {} saved", name);
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to save the settings of the modules: {}", e.what());
    }

    ScriptManager::saveSettings();
}
