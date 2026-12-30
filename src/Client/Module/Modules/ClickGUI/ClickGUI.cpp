#include "ClickGUI.hpp"
#include "Client/Language/Language.hpp"

#include <random>
#include <algorithm>
#include <array>
#include <Scripting/ScriptManager.hpp>
#include <Scripting/ModuleScript.hpp>

#include <Client/GUI/Engine/Effects/Blur.hpp>
#include "Elements/CosmeticsPage.hpp"
#include "Elements/Menu.hpp"
#include "Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp"
#include "Utils/PlatformUtils.hpp"
#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

ClickGUI::HudFadeGuard::HudFadeGuard()
    : vtxStart(ImGui::GetBackgroundDrawList()->VtxBuffer.Size) {}

ClickGUI::HudFadeGuard::~HudFadeGuard() {
    if (hudOpacity >= 1.0f) return;
    auto* drawList = ImGui::GetBackgroundDrawList();
    for (int i = vtxStart; i < drawList->VtxBuffer.Size; i++) {
        ImU32& col = drawList->VtxBuffer[i].col;
        ImU32 a = (col >> IM_COL32_A_SHIFT) & 0xFF;
        a = static_cast<ImU32>(a * hudOpacity);
        col = (col & ~(static_cast<ImU32>(0xFF) << IM_COL32_A_SHIFT)) | (a << IM_COL32_A_SHIFT);
    }
}

/// The module itself, without looking for it in the list for each color of each frame.
static ClickGUI* currentMenu = nullptr;

D2D_COLOR_F ClickGUI::getColor(const std::string_view text) {
    if (currentMenu == nullptr) return D2D1::ColorF(D2D1::ColorF::White);
    return currentMenu->Module::getColor(text);
}

D2D_COLOR_F ClickGUI::getFormatColor(const std::string& colorName) {
    // Convert to lowercase for consistent lookup
    std::string lowerName = colorName;
    for (char& c : lowerName) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }

    std::string settingName = "formatColor_" + lowerName;

    // Check if the setting exists
    auto* colSetting = clickgui->settings.getSettingByName<std::string>(settingName + "Col");
    if (!colSetting) {
        // Return white as fallback if setting doesn't exist
        return D2D1::ColorF(D2D1::ColorF::White);
    }

    // Get color similar to getColor but for format colors
    bool useRGB = false;
    auto* rgbSetting = clickgui->settings.getSettingByName<bool>(settingName + "RGB");
    if (rgbSetting) {
        useRGB = rgbSetting->value;
    }

    D2D_COLOR_F col = useRGB ? FlarialGUI::rgbColor : FlarialGUI::HexToColorF(colSetting->value);

    auto* opacitySetting = clickgui->settings.getSettingByName<float>(settingName + "Opacity");
    if (opacitySetting) {
        col.a = opacitySetting->value;
    }

    return col;
}

/// The general settings use the same place as the settings of a module: without this they would flash on the way out.
static void leaveModulePage() {
    if (ClickGUI::page.type != "normal") ClickGUI::settingsOpacity = 0.0f;
    ClickGUI::page.type = "normal";
}

/// Changes the page of the panel. Each one remembers how far it was scrolled.
void ClickGUI::openPage(const std::string& name) {
    const bool keepsPosition = Client::settings.getSettingByName<bool>("saveScrollPos")->value;
    if (page.type == "normal") scrollInfo[curr] = {accumilatedPos, accumilatedBarPos};
    if (curr == "modules") {
        saved_acumilatedPos = accumilatedPos;
        saved_acumilatedBarPos = accumilatedBarPos;
    }
    if (curr == "cosmetics") CosmeticsPage::close();

    curr = name;
    leaveModulePage();

    // The other text boxes are forgotten, but not the search
    const std::string search = searchBarString;
    FlarialGUI::ResetUIState();
    searchBarString = search;
    FlarialGUI::TextBoxes[0].text = search;

    const ScrollInfo place = curr == "modules" && keepsPosition ? ScrollInfo{saved_acumilatedPos, saved_acumilatedBarPos} : scrollInfo[curr];
    accumilatedPos = FlarialGUI::scrollpos = place.scrollpos;
    accumilatedBarPos = FlarialGUI::barscrollpos = place.barscrollpos;
}

void ClickGUI::follow(const Menu::Page wanted) {
    switch (wanted) {
        case Menu::Page::None: break;
        case Menu::Page::Home: openPage("home"); break;
        case Menu::Page::Mods: openPage("modules"); break;
        case Menu::Page::Cosmetics: openPage("cosmetics"); break;
        case Menu::Page::Settings: openPage("settings"); break;
        case Menu::Page::Scripts: openPage("scripting"); break;
        case Menu::Page::EditHud:
            WinrtUtils::setCursorTypeThreaded(winrt::Windows::UI::Core::CoreCursorType::Arrow);
            this->active = false;
            menuOpen = false;
            Client::SaveSettings();
            editmenu = true;
            break;
    }
}

