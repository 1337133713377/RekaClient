#pragma once

#include "../Module.hpp"
#include "../../../Client.hpp"
#include "Elements/ClickGUIElements.hpp"
#include "Elements/Menu.hpp"
#include "Utils/WinrtUtils.hpp"
#include "Utils/PlatformUtils.hpp"
#include <atomic>
#include <chrono>
#include <algorithm>
#include <Modules/Misc/Input/GUIMouseListener.hpp>
#include <Hook/Hooks/Input/CursorHandler.hpp>
#include "../../../GUI/Engine/Constraints.hpp"
#include "../../../GUI/D2D.hpp"
#include "../../../../Assets/Assets.hpp"

#define clickgui ModuleManager::getModule("ClickGUI")

struct PageType {
    std::string type = "normal";
    std::string module;
};

struct ScrollInfo {
    float scrollpos = 0;
    float barscrollpos = 0;
};

class ClickGUI : public Module {
private:
    bool grab = false;
    std::atomic<bool> pendingClose = false;

    bool pendingSaveScrollPos = false;
    float pendingSavedAccumPos = 0;
    float pendingSavedAccumBarPos = 0;
    float baseHeightReal = 0.f;
    float realBlurAmount = 0.00001f;
    float homeOpacity = 0.f;
    float cosmeticsOpacity = 0.f;
    std::string searchBarString;
    Module *ghostMainModule;

    enum class ModFilter { All, Hud, Gameplay, Enabled, Favorites };
    ModFilter filter = ModFilter::All;

    void openPage(const std::string& name);
    void follow(Menu::Page wanted);
    [[nodiscard]] bool passesFilter(Module& module) const;
    void drawModCards(const std::vector<std::shared_ptr<Module>>& modules, const Menu::Area& view, float opacity);

public:
    static inline float baseHeightActual = 0.00001f;
    static inline float modcardOpacity = 1.f;
    static inline float settingsOpacity = 0.f;
    static inline float scriptingOpacity = 0.f;
    static inline float settingsOffset = Constraints::RelativeConstraint(2.f, "height", true);

    static inline PageType page;
    static inline std::string curr = "modules"; ///< Or "home", "cosmetics", "settings", "scripting"
    static inline std::map<std::string, ScrollInfo> scrollInfo;
    static float inline saved_acumilatedPos = 1;
    static float inline saved_acumilatedBarPos = 1;
    static float inline accumilatedPos = 1;
    static float inline accumilatedBarPos = 1;
    static bool inline isAnimatingModSet = false;

    static D2D_COLOR_F getColor(std::string_view text);
    static D2D_COLOR_F getFormatColor(const std::string& colorName);

    ClickGUI();
    ~ClickGUI() override;

    void onSetup() override {
    }

    void onEnable() override {
    }

    void onDisable() override {
    }

    void terminate() override {
        Deafen(this, MouseEvent, &ClickGUI::onMouse);
        Deafen(this, KeyEvent, &ClickGUI::onKey);
        Deafen(this, RenderEvent, &ClickGUI::onRender);
        Deafen(this, SetupAndRenderEvent, &ClickGUI::onSetupAndRender);
        Module::terminate();
    }

    /// Hides the cursor and gives the mouse back to the game.
    static void lockCursor() {
        if (SDK::clientInstance != nullptr) SDK::clientInstance->grabMouse(10);
        else CursorHandler::grabCursor();
    }

    /// Frees the cursor so that the player can use a menu.
    static void freeCursor() {
        if (SDK::clientInstance != nullptr) SDK::clientInstance->releaseMouse();
        else CursorHandler::releaseCursor();
    }

    /// True on the screens where the game itself holds the mouse.
    static bool isGameHoldingMouse() {
        const std::string& screen = SDK::getCurrentScreen();
        return screen == "hud_screen" || screen == "f3_screen" || screen == "zoom_screen";
    }

