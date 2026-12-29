#pragma once

#include "Model.hpp"

namespace Cosmetics {
    /// The player of the previews, with a skin of our own.
    const Model& mannequin();
    const Model& mannequinArm(bool isRight); ///< Straight, where it is on the model of the player
}
