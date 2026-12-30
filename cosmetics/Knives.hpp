#pragma once

#include <memory>
#include <span>

#include "Catalog.hpp"
#include "Math.hpp"

/// Knives take the place of the swords. Only the look changes: the game still sees a sword.
namespace Cosmetics {
    std::span<const Item> knives();
    std::span<const Item> finishes();

    /// What the sword is made of: a part of the knife always keeps this color, to know which sword it is.
    struct Tier {
        const char* sword; ///< Name of the item in the game
        const char* icon;  ///< File of its picture in the game
        Rgba color;
    };
    std::span<const Tier> tiers();
    constexpr size_t previewTier = 5; ///< Diamond

    /// Without a finish, the blade has the color of the sword.
    Model buildKnife(const Item& knife, const Item* finish, const Tier& tier);
    /// The last ones are kept: a knife that has a 3D model takes a moment to paint.
    std::shared_ptr<const Model> cachedKnife(const Item& knife, const Item* finish);

    /// The picture in the inventory.
    Image knifeIcon(const Item& knife, const Item* finish, const Tier& tier);

    /// The definitions of the game for all the swords: where the knife is in the hand, and how it moves.
    std::string knifeAnimations(const Item& knife, bool isInFist, int size);
    std::string knifeAttachable(const Item& knife, const Tier& tier, const std::string& inspection, bool isInFist); ///< In the fist: with the arm of the player, see ArmMoves.hpp

    Matrix knifeInHand(const Item& knife, int size); ///< In the hand of the player of the preview
    Matrix knifeOnScreen(const Item& knife, const Matrix& screen, int size); ///< In front of the camera, with what the hand does
}