    void defaultConfig() override {
        getKeybind();
        Module::defaultConfig("core");
        setDef("editmenubind", (std::string) "L");
        setDef("homescreen", true);
        setDef("globalText", (std::string) "ffffff", 1.f, false);
        setDef("headerText", (std::string) "ffffff", 1.f, false);
        setDef("settingsText", (std::string) "ffffff", 1.f, false);
        setDef("settingsSubtext", (std::string) "8f88a3", 1.f, false);
        setDef("modNameText", (std::string) "b4adc4", 1.f, false);
        setDef("modCardEnabled", (std::string) "2a9d62", 1.f, false);
        setDef("modCardDisabled", (std::string) "8f2935", 1.f, false);
        setDef("primary1", (std::string) "7c4dff", 1.f, false);
        setDef("primary2", (std::string) "ffffff", 1.f, false);
        setDef("primary3", (std::string) "7c6b9a", 1.f, false);
        setDef("primary4", (std::string) "594b70", 1.f, false);
        setDef("secondary1", (std::string) "322a3f", 1.f, false);
        setDef("secondary2", (std::string) "1c1a20", 1.f, false);
        setDef("secondary3", (std::string) "0f0e12", 1.f, false);
        setDef("secondary4", (std::string) "18161c", 1.f, false);
        setDef("secondary5", (std::string) "441b8b", 1.f, false);
        setDef("secondary6", (std::string) "8a5cff", 1.f, false);
        setDef("secondary7", (std::string) "5c3c94", 1.f, false);
        setDef("secondary8", (std::string) "2a2730", 1.0f, false);
        setDef("modcard1", (std::string) "1c1a20", 1.0f, false);
        setDef("modcard2", (std::string) "25202f", 1.0f, false);
        setDef("modcard3", (std::string) "322a3f", 1.0f, false);
        setDef("modcard4", (std::string) "645d70", 1.0f, false);
        setDef("modicon", (std::string) "a07cff", 1.0f, false);
        setDef("logo", (std::string) "a874ff", 1.0f, false);
        setDef("modsettings", (std::string) "FFFFFF", 1.0f, false);
        setDef("enabledRadioButton", (std::string) "b2a0d0", 1.0f, false);
        setDef("disabledRadioButton", (std::string) "FFFFFF", 1.0f, false);


        // Format tag colors for HUD labels (used with {red}, {green}, etc. in label text)
        setDef("formatColor_red", (std::string) "ff0000", 1.0f, false);
        setDef("formatColor_green", (std::string) "00ff00", 1.0f, false);
        setDef("formatColor_blue", (std::string) "0000ff", 1.0f, false);
        setDef("formatColor_yellow", (std::string) "ffff00", 1.0f, false);
        setDef("formatColor_orange", (std::string) "ffaa00", 1.0f, false);
        setDef("formatColor_purple", (std::string) "aa55ff", 1.0f, false);
        setDef("formatColor_pink", (std::string) "ff55ff", 1.0f, false);
        setDef("formatColor_cyan", (std::string) "55ffff", 1.0f, false);
        setDef("formatColor_white", (std::string) "ffffff", 1.0f, false);
        setDef("formatColor_black", (std::string) "000000", 1.0f, false);
        setDef("formatColor_gray", (std::string) "aaaaaa", 1.0f, false);
    }

