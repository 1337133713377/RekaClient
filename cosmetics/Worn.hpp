#pragma once

#include <span>

#include "Catalog.hpp"

/// What the player wears. Each file holds one kind.
namespace Cosmetics {
    std::span<const Item> wings();
    std::span<const Item> orbits();
    std::span<const Item> hats();
    std::span<const Item> faces();
    std::span<const Item> capes();
    std::span<const Item> backs();
    std::span<const Item> auras();
    std::span<const Item> companions();

    const Model& cachedModel(const Item& item);
}
