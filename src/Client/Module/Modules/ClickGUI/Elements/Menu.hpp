#pragma once

#include <string>

#include <Client/GUI/Engine/Engine.hpp>

/// The look of the menu. These functions draw one piece each and say what was clicked: what happens next is decided elsewhere.
/// The sizes are parts of the height of the window, so that the menu looks the same on every screen.
namespace Menu {
    struct Area {
        float x = 0, y = 0, width = 0, height = 0;
    };

    enum class Page { None, Home, Mods, Cosmetics, Settings, Scripts, EditHud };

    /// Part of the height of the window, in pixels.
    float size(float part);

    /// The colors come from the settings of the menu. The opacity is multiplied by the given one.
    D2D1_COLOR_F color(const char* name, float opacity = 1);
    D2D1_COLOR_F withOpacity(D2D1_COLOR_F color, float opacity);

    /// True under the cursor. What is outside of the scroll view does not count.
    bool isHovered(const Area& area);
    /// True once for each click, which nothing else receives afterwards. The cursor becomes a hand over the area.
    bool isClicked(const Area& area);
    /// To call once per frame, before and after everything else. The second one puts the right cursor.
    void startFrame(bool canClick, int logo);
    void finishFrame();

    void box(const Area& area, D2D1_COLOR_F color, float radius = 0, ImDrawFlags corners = ImDrawFlags_RoundCornersAll);
    void outline(const Area& area, D2D1_COLOR_F color, float radius, float thickness);
    /// In the middle of the height of the area. The size is the one of the letters.
    void write(const std::string& text, const Area& area, float size, D2D1_COLOR_F color, DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_CENTER, bool isBold = false);
    void icon(int resource, const Area& area, D2D1_COLOR_F color);
    void hanger(const Area& area, D2D1_COLOR_F color); ///< The icon of the cosmetics

    /// A choice among others, on a line. Returns true when it was clicked. The width follows the text and is written in the area.
    bool chip(const std::string& text, Area& area, bool isChosen, float opacity);
    /// A button with a text. Returns true when it was clicked.
    bool button(const std::string& text, const Area& area, D2D1_COLOR_F color, float opacity, float letters = 0.0145f);

    /// The first screen: the name of the client and a few large buttons.
    Page drawHome(float opacity);

    /// The bar on the left of the panel. Returns the page that was chosen, or None.
    Page drawSideBar(const Area& area, Page current, const std::string& footer, float opacity);

    struct ModCard {
        std::string name;
        int icon = 0;
        bool isEnabled = false;
        bool isFavorite = false;
        float* glow = nullptr; ///< From 0 to 1, kept from a frame to the next one: how much the cursor is over the card
    };
    enum class ModCardClick { None, Toggle, Options, Favorite };
    constexpr float modCardWidth = 0.178f;
    constexpr float modCardHeight = 0.141f;
    ModCardClick drawModCard(const Area& area, const ModCard& card, float opacity);
}
