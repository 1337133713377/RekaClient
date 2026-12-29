#pragma once

#include <cstdint>
#include <functional>
#include <utility>
#include <string>
#include <vector>

namespace Cosmetics {
    struct Rgba {
        uint8_t r = 0, g = 0, b = 0, a = 0;
        bool operator==(const Rgba&) const = default;
    };

    constexpr Rgba hex(const uint32_t rgb, const uint8_t alpha = 255) {
        return {static_cast<uint8_t>(rgb >> 16), static_cast<uint8_t>(rgb >> 8), static_cast<uint8_t>(rgb), alpha};
    }

    Rgba mix(Rgba from, Rgba to, float amount);
    Rgba shade(Rgba color, float factor); ///< Darker under 1, lighter above
    Rgba hue(float turns, float saturation = 1, float value = 1);
    Rgba gradient(const std::vector<Rgba>& colors, float position); ///< From 0 to 1

    /// Always the same value for the same place, from 0 to 1.
    float noise(int x, int y, int seed = 0);
    float smoothNoise(float x, float y, int seed = 0);

    struct Point {
        float x, y;
    };

    /// A color for each pixel. A transparent one leaves the picture as it is.
    using Painter = std::function<Rgba(int x, int y)>;

    /// Pixel art: nothing is smoothed.
    class Image {
    public:
        Image() = default;
        Image(int width, int height) : width(width), height(height), pixels(static_cast<size_t>(width) * height) {}

        /// One character for each pixel. The characters that are not in the palette stay empty.
        static Image fromText(const std::vector<std::string>& rows, const std::vector<std::pair<char, Rgba>>& palette);

        int width = 0, height = 0;
        std::vector<Rgba> pixels;

        [[nodiscard]] bool contains(int x, int y) const { return x >= 0 && y >= 0 && x < width && y < height; }
        [[nodiscard]] Rgba get(const int x, const int y) const { return contains(x, y) ? pixels[static_cast<size_t>(y) * width + x] : Rgba{}; }
        void set(int x, int y, Rgba color);

        void fill(const Painter& paint);
        void polygon(const std::vector<Point>& points, const Painter& paint);
        void polygon(const std::vector<Point>& points, Rgba color);
        void ellipse(Point center, float radiusX, float radiusY, const Painter& paint);
        void ellipse(Point center, float radiusX, float radiusY, Rgba color);
        void ring(Point center, float radius, float thickness, const Painter& paint);
        void line(Point from, Point to, float thickness, const Painter& paint);
        void line(Point from, Point to, float thickness, Rgba color);

        /// Draws around what is already there.
        void outline(Rgba color);
        void recolor(const std::function<Rgba(int x, int y, Rgba before)>& change); ///< Only where there is something

        [[nodiscard]] Image mirrored() const;
        [[nodiscard]] std::string png() const;
    };
}
