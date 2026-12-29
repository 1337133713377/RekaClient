#pragma once

#include <array>
#include <span>
#include <string>
#include <string_view>

#include "Model.hpp"

/// Everything that the player can wear or hold. The launcher and the menu in the game show this list.
namespace Cosmetics {
    enum class Slot { Knife, Finish, Wings, Orbit, Hat, Cape, Aura, Companion };
    constexpr size_t slotCount = 8;

    struct Text {
        const char* english;
        const char* french;
        [[nodiscard]] const char* in(const bool useFrench) const { return useFrench ? french : english; }
    };

    struct Item {
        const char* id; ///< Written in the settings of the player: never change it
        Text name;
        Model (*build)() = nullptr; ///< Knives and finishes are built together, see Knives.hpp
    };

    struct SlotInfo {
        const char* id;
        Text name;
        std::span<const Item> items; ///< What the player has at the start comes first
    };

    const SlotInfo& info(Slot slot);
    const std::array<SlotInfo, slotCount>& allSlots();

    /// What the player has chosen. Saved in cosmetics.txt, in the data folder.
    class Selection {
    public:
        /// Null when nothing is chosen for this place.
        [[nodiscard]] const Item* get(Slot slot) const { return chosen[static_cast<size_t>(slot)]; }
        void set(Slot slot, const Item* item) { chosen[static_cast<size_t>(slot)] = item; }

        bool onEveryone = false;  ///< The other players wear the same things, on the screen of the player only
        bool inspects = true;     ///< Sneaking shows the knife
        bool holdsLikeCs = true;  ///< The arm of the player holds the knife like in CS2. Otherwise the knife is held like a sword
        int handFov = usualHandFov; ///< In degrees, from the top to the bottom, for everything that is in the hands
        bool titleScreen = true;  ///< Our own title screen in the game

        static constexpr int usualHandFov = 70, smallestHandFov = 50, largestHandFov = 100;

        [[nodiscard]] bool wearsSomething() const;
        [[nodiscard]] bool showsArm() const { return holdsLikeCs && get(Slot::Knife) != nullptr; }
        [[nodiscard]] bool isEmpty() const;

        /// Unknown lines and names are ignored, so that an older version can read the file of a newer one.
        static Selection parse(std::string_view text);
        [[nodiscard]] std::string toText() const;
        bool operator==(const Selection&) const = default;

    private:
        std::array<const Item*, slotCount> chosen{};
    };
}
