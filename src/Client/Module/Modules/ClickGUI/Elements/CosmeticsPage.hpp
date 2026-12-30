#pragma once

#include "Menu.hpp"

/// The page of the menu where the player chooses what to wear.
///
/// The game draws the cosmetics thanks to resource packs, which it only reads when it starts. This page saves the choice in the
/// same file as the launcher, which makes the packs the next time.
namespace CosmeticsPage {
    void draw(const Menu::Area& area, float opacity);

    /// The choice is read again the next time the page is shown: the launcher may have changed it.
    void close();

    /// The key that shows the knife, or 0. It is the one that the packs of this start of the game know.
    int inspectKey();
}