    void settingsRender(float settingsOffset) override {
        if (getOps<std::string>("editmenubind").empty()) getOps<std::string>("editmenubind") = "L";

        initSettingsPage();

        this->addHeader("Keybinds");
        this->addKeybind("Open Menu Bind", "", "keybind", true);
        this->addKeybind("Edit Menu Bind", "", "editmenubind", true);
        this->addToggle("Home Screen", "Shows the large buttons first. Turn it off to go straight to the mods.", "homescreen");

        this->extraPadding();

        this->addHeader("Logo");
        this->addColorPicker("Logo Color", "", "logo");

        addHeader("Colors");
        addColorPicker("Radio Button Icon Disabled", "", "enabledRadioButton");
        addColorPicker("Radio Button Icon Enabled", "", "disabledRadioButton");
        addColorPicker("Text Color", "", "globalText");
        addColorPicker("Header Text", "", "headerText");
        addColorPicker("Settings Text", "", "settingsText");
        addColorPicker("Settings Subtext", "", "settingsSubtext");
        addColorPicker("Module Name Text Color", "", "modNameText");
        addColorPicker("Enabled", "", "modCardEnabled");
        addColorPicker("Disabled", "", "modCardDisabled");
        addColorPicker("Primary 1", "Active elements, main color of sliders, bg color of enabled toggles", "primary1");
        addColorPicker("Primary 2", "Minor color of toggles and sliders, text Indicator color", "primary2");
        addColorPicker("Primary 3", "Color of inactive elements, unfilled slider bar color, inner color of color\npickers, background color of disabled toggles", "primary3");
        addColorPicker("Primary 4", "Base color of color pickers, hover color of dropdown childrens", "primary4");
        addColorPicker("Secondary 1", "Background color of settings", "secondary1");
        addColorPicker("Secondary 2", "Background color of navigation bar, tooltips, and buttons", "secondary2");
        addColorPicker("Secondary 3", "Background color of base Click GUI rectangle", "secondary3");
        addColorPicker("Secondary 4", "Background color of active Modules search bar", "secondary4");
        addColorPicker("Secondary 5", "Background color of navigation bar icons", "secondary5");
        addColorPicker("Secondary 6", "Background color of active navigation bar buttons", "secondary6");
        addColorPicker("Secondary 7", "Outline color of tooltips", "secondary7");
        addColorPicker("Secondary 8", "Navigation bar background deactivated Color", "secondary8");
        addColorPicker("Modcard 1", "Color of top rounded rectangle", "modcard1");
        addColorPicker("Modcard 2", "Color of bottom rounded rectangle", "modcard2");
        addColorPicker("Modcard 3", "Background color of module icons, outer color of module settings icon", "modcard3");
        addColorPicker("Modcard 4", "Inner color of module settings icon", "modcard4");
        addColorPicker("Modcard Icon", "Color of the mod's icon", "modicon");
        addColorPicker("Setting Icon Color", "Color of the mod's settings icon", "modsettings");

        addHeader("Format Tag Colors");
        addElementText("Use {color} tags in HUD label text formats.", "Example: {red}Hello {reset}world!");
        extraPadding();
        addElementText("You can also use hex colors, for example: {#ff00ff}.", "Use {reset} to return to the module's text color.");
        extraPadding();
        addColorPicker("Red", "Color for {red} tag", "formatColor_red");
        addColorPicker("Green", "Color for {green} tag", "formatColor_green");
        addColorPicker("Blue", "Color for {blue} tag", "formatColor_blue");
        addColorPicker("Yellow", "Color for {yellow} tag", "formatColor_yellow");
        addColorPicker("Orange", "Color for {orange} tag", "formatColor_orange");
        addColorPicker("Purple", "Color for {purple} tag", "formatColor_purple");
        addColorPicker("Pink", "Color for {pink} tag", "formatColor_pink");
        addColorPicker("Cyan", "Color for {cyan} tag", "formatColor_cyan");
        addColorPicker("White", "Color for {white} tag", "formatColor_white");
        addColorPicker("Black", "Color for {black} tag", "formatColor_black");
        addColorPicker("Gray", "Color for {gray} tag", "formatColor_gray");

        FlarialGUI::UnsetScrollView();
        this->resetPadding();
    }

    static inline bool editmenu = false;
    // True when the main ClickGUI menu or edit menu is open.
    // Mirrors this->active but accessible statically from hooks.
    static inline bool menuOpen = false;
    // True when the ClickGUI background blur is visually active.
    // HUD modules check this to skip rendering so they don't draw
    // crisp on top of the blur (creating a half-blurred, half-sharp look).
    static inline bool blurActive = false;
    // Opacity for HUD elements during blur transitions (1.0 = fully visible, 0.0 = hidden).
    // Fades inversely with the blur amount so HUD elements smoothly disappear.
    static inline float hudOpacity = 1.0f;

