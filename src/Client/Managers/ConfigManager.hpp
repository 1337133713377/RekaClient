#pragma once

#include <atomic>
#include <string>
#include <vector>

/// The configs are the .json files of the Config folder: each one holds the settings of all the modules.
/// The names given to these functions are file names, such as "default.json".
class ConfigManager {
public:
    static ConfigManager& instance();

    static constexpr const char* defaultConfig = "default.json";

    /// Name of the config in use.
    [[nodiscard]] std::string getCurrentConfig() const;
    [[nodiscard]] static std::string getPath(const std::string& name);

    /// Saves the current config, then restarts the modules with another one.
    bool switchConfig(const std::string& name);
    /// Same as switchConfig, with a config that starts with the default settings.
    bool createConfig(const std::string& name);
    /// Deletes a config. When it is the current one, goes back to the default one.
    bool deleteConfig(const std::string& name);
    /// Restarts the modules with what the file of the current config contains.
    void reload();

    /// The configs of the folder, read again after refresh(). Only for the thread that draws the menu.
    const std::vector<std::string>& getConfigs();
    void refresh() { configsChanged = true; }

    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

private:
    ConfigManager() = default;

    static bool isValidName(const std::string& name);
    void select(const std::string& name);
    [[nodiscard]] std::vector<std::string> findConfigs() const;

    std::vector<std::string> configs;
    std::atomic<bool> configsChanged = true;
};
