#include "Menu.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include <Assets/Assets.hpp>
#include <Client/Language/Language.hpp>
#include <Client/Module/Modules/ClickGUI/ClickGUI.hpp>
#include <Utils/WinrtUtils.hpp>

// Several files are compiled together: these names must stay in here.
namespace Menu {
namespace {
    bool wantsHand = false; ///< The cursor is over something that can be clicked, in this frame
    bool hasHand = false;
    bool acceptsClicks = false;
    int logo = IDR_WHITE_LOGO_PNG;

    void drawLogo(const Area& area, const float opacity) {
        Menu::icon(logo, area, logo == IDR_WHITE_LOGO_PNG ? Menu::color("logo", opacity) : D2D1::ColorF(1.f, 1.f, 1.f, opacity));
    }

    float scrollOffset() { return FlarialGUI::isInScrollView ? FlarialGUI::scrollpos : 0; }

    Area inside(const Area& area, const float margin) { return {area.x + margin, area.y + margin, area.width - 2 * margin, area.height - 2 * margin}; }
    Area middle(const Area& area, const float width, const float height) {
        return {area.x + (area.width - width) / 2, area.y + (area.height - height) / 2, width, height};
    }

    /// Goes from 0 to 1 while the cursor is there, and back. One value for each button of the menu, found with its number.
    float& hoverAmount(const size_t index) {
        static std::array<float, 32> amounts{};
        return amounts[index % amounts.size()];
    }
    float follow(float& amount, const bool isUp) {
        FlarialGUI::lerp(amount, isUp ? 1.f : 0.f, std::min(0.2f * FlarialGUI::frameFactor, 1.f));
        return amount;
    }
}
}

float Menu::size(const float part) { return MC::windowSize.y * part; }

D2D1_COLOR_F Menu::withOpacity(D2D1_COLOR_F color, const float opacity) {
    color.a *= opacity;
    return color;
}

D2D1_COLOR_F Menu::color(const char* name, const float opacity) { return withOpacity(ClickGUI::getColor(name), opacity); }

bool Menu::isHovered(const Area& area) {
    if (FlarialGUI::isInScrollView) {
        const D2D1_RECT_F& view = FlarialGUI::ScrollViewRect;
        if (!FlarialGUI::CursorInRect(view.left, view.top, view.right - view.left, view.bottom - view.top)) return false;
    }
    return FlarialGUI::CursorInRect(area.x, area.y + scrollOffset(), area.width, area.height);
}

bool Menu::isClicked(const Area& area) {
    if (!acceptsClicks || FlarialGUI::activeColorPickerWindows || !isHovered(area)) return false;
    wantsHand = true;
    if (MC::mouseButton != MouseButton::Left || MC::held) return false;
    MC::mouseButton = MouseButton::None;
    return true;
}

void Menu::startFrame(const bool canClick, const int logoResource) {
    acceptsClicks = canClick;
    logo = logoResource;
    wantsHand = false;
}

void Menu::finishFrame() {
    // Only on a change: the controls of the settings choose the cursor too
    if (wantsHand != hasHand) {
        using winrt::Windows::UI::Core::CoreCursorType;
        WinrtUtils::setCursorTypeThreaded(wantsHand ? CoreCursorType::Hand : CoreCursorType::Arrow);
        hasHand = wantsHand;
    }
}

void Menu::box(const Area& area, const D2D1_COLOR_F color, const float radius, const ImDrawFlags corners) {
    if (color.a > 0.004f) FlarialGUI::RoundedRect(area.x, area.y, color, area.width, area.height, radius, radius, corners);
}

void Menu::outline(const Area& area, const D2D1_COLOR_F color, const float radius, const float thickness) {
    if (color.a <= 0.004f) return;
    const float y = area.y + scrollOffset();
    ImGui::GetBackgroundDrawList()->AddRect(ImVec2(area.x, y), ImVec2(area.x + area.width, y + area.height), FlarialGUI::D2DColorToImColor(color), radius,
                                            ImDrawFlags_RoundCornersAll, thickness);
}

