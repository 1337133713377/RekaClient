#include "Preview.hpp"

#include <algorithm>
#include <map>

#include "Knives.hpp"
#include "Mannequin.hpp"
#include "Worn.hpp"

namespace Cosmetics {
    namespace {
        constexpr int smoothing = 2; ///< Each pixel is the average of a square of this size

        Vec3 minus(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
        Vec3 cross(const Vec3& a, const Vec3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
        float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

        /// The eight corners are numbered x + 2y + 4z. Each side lists its own from the top left, as seen from the outside.
        constexpr std::array<std::array<int, 4>, 6> sides{{{2, 3, 1, 0}, {7, 6, 4, 5}, {6, 2, 0, 4}, {3, 7, 5, 1}, {6, 7, 3, 2}, {0, 1, 5, 4}}};
    }

    Preview::Preview(const int width, const int height)
        : width(width * smoothing), height(height * smoothing), colors(static_cast<size_t>(this->width) * this->height),
          depths(colors.size(), -1e9f) {}

    void Preview::look(const Vec3 target, const float yaw, const float pitch, const float newZoom) {
        // The front of the player is at -z, and the camera looks from +z
        camera = Matrix::turnX(pitch) * Matrix::turnY(180 + yaw) * Matrix::move({target.x, -target.y, -target.z});
        zoom = newZoom * smoothing;
        perspective = 90;
    }

    Vec3 Preview::project(const Vec3& point) const {
        const float size = perspective > 0 ? zoom * perspective / std::max(perspective - point.z, 1.f) : zoom;
        return {static_cast<float>(width) / 2 + point.x * size, static_cast<float>(height) / 2 - point.y * size, point.z};
    }

    void Preview::draw(const Model& model, const float time, const Matrix& place) {
        std::map<std::string, Matrix> known;
        const Matrix world = camera * place;
        for (const Bone& bone : model.bones) { // The parents always come first
            const Vec3 turn{bone.turn[0].at(time), bone.turn[1].at(time), bone.turn[2].at(time)};
            const Vec3 move{bone.move[0].at(time), bone.move[1].at(time), bone.move[2].at(time)};
            const auto parent = known.find(bone.parent);
            const Matrix matrix = (parent == known.end() ? world : parent->second) * Matrix::turnAround(bone.pivot, bone.rotation + turn, move);
            known[bone.name] = matrix;

            for (const Cube& cube : bone.cubes) {
                const Matrix placed = cube.rotation == Vec3{} ? matrix : matrix * Matrix::turnAround(cube.pivot, cube.rotation);
                std::array<Vec3, 8> corners;
                for (int i = 0; i < 8; i++) {
                    corners[i] = placed * Vec3{-(cube.origin.x + (i & 1 ? cube.size.x : 0)), cube.origin.y + (i & 2 ? cube.size.y : 0),
                                               cube.origin.z + (i & 4 ? cube.size.z : 0)};
                }
                for (int side = 0; side < 6; side++) {
                    const FaceUv& uv = cube.faces[side];
                    if (uv.width == 0 && uv.height == 0) continue;
                    drawFace({corners[sides[side][0]], corners[sides[side][1]], corners[sides[side][2]], corners[sides[side][3]]}, uv, model);
                }
            }
        }
    }

    void Preview::drawFace(const std::array<Vec3, 4>& corners, const FaceUv& uv, const Model& model) {
        const Vec3 normal = cross(minus(corners[1], corners[0]), minus(corners[3], corners[0]));
        const float length = std::sqrt(dot(normal, normal));
        if (length < 1e-6f) return;
        float light = 1;
        if (!model.glows) {
            // Both sides are lit: some parts have no thickness
            const float front = std::abs(normal.z) / length;
            const float top = std::abs(normal.y) / length;
            const float side = std::abs(normal.x) / length;
            light = 0.62f * front + 0.95f * top * top + 0.42f * side * side + 0.32f;
            light = std::clamp(light, 0.45f, 1.08f);
        }
        const auto corner = [&](const int index, const float u, const float v) {
            return Corner{project(corners[index]), uv.u + uv.width * u, uv.v + uv.height * v};
        };
        const Corner a = corner(0, 0, 0), b = corner(1, 1, 0), c = corner(2, 1, 1), d = corner(3, 0, 1);
        drawTriangle(a, b, c, model, light);
        drawTriangle(a, c, d, model, light);
    }

    void Preview::drawTriangle(const Corner& a, const Corner& b, const Corner& c, const Model& model, const float light) {
        const Vec3 &p = a.position, &q = b.position, &r = c.position;
        const float area = (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x);
        if (std::abs(area) < 1e-6f) return;
        const int left = std::max(0, static_cast<int>(std::floor(std::min({p.x, q.x, r.x}))));
        const int right = std::min(width - 1, static_cast<int>(std::ceil(std::max({p.x, q.x, r.x}))));
        const int top = std::max(0, static_cast<int>(std::floor(std::min({p.y, q.y, r.y}))));
        const int bottom = std::min(height - 1, static_cast<int>(std::ceil(std::max({p.y, q.y, r.y}))));

        const float uLow = std::min({a.u, b.u, c.u}), uHigh = std::max({a.u, b.u, c.u}) - 0.01f;
        const float vLow = std::min({a.v, b.v, c.v}), vHigh = std::max({a.v, b.v, c.v}) - 0.01f;
        for (int y = top; y <= bottom; y++) {
            for (int x = left; x <= right; x++) {
                const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f;
                const float wb = ((px - p.x) * (r.y - p.y) - (py - p.y) * (r.x - p.x)) / area;
                const float wc = ((q.x - p.x) * (py - p.y) - (q.y - p.y) * (px - p.x)) / area;
                const float wa = 1 - wb - wc;
                if (wa < 0 || wb < 0 || wc < 0) continue;

                const size_t index = static_cast<size_t>(y) * width + x;
                const float depth = wa * p.z + wb * q.z + wc * r.z;
                if (depth <= depths[index]) continue;
                const float u = std::clamp(wa * a.u + wb * b.u + wc * c.u, uLow, uHigh);
                const float v = std::clamp(wa * a.v + wb * b.v + wc * c.v, vLow, vHigh);
                Rgba color = model.texture.get(static_cast<int>(std::floor(u)), static_cast<int>(std::floor(v)));
                if (color.a == 0) continue;
                color.a = 255;
                depths[index] = depth;
                colors[index] = shade(color, light);
            }
        }
    }

    Image Preview::picture() const {
        Image result(width / smoothing, height / smoothing);
        for (int y = 0; y < result.height; y++) {
            for (int x = 0; x < result.width; x++) {
                int r = 0, g = 0, b = 0, count = 0;
                for (int i = 0; i < smoothing * smoothing; i++) {
                    const Rgba color = colors[static_cast<size_t>(y * smoothing + i / smoothing) * width + x * smoothing + i % smoothing];
                    if (color.a == 0) continue;
                    r += color.r;
                    g += color.g;
                    b += color.b;
                    count++;
                }
                if (count == 0) continue;
                result.set(x, y, {static_cast<uint8_t>(r / count), static_cast<uint8_t>(g / count), static_cast<uint8_t>(b / count),
                                  static_cast<uint8_t>(255 * count / (smoothing * smoothing))});
            }
        }
        return result;
    }

    Image Preview::player(const Selection& selection, const int width, const int height, const float yaw, const float time) {
        Preview preview(width, height);
        preview.look({0, 19, 0}, yaw, 8, static_cast<float>(std::min(height, width * 5 / 4)) / 52);
        preview.draw(mannequin());
        for (const Slot slot : {Slot::Wings, Slot::Orbit, Slot::Hat, Slot::Cape, Slot::Aura, Slot::Companion})
            if (const Item* item = selection.get(slot)) preview.draw(cachedModel(*item), time);
        if (const Item* knife = selection.get(Slot::Knife)) preview.draw(cachedKnife(*knife, selection.get(Slot::Finish)), time, knifeInHand());
        return preview.picture();
    }

    Image Preview::item(const Slot slot, const Item& item, const Selection& selection, const int size, const float yaw, const float time) {
        const bool isKnife = slot == Slot::Knife || slot == Slot::Finish;
        const Item* knife = slot == Slot::Knife ? &item : selection.get(Slot::Knife);
        if (isKnife && knife == nullptr) knife = &info(Slot::Knife).items.front();
        const Model& model = !isKnife ? cachedModel(item) : cachedKnife(*knife, slot == Slot::Finish ? &item : selection.get(Slot::Finish));

        // Drawn once small to know how much room it takes, then again to fill the picture
        Vec3 target{0, isKnife ? 8.f : 20.f, 0};
        const float pitch = slot == Slot::Aura ? 28.f : isKnife ? 0.f : 10.f;
        float zoom = static_cast<float>(size) / 90;
        for (int attempt = 0;; attempt++) {
            Preview preview(size, size);
            const Matrix place = isKnife ? Matrix::move({0, 8, 0}) * Matrix::turnZ(-40) * Matrix::move({0, -8, 0}) : Matrix{};
            preview.look(target, isKnife ? 14.f : yaw, pitch, zoom);
            preview.draw(model, time, place);
            const Image picture = preview.picture();
            if (attempt == 2) return picture;

            int left = size, right = -1, top = size, bottom = -1;
            for (int y = 0; y < size; y++)
                for (int x = 0; x < size; x++) {
                    if (picture.get(x, y).a == 0) continue;
                    left = std::min(left, x);
                    right = std::max(right, x);
                    top = std::min(top, y);
                    bottom = std::max(bottom, y);
                }
            if (right < left) return picture;
            // Moves the target to the middle of what was drawn: only the axes of the picture count
            const float half = static_cast<float>(size) / 2;
            const float shiftX = (static_cast<float>(left + right + 1) / 2 - half) / zoom;
            const float shiftY = (half - static_cast<float>(top + bottom + 1) / 2) / zoom;
            const Matrix back = Matrix::turnY(-180 - (isKnife ? 14.f : yaw)) * Matrix::turnX(-pitch);
            const Vec3 shift = back * Vec3{shiftX, shiftY, 0};
            target = {target.x - shift.x, target.y + shift.y, target.z + shift.z};
            zoom *= static_cast<float>(size) * 0.92f / static_cast<float>(std::max(right - left, bottom - top) + 1);
        }
    }

    Image Preview::firstPerson(const Selection& selection, const int width, const int height, const float time) {
        Preview preview(width, height);
        const Item* knife = selection.get(Slot::Knife);
        if (knife == nullptr) return preview.picture();
        // The game shows the hand with an angle of 70° from the top to the bottom, and one block is 16 units
        preview.perspective = 1;
        preview.zoom = static_cast<float>(preview.height) / 2 / std::tan(35 * 3.14159265f / 180);
        preview.camera = knifeOnScreen();
        // The camera is at the origin and looks towards -z: its distance is counted from there
        preview.camera = Matrix::move({0, 0, 1}) * preview.camera;
        preview.draw(cachedKnife(*knife, selection.get(Slot::Finish)), time);
        return preview.picture();
    }
}
