#pragma once

#include <array>
#include <filesystem>
#include <map>
#include <string>

#include "Catalog.hpp"

/// The game draws the cosmetics by itself, thanks to resource packs that are made for each player. Nothing in its memory is
/// changed: they work with every version that knows the files, and stay in place when the client is not there.
namespace Cosmetics::Pack {
    struct Identity {
        const char* folder;
        const char* name;
        const char* id; ///< Never change it: the game would see another pack
        std::array<int, 3> gameVersion; ///< The oldest one that can use it
    };

    /// The knives and the title screen on one side, what the player wears on the other: the second one needs a recent game.
    const std::array<Identity, 2>& identities();

    /// The content of the packs: the name of each file, from the folder of the resource packs. Nothing for the ones that are not needed.
    std::map<std::string, std::string> build(const Selection& selection);

    /// Replaces our packs in the given folder of the game ("com.mojang"). Only touches the files that change. Throws when it fails.
    void install(const std::filesystem::path& resourcePacks, const Selection& selection);

    /// Adds our packs to the ones that are active, or removes them, and leaves the others as they are.
    /// The text is the content of global_resource_packs.json. Returns an empty text when it cannot be understood.
    std::string activate(const std::string& activePacks, const Selection& selection);
}