/// The search looks at the name of the module and at the other words that lead to it.
static bool matchesSearch(const Module& module, const std::string& search) {
    if (search.empty()) return true;
    const std::string wanted = String::toLower(search);
    return String::toLower(module.name).contains(wanted) ||
           (Language::isFrench() && wanted.size() > 2 && String::toLower(Language::of(module.tooltip)).contains(wanted)) ||
           std::ranges::any_of(module.aliases, [&](const std::string& alias) { return String::toLower(alias).contains(wanted); });
}

bool ClickGUI::passesFilter(Module& module) const {
    switch (filter) {
        case ModFilter::Hud: return module.settings.getSettingByName<float>("percentageX") != nullptr;
        case ModFilter::Gameplay: return module.settings.getSettingByName<float>("percentageX") == nullptr;
        case ModFilter::Enabled: return module.isEnabled();
        case ModFilter::Favorites: {
            const auto* favorite = module.settings.getSettingByName<bool>("favorite");
            return favorite != nullptr && favorite->value;
        }
        default: return true;
    }
}

void ClickGUI::drawModCards(const std::vector<std::shared_ptr<Module>>& modules, const Menu::Area& view, const float opacity) {
    constexpr int columns = 4;
    const float width = Menu::size(Menu::modCardWidth), height = Menu::size(Menu::modCardHeight);
    const float gap = (view.width - columns * width) / (columns + 1);
    const int count = static_cast<int>(modules.size());

    FlarialGUI::ScrollBar(view.x, view.y, 10, static_cast<float>((count + columns - 1) / columns) * (height + gap), 2);
    FlarialGUI::SetScrollView(view.x, view.y, view.width, view.height);
    for (int i = 0; i < count; i++) {
        const float y = view.y + gap * 0.5f + static_cast<float>(i / columns) * (height + gap);
        const float shown = y + FlarialGUI::scrollpos;
        const bool isVisible = shown + height > view.y && shown < view.y + view.height;
        ClickGUIElements::ModCard(view.x + gap + static_cast<float>(i % columns) * (width + gap), y, modules[static_cast<size_t>(i)].get(),
                                  modules[static_cast<size_t>(i)]->icon, i, isVisible, opacity);
    }
    FlarialGUI::UnsetScrollView();
    if (count == 0) Menu::write(Language::of("Nothing here"), {view.x, view.y, view.width, Menu::size(0.12f)}, 0.018f, Menu::color("settingsSubtext", opacity));
}

ClickGUI::ClickGUI() : Module("ClickGUI", "What do you think it is?",
    IDR_CLICKGUI_PNG, "K", false, {"theme", "key", "watermark", "logo"}
) {
    currentMenu = this;
    this->ghostMainModule = new Module("main", "troll", IDR_COMBO_PNG, "");
    this->ghostMainModule->requiredLevel = SupportLevel::Basic;

    Listen(this, MouseEvent, &ClickGUI::onMouse)

    Listen(this, KeyEvent, &ClickGUI::onKey)
    ListenOrdered(this, RenderEvent, &ClickGUI::onRender, EventOrder::IMMEDIATE)
    Listen(this, SetupAndRenderEvent, &ClickGUI::onSetupAndRender)
}

ClickGUI::~ClickGUI() {
    if (currentMenu == this) currentMenu = nullptr;
}