    // RAII guard that applies hudOpacity to all ImGui vertices drawn during its lifetime.
    // Place after the blurActive early-return check in any HUD render function.
    struct HudFadeGuard {
        int vtxStart;
        HudFadeGuard();
        ~HudFadeGuard();
        HudFadeGuard(const HudFadeGuard&) = delete;
        HudFadeGuard& operator=(const HudFadeGuard&) = delete;
    };

    static std::pair<float, float>
    centerChildRectangle(float parentWidth, float parentHeight, float childWidth, float childHeight) {
        return std::make_pair((parentWidth - childWidth) / 2, (parentHeight - childHeight) / 2);
    }

    void onRender(RenderEvent &event);


    void onKey(KeyEvent &event) {
        std::string &clickguiKey = getOps<std::string>("keybind");
        if (!this->active && clickguiKey.empty()) {
            clickguiKey = "k";
            FlarialGUI::Notify("To change it to a different key, go to ClickGUI settings or use \'.bind <key>\'");
            FlarialGUI::Notify("Your ClickGUI Keybind was unset, it has been reset to \'k\'.");
            Client::SaveSettings();
        }

        SettingType<std::string> *ejectKey = Client::settings.getSettingByName<std::string>("ejectKeybind");

        if (!clickguiKey.empty() && clickguiKey == ejectKey->value) {
            ejectKey->value = "";
            FlarialGUI::Notify("Your Eject key has been unset.");
            FlarialGUI::Notify("Your ClickGUI and Eject keybind was the same.");
            Client::SavePrivate();
            Client::LoadPrivate();
        }

        //TODO: MAKE module->setActive() module->isActive() module->isRestricted()
        // #if !defined(__DEBUG__)
        if (SDK::getCurrentScreen() != "zoom_screen" &&
            SDK::getCurrentScreen() != "f3_screen" &&
            SDK::getCurrentScreen() != "hud_screen" &&
            SDK::getCurrentScreen() != "pause_screen"
#if defined(__DEBUG__)
            && SDK::getServerIP() != "none"
#endif
        )
            return;

        if (event.getKey() == VK_CONTROL && event.getAction() == ActionType::Pressed) MC::holdingCTRL = true;
        else if (event.getKey() == VK_CONTROL && event.getAction() == ActionType::Released) MC::holdingCTRL = false;

        // The key of the menu is also a letter: it must not close the menu while the player is typing
        const bool isTyping = this->active && std::ranges::any_of(FlarialGUI::TextBoxes, [](const auto& box) { return box.second.isActive; });

        if (!isTyping && this->isKeybind(event.keys) && this->isKeyPartOfKeybind(event.key) && event.getAction() == ActionType::Pressed) {
            bool wasActive = this->active;
            if (!editmenu) {
                ModuleManager::cguiRefresh = true;
                if (wasActive) closeMenu();
                else keybindActions[0]({}); // Opening - safe to toggle directly
            }

            if (!wasActive && this->active) {
                // Just opened — release any held mouse buttons so in-game
                // clicks don't bleed into the GUI.
                menuOpen = true;
                MC::held = false;
                MC::heldLeft = false;
                MC::heldRight = false;
                MC::lastMouseScroll = MouseAction::Release;
                accumilatedPos = 0;
                accumilatedBarPos = 0;
                if (Client::settings.getSettingByName<bool>("saveScrollPos")->value) {
                    accumilatedPos = saved_acumilatedPos;
                    accumilatedBarPos = saved_acumilatedBarPos;
                }

                page.type = "normal";
                curr = getOps<bool>("homescreen") ? "home" : "modules";
            }
        }

        // if clicked esc
        if ((event.getKey() == VK_ESCAPE && event.getAction() == ActionType::Released)) {
            if (!editmenu) {
                // If color picker windows are open, close them instead of the whole GUI
                // This prevents a crash from ResetUIState() modifying shared state
                // while the render thread is still using it
                if (this->active && FlarialGUI::activeColorPickerWindows > 0) {
                    for (auto& [key, cp] : FlarialGUI::ColorPickers) {
                        if (cp.isActive) {
                            cp.isActive = false;
                        }
                    }
                    FlarialGUI::activeColorPickerWindows = 0;
                    return;
                }
                if (this->active) closeMenu();
            } else {
                // switch from edit mode back to ClickGUI
                WinrtUtils::setCursorTypeThreaded(winrt::Windows::UI::Core::CoreCursorType::Arrow);
                MC::lastMouseScroll = MouseAction::Release;
                editmenu = false;
                this->active = true;
                menuOpen = true;
            }
        }

        if (this->active && !pendingClose.load()) {
            freeCursor();


            if (page.type == "normal" && curr == "modules" && event.getAction() == ActionType::Pressed) {
                if (!isKeyPartOfAdditionalKeybind(event.key, this->settings.getSettingByName<std::string>("editmenubind")->value) && !FlarialGUI::TextBoxes[0].text.empty()) {
                    // auto search logic
                    if (Client::settings.getSettingByName<bool>("autosearch")->value && !FlarialGUI::TextBoxes[0].isActive) {
                        FlarialGUI::TextBoxes[0].isActive = true;
                        event.setKey(MouseButton::None);
                        event.setAction(MouseAction::Release);
                    }
                    // you searching
                    if (FlarialGUI::TextBoxes[0].isActive) {
                        FlarialGUI::scrollpos = 0;
                        FlarialGUI::barscrollpos = 0;

                        accumilatedPos = 0;
                        accumilatedBarPos = 0;
                        if (FlarialGUI::TextBoxes[0].text.empty() && Client::settings.getSettingByName<bool>("saveScrollPos")->value) {
                            accumilatedPos = saved_acumilatedPos;
                            accumilatedBarPos = saved_acumilatedBarPos;
                        }
                    }
                };
            }

            if ((!isTyping || curr == "modules") && !FlarialGUI::TextBoxes[0].isActive && isKeyPartOfAdditionalKeybind(event.key, this->settings.getSettingByName<std::string>("editmenubind")->value)) {
                event.setKey(MouseButton::None);
                event.setAction(MouseAction::Release);
                if (!editmenu) {
                    MC::lastMouseScroll = MouseAction::Release;
                    WinrtUtils::setCursorTypeThreaded(winrt::Windows::UI::Core::CoreCursorType::Arrow);
                    this->active = false;
                    menuOpen = false;
                    FlarialGUI::Notify("Right click a module to directly go to their settings page.");
                    FlarialGUI::Notify("To disable this menu press ESC or " +
                                       getOps<std::string>("editmenubind"));
                    editmenu = true;
                }
            }
            // switch back to ClickGUI if clicked on Edit Mode bind
        } else if (editmenu && this->isAdditionalKeybind(event.keys, this->settings.getSettingByName<std::string>("editmenubind")->value) && isKeyPartOfAdditionalKeybind(event.key,
                                                                                                                             this->settings.getSettingByName<std::string>(
                                                                                                                                 "editmenubind")->value) ||
                   editmenu && this->isKeybind(event.keys) && isKeyPartOfAdditionalKeybind(event.key,
                                                                                                   this->settings.getSettingByName<std::string>(
                                                                                                       "editmenubind")->value)) {
            MC::lastMouseScroll = MouseAction::Release;
            editmenu = false;
            this->active = true;
            menuOpen = true;
        }

        if ((this->active && !pendingClose.load()) || (editmenu && SDK::getCurrentScreen() == "hud_screen")) freeCursor();

        if (this->active || editmenu) event.cancel(); // do not pass key event to the game
    }

