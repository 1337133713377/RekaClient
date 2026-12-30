#include "Catalog.hpp"

#include <algorithm>
#include <charconv>
#include <map>
#include <mutex>

#include "Knives.hpp"
#include "Worn.hpp"

namespace Cosmetics {
    const std::array<SlotInfo, slotCount>& allSlots() {
        static const std::array<SlotInfo, slotCount> list{{
            {"knife", {"Knives", "Couteaux"}, knives()},
            {"finish", {"Knife Skins", "Skins de couteau"}, finishes()},
            {"wings", {"Wings", "Ailes"}, wings()},
            {"orbit", {"Around the Head", "Autour de la tête"}, orbits()},
            {"hat", {"Hats", "Chapeaux"}, hats()},
            {"face", {"Face", "Visage"}, faces()},
            {"cape", {"Capes", "Capes"}, capes()},
            {"back", {"Back", "Dos"}, backs()},
            {"aura", {"Auras", "Auras"}, auras()},
            {"companion", {"Companions", "Compagnons"}, companions()},
        }};
        return list;
    }

    const SlotInfo& info(const Slot slot) { return allSlots()[static_cast<size_t>(slot)]; }

    const Model& cachedModel(const Item& item) {
        static std::mutex mutex; // The previews may be drawn beside the window
        static std::map<std::pair<const Item*, int>, Model> known; // The old ones stay: someone may be drawing them
        const std::lock_guard lock(mutex);
        const auto [place, isNew] = known.try_emplace({&item, isCustomCape(item) ? customCapeVersion() : 0});
        if (isNew) place->second = item.build();
        return place->second;
    }

    void Selection::chooseRandomly(std::mt19937& generator) {
        const auto below = [&](const size_t count) { return std::uniform_int_distribution<size_t>(0, count - 1)(generator); };
        constexpr std::array back{Slot::Wings, Slot::Cape, Slot::Back};
        const Slot onBack = back[below(back.size())];
        for (size_t slot = 0; slot < slotCount; slot++) {
            const auto items = allSlots()[slot].items;
            chosen[slot] = isBehind(static_cast<Slot>(slot)) && static_cast<Slot>(slot) != onBack ? nullptr : &items[below(items.size())];
            if (chosen[slot] && isCustomCape(*chosen[slot]) && !hasCustomCape()) chosen[slot] = &items.front();
        }
    }

    bool Selection::wearsSomething() const {
        return std::ranges::any_of(wornSlots, [this](const Slot slot) { return get(slot) != nullptr; });
    }

    bool Selection::isEmpty() const { return get(Slot::Knife) == nullptr && !wearsSomething(); }

    Selection Selection::parse(const std::string_view text) {
        Selection selection;
        const auto read = [](int& setting, const std::string_view value, const int low, const int high) {
            int number = 0;
            if (std::from_chars(value.data(), value.data() + value.size(), number).ec == std::errc()) setting = std::clamp(number, low, high);
        };
        for (size_t start = 0; start < text.size();) {
            const size_t end = std::min(text.find('\n', start), text.size());
            std::string_view line = text.substr(start, end - start);
            start = end + 1;
            if (line.ends_with('\r')) line.remove_suffix(1);
            const size_t separator = line.find(':');
            if (separator == std::string_view::npos) continue;
            const std::string_view name = line.substr(0, separator), value = line.substr(separator + 1);

            if (name == "everyone") selection.onEveryone = value == "1";
            else if (name == "inspect") selection.inspects = value == "1";
            else if (name == "inspect_key") read(selection.inspectKey, value, 0, 254);
            else if (name == "title_screen") selection.titleScreen = value == "1";
            else if (name == "fewer_particles") selection.fewerParticles = value == "1";
            else if (name == "hold") selection.holdsLikeCs = value != "sword";
            else if (name == "hand_fov") read(selection.handFov, value, smallestHandFov, largestHandFov);
            else if (name == "knife_size") read(selection.knifeSize, value, smallestKnifeSize, largestKnifeSize);
            for (size_t slot = 0; slot < slotCount; slot++) {
                const SlotInfo& kind = allSlots()[slot];
                if (name != kind.id) continue;
                const auto item = std::ranges::find(kind.items, value, [](const Item& candidate) { return std::string_view(candidate.id); });
                if (item != kind.items.end()) selection.chosen[slot] = &*item;
                else if (kind.id == std::string_view("knife") && !value.empty()) selection.chosen[slot] = &kind.items.front(); // One that does not exist any more
            }
        }
        return selection;
    }

    std::string Selection::toText() const {
        std::string text;
        for (size_t slot = 0; slot < slotCount; slot++) text += std::string(allSlots()[slot].id) + ":" + (chosen[slot] ? chosen[slot]->id : "") + "\n";
        const auto flag = [&](const char* name, const bool value) { text += std::string(name) + (value ? ":1\n" : ":0\n"); };
        flag("everyone", onEveryone);
        flag("inspect", inspects);
        flag("title_screen", titleScreen);
        flag("fewer_particles", fewerParticles);
        text += std::string("hold:") + (holdsLikeCs ? "cs2" : "sword") + "\nhand_fov:" + std::to_string(handFov) + "\ninspect_key:" + std::to_string(inspectKey) + "\nknife_size:" + std::to_string(knifeSize) + "\n";
        return text;
    }

    namespace {
        constexpr std::string_view codeStart = "REKA|";
    }

    std::string Selection::toCode() const {
        std::string code(codeStart);
        for (size_t slot = 0; slot < slotCount; slot++)
            if (chosen[slot]) code += std::string(allSlots()[slot].id) + ":" + chosen[slot]->id + "|";
        if (get(Slot::Knife)) code += std::string("hold:") + (holdsLikeCs ? "cs2" : "sword") + "|knife_size:" + std::to_string(knifeSize) + "|";
        return code + "end";
    }

    bool Selection::wear(const std::string_view code) {
        // It may come with the rest of a message
        const size_t start = code.find(codeStart), end = code.find("|end", start == std::string_view::npos ? 0 : start);
        if (start == std::string_view::npos || end == std::string_view::npos || end - start > 1000) return false;
        std::string text(code.substr(start + codeStart.size() - 1, end - start - codeStart.size() + 1));
        std::ranges::replace(text, '|', '\n');
        const Selection other = parse(text);
        chosen = other.chosen;
        if (get(Slot::Knife)) holdsLikeCs = other.holdsLikeCs, knifeSize = other.knifeSize;
        return true;
    }
}
