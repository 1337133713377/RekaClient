#include "../../../../../Module/Modules/ClickGUI/Elements/ClickGUIElements.hpp"
#include "Client/Language/Language.hpp"
#include "../../../../../Module/Modules/ClickGUI/Elements/Menu.hpp"
#include "../../../../../Module/Modules/ClickGUI/ClickGUI.hpp"

#include <unordered_map>

void ClickGUIElements::ModCard(const float x, const float y, Module* mod, const int iconId, const int index, const bool visible, const float opacity) {
    if (!visible) return;

    const Menu::Area area{x, y, Menu::size(Menu::modCardWidth), Menu::size(Menu::modCardHeight)};
    const float shownY = FlarialGUI::isInScrollView ? y + FlarialGUI::scrollpos : y;
    const auto* favorite = mod->settings.getSettingByName<bool>("favorite");

    static std::unordered_map<std::string, float> glows; // By name: the order of the cards changes
    const Menu::ModCard card{.name = mod->name, .icon = iconId, .isEnabled = mod->isEnabled(), .isFavorite = favorite && favorite->value, .glow = &glows[mod->name]};
    const Menu::ModCardClick click = Menu::drawModCard(area, card, opacity);

    // Neither over the two buttons, nor over what the scroll hides
    const Menu::Area top{x, y, area.width, area.height * 0.63f};
    if (Menu::isHovered(top)) {
        mod->checkForRightClickAndOpenSettings(x, shownY, area.width, area.height);
        FlarialGUI::Tooltip("mod_" + FlarialGUI::cached_to_string(index), x, shownY, Language::of(mod->tooltip), top.width, top.height, true, false, std::chrono::milliseconds(1));
    }

    switch (click) {
        case Menu::ModCardClick::Toggle:
            // Queued, because a module cannot be stopped while everything is being drawn
            if (ClickGUI::baseHeightActual > 0.6f)
                ModuleManager::queueToggle(ModuleManager::getModule(mod->name), !mod->settings.getSettingByName<bool>("enabled")->value);
            break;
        case Menu::ModCardClick::Favorite:
            mod->getOps<bool>("favorite") = !mod->getOps<bool>("favorite");
            ModuleManager::cguiRefresh = true;
            break;
        case Menu::ModCardClick::Options:
            FlarialGUI::TextBoxes[0].isActive = false;
            ClickGUI::page.type = "settings";
            ClickGUI::page.module = mod->name;
            ClickGUI::curr = "settings";
            ClickGUI::saved_acumilatedPos = ClickGUI::accumilatedPos;
            ClickGUI::saved_acumilatedBarPos = ClickGUI::accumilatedBarPos;
            FlarialGUI::scrollpos = 0;
            FlarialGUI::barscrollpos = 0;
            ClickGUI::accumilatedPos = 0;
            ClickGUI::accumilatedBarPos = 0;
            break;
        default: break;
    }
}
