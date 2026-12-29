#pragma once

#include <string>
#include <utility>
#include <vector>

/// The particles that only decorate, replaced by nothing: smoke, explosions, falling leaves, drops…
namespace Cosmetics {
    /// The name of each file and its content. The ones that tell something to the player (hits, potions, hearts) are left alone.
    std::vector<std::pair<std::string, std::string>> quietParticles();
}
