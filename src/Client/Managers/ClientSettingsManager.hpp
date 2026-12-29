#pragma once

#include <mutex>
#include <string>

/// Reads and writes the two kinds of files of the Config folder: PRIVATE, with the settings of the client itself, and
/// the configs, with those of the modules.
class ClientSettingsManager {
public:
    static ClientSettingsManager& instance();

    void loadPrivate();
    void savePrivate();

    /// Reads the current config into Client::globalSettings. The modules pick their settings from there.
    void loadSettings();
    void saveSettings();

    ClientSettingsManager(const ClientSettingsManager&) = delete;
    ClientSettingsManager& operator=(const ClientSettingsManager&) = delete;

private:
    ClientSettingsManager() = default;

    std::mutex mutex;
};
