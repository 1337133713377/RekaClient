#include "Image.hpp"

#include <algorithm>
#include <cmath>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
#include <stb_image_write.h>

namespace Cosmetics {
    namespace {
        uint8_t toByte(const float value) { return static_cast<uint8_t>(std::clamp(value, 0.f, 255.f) + 0.5f); }

        float distanceToSegment(const Point p, const Point a, const Point b) {
            const float dx = b.x - a.x;
            const float dy = b.y - a.y;
            const float length = dx * dx + dy * dy;
            const float t = length > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / length, 0.f, 1.f) : 0.f;
            return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
        }
    }

    Rgba mix(const Rgba from, const Rgba to, const float amount) {
        const float t = std::clamp(amount, 0.f, 1.f);
        const auto channel = [t](const uint8_t a, const uint8_t b) { return toByte(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t); };
        return {channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b), channel(from.a, to.a)};
    }

    Rgba shade(const Rgba color, const float factor) {
        if (factor > 1) return mix(color, {255, 255, 255, color.a}, factor - 1);
        return {toByte(static_cast<float>(color.r) * factor), toByte(static_cast<float>(color.g) * factor), toByte(static_cast<float>(color.b) * factor), color.a};
    }

    Rgba hue(const float turns, const float saturation, const float value) {
        const auto channel = [&](const float offset) {
            const float k = std::fmod(offset + (turns - std::floor(turns)) * 6, 6.f);
            return toByte(255 * value * (1 - saturation * std::clamp(std::min(k, 4 - k), 0.f, 1.f)));
        };
        return {channel(5), channel(3), channel(1), 255};
    }

    Rgba gradient(const std::vector<Rgba>& colors, const float position) {
        const float place = std::clamp(position, 0.f, 1.f) * static_cast<float>(colors.size() - 1);
        const size_t index = std::min(static_cast<size_t>(place), colors.size() - 1);
        return mix(colors[index], colors[std::min(index + 1, colors.size() - 1)], place - static_cast<float>(index));
    }

    float noise(const int x, const int y, const int seed) {
        uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + static_cast<uint32_t>(seed) * 2147483647u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return static_cast<float>((h ^ (h >> 16)) & 0xffff) / 65535.f;
    }

    float smoothNoise(const float x, const float y, const int seed) {
        const float left = std::floor(x);
        const float top = std::floor(y);
        const auto ease = [](const float t) { return t * t * (3 - 2 * t); };
        const float u = ease(x - left);
        const float v = ease(y - top);
        const auto at = [&](const int dx, const int dy) { return noise(static_cast<int>(left) + dx, static_cast<int>(top) + dy, seed); };
        return std::lerp(std::lerp(at(0, 0), at(1, 0), u), std::lerp(at(0, 1), at(1, 1), u), v);
    }

    Image Image::fromText(const std::vector<std::string>& rows, const std::vector<std::pair<char, Rgba>>& palette) {
        size_t width = 0;
        for (const std::string& row : rows) width = std::max(width, row.size());
        Image image(static_cast<int>(width), static_cast<int>(rows.size()));
        for (int y = 0; y < image.height; y++) {
            for (int x = 0; x < static_cast<int>(rows[y].size()); x++) {
                const auto color = std::ranges::find(palette, rows[y][x], &std::pair<char, Rgba>::first);
                if (color != palette.end()) image.set(x, y, color->second);
            }
        }
        return image;
    }

    void Image::set(const int x, const int y, const Rgba color) {
        if (contains(x, y) && color.a > 0) pixels[static_cast<size_t>(y) * width + x] = color;
    }

    void Image::fill(const Painter& paint) {
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++) set(x, y, paint(x, y));
    }

    void Image::polygon(const std::vector<Point>& points, const Painter& paint) {
        fill([&](const int x, const int y) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            bool inside = false;
            for (size_t i = 0, j = points.size() - 1; i < points.size(); j = i++) {
                const Point a = points[i];
                const Point b = points[j];
                if ((a.y > py) != (b.y > py) && px < (b.x - a.x) * (py - a.y) / (b.y - a.y) + a.x) inside = !inside;
            }
            return inside ? paint(x, y) : Rgba{};
        });
    }

    void Image::ellipse(const Point center, const float radiusX, const float radiusY, const Painter& paint) {
        fill([&](const int x, const int y) {
            const float dx = (static_cast<float>(x) + 0.5f - center.x) / radiusX;
            const float dy = (static_cast<float>(y) + 0.5f - center.y) / radiusY;
            return dx * dx + dy * dy <= 1 ? paint(x, y) : Rgba{};
        });
    }

    void Image::ring(const Point center, const float radius, const float thickness, const Painter& paint) {
        fill([&](const int x, const int y) {
            const float distance = std::hypot(static_cast<float>(x) + 0.5f - center.x, static_cast<float>(y) + 0.5f - center.y);
            return std::abs(distance - radius) <= thickness / 2 ? paint(x, y) : Rgba{};
        });
    }

    void Image::line(const Point from, const Point to, const float thickness, const Painter& paint) {
        fill([&](const int x, const int y) {
            const Point pixel{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};
            return distanceToSegment(pixel, from, to) <= thickness / 2 ? paint(x, y) : Rgba{};
        });
    }

    void Image::polygon(const std::vector<Point>& points, const Rgba color) {
        polygon(points, [color](int, int) { return color; });
    }
    void Image::ellipse(const Point center, const float radiusX, const float radiusY, const Rgba color) {
        ellipse(center, radiusX, radiusY, [color](int, int) { return color; });
    }
    void Image::line(const Point from, const Point to, const float thickness, const Rgba color) {
        line(from, to, thickness, [color](int, int) { return color; });
    }

    void Image::outline(const Rgba color) {
        const Image before = *this;
        fill([&](const int x, const int y) {
            if (before.get(x, y).a > 0) return Rgba{};
            const bool near = before.get(x - 1, y).a || before.get(x + 1, y).a || before.get(x, y - 1).a || before.get(x, y + 1).a;
            return near ? color : Rgba{};
        });
    }

    void Image::recolor(const std::function<Rgba(int, int, Rgba)>& change) {
        fill([&](const int x, const int y) { return get(x, y).a > 0 ? change(x, y, get(x, y)) : Rgba{}; });
    }

    Image Image::mirrored() const {
        Image result(width, height);
        result.fill([this](const int x, const int y) { return get(width - 1 - x, y); });
        return result;
    }

    std::string Image::png() const {
        std::string result;
        const auto append = [](void* context, void* data, const int size) {
            static_cast<std::string*>(context)->append(static_cast<const char*>(data), static_cast<size_t>(size));
        };
        stbi_write_png_to_func(append, &result, width, height, 4, pixels.data(), width * 4);
        return result;
    }
}
