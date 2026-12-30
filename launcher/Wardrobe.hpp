#pragma once

#include <array>
#include <optional>

#include <cosmetics/Catalog.hpp>

/// What the player chose to wear: read, saved, and given to the game.
namespace Wardrobe {
    Cosmetics::Selection load();
    void save(const Cosmetics::Selection& selection); ///< Throws when it fails

    /// The outfits that the player keeps, each at its place.
    using Outfits = std::array<std::optional<Cosmetics::Selection>, 12>;
    Outfits loadOutfits();
    void saveOutfits(const Outfits& outfits); ///< Throws when it fails

    /// Makes the resource packs and turns them on. The game reads them when it starts, and must be closed.
    /// Throws when it fails. Returns false when the game has never been started: it has no folder yet.
    bool giveToGame(const Cosmetics::Selection& selection);
}
