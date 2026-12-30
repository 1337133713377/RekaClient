#include "CosmeticsPage.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <random>

#include <cosmetics/Preview.hpp>
#include <imgui/stb.h>

#include <Client/Language/Language.hpp>
#include <Client/Module/Modules/ClickGUI/ClickGUI.hpp>
#include <Utils/BackgroundTasks.hpp>
#include <Utils/Logger/Logger.hpp>
#include <Utils/Utils.hpp>

// Several files are compiled together, and the game has an Item of its own: these names must stay in here.
namespace CosmeticsPage {
namespace {
    using Clock = std::chrono::steady_clock;
    using Cosmetic = Cosmetics::Item;
    using Cosmetics::Slot;
    using Menu::Area;

    Cosmetics::Selection selection;
    bool isLoaded = false;
    bool hasChanged = false; ///< Since the game started: the packs are not the ones of the choice any more
    Slot category = Slot::Knife;

    std::filesystem::path savedChoice() { return std::filesystem::path(Utils::getClientPath()) / "cosmetics.txt"; }

    void load() {
        isLoaded = true;
        // The cape that the player made in the launcher
        std::ifstream cape(std::filesystem::path(Utils::getClientPath()) / "cape.png", std::ios::binary);
        const std::vector<char> bytes{std::istreambuf_iterator<char>(cape), std::istreambuf_iterator<char>()};
        int width = 0, height = 0, channels = 0;
        if (!bytes.empty()) {
            const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()), &width, &height, &channels, 4), &stbi_image_free);
            if (pixels) {
                Cosmetics::Image picture(width, height);
                std::memcpy(picture.pixels.data(), pixels.get(), picture.pixels.size() * sizeof(Cosmetics::Rgba));
                Cosmetics::setCustomCape(picture);
            }
        }
        std::ifstream file(savedChoice(), std::ios::binary);
        selection = Cosmetics::Selection::parse(std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()));
    }

    void save() {
        hasChanged = true;
        std::ofstream file(savedChoice(), std::ios::binary | std::ios::trunc);
        file << selection.toText();
        file.close();
        if (file) return;
        Logger::warn("The choice of cosmetics could not be saved");
        FlarialGUI::Notify("Your cosmetics could not be saved.");
    }

    // ---- Small pictures. All the ones of a category are on the same sheet, drawn beside the work of the game.

    constexpr int thumbnailSize = 72;
    constexpr int sheetColumns = 6;

    struct Sheet {
        Cosmetics::Image image;
        std::atomic<bool> isReady = false;
    };

    const Sheet* findSheet(const Slot slot, std::string& name) {
        // A knife is shown with its skin, and a skin on the knife
        const Cosmetic* other = slot == Slot::Knife ? selection.get(Slot::Finish) : slot == Slot::Finish ? selection.get(Slot::Knife) : nullptr;
        name = std::string("cosmetics/") + info(slot).id + "/" + (other ? other->id : "");

        static std::map<std::string, std::shared_ptr<Sheet>> sheets;
        auto& sheet = sheets[name];
        if (!sheet) {
            sheet = std::make_shared<Sheet>();
            BackgroundTasks::run([sheet, slot, worn = selection] {
                const auto items = info(slot).items;
                const int rows = (static_cast<int>(items.size()) + sheetColumns - 1) / sheetColumns;
                Cosmetics::Image image(sheetColumns * thumbnailSize, rows * thumbnailSize);
                for (int i = 0; i < static_cast<int>(items.size()); i++) {
                    if (BackgroundTasks::isStopping()) return;
                    const float yaw = isBehind(slot) ? 160.f : -30.f;
                    const auto picture = Cosmetics::Preview::item(slot, items[static_cast<size_t>(i)], worn, thumbnailSize, yaw);
                    const int left = i % sheetColumns * thumbnailSize, top = i / sheetColumns * thumbnailSize;
                    for (int y = 0; y < thumbnailSize; y++)
                        for (int x = 0; x < thumbnailSize; x++) image.set(left + x, top + y, picture.get(x, y));
                }
                sheet->image = std::move(image);
                sheet->isReady = true;
            });
        }
        return sheet->isReady ? sheet.get() : nullptr;
    }

    void drawThumbnail(const Slot slot, const int index, const Area& area, const float opacity) {
        std::string name;
        const Sheet* sheet = findSheet(slot, name);
        if (sheet == nullptr) return;
        const auto part = [](const int cell, const int length) { return static_cast<float>(cell * thumbnailSize) / static_cast<float>(length); };
        const int column = index % sheetColumns, row = index / sheetColumns;
        FlarialGUI::picture(name, sheet->image, D2D1::RectF(area.x, area.y, area.x + area.width, area.y + area.height),
                            ImVec2(part(column, sheet->image.width), part(row, sheet->image.height)), ImVec2(part(column + 1, sheet->image.width), part(row + 1, sheet->image.height)),
                            ImColor(1.f, 1.f, 1.f, opacity));
    }

    // ---- The player with everything on. It moves, so it is not a picture of the graphics card but a mosaic of squares.

    void drawMosaic(const Cosmetics::Image& image, const Area& area, const float opacity) {
        auto* list = ImGui::GetBackgroundDrawList();
        const float cell = std::min(area.width / static_cast<float>(image.width), area.height / static_cast<float>(image.height));
        const float left = area.x + (area.width - cell * static_cast<float>(image.width)) / 2, top = area.y + (area.height - cell * static_cast<float>(image.height)) / 2;
        for (int y = 0; y < image.height; y++) {
            for (int x = 0; x < image.width;) {
                const Cosmetics::Rgba color = image.get(x, y);
                const int start = x;
                do x++; while (x < image.width && image.get(x, y) == color); // One rectangle for the neighbours of the same color
                if (color.a == 0) continue;
                list->AddRectFilled(ImVec2(left + static_cast<float>(start) * cell, top + static_cast<float>(y) * cell),
                                    ImVec2(left + static_cast<float>(x) * cell, top + static_cast<float>(y + 1) * cell),
                                    IM_COL32(color.r, color.g, color.b, static_cast<int>(static_cast<float>(color.a) * opacity)));
            }
        }
    }

    void drawPreview(const Area& area, const float opacity) {
        static Cosmetics::Image player, hand;
        static Clock::time_point last;
        static float yaw = -28;
        static bool isHeld = false;
        static float heldFrom = 0;

        // Turns with the mouse, or slowly by itself
        const bool isOver = Menu::isHovered(area);
        if (!MC::held) isHeld = false;
        else if (isOver && !isHeld) isHeld = true, heldFrom = MC::mousePos.x;
        if (isHeld) yaw += (MC::mousePos.x - heldFrom) / Menu::size(1) * 500, heldFrom = MC::mousePos.x;

        const auto now = Clock::now();
        const float passed = std::min(std::chrono::duration<float>(now - last).count(), 0.2f);
        if (passed > 0.045f) { // Twenty pictures per second are enough
            last = now;
            if (!isHeld) yaw += passed * 22;
            yaw = std::fmod(yaw, 360.f);
            static const auto start = now;
            const float time = std::chrono::duration<float>(now - start).count();
            const bool isKnife = category == Slot::Knife || category == Slot::Finish;
            player = Cosmetics::Preview::player(selection, 100, isKnife ? 92 : 148, yaw, time);
            hand = isKnife ? Cosmetics::Preview::firstPerson(selection, 100, 56, time) : Cosmetics::Image();
        }

        const float radius = Menu::size(0.009f);
        Menu::box(area, Menu::color("modcard1", opacity), radius);
        Area rest{area.x, area.y, area.width, area.height};
        if (hand.width > 0) { // As the player sees it in the game
            const float margin = Menu::size(0.006f);
            const Area view{area.x + margin, area.y + margin, area.width - 2 * margin, (area.width - 2 * margin) * 0.56f};
            Menu::box(view, D2D1::ColorF(0.36f, 0.28f, 0.62f, opacity), radius);
            drawMosaic(hand, view, opacity);
            const float arm = Menu::size(0.006f), line = Menu::size(0.0015f);
            const D2D1_COLOR_F white = D2D1::ColorF(1.f, 1.f, 1.f, 0.85f * opacity);
            Menu::box({view.x + view.width / 2 - arm, view.y + view.height / 2 - line / 2, 2 * arm, line}, white);
            Menu::box({view.x + view.width / 2 - line / 2, view.y + view.height / 2 - arm, line, 2 * arm}, white);
            rest = {area.x, view.y + view.height, area.width, area.height - view.height - margin};
        }
        drawMosaic(player, rest, opacity);
    }

    /// The ones that the player keeps in the launcher, one after the other.
    void wearNextOutfit() {
        std::ifstream file(std::filesystem::path(Utils::getClientPath()) / "outfits.txt", std::ios::binary);
        std::vector<std::string> codes;
        for (std::string line; std::getline(file, line);) if (Cosmetics::Selection outfit; outfit.wear(line)) codes.push_back(outfit.toCode());
        if (codes.empty()) return FlarialGUI::Notify(Language::pick("Keep some outfits in the launcher first.", "Garde d'abord des tenues dans le lanceur."));
        const auto current = std::ranges::find(codes, selection.toCode());
        selection.wear(current == codes.end() || current + 1 == codes.end() ? codes.front() : *(current + 1));
        save();
    }

    void chooseRandomly() {
        static std::mt19937 generator(std::random_device{}());
        selection.chooseRandomly(generator);
        save();
    }
}
}

