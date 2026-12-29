#pragma once

#include <array>

#include "Image.hpp"

/// Our title screen in the game: a name and a night landscape.
namespace Cosmetics {
    Image title();

    /// The six sides of the landscape, in the order of the game: front, right, back, left, top and bottom.
    std::array<Image, 6> panorama(int size = 512);

    /// The same landscape on a flat picture, for the launcher. The angle turns around, in degrees.
    Image landscape(int width, int height, float angle = 0, float horizon = 0.62f);
}