void Menu::write(const std::string& text, const Area& area, const float letters, const D2D1_COLOR_F color, const DWRITE_TEXT_ALIGNMENT alignment, const bool isBold) {
    if (color.a <= 0.004f) return;
    constexpr float pixelsForEachUnit = 0.18f; // See prepareText() in Text.cpp
    const auto weight = isBold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL;
    const std::wstring wide = FlarialGUI::to_wide(text);
    float fontSize = size(letters) / pixelsForEachUnit;
    const float width = FlarialGUI::getFlarialTextSize(wide.c_str(), area.width, area.height, alignment, fontSize, weight).x;
    if (width > area.width && width > 0) fontSize *= area.width / width; // Long names become smaller
    FlarialGUI::FlarialTextWithFont(area.x, area.y, wide.c_str(), area.width, area.height, alignment, fontSize, weight, color, false);
}

void Menu::icon(const int resource, const Area& area, const D2D1_COLOR_F color) {
    if (color.a > 0.004f)
        FlarialGUI::image(resource, D2D1::RectF(area.x, area.y, area.x + area.width, area.y + area.height), "PNG", true, FlarialGUI::D2DColorToImColor(color));
}

void Menu::hanger(const Area& area, const D2D1_COLOR_F color) {
    if (color.a <= 0.004f) return;
    const float scale = area.height / 24;
    const auto at = [&](const float x, const float y) { return ImVec2(area.x + x * scale, area.y + scrollOffset() + y * scale); };
    const ImU32 paint = FlarialGUI::D2DColorToImColor(color);
    auto* list = ImGui::GetBackgroundDrawList();
    list->PathArcTo(at(12, 5.7f), 2.7f * scale, IM_PI, IM_PI * 2.5f - 0.35f, 12);
    list->PathLineTo(at(12, 11));
    list->PathStroke(paint, 0, 2 * scale);
    const std::array points{at(12, 11), at(21, 17), at(20, 19.5f), at(4, 19.5f), at(3, 17)};
    list->AddPolyline(points.data(), static_cast<int>(points.size()), paint, ImDrawFlags_Closed, 2 * scale);
}

bool Menu::chip(const std::string& text, Area& area, const bool isChosen, const float opacity) {
    constexpr float letters = 0.0135f;
    area.width = FlarialGUI::getFlarialTextSize(FlarialGUI::to_wide(text).c_str(), 0, area.height, DWRITE_TEXT_ALIGNMENT_CENTER, size(letters) / 0.18f, DWRITE_FONT_WEIGHT_NORMAL).x + size(0.02f);
    const bool hovered = isHovered(area);
    box(area, isChosen ? color("primary1", opacity) : color("secondary1", opacity * (hovered ? 1 : 0.55f)), area.height / 2);
    write(text, area, letters, color("globalText", opacity * (isChosen || hovered ? 1 : 0.75f)));
    return isClicked(area);
}

bool Menu::button(const std::string& text, const Area& area, const D2D1_COLOR_F color, const float opacity, const float letters) {
    const float radius = size(0.006f);
    box(area, withOpacity(color, opacity), radius);
    if (isHovered(area)) box(area, D2D1::ColorF(1.f, 1.f, 1.f, 0.1f * opacity), radius);
    write(text, area, letters, Menu::color("globalText", opacity), DWRITE_TEXT_ALIGNMENT_CENTER, true);
    return isClicked(area);
}