void CosmeticsPage::close() { isLoaded = false; }

int CosmeticsPage::inspectKey() {
    static const int key = [] {
        std::ifstream file(savedChoice(), std::ios::binary);
        const auto saved = Cosmetics::Selection::parse(std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()));
        return saved.inspects && saved.get(Slot::Knife) ? saved.inspectKey : 0;
    }();
    return key;
}

void CosmeticsPage::draw(const Area& area, const float opacity) {
    if (!isLoaded) load();
    const float gap = Menu::size(0.008f);

    // The categories, on two lines when there is not enough room
    Area chip{area.x, area.y, 0, Menu::size(0.026f)};
    for (size_t slot = 0; slot < Cosmetics::slotCount; slot++) {
        const auto& kind = Cosmetics::allSlots()[slot];
        const std::string name = (selection.get(static_cast<Slot>(slot)) ? "• " : "") + std::string(kind.name.in(Language::isFrench()));
        const float width = FlarialGUI::getFlarialTextSize(FlarialGUI::to_wide(name).c_str(), 0, 0, DWRITE_TEXT_ALIGNMENT_CENTER, Menu::size(0.0135f) / 0.18f, DWRITE_FONT_WEIGHT_NORMAL).x + Menu::size(0.02f);
        if (chip.x + width > area.x + area.width) chip.x = area.x, chip.y += chip.height + gap;
        if (Menu::chip(name, chip, category == static_cast<Slot>(slot), opacity)) {
            category = static_cast<Slot>(slot);
            ClickGUI::accumilatedPos = 0;
            FlarialGUI::scrollpos = 0;
        }
        chip.x += chip.width + gap;
    }

    const float top = chip.y + chip.height + gap * 1.5f;
    const float previewWidth = Menu::size(0.21f);
    const float listWidth = area.width - previewWidth - 2 * gap;
    const float bottom = area.y + area.height;

    // The player on the right, and what applies to everything
    const float buttonHeight = Menu::size(0.029f);
    const float previewLeft = area.x + area.width - previewWidth;
    const bool isKnife = category == Slot::Knife || category == Slot::Finish; // They have one more line of settings
    const Area preview{previewLeft, top, previewWidth, bottom - top - (isKnife ? 3 : 2) * (buttonHeight + gap) - Menu::size(0.026f)};
    drawPreview(preview, opacity);
    float line = preview.y + preview.height + gap;
    const float half = (previewWidth - gap) / 2;
    if (Menu::button(Language::of("Surprise me"), {previewLeft, line, half, buttonHeight}, Menu::color("primary1"), opacity, 0.0135f)) chooseRandomly();
    if (Menu::button(Language::of("Take all off"), {previewLeft + half + gap, line, half, buttonHeight}, Menu::color("secondary1"), opacity, 0.0135f)) {
        for (size_t slot = 0; slot < Cosmetics::slotCount; slot++) selection.set(static_cast<Slot>(slot), nullptr);
        save();
    }
    line += buttonHeight + gap;
    if (isKnife) {
        if (Menu::button(Language::of(selection.holdsLikeCs ? "Held like in CS2" : "Held like a sword"), {previewLeft, line, previewWidth, buttonHeight}, Menu::color(selection.holdsLikeCs ? "modCardEnabled" : "secondary1"), opacity, 0.0125f)) {
            selection.holdsLikeCs = !selection.holdsLikeCs;
            save();
        }
        line += buttonHeight + gap;
        const auto number = [&](const std::string& text, int& value, const int low, const int high, const float left) {
            const float step = buttonHeight;
            int by = 0;
            if (Menu::button("-", {left, line, step, buttonHeight}, Menu::color("secondary1"), opacity, 0.0155f)) by = -5;
            if (Menu::button("+", {left + half - step, line, step, buttonHeight}, Menu::color("secondary1"), opacity, 0.0155f)) by = 5;
            if (by != 0) {
                value = std::clamp(value + by, low, high);
                save();
            }
            Menu::write(text + std::to_string(value), {left + step, line, half - 2 * step, buttonHeight}, 0.0115f, Menu::color("globalText", opacity));
        };
        number(Language::pick("Size ", "Taille "), selection.knifeSize, Cosmetics::Selection::smallestKnifeSize, Cosmetics::Selection::largestKnifeSize, previewLeft);
        number(Language::pick("Hand FOV ", "FOV "), selection.handFov, Cosmetics::Selection::smallestHandFov, Cosmetics::Selection::largestHandFov, previewLeft + half + gap);
    } else {
        if (Menu::button(Language::of(selection.onEveryone ? "On everyone: yes" : "On everyone: no"), {previewLeft, line, half, buttonHeight}, Menu::color(selection.onEveryone ? "modCardEnabled" : "secondary1"), opacity, 0.0125f)) {
            selection.onEveryone = !selection.onEveryone;
            save();
        }
        if (Menu::button(Language::of("Next outfit"), {previewLeft + half + gap, line, half, buttonHeight}, Menu::color("secondary1"), opacity, 0.0125f)) wearNextOutfit();
    }
    line += buttonHeight + gap * 0.5f;
    Menu::write(Language::of(hasChanged ? "Restart from the launcher to see it" : "Made for the next start of the game"), {previewLeft, line, previewWidth, Menu::size(0.022f)}, 0.0122f,
                Menu::color(hasChanged ? "logo" : "settingsSubtext", opacity));

    // The cards
    constexpr int columns = 4;
    const float width = (listWidth - gap * (columns - 1)) / columns;
    const float height = width * 1.02f;
    const auto items = info(category).items;
    const int count = static_cast<int>(items.size()) + 1;
    const float content = static_cast<float>((count + columns - 1) / columns) * (height + gap);

    FlarialGUI::ScrollBar(area.x, top, 10, content, 2);
    FlarialGUI::SetScrollView(area.x - gap / 2, top - gap / 2, listWidth + gap, bottom - top + gap / 2);
    for (int i = 0; i < count; i++) {
        const Area card{area.x + static_cast<float>(i % columns) * (width + gap), top + static_cast<float>(i / columns) * (height + gap), width, height};
        const float place = card.y + FlarialGUI::scrollpos;
        if (place > bottom || place + height < top) continue;

        const Cosmetic* item = i == 0 ? nullptr : &items[static_cast<size_t>(i) - 1];
        const bool isChosen = selection.get(category) == item;
        const float radius = Menu::size(0.007f);
        Menu::box(card, Menu::color(isChosen ? "secondary5" : Menu::isHovered(card) ? "modcard2" : "modcard1", opacity), radius);
        if (isChosen) Menu::outline(card, Menu::color("primary1", opacity), radius, std::max(1.f, Menu::size(0.0018f)));

        const float label = Menu::size(0.024f), margin = Menu::size(0.006f);
        const float side = height - label - margin;
        const Area picture{card.x + (width - side) / 2, card.y + margin * 0.7f, side, side};
        if (item) {
            drawThumbnail(category, i - 1, picture, opacity);
        } else {
            const float x = picture.x + side / 2, y = picture.y + side / 2 + FlarialGUI::scrollpos, reach = side * 0.14f;
            const ImU32 paint = FlarialGUI::D2DColorToImColor(Menu::color("settingsSubtext", opacity));
            ImGui::GetBackgroundDrawList()->AddLine(ImVec2(x - reach, y - reach), ImVec2(x + reach, y + reach), paint, Menu::size(0.0022f));
            ImGui::GetBackgroundDrawList()->AddLine(ImVec2(x + reach, y - reach), ImVec2(x - reach, y + reach), paint, Menu::size(0.0022f));
        }
        const char* name = item ? item->name.in(Language::isFrench()) : category == Slot::Finish ? Language::pick("Like the sword", "Comme l'épée") : Language::pick("None", "Aucun");
        Menu::write(name, {card.x + margin, card.y + height - label, width - 2 * margin, label * 0.9f}, 0.0132f, Menu::color("globalText", opacity * (isChosen ? 1 : 0.85f)));

        if (Menu::isClicked(card) && !isChosen) {
            selection.set(category, item);
            // A skin needs a knife to be seen
            if (category == Slot::Finish && item && !selection.get(Slot::Knife)) selection.set(Slot::Knife, &info(Slot::Knife).items.front());
            save();
        }
    }
    FlarialGUI::UnsetScrollView();
}
