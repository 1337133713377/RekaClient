#include "Client.hpp"

#include <lib/json/json.hpp>

#include "Command/CommandManager.hpp"
#include "Config/Settings.hpp"
#include "Hook/Manager.hpp"
#include "Managers/ConfigManager.hpp"
#include "Managers/ClientSettingsManager.hpp"
#include "Managers/WindowManager.hpp"
#include "Module/Manager.hpp"

#include <Scripting/ScriptManager.hpp>
#include <Utils/GameSupport.hpp>
#include <Utils/PlatformUtils.hpp>
#include <Utils/Utils.hpp>
#include <Utils/VersionUtils.hpp>
#include <Utils/WinrtUtils.hpp>

std::atomic<bool> Client::init = false;
std::atomic<bool> Client::disable = false;

std::string Client::version;
HMODULE Client::currentModule = nullptr;
HWND Client::window = nullptr;
std::thread::id Client::g_mainThreadId;

Settings Client::settings = Settings();
nlohmann::json Client::globalSettings;
std::string Client::activeConfig;

namespace {
    void createFolders() {
        const std::filesystem::path root = Utils::getClientPath();
        for (const char* name : {"assets", "logs", "Config", "Scripts", "Crosshairs", "MessageLogger"}) {
            std::error_code error;
            std::filesystem::create_directories(root / name, error);
            if (error) LOG_ERROR("Failed to create the folder {}: {}", name, error.message());
        }
    }

    /// Declares a setting, unless the saved settings already have it.
    template <typename T>
    void addSetting(const std::string& name, const T& value) {
        if (Client::settings.getSettingByName<T>(name) == nullptr) Client::settings.addSetting(name, value);
    }

    void addDefaultSettings() {
        addSetting("currentConfig", std::string("default.json"));

        // Text
        addSetting("fontname", std::string("Space Grotesk"));
        addSetting("mod_fontname", std::string("Space Grotesk"));
        addSetting("fontWeight", std::string("Normal"));
        addSetting("overrideFontWeight", false);
        addSetting("pixelateFonts", false);
        addSetting("gui_font_scale", 1.0f);
        addSetting("modules_font_scale", 1.0f);

        // Rendering
        addSetting("unlimitedfps", true);
        addSetting("highPriority", true);
        addSetting("killdx", false);
        addSetting("blurintensity", 2.0f);
        addSetting("disableanims", false);
        addSetting("noicons", false);
        addSetting("noshadows", false);
        addSetting("watermark", true);
        addSetting("rgb_speed", 1.0f);
        addSetting("rgb_saturation", 1.0f);
        addSetting("rgb_value", 1.0f);

        // Menu
        addSetting("enabledModulesOnTop", true);
        addSetting("hideHudAndMods", true);
        addSetting("saveScrollPos", true);
        addSetting("pageScrollMultiplier", 5.0f);
        addSetting("snappinglines", true);
        addSetting("resettableSettings", true);
        addSetting("language", std::string("Automatic"));
        addSetting("clearTextBoxWhenClicked", true);
        addSetting("autosearch", false);

        // Controls
        addSetting("centreCursor", false);
        addSetting("ejectKeybind", std::string());
        addSetting("dotcmdprefix", std::string("."));
    }
}

void Client::initialize() {
    PlatformUtils::initialize();
    winrt::init_apartment();

    WindowManager& windowManager = WindowManager::instance();
    windowManager.findGameWindow();
    window = windowManager.getWindow();
    g_mainThreadId = std::this_thread::get_id();
    if (disable) return;

    VersionUtils::initialize();
    version = WinrtUtils::impl::toRawString(WinrtUtils::impl::getGameVersion());
    GameSupport::detect(version);
    VersionUtils::addData();
    GameSupport::checkSignatures();

    createFolders();
    LoadPrivate();
    addDefaultSettings();
    SavePrivate();
    LoadSettings();
    HookManager::initialize();
    MH_ApplyQueued();

    ModuleManager::initialize();
    CommandManager::initialize();
    ScriptManager::initialize();
    init = true;
}

bool Client::createConfig(const std::string& name) { return ConfigManager::instance().createConfig(name); }
bool Client::switchConfig(const std::string& name) { return ConfigManager::instance().switchConfig(name); }
bool Client::deleteConfig(const std::string& name) { return ConfigManager::instance().deleteConfig(name); }
void Client::reloadConfig() { ConfigManager::instance().reload(); }
const std::vector<std::string>& Client::getConfigs() { return ConfigManager::instance().getConfigs(); }
void Client::refreshConfigs() { ConfigManager::instance().refresh(); }

void Client::SavePrivate() { ClientSettingsManager::instance().savePrivate(); }
void Client::LoadPrivate() { ClientSettingsManager::instance().loadPrivate(); }
void Client::SaveSettings() { ClientSettingsManager::instance().saveSettings(); }
void Client::LoadSettings() { ClientSettingsManager::instance().loadSettings(); }

void Client::centerCursor() {
    if (!disable) WindowManager::instance().centerCursor();
}

Client::LocalPlayerState& Client::getPlayerState() {
    static LocalPlayerState inst{};
    return inst;
}

void Client::LocalPlayerState::update(LocalPlayer* player) {
    using Clock = std::chrono::steady_clock;
    static Clock::time_point nextUpdate{};

    const bool inWorld = player != nullptr;
    const auto now = Clock::now();
    if (inWorld == _isInWorld && now < nextUpdate) return;
    nextUpdate = now + std::chrono::milliseconds(500);

    // Read before the lock is taken: a memory fault in the middle would leave it locked for ever.
    std::string serverIP;
    std::string userName;
    if (inWorld) {
        serverIP = SDK::getServerIP();
        if (GameSupport::has(SupportLevel::Full)) userName = player->getPlayerName();
    }

    std::unique_lock lock(playerStateMutex);
    _isInWorld = inWorld;
    if (inWorld) {
        lastKnownServerIP = std::move(serverIP);
        lastKnownUserName = std::move(userName);
    }
}

const std::string Client::LocalPlayerState::getServerIP() {
    std::shared_lock lock(playerStateMutex);
    return lastKnownServerIP;
}

const std::string Client::LocalPlayerState::getUserName() {
    std::shared_lock lock(playerStateMutex);
    return lastKnownUserName;
}

const bool Client::LocalPlayerState::isInWorld() {
    std::shared_lock lock(playerStateMutex);
    return _isInWorld;
}