Menu::Page Menu::drawHome(const float opacity) {
    Page chosen = Page::None;
    box({0, 0, MC::windowSize.x, MC::windowSize.y}, D2D1::ColorF(0.03f, 0.02f, 0.06f, 0.45f * opacity));
    const float centerX = MC::windowSize.x / 2;
    const float slide = size(0.03f) * (1 - opacity); // Everything comes up a little while it appears
    const float top = MC::windowSize.y / 2 - size(0.17f) + slide;

    const float mark = size(0.15f);
    drawLogo({centerX - mark / 2, top, mark, mark}, opacity);
    write("REKACLIENT", {centerX - size(0.3f), top + size(0.155f), size(0.6f), size(0.05f)}, 0.044f, color("globalText", opacity), DWRITE_TEXT_ALIGNMENT_CENTER, true);

    const auto tile = [&](const Area& area, const size_t index, const D2D1_COLOR_F& base, const Page page) {
        const float amount = follow(hoverAmount(index), isHovered(area));
        const float radius = size(0.009f);
        box(area, withOpacity(base, opacity), radius);
        box(area, D2D1::ColorF(1.f, 1.f, 1.f, 0.1f * amount * opacity), radius);
        outline(area, D2D1::ColorF(1.f, 1.f, 1.f, (0.14f + 0.36f * amount) * opacity), radius, std::max(1.f, size(0.0012f)));
        if (isClicked(area)) chosen = page;
        return withOpacity(color("globalText"), opacity * (0.82f + 0.18f * amount));
    };

    // One wide button, and square ones on each side
    const float height = size(0.054f), gap = size(0.009f), wide = size(0.2f);
    const float y = top + size(0.225f);
    const D2D1_COLOR_F dark = D2D1::ColorF(0.055f, 0.05f, 0.075f, 0.72f);
    const Area mods{centerX - wide / 2, y, wide, height};
    write(Language::of("MODS"), mods, 0.022f, tile(mods, 0, color("primary1"), Page::Mods), DWRITE_TEXT_ALIGNMENT_CENTER, true);

    const auto square = [&](const float x, const size_t index, const Page page, const char* name, const int resource) {
        const Area area{x, y, height, height};
        const D2D1_COLOR_F paint = tile(area, index, dark, page);
        const Area drawing = middle(area, height * 0.46f, height * 0.46f);
        if (resource) icon(resource, drawing, paint);
        else hanger(drawing, paint);
        const float amount = hoverAmount(index);
        write(Language::of(name), {x - height, y + height + size(0.006f), 3 * height, size(0.022f)}, 0.0145f, color("globalText", opacity * amount));
    };
    square(mods.x - 2 * (height + gap), 1, Page::Settings, "Settings", IDR_SETTINGS_WHITE_PNG);
    square(mods.x - (height + gap), 2, Page::Cosmetics, "Cosmetics", 0);
    square(mods.x + wide + gap, 3, Page::EditHud, "Move the HUD", IDR_STYLUS_WHITE_PNG);
    square(mods.x + wide + height + 2 * gap, 4, Page::Scripts, "Scripts", IDR_SCRIPTING_WHITE_PNG);
    return chosen;
}

Menu::Page Menu::drawSideBar(const Area& area, const Page current, const std::string& footer, const float opacity) {
    Page chosen = Page::None;
    const float margin = size(0.014f);

    const float mark = size(0.036f);
    const Area home{area.x + margin, area.y + size(0.02f), area.width - 2 * margin, mark};
    drawLogo({home.x + size(0.002f), home.y, mark, mark}, opacity);
    write("Rekaclient", {home.x + mark + size(0.009f), home.y, home.width - mark - size(0.009f), mark}, 0.0195f, color("globalText", opacity), DWRITE_TEXT_ALIGNMENT_LEADING, true);
    if (isClicked(home)) chosen = Page::Home;

    struct Line {
        Page page;
        const char* name;
        int icon;
    };
    constexpr std::array lines{Line{Page::Mods, "Mods", IDR_FOLDER_WHITE_PNG}, Line{Page::Cosmetics, "Cosmetics", 0}, Line{Page::Settings, "Settings", IDR_SETTINGS_WHITE_PNG},
                               Line{Page::Scripts, "Scripts", IDR_SCRIPTING_WHITE_PNG}, Line{Page::EditHud, "Move the HUD", IDR_STYLUS_WHITE_PNG}};
    const float height = size(0.041f);
    Area line{area.x + margin, home.y + mark + size(0.026f), area.width - 2 * margin, height};
    for (size_t i = 0; i < lines.size(); i++) {
        const bool isCurrent = lines[i].page == current;
        const float amount = follow(hoverAmount(8 + i), isCurrent || isHovered(line));
        const float radius = size(0.007f);
        box(line, color(isCurrent ? "primary1" : "secondary1", opacity * amount), radius);

        const D2D1_COLOR_F paint = color("globalText", opacity * (0.66f + 0.34f * amount));
        const float drawing = size(0.019f);
        const Area picture{line.x + size(0.011f), line.y + (height - drawing) / 2, drawing, drawing};
        if (lines[i].icon) icon(lines[i].icon, picture, paint);
        else hanger(picture, paint);
        const float left = size(0.04f);
        write(Language::of(lines[i].name), {line.x + left, line.y, line.width - left - size(0.005f), height}, 0.0155f, paint, DWRITE_TEXT_ALIGNMENT_LEADING, isCurrent);
        if (isClicked(line)) chosen = lines[i].page;
        line.y += height + size(0.005f);
    }

    write(footer, {area.x + margin, area.y + area.height - size(0.038f), area.width - 2 * margin, size(0.022f)}, 0.013f, color("settingsSubtext", opacity), DWRITE_TEXT_ALIGNMENT_LEADING);
    return chosen;
}

