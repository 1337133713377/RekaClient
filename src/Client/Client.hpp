#pragma once

#include <atomic>
#include <filesystem>
#include <shared_mutex>
#include <string>
#include <thread>
#include <vector>

#include <lib/json/json_fwd.hpp>
#include <windows.h>

class Settings;
class LocalPlayer;

namespace fs = std::filesystem;

/// What the whole client shares: its state, its settings and the window of the game.
class Client {
public:
    static std::atomic<bool> init;    ///< Everything is ready
    static std::atomic<bool> disable; ///< The client is being ejected: hooks must only call the game

    static std::string version; ///< Version of the game, such as "1.26.71"
    static HMODULE currentModule;
    static HWND window;
    static std::thread::id g_mainThreadId;

    /// Settings of the client itself. Those of the modules are in the modules.
    static Settings settings;
    /// The active config as it was read from the disk: the settings of every module, by name.
    static nlohmann::json globalSettings;

    /// The config that the menu shows. When the player chooses another one there, the menu switches to it.
    static std::string activeConfig;

    class LocalPlayerState {
    private:
        bool _isInWorld{};
        std::string lastKnownUserName{};
        std::string lastKnownServerIP{};

        mutable std::shared_mutex playerStateMutex;
    public:
        const bool isInWorld();
        const std::string getUserName();
        const std::string getServerIP();

        /// Called by the game thread for each frame, with nullptr outside a world.
        void update(LocalPlayer* player);
    };

    static LocalPlayerState& getPlayerState();

    static void initialize();

    // Configs are named after their file, such as "default.json". The modules restart when the config changes.
    static bool createConfig(const std::string& name);
    static bool switchConfig(const std::string& name);
    static bool deleteConfig(const std::string& name);
    static void reloadConfig();
    /// The configs of the folder. Only for the thread that draws the menu.
    static const std::vector<std::string>& getConfigs();
    /// Makes getConfigs read the folder again.
    static void refreshConfigs();

    static void SavePrivate();
    static void LoadPrivate();
    static void SaveSettings();
    static void LoadSettings();

    static void centerCursor();
};
