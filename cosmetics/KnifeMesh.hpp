#pragma once

#include <string_view>
#include <vector>

#include "Model.hpp"

/// The knives that come from a 3D model, in the models folder. Their colors are not there: Knives.cpp adds them.
namespace Cosmetics {
    struct KnifeMesh {
        struct Part {
            int parent; ///< -1 for the part that the hand holds
            Vec3 pivot;
            Mesh mesh;
            /// The same shape with small boxes, inside of the other one. They are only seen if a future version of the game
            /// ignores the triangles, which its documentation announces.
            std::vector<Cube> boxes;
        };

        /// A pixel of the texture.
        struct Texel {
            int material = 0;       ///< 0 when nothing uses it, then the order of Part in Knives.cpp from 1
            float shade = 0;        ///< Multiplies the color: the shadows are painted, because the game does not make any
            float shine = 0;        ///< White that is added, from 0 to 1
            float along = 0;        ///< From the handle (0) to the tip (1)
            float across = 0;       ///< From the back of the blade (0) to its edge (1)
            float x = 0, y = 0;     ///< Its place on the knife, in the units of the model
        };

        std::vector<Part> parts;
        int size = 0; ///< Of the texture, in pixels
        std::vector<Texel> texels;

        /// Null for the knives that are drawn by the code.
        static const KnifeMesh* find(std::string_view knife);
    };
}