Menu::ModCardClick Menu::drawModCard(const Area& area, const ModCard& card, const float opacity) {
    ModCardClick click = ModCardClick::None;
    float still = 0;
    const float amount = follow(card.glow ? *card.glow : still, isHovered(area));
    const float radius = size(0.009f);

    if (amount > 0.05f) box({area.x, area.y + size(0.003f), area.width, area.height}, D2D1::ColorF(0.f, 0.f, 0.f, 0.35f * amount * opacity), radius);
    box(area, color("modcard1", opacity), radius);
    if (card.isEnabled) box(area, color("modCardEnabled", 0.1f * opacity), radius);
    outline(area, withOpacity(color(card.isEnabled ? "modCardEnabled" : "modcard3"), opacity * (0.55f + 0.45f * amount)), radius, std::max(1.f, size(0.0014f)));

    const float strip = size(0.0255f);
    const Area top{area.x, area.y, area.width, area.height - 2 * strip};
    const float drawing = size(0.036f + 0.003f * amount);
    icon(card.icon, middle({top.x, top.y + size(0.008f), top.width, size(0.046f)}, drawing, drawing), color("modicon", opacity));
    write(card.name, {area.x + size(0.008f), top.y + top.height - size(0.031f), area.width - size(0.016f), size(0.026f)}, 0.0155f, color("modNameText", opacity));

    // The star is only visible when it is useful
    const float star = size(0.019f);
    const Area favorite{area.x + area.width - star - size(0.007f), area.y + size(0.007f), star, star};
    if (card.isFavorite || amount > 0.3f) {
        const D2D1_COLOR_F gold = D2D1::ColorF(1.f, 0.78f, 0.2f, opacity);
        const D2D1_COLOR_F paint = card.isFavorite ? gold : color("globalText", opacity * (isHovered(favorite) ? 0.9f : 0.35f));
        std::array<ImVec2, 10> points;
        const float x = favorite.x + star / 2, y = favorite.y + star / 2 + scrollOffset();
        for (size_t i = 0; i < points.size(); i++) {
            const float angle = static_cast<float>(i) * IM_PI / 5, reach = star * (i % 2 ? 0.2f : 0.46f);
            points[i] = ImVec2(x + std::sin(angle) * reach, y - std::cos(angle) * reach);
        }
        auto* list = ImGui::GetBackgroundDrawList();
        if (card.isFavorite) list->AddConcavePolyFilled(points.data(), static_cast<int>(points.size()), FlarialGUI::D2DColorToImColor(paint));
        else list->AddPolyline(points.data(), static_cast<int>(points.size()), FlarialGUI::D2DColorToImColor(paint), ImDrawFlags_Closed, std::max(1.f, size(0.0012f)));
        if (isClicked(favorite)) click = ModCardClick::Favorite;
    }

    const Area options{area.x, area.y + area.height - 2 * strip, area.width, strip};
    box(options, color("modcard3", opacity * (isHovered(options) ? 1 : 0.6f)));
    write(Language::of("OPTIONS"), options, 0.0125f, color("globalText", opacity * 0.9f));
    if (isClicked(options)) click = ModCardClick::Options;

    const Area state{area.x, options.y + strip, area.width, strip};
    box(state, color(card.isEnabled ? "modCardEnabled" : "modCardDisabled", opacity), radius, ImDrawFlags_RoundCornersBottom);
    if (isHovered(state)) box(state, D2D1::ColorF(1.f, 1.f, 1.f, 0.12f * opacity), radius, ImDrawFlags_RoundCornersBottom);
    write(Language::of(card.isEnabled ? "ENABLED" : "DISABLED"), state, 0.0125f, color("globalText", opacity), DWRITE_TEXT_ALIGNMENT_CENTER, true);
    if (isClicked(state)) click = ModCardClick::Toggle;
    return click;
}
