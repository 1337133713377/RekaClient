#pragma once

#include <array>
#include <random>
#include <span>
#include <string>
#include <string_view>

#include "Model.hpp"

/// Everything that the player can wear or hold. The launcher and the menu in the game show this list.
namespace Cosmetics {
    enum class Slot { Knife, Finish, Wings, Orbit, Hat, Face, Cape, Back, Aura, Companion };
    constexpr size_t slotCount = 10;

    /// What is on the player, and not in their hand.
    constexpr std::array wornSlots{Slot::Wings, Slot::Orbit, Slot::Hat, Slot::Face, Slot::Cape, Slot::Back, Slot::Aura, Slot::Companion};
    /// Seen from behind.
    constexpr bool isBehind(const Slot slot) { return slot == Slot::Wings || slot == Slot::Cape || slot == Slot::Back; }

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

    /// The picture of the player for their own cape, or an empty one. Any size: its middle is kept, with the shape of a cape.
    void setCustomCape(const Image& picture);
    [[nodiscard]] Image customCape(); ///< As it is worn
    [[nodiscard]] bool hasCustomCape();
    [[nodiscard]] int customCapeVersion(); ///< Changes with the picture, for those who keep drawings of it
    [[nodiscard]] bool isCustomCape(const Item& item);

    /// What the player has chosen. Saved in cosmetics.txt, in the data folder.
    class Selection {
    public:
        /// Null when nothing is chosen for this place.
        [[nodiscard]] const Item* get(Slot slot) const { return chosen[static_cast<size_t>(slot)]; }
        void set(Slot slot, const Item* item) { chosen[static_cast<size_t>(slot)] = item; }

        bool onEveryone = false;  ///< The other players wear the same things, on the screen of the player only
        bool inspects = true;     ///< Sneaking shows the knife, or the key below
        int inspectKey = 0;       ///< The number that Windows gives to it, or 0 to sneak instead
        /// What tells the game, in Molang, that the player wants to look at the knife. A resource pack knows nothing of the keyboard:
        /// the client gives the player a mark that only sheep have, on this screen only.
        [[nodiscard]] const char* inspection() const { return !inspects ? "0" : inspectKey ? "q.is_sheared" : "q.is_sneaking"; }
        bool holdsLikeCs = true;  ///< The arm of the player holds the knife like in CS2. Otherwise the knife is held like a sword
        int handFov = usualHandFov; ///< In degrees, from the top to the bottom, for everything that is in the hands
        int knifeSize = usualKnifeSize; ///< In percent, for the player and for the ones who see them
        bool titleScreen = true;  ///< Our own title screen in the game
        bool fewerParticles = false; ///< See QuietParticles.hpp

        static constexpr int usualHandFov = 70, smallestHandFov = 50, largestHandFov = 100;
        static constexpr int usualKnifeSize = 100, smallestKnifeSize = 60, largestKnifeSize = 200;

        /// One line that a player can send to a friend: what is worn, how the knife is held and its size.
        [[nodiscard]] std::string toCode() const;
        /// Puts on what a code says, and leaves the other settings alone. Returns false when it is not a code.
        bool wear(std::string_view code);
        [[nodiscard]] bool looksLike(const Selection& other) const { return toCode() == other.toCode(); }

        /// Something of each kind, but only one thing on the back.
        void chooseRandomly(std::mt19937& generator);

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