    static HCURSOR getGdkCursorFromType(winrt::Windows::UI::Core::CoreCursorType type) {
        using namespace winrt::Windows::UI::Core;
        switch (type) {
            case CoreCursorType::Hand: return LoadCursor(nullptr, IDC_HAND);
            case CoreCursorType::IBeam: return LoadCursor(nullptr, IDC_IBEAM);
            case CoreCursorType::SizeWestEast: return LoadCursor(nullptr, IDC_SIZEWE);
            case CoreCursorType::SizeNorthSouth: return LoadCursor(nullptr, IDC_SIZENS);
            case CoreCursorType::SizeAll: return LoadCursor(nullptr, IDC_SIZEALL);
            case CoreCursorType::UniversalNo: return LoadCursor(nullptr, IDC_NO);
            case CoreCursorType::Wait: return LoadCursor(nullptr, IDC_WAIT);
            case CoreCursorType::Cross: return LoadCursor(nullptr, IDC_CROSS);
            default: return LoadCursor(nullptr, IDC_ARROW);
        }
    }

    void onSetupAndRender(SetupAndRenderEvent &event) {
        if ((!this->active || pendingClose.load()) && !editmenu) return;

        // Every frame: the game may take the mouse back at any time
        freeCursor();
        if (PlatformUtils::isGDK()) SetCursor(getGdkCursorFromType(WinrtUtils::currentCursorType));

        // Clear movement inputs when menu is open to prevent player movement
        if (auto* player = SDK::localPlayer.load()) {
            auto handler = player->getHandler();
            handler.setForward(false);
            handler.setRawForward(false);
            handler.setBackward(false);
            handler.setRawBackward(false);
            handler.setLeft(false);
            handler.setRawLeft(false);
            handler.setRight(false);
            handler.setRawRight(false);
        }
    }

