#pragma once

#include "Catalog.hpp"
#include "KnifeMoves.hpp"
#include "Math.hpp"

/// Small 3D pictures of the cosmetics, drawn without the graphics card: they look the same in the launcher and in the game.
namespace Cosmetics {
    class Preview {
    public:
        Preview(int width, int height);

        /// The place of the camera: it looks at the target from the front, turned by the given angles.
        void look(Vec3 target, float yaw, float pitch, float zoom);

        /// The pose is for the knives: what the hand itself does has to be in the place.
        void draw(const Model& model, float time = 0, const Matrix& place = {}, const Pose* pose = nullptr);

        /// Transparent around the models. The edges are smooth.
        [[nodiscard]] Image picture() const;

        /// The player with everything that is chosen.
        static Image player(const Selection& selection, int width, int height, float yaw, float time);
        /// Only one thing, as large as possible.
        static Image item(Slot slot, const Item& item, const Selection& selection, int size, float yaw = 30, float time = 0.4f);
        /// A knife along the diagonal, like the pictures of the swords in the game.
        static Image alone(const Model& knife, int size);
        /// The knife as the player sees it in the game. It shows everything that it can do.
        static Image firstPerson(const Selection& selection, int width, int height, float time);

    private:
        struct Corner {
            Vec3 position; ///< On the picture, with the depth as z
            float u, v;
        };

        void drawFace(const std::array<Vec3, 4>& corners, const FaceUv& uv, const Model& model);
        void drawTriangle(const Corner& a, const Corner& b, const Corner& c, const Model& model, float light, bool isMesh = false);
        void drawMesh(const Mesh& mesh, const Matrix& matrix, const Model& model);

        /// Drawn once small to know how much room it takes, then again to fill the picture.
        static Image fill(const Model& model, int size, float yaw, float pitch, Vec3 target, const Matrix& place, float time);
        [[nodiscard]] Vec3 project(const Vec3& point) const;

        int width, height; ///< Larger than the final picture
        Matrix camera;
        float zoom = 1;
        float perspective = 0; ///< The distance of the camera, or 0 to see everything at its real size
        std::vector<Rgba> colors;
        std::vector<float> depths;
    };
}
