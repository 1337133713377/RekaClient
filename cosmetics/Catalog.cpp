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
            {"cape", {"Capes", "Capes"}, capes()},
            {"aura", {"Auras", "Auras"}, auras()},
            {"companion", {"Companions", "Compagnons"}, companions()},
        }};
        return list;
    }

    const SlotInfo& info(const Slot slot) { return allSlots()[static_cast<size_t>(slot)]; }

    const Model& cachedModel(const Item& item) {
        static std::mutex mutex; // The previews may be drawn beside the window
        static std::map<const Item*, Model> known;
        const std::lock_guard lock(mutex);
        const auto [place, isNew] = known.try_emplace(&item);
        if (isNew) place->second = item.build();
        return place->second;
    }

    bool Selection::wearsSomething() const {
        return std::ranges::any_of(std::array{Slot::Wings, Slot::Orbit, Slot::Hat, Slot::Cape, Slot::Aura, Slot::Companion}, [this](const Slot slot) { return get(slot) != nullptr; });
    }

    bool Selection::isEmpty() const { return get(Slot::Knife) == nullptr && !wearsSomething(); }

    Selection Selection::parse(const std::string_view text) {
        Selection selection;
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
            else if (name == "title_screen") selection.titleScreen = value == "1";
            else if (name == "hold") selection.holdsLikeCs = value != "sword";
            else if (name == "hand_fov") {
                int angle = 0;
                if (std::from_chars(value.data(), value.data() + value.size(), angle).ec == std::errc()) selection.handFov = std::clamp(angle, smallestHandFov, largestHandFov);
            }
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
        text += std::string("hold:") + (holdsLikeCs ? "cs2" : "sword") + "\nhand_fov:" + std::to_string(handFov) + "\n";
        return text;
    }
}