    /// Closes the menu from the input thread. The render thread cleans up later: it may be using the same texts.
    void closeMenu() {
        this->active = false;
        menuOpen = false;
        if (isGameHoldingMouse()) lockCursor();

        pendingSaveScrollPos = Client::settings.getSettingByName<bool>("saveScrollPos")->value;
        if (pendingSaveScrollPos) {
            pendingSavedAccumPos = accumilatedPos;
            pendingSavedAccumBarPos = accumilatedBarPos;
        }
        pendingClose = true;

        Client::SaveSettings();
        Client::SavePrivate();
    }

    void onMouse(MouseEvent &event) {
        GUIMouseListener::trackMouse(event);

        if (!this->active && !editmenu) {
            GUIMouseListener::countClick(event);
        } else if (POINT cursor; PlatformUtils::isGDK() && GetCursorPos(&cursor) && ScreenToClient(Client::window, &cursor)) {
            // The game does not follow the free cursor while it plays
            MC::mousePos.x = static_cast<float>(cursor.x);
            MC::mousePos.y = static_cast<float>(cursor.y);
        }

        if (event.getButton() == MouseButton::Scroll) {
            int scrollActionValue = static_cast<int>(event.getAction());

            if (editmenu == true) {
                if (!MC::scrollId) MC::scrollId = -1;
                MC::lastScrollId = MC::scrollId;
                MC::scrollId = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

                MC::lastMouseScroll = event.getAction();
            } else {
                MC::lastMouseScroll = MouseAction::Release;
            }

            if (scrollActionValue == static_cast<int>(MouseAction::ScrollUp)) {
                accumilatedPos += FlarialGUI::scrollposmodifier;
                accumilatedBarPos += FlarialGUI::barscrollposmodifier;
            } else if (scrollActionValue == static_cast<int>(MouseAction::ScrollDown)) {
                accumilatedPos -= FlarialGUI::scrollposmodifier;
                accumilatedBarPos -= FlarialGUI::barscrollposmodifier;
            }
        }

        if (this->active) event.cancel();

#if !defined(__DEBUG__)
        if (SDK::getCurrentScreen() != "hud_screen" && SDK::getCurrentScreen() != "pause_screen" && SDK::getCurrentScreen() != "f3_screen" && SDK::getCurrentScreen() != "zoom_screen") {
            if (this->active) { this->active = false; menuOpen = false; }
        }
#endif

        if ((this->active || editmenu) && (
                SDK::getCurrentScreen() == "hud_screen" ||
                SDK::getCurrentScreen() == "zoom_screen" ||
                SDK::getCurrentScreen() == "f3_screen"
            ))
            event.cancel(); // TODO: modules dont listen for canceled state!!!
    }
};