void ClickGUI::onRender(RenderEvent &event) {
    if (const auto* language = Client::settings.getSettingByName<std::string>("language")) Language::choose(language->value);
    // Handle deferred close from the key handler thread safely on the render thread.
    // All shared state modifications (strings, maps, etc.) happen here on the render
    // thread to avoid data races with concurrent reads during rendering.
    if (pendingClose.exchange(false)) {
        // Mouse grab + active=false already done immediately in the key handler.
        // Only the unsafe state cleanup (strings, maps, ResetUIState) is deferred here.
        MC::lastMouseScroll = MouseAction::Release;
        leaveModulePage();
        CosmeticsPage::close();
        curr = "modules";
        if (pendingSaveScrollPos) {
            saved_acumilatedPos = pendingSavedAccumPos;
            saved_acumilatedBarPos = pendingSavedAccumBarPos;
        }
        FlarialGUI::ResetUIState();
        searchBarString.clear();
        // TextBoxes[0].text is not changed here: the input thread may be reading it. The search bar does it when it is drawn.

        // Clear ImGui's active widget and input queue so stale text input
        // doesn't carry over to the next frame's NewFrame() processing.
        if (ImGui::GetCurrentContext()) {
            ImGui::ClearActiveID();
            ImGui::GetIO().ClearInputKeys();
        }
    }

    float watermarkWidth = Constraints::RelativeConstraint(0.65);
    float watermarkHeight = Constraints::RelativeConstraint(0.25);

    if (editmenu) {
        D2D1_COLOR_F c = D2D1::ColorF(D2D1::ColorF::Black);
        c.a = 0.75f;
        FlarialGUI::RoundedRect(0, 0, c, MC::windowSize.x, MC::windowSize.y, 0, 0);
        FlarialGUI::FlarialTextWithFont(MC::windowSize.x / 2.f, 0.01f * MC::windowSize.y,
                                        L"Use the scroll wheel to resize modules by hovering over them.",
                                        0, 0, DWRITE_TEXT_ALIGNMENT_CENTER,
                                        Constraints::RelativeConstraint(0.128, "height", true),
                                        DWRITE_FONT_WEIGHT_NORMAL, false);
        FlarialGUI::FlarialTextWithFont(MC::windowSize.x / 2.f, 0.035f * MC::windowSize.y,
                                        FlarialGUI::to_wide(
                                            "To disable this menu press ESC or " + getOps<std::string>("editmenubind")).
                                        c_str(),
                                        0, 0, DWRITE_TEXT_ALIGNMENT_CENTER,
                                        Constraints::RelativeConstraint(0.128, "height", true),
                                        DWRITE_FONT_WEIGHT_NORMAL, false);
    }
    Vec2<float> watermarkPos = Constraints::CenterConstraint(watermarkWidth, watermarkHeight, "y", 1.175, 1.175);
    // TODO: add inventory screen to onRender?
    // watermark
    if (SDK::getCurrentScreen() == "inventory_screen" || SDK::getCurrentScreen().contains("chest"))
        if (Client::settings.getSettingByName<bool>("watermark")->value)
            FlarialGUI::image(IDR_TITLE_PNG, D2D1::RectF(watermarkPos.x, watermarkPos.y, watermarkPos.x + watermarkWidth,
                                                                 watermarkPos.y + watermarkHeight));


    if (FlarialGUI::scrollposmodifier == 0) {
        FlarialGUI::scrollposmodifier = Constraints::RelativeConstraint(0.1f);
    }

    // When viewing a module's settings page, lerp blur out so HUD modules
    // smoothly reappear and sliders can be previewed in real time.
    const bool onSettingsPage = (page.type != "normal");

    const bool isHome = curr == "home"; // The panel is not there yet

    if (this->active) {
        setEnabled(true);
        float openFactor = floorf(FlarialGUI::frameFactor * 100.0f) / 100.0f;
        FlarialGUI::lerp(baseHeightActual, isHome ? 0.00001f : 0.64f, (isHome ? 0.30f : 0.18f) * openFactor);
        if (isHome) FlarialGUI::lerp(baseHeightReal, 0.0001f, 0.22f * openFactor);

        if (onSettingsPage) {
            // Fade blur out when entering a settings page
            FlarialGUI::lerp(realBlurAmount, 0.00001f, 0.18f * openFactor);
        } else {
            FlarialGUI::lerp(realBlurAmount, Client::settings.getSettingByName<float>("blurintensity")->value,
                             0.18f * openFactor);
        }
    } else {
        float closeFactor = floorf(FlarialGUI::frameFactor * 100.0f) / 100.0f;
        FlarialGUI::lerp(baseHeightReal, 0.0001f, 0.22f * closeFactor);
        FlarialGUI::lerp(baseHeightActual, 0.00001f, 0.30f * closeFactor);
        FlarialGUI::lerp(realBlurAmount, 0.00001f, 0.30f * closeFactor);

        for (auto &box: FlarialGUI::TextBoxes) box.second.isActive = false;
    }

    // Render blur when there's any meaningful blur amount.
    bool shouldRenderBlur = !editmenu && realBlurAmount > 0.05f;
    if (shouldRenderBlur)
        Blur::RenderBlur(3, realBlurAmount);

    // Compute HUD fade opacity — inverse of blur progress.
    // As blur fades in, HUD elements smoothly fade out and vice versa.
    float maxBlur = Client::settings.getSettingByName<float>("blurintensity")->value;
    if (!editmenu && maxBlur > 0.001f) {
        hudOpacity = 1.0f - std::clamp(realBlurAmount / maxBlur, 0.0f, 1.0f);
    } else {
        hudOpacity = 1.0f;
    }
    blurActive = hudOpacity <= 0.01f;

    // Nothing can be clicked while the menu fades away: the mouse belongs to the game again
    const auto lewis = ModuleManager::getModule("Lewis");
    Menu::startFrame(this->active, lewis != nullptr && lewis->getOps<bool>("lewislogo") ? IDR_LEWIS_PNG : IDR_WHITE_LOGO_PNG);

    FlarialGUI::lerp(homeOpacity, this->active && isHome ? 1.f : 0.f, std::min(0.16f * FlarialGUI::frameFactor, 1.f));
    if (SwapchainHook::init && homeOpacity > 0.02f) follow(Menu::drawHome(homeOpacity));

    if (SwapchainHook::init && baseHeightActual > 0.1f) {
        /* The panel: a bar on the left, and the page */

        float baseWidth = Constraints::RelativeConstraint(0.81);

        if (this->active && !isHome) {
            FlarialGUI::lerp(baseHeightReal, 0.64f, 0.28f * floorf(FlarialGUI::frameFactor * 100.0f) / 100.0f);
        }

        float baseHeight = Constraints::RelativeConstraint(baseHeightReal);
        const float barWidth = Menu::size(0.185f);
        Vec2<float> center = Constraints::CenterConstraint(baseWidth, baseHeight, "r", 1, 1);
        center.x += barWidth / 2; // The middle of the screen is the one of the bar and the page together

        Vec2<float> round = Constraints::RoundingConstraint(30, 30);
        const Menu::Area whole{center.x - barWidth, center.y, baseWidth + barWidth, baseHeight};
        FlarialGUI::ShadowRect(Vec2{whole.x, whole.y}, Vec2{whole.width, whole.height}, D2D1::ColorF(0.f, 0.f, 0.f, 0.6f), round.x, 14);
        Menu::box(whole, ClickGUI::getColor("secondary3"), round.x);
        Menu::box({whole.x, whole.y, barWidth, whole.height}, ClickGUI::getColor("secondary4"), round.x, ImDrawFlags_RoundCornersLeft);
        Menu::outline(whole, Menu::color("secondary1", 0.8f), round.x, std::max(1.f, Menu::size(0.0014f)));

        // What the panel contains appears when there is enough room for it
        const float pageOpacity = std::clamp((baseHeightReal - 0.5f) / 0.13f, 0.f, 1.f);
        const bool isModulePage = page.type != "normal";
        const Menu::Page current = isModulePage || curr == "modules" ? Menu::Page::Mods
                                   : curr == "cosmetics"             ? Menu::Page::Cosmetics
                                   : curr == "scripting"             ? Menu::Page::Scripts
                                   : curr == "settings"              ? Menu::Page::Settings
                                                                     : Menu::Page::None; // On the way back to the first screen
        Menu::Page wanted = Menu::Page::None;
        if (pageOpacity > 0) {
            if (ModuleManager::cguiRefresh.exchange(false) || ModuleManager::modulesVector.empty()) ModuleManager::updateModulesVector();
            const auto enabled = std::ranges::count_if(ModuleManager::modulesVector, [](const auto& module) { return module->isEnabled(); });
            FlarialGUI::PushImClipRect(D2D1::RectF(whole.x, whole.y, whole.x + whole.width, whole.y + whole.height));
            wanted = Menu::drawSideBar({whole.x, whole.y, barWidth, whole.height}, current, std::to_string(enabled) + Language::of(" mods enabled"), pageOpacity);
            FlarialGUI::PopImClipRect();
        }

        FlarialGUI::PushSize(center.x, center.y, baseWidth, Constraints::RelativeConstraint(baseHeightActual));

        /* The line above the page: its name, what it shows and the search */

        float navigationBarWidth = Constraints::RelativeConstraint(1.235f);
        float navigationBarHeight = Constraints::RelativeConstraint(0.124f);
        float navx = Constraints::PercentageConstraint(0.013f, "left");
        float navy = Constraints::PercentageConstraint(0.019f, "top");
        FlarialGUI::PushSize(navx, navy, navigationBarWidth, navigationBarHeight);
        if (pageOpacity > 0) {
            const std::string title = Language::of(isModulePage ? "Options" : curr == "modules" ? "Mods" : curr == "cosmetics" ? "Cosmetics" : curr == "scripting" ? "Scripts" : curr == "settings" ? "Settings" : "");
            constexpr float letters = 0.026f;
            const float left = navx + Menu::size(0.01f);
            Menu::write(title, {left, navy, Menu::size(0.3f), navigationBarHeight}, letters, Menu::color("globalText", pageOpacity), DWRITE_TEXT_ALIGNMENT_LEADING, true);
            const float titleWidth = FlarialGUI::getFlarialTextSize(FlarialGUI::to_wide(title).c_str(), 0, 0, DWRITE_TEXT_ALIGNMENT_LEADING, Menu::size(letters) / 0.18f, DWRITE_FONT_WEIGHT_BOLD).x;
            Menu::Area chip{left + std::min(titleWidth, Menu::size(0.3f)) + Menu::size(0.018f), navy + (navigationBarHeight - Menu::size(0.027f)) / 2, 0, Menu::size(0.027f)};
            if (isModulePage) {
                if (Menu::chip(Language::of("Back"), chip, false, pageOpacity)) wanted = Menu::Page::Mods;
            } else if (curr == "modules") {
                constexpr std::array<std::pair<const char*, ModFilter>, 5> filters{{{"All", ModFilter::All}, {"HUD", ModFilter::Hud}, {"Gameplay", ModFilter::Gameplay}, {"Enabled", ModFilter::Enabled}, {"Favorites", ModFilter::Favorites}}};
                for (const auto& [name, kind] : filters) {
                    if (Menu::chip(Language::of(name), chip, filter == kind, pageOpacity)) {
                        filter = kind;
                        accumilatedPos = 0;
                    }
                    chip.x += chip.width + Menu::size(0.007f);
                }
            } else if (curr == "scripting" && Menu::chip(Language::of("Open the folder"), chip, false, pageOpacity)) {
                PlatformUtils::openFolder(std::filesystem::path(Utils::getClientPath()) / "Scripts");
            }
        }

        const float h = Constraints::RelativeConstraint(0.42, "height");
        ClickGUIElements::SearchBar(0, searchBarString, 12, Constraints::PercentageConstraint(0.022, "right"), navy + navigationBarHeight / 2.0f - h / 2.0f);
        FlarialGUI::PopSize();

        /* The page */

        const auto fade = [&](float& opacity, const bool isShown) { FlarialGUI::lerp(opacity, isShown ? 1.f : 0.f, std::min((isShown ? 0.12f : 0.3f) * FlarialGUI::frameFactor, 1.f)); };
        fade(modcardOpacity, !isModulePage && curr == "modules");
        fade(scriptingOpacity, !isModulePage && curr == "scripting");
        fade(cosmeticsOpacity, !isModulePage && curr == "cosmetics");
        if (curr == "settings" || isModulePage) {
            FlarialGUI::lerp(settingsOpacity, 1.0f, 0.1f * FlarialGUI::frameFactor);
            FlarialGUI::lerp(settingsOffset, 0.0f, 0.245f * FlarialGUI::frameFactor);
        } else {
            FlarialGUI::lerp(settingsOpacity, 0.0f, std::min(0.3f * FlarialGUI::frameFactor, 1.f));
            FlarialGUI::lerp(settingsOffset, Constraints::RelativeConstraint(2.f, "height", true), 0.08f * FlarialGUI::frameFactor);
        }

        const float viewTop = navy + navigationBarHeight + Menu::size(0.002f);
        const Menu::Area view{center.x, viewTop, baseWidth, std::max(0.f, center.y + baseHeight - viewTop - Menu::size(0.012f))};
        const float margin = Menu::size(0.018f);

        // Only one of them at a time: they share the position of the scroll
        if (!isModulePage && curr == "modules" && pageOpacity > 0) {
            std::vector<std::shared_ptr<Module>> shown;
            for (const auto& module : ModuleManager::modulesVector) if (matchesSearch(*module, searchBarString) && passesFilter(*module)) shown.push_back(module);
            drawModCards(shown, view, modcardOpacity * pageOpacity);
        } else if (!isModulePage && curr == "scripting" && pageOpacity > 0) {
            const auto scripts = ScriptManager::getLoadedModules();
            drawModCards({scripts.begin(), scripts.end()}, view, scriptingOpacity * pageOpacity);
        } else if (!isModulePage && curr == "cosmetics" && pageOpacity > 0) {
            CosmeticsPage::draw({view.x + margin, view.y, view.width - 2 * margin, view.height}, cosmeticsOpacity * pageOpacity);
        }

        if (page.type == "normal") {
            /* SETTINGS RENDER */

            if (curr == "settings" && settingsOpacity > 0.05f) {
                FlarialGUI::PushSize(center.x, center.y, baseWidth, baseHeight);

                float rectXNoOff = Constraints::PercentageConstraint(0.015, "left");
                float rectX = Constraints::PercentageConstraint(0.015, "left") + settingsOffset;
                float rectY = Constraints::PercentageConstraint(0.167, "top");
                float rectWidth = Constraints::RelativeConstraint(0.965, "width");
                float rectHeight = Constraints::RelativeConstraint(0.85);
                round = Constraints::RoundingConstraint(38.f, 38.5f);

                float anotherRectHeight = Constraints::RelativeConstraint(0.8105);
                float anotherRectWidth = Constraints::RelativeConstraint(0.972, "width");

                D2D1_COLOR_F colorThing = ClickGUI::getColor("secondary2");

                D2D1_RECT_F rect = {rectXNoOff, rectY, rectXNoOff + anotherRectWidth, rectY + anotherRectHeight};
                FlarialGUI::PushImClipRect(rect);

                FlarialGUI::RoundedRect(rectX, rectY, colorThing,
                                        anotherRectWidth, anotherRectHeight, round.x, round.x);

                FlarialGUI::PopImClipRect();

                D2D1_COLOR_F bruv = ClickGUI::getColor("secondary1");
                D2D1_COLOR_F textCol = ClickGUI::getColor("globalText");

                FlarialGUI::PopSize();

                FlarialGUI::PushSize(rectXNoOff + Constraints::SpacingConstraint(0.0085, rectWidth),
                                     rectY + Constraints::SpacingConstraint(0.01, rectWidth), rectWidth,
                                     rectHeight);


                float toggleX = Constraints::PercentageConstraint(0.019, "left");
                float toggleY = Constraints::PercentageConstraint(0.10, "top");

                const float scrollviewWidth = Constraints::RelativeConstraint(0.12, "height", true);


                FlarialGUI::ScrollBar(toggleX, toggleY, 140, Constraints::SpacingConstraint(20.5, scrollviewWidth), 2);
                FlarialGUI::SetScrollView(toggleX, Constraints::PercentageConstraint(0.00, "top"),
                                          Constraints::RelativeConstraint(1.0, "width"),
                                          Constraints::RelativeConstraint(0.88f, "height"));

                FlarialGUI::PopSize();

                FlarialGUI::PushSize(rectX + Constraints::SpacingConstraint(0.0085, rectWidth),
                                     rectY + Constraints::SpacingConstraint(0.01, rectWidth), rectWidth,
                                     rectHeight);

                // The list below only changes activeConfig: the switch itself happens here
                if (Client::activeConfig != Client::settings.getSettingByName<std::string>("currentConfig")->value) {
                    Client::switchConfig(std::string(Client::activeConfig));
                    FlarialGUI::UnsetScrollView();
                    FlarialGUI::PopSize();
                    FlarialGUI::PopSize();
                    return;
                }
                Module *c = this->ghostMainModule;
                c->addHeader("Config Manager");
                c->addDropdown("Selected Config", "", Client::getConfigs(), Client::activeConfig);
                c->addButton("Add a new config", "", "ADD", []() {
                    std::random_device rd;
                    std::mt19937 gen(rd());

                    std::uniform_int_distribution<> distrib(1000, 9000);

                    int random_number = distrib(gen);
                    std::string configname = "config-" + std::to_string(random_number) + ".json";
                    if (Client::createConfig(configname)) FlarialGUI::Notify("Created & loaded: " + configname);
                });
                c->addButton("Remove selected config", "DELETES YOUR CURRENT CONFIG", "DELETE", []() {
                    if (Client::settings.getSettingByName<std::string>("currentConfig")->value != "default.json") {
                        std::string to = Client::settings.getSettingByName<std::string>("currentConfig")->value;
                        Client::deleteConfig(to);
                        FlarialGUI::Notify("Deleted " + to);
                    } else {
                        FlarialGUI::Notify("Cannot delete default config.");
                    }
                });
                c->addButton("Reload Configs", "Reloads the configs of all modules.", "RELOAD", []() {
                    Client::reloadConfig();
                    std::string to = Client::settings.getSettingByName<std::string>("currentConfig")->value;
                    FlarialGUI::Notify("Reloaded " + to);
                });
                c->extraPadding();

                c->addHeader("Keybinds");
                c->addKeybind("Eject Keybind", "",
                              Client::settings.getSettingByName<std::string>("ejectKeybind")->value);

                c->extraPadding();

                c->addHeader("Fonts");
                c->addToggle("Pixelate Fonts (Enable For MC Font)", "",
                             Client::settings.getSettingByName<bool>("pixelateFonts")->value);
                c->addTextBox("ClickGUI", "", Client::settings.getSettingByName<std::string>("fontname")->value, 48);
                c->addSlider("Universal Font Scale", "",
                             Client::settings.getSettingByName<float>("gui_font_scale")->value, 2.f, 0.5f, true);
                c->addTextBox("Modules", "", Client::settings.getSettingByName<std::string>("mod_fontname")->value, 48);
                c->addSlider("Universal Font Scale", "",
                             Client::settings.getSettingByName<float>("modules_font_scale")->value, 2.f, 0.5f, true);
                c->addToggle("Override Font Weight", "",
                             Client::settings.getSettingByName<bool>("overrideFontWeight")->value);
                c->addDropdown("Font Weight", "Bold, Thin, etc.",
                               {"Bold", "Normal", "SemiBold", "ExtraBold", "Medium", "Light", "ExtraLight"},
                               Client::settings.getSettingByName<std::string>("fontWeight")->value);
                c->extraPadding();


                c->addHeader("Rendering");

                c->addToggle("Unlimited FPS", "Ignores the V-Sync of the game. Turn it off if the picture tears.",
                             Client::settings.getSettingByName<bool>("unlimitedfps")->value);
                c->addToggle("High Priority", "The game goes before the other open programs, for steadier FPS.",
                             Client::settings.getSettingByName<bool>("highPriority")->value);
                if (GameSupport::has(SupportLevel::Full)) {
                    c->addToggle("Better Frames", "Uses DirectX 11, without ray tracing. Restart the game to apply.",
                                 Client::settings.getSettingByName<bool>("killdx")->value);
                    c->addButton("Reload Scripts", "", "RELOAD", []() { ModuleManager::restartModules = true; });
                }
                c->addToggle("Disable Animations", "", Client::settings.getSettingByName<bool>("disableanims")->value);
                c->addSlider("UI Blur Intensity", "", Client::settings.getSettingByName<float>("blurintensity")->value,
                             25.f);
                c->addSlider("Chroma / RGB Speed", "", Client::settings.getSettingByName<float>("rgb_speed")->value,
                             10.f);
                c->addSlider("Chroma / RGB Saturation", "",
                             Client::settings.getSettingByName<float>("rgb_saturation")->value, 1.f);
                c->addSlider("Chroma / RGB Value", "", Client::settings.getSettingByName<float>("rgb_value")->value,
                             1.f);
                c->addToggle("Inventory Watermark", "", Client::settings.getSettingByName<bool>("watermark")->value);
                c->addToggle("Enabled Modules on Top", "",
                             Client::settings.getSettingByName<bool>("enabledModulesOnTop")->value);
                c->addToggle("No UI Icons / Images", "",
                             Client::settings.getSettingByName<bool>("noicons")->value);
                c->addToggle("Disable UI Shadows", "",
                             Client::settings.getSettingByName<bool>("noshadows")->value);

                c->extraPadding();

                c->addHeader("Misc");
                c->addDropdown("Language", "The language of this menu.", {"Automatic", "Français", "English"}, Client::settings.getSettingByName<std::string>("language")->value);
                c->addToggle("Hide Modules when F1",
                             "Hide Hud will also Hide Modules",
                             Client::settings.getSettingByName<bool>("hideHudAndMods")->value);
                c->addToggle("Save Scroll Position",
                             "Save scroll position in ClickGUI",
                             Client::settings.getSettingByName<bool>("saveScrollPos")->value);
                c->addSlider("Page Up/Down Scroll Speed",
                             "How much to scroll when pressing Page Up or Page Down keys",
                             Client::settings.getSettingByName<float>("pageScrollMultiplier")->value, 15.0f, 1.0f);
                c->addToggle("Auto Search ClickGUI",
                             "Start searching for modules already when you press a key in ClickGUI",
                             Client::settings.getSettingByName<bool>("autosearch")->value);
                c->addToggle("Resettable Settings",
                             "Allows settings to be reset by left clicking and then right clicking",
                             Client::settings.getSettingByName<bool>("resettableSettings")->value);
                c->addToggle("Snapping Lines", "Y'know, those pink lines in edit mode.",
                             Client::settings.getSettingByName<bool>("snappinglines")->value);
                c->addToggle("Center Cursor", "Centers your cursor everytime you open your inventory, etc.",
                             Client::settings.getSettingByName<bool>("centreCursor")->value);
                c->addToggle("Clear Text Box When Clicked", "",
                             Client::settings.getSettingByName<bool>("clearTextBoxWhenClicked")->value);

                c->resetPadding();

                FlarialGUI::UnsetScrollView();
                FlarialGUI::PopSize();
            }

            /* SETTINGS RENDER END */
        }

        std::shared_ptr<Module> settingMod = ModuleManager::getModule(page.module);
        if (!settingMod) {
            settingMod = ScriptManager::getModuleByName(ScriptManager::getLoadedModules(), page.module);
        }


        if (settingMod && page.type != "normal" && settingsOpacity > 0.05f) {
            FlarialGUI::PushSize(center.x, center.y, baseWidth, baseHeight);

            float rectXNoOff = Constraints::PercentageConstraint(0.015, "left");
            float rectX = Constraints::PercentageConstraint(0.015, "left") + settingsOffset;
            float rectY = Constraints::PercentageConstraint(0.167, "top");
            float rectWidth = Constraints::RelativeConstraint(0.965, "width");
            float rectHeight = Constraints::RelativeConstraint(0.85);
            round = Constraints::RoundingConstraint(38.f, 38.5f);

            float anotherRectHeight = Constraints::RelativeConstraint(0.8105);
            float anotherRectWidth = Constraints::RelativeConstraint(0.972, "width");

            D2D1_COLOR_F colorThing = ClickGUI::getColor("secondary2");

            D2D1_RECT_F rect = {rectXNoOff, rectY, rectXNoOff + anotherRectWidth, rectY + anotherRectHeight};
            FlarialGUI::PushImClipRect(rect);

            FlarialGUI::RoundedRect(rectX, rectY, colorThing,
                                    anotherRectWidth, anotherRectHeight, round.x, round.x);

            FlarialGUI::PopImClipRect();

            D2D1_COLOR_F bruv = ClickGUI::getColor("secondary1");
            D2D1_COLOR_F textCol = ClickGUI::getColor("globalText");

            FlarialGUI::PopSize();

            FlarialGUI::PushSize(rectX + Constraints::SpacingConstraint(0.0085, rectWidth),
                                 rectY + Constraints::SpacingConstraint(0.01, rectWidth), rectWidth,
                                 rectHeight);

            // Module's settingsRender handles its own scroll view via initSettingsPage()
            // No need to set up an outer scroll view here - it would conflict
            settingMod->settingsRender(settingsOffset);

            FlarialGUI::PopSize();

            if (!FlarialGUI::activeColorPickerWindows) {
                float childHeight = Constraints::SpacingConstraint(0.3, rectHeight);
                float childWidth = Constraints::SpacingConstraint(0.45, rectWidth);
                std::pair<float, float> centered = centerChildRectangle(rectWidth, rectHeight, childWidth,
                                                                        childHeight);

                round = Constraints::RoundingConstraint(25, 25);

                float buttonWidth = Constraints::RelativeConstraint(0.19f, "width");
                float buttonHeight = Constraints::RelativeConstraint(0.1f, "height");
                float spacingX = Constraints::RelativeConstraint(0.03);

                std::pair<float, float> thingYes = centerChildRectangle(childWidth, childHeight, buttonWidth,
                                                                        buttonHeight);


                textCol.a = settingsOpacity;
                if (FlarialGUI::RoundedButton(0, spacingX + centered.first + rectX - settingsOffset,
                                              thingYes.second + rectHeight + rectY -
                                              Constraints::RelativeConstraint(0.06f), colorThing, textCol, L"RESET ALL",
                                              buttonWidth, buttonHeight, round.x, round.x)) {
                    auto currentModule = ModuleManager::getModule(page.module);
                    if (currentModule != nullptr) {
                        bool wasEnabled = currentModule->isEnabled();
                        currentModule->enabledState = false; // THIS MIGHT BE WITH DELAY !!!
                        currentModule->active = false;
                        currentModule->settings.reset();
                        currentModule->postLoad(true);
                        FlarialGUI::ResetUIState();
                        if (wasEnabled) {
                            currentModule->settings.setValue("enabled", true);
                            currentModule->enabledState = true;
                        }
                        Client::SaveSettings();
                        Client::LoadSettings();
                        FlarialGUI::Notify("Reset all settings of " + currentModule->name);
                    }
                }


                if (FlarialGUI::RoundedButton(
                    1, -spacingX + centered.first + rectX + childWidth - buttonWidth - settingsOffset,
                    thingYes.second + rectHeight + rectY - Constraints::RelativeConstraint(0.06f), colorThing, textCol,
                    L"RESET POS", buttonWidth, buttonHeight, round.x, round.x)) {
                    auto currentModule = ModuleManager::getModule(page.module);
                    if (currentModule != nullptr) {
                        currentModule->settings.deleteSetting("percentageX");
                        currentModule->settings.deleteSetting("percentageY");
                        currentModule->defaultConfig();
                        FlarialGUI::ResetUIState();
                    }
                }
            }
        }
        FlarialGUI::PopSize(); // Pops base rect

        follow(wanted); // At the end, because it changes what is drawn above
    }
    Menu::finishFrame();

    if (realBlurAmount < 0.1f) setEnabled(false);

    FlarialGUI::inMenu = this->enabledState;

    FlarialGUI::displayToolTips();
    FlarialGUI::NotifyHeartbeat();
}
