#pragma once

#include <array>
#include <string>
#include <vector>

#include "Image.hpp"

/// Models use the axes of the game: one unit is a sixteenth of a block, y goes up, the player looks towards -z and has
/// their right arm at -x.
namespace Cosmetics {
    struct Vec3 {
        float x = 0, y = 0, z = 0;
        Vec3 operator+(const Vec3& other) const { return {x + other.x, y + other.y, z + other.z}; }
        bool operator==(const Vec3&) const = default;
    };

    enum Face { North, South, East, West, Up, Down }; ///< Towards -z, +z, -x, +x, +y, -y

    /// A part of the texture, in pixels. A negative size flips it. Nothing is drawn when both sizes are 0.
    struct FaceUv {
        float u = 0, v = 0, width = 0, height = 0;
    };

    struct Cube {
        Vec3 origin, size;
        Vec3 pivot, rotation;
        std::array<FaceUv, 6> faces;
    };

    /// Triangles, for the shapes that boxes cannot make. The game keeps them for old models: they still work, but its documentation
    /// asks not to use them in new ones, so they are only for what needs them.
    struct Mesh {
        struct Point {
            Vec3 position, normal;
            float u, v; ///< From 0 to 1, from the top left corner of the texture
        };
        std::vector<Point> points;
        std::vector<std::array<uint16_t, 3>> triangles;
    };

    /// base + amplitude × sin(speed × time + phase) + rate × (time, which starts again at the end of each period)
    /// The angles are in degrees and the time in seconds.
    struct Wave {
        float base = 0;
        float amplitude = 0, speed = 0, phase = 0;
        float rate = 0, period = 0, offset = 0;

        [[nodiscard]] bool isZero() const { return base == 0 && amplitude == 0 && rate == 0; }
        [[nodiscard]] float at(float time) const;
        [[nodiscard]] std::string expression(const std::string& time) const; ///< The same thing for the game, in Molang
    };

    struct Bone {
        std::string name, parent;
        Vec3 pivot, rotation;
        std::vector<Cube> cubes;
        Mesh mesh;
        std::array<Wave, 3> turn, move;
        bool staysLevel = false; ///< Does not tilt with the head
        std::string binding;     ///< In Molang, the bone of the player that holds this one. Things in the hand need it.
    };

    struct Model {
        Image texture;
        std::vector<Bone> bones;
        bool glows = false;      ///< Stays bright in the dark
        float liveliness = 0;    ///< How much faster it moves while the player runs or glides

        /// The skeleton of the player, for the parts to hold on to: root, waist, body and head.
        static Model worn();

        Bone& add(std::string name, std::string parent, Vec3 pivot, Vec3 rotation = {});

        /// Gives thickness to a picture, which faces the front. Its top left corner goes to the given place.
        void addPicture(size_t bone, const Image& picture, Vec3 topLeft, float pixelSize, float depth);

        /// A box with a picture on each side. The painter is given the side and the place on it.
        using BoxPainter = std::function<Rgba(Face face, int x, int y, int width, int height)>;
        void addBox(size_t bone, Vec3 origin, Vec3 size, const BoxPainter& paint, Vec3 rotation = {});
        void addBox(size_t bone, Vec3 origin, Vec3 size, Rgba color, Vec3 rotation = {}); ///< With a little grain

        /// Reserves room in the texture and returns its top left corner.
        std::pair<int, int> place(const Image& picture);

        /// The bones of the arms, without anything on them. The game looks for them in any of the models that the player wears, to
        /// know where the hands are: without them, what the player holds moves away (MCPE-126660).
        void addArms();

        /// Must be called once everything is there. The texture then has the size that the game wants.
        void finish();

        [[nodiscard]] std::string geometry(const std::string& name) const;
        /// The time is a Molang expression.
        [[nodiscard]] std::string animation(const std::string& name, const std::string& time) const;
        [[nodiscard]] bool isAnimated() const;

    private:
        int rowX = 0, rowY = 0, rowHeight = 0;
    };

    /// A number for JSON and Molang: without useless digits, and with a dot whatever the language of Windows.
    std::string number(float value, int digits = 3);
}
