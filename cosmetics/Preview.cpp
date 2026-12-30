#include "Preview.hpp"

#include <algorithm>
#include <map>

#include "ArmMoves.hpp"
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

    void Preview::draw(const Model& model, const float time, const Matrix& place, const Pose* pose) {
        std::map<std::string, Matrix> known;
        const Matrix world = camera * place;
        for (const Bone& bone : model.bones) { // The parents always come first
            Vec3 turn{bone.turn[0].at(time), bone.turn[1].at(time), bone.turn[2].at(time)};
            Vec3 move{bone.move[0].at(time), bone.move[1].at(time), bone.move[2].at(time)};
            if (pose) {
                constexpr std::array<std::pair<const char*, Joint>, 4> joints{
                    {{"rekaclient_grip", Joint::Grip}, {"rekaclient_knife", Joint::Knife}, {"rekaclient_blade", Joint::Blade}, {"rekaclient_handle", Joint::Handle}}};
                for (const auto& [name, joint] : joints) {
                    if (bone.name != name) continue;
                    const auto& values = (*pose)[joint]; // The bones of the game have x the other way round
                    turn = turn + Vec3{-values[0], -values[1], values[2]};
                    move = move + Vec3{-values[3], values[4], values[5]};
                }
            }
            const auto parent = known.find(bone.parent);
            const Matrix matrix = (parent == known.end() ? world : parent->second) * Matrix::turnAround(bone.pivot, bone.rotation + turn, move);
            known[bone.name] = matrix;

            if (!bone.mesh.triangles.empty()) drawMesh(bone.mesh, matrix, model);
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

    void Preview::drawMesh(const Mesh& mesh, const Matrix& matrix, const Model& model) {
        std::vector<Corner> corners;
        corners.reserve(mesh.points.size());
        for (const Mesh::Point& point : mesh.points)
            corners.push_back({project(matrix * Vec3{-point.position.x, point.position.y, point.position.z}), point.u * static_cast<float>(model.texture.width),
                               point.v * static_cast<float>(model.texture.height)});
        for (const auto& [a, b, c] : mesh.triangles) drawTriangle(corners[a], corners[b], corners[c], model, 1, true); // The light is in the texture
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
            light = std::clamp(light, 0.45f, 1.f);
        }
        const auto corner = [&](const int index, const float u, const float v) {
            return Corner{project(corners[index]), uv.u + uv.width * u, uv.v + uv.height * v};
        };
        const Corner a = corner(0, 0, 0), b = corner(1, 1, 0), c = corner(2, 1, 1), d = corner(3, 0, 1);
        drawTriangle(a, b, c, model, light);
        drawTriangle(a, c, d, model, light);
    }

    void Preview::drawTriangle(const Corner& a, const Corner& b, const Corner& c, const Model& model, const float light, const bool isMesh) {
        const Vec3 &p = a.position, &q = b.position, &r = c.position;
        const float area = (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x);
        if (std::abs(area) < 1e-6f) return;
        const int left = std::max(0, static_cast<int>(std::floor(std::min({p.x, q.x, r.x}))));
        const int right = std::min(width - 1, static_cast<int>(std::ceil(std::max({p.x, q.x, r.x}))));
        const int top = std::max(0, static_cast<int>(std::floor(std::min({p.y, q.y, r.y}))));
        const int bottom = std::min(height - 1, static_cast<int>(std::ceil(std::max({p.y, q.y, r.y}))));

        if (left > right || top > bottom) return;

        // The texture is read inside of the face only: its edges must not take the color of the neighbours
        const auto low = [](const float x, const float y, const float z) { return static_cast<int>(std::floor(std::min({x, y, z}) + 0.001f)); };
        const auto high = [](const float x, const float y, const float z) { return static_cast<int>(std::ceil(std::max({x, y, z}) - 0.001f)) - 1; };
        const Image& texture = model.texture;
        const int uLow = std::max(0, low(a.u, b.u, c.u)), uHigh = std::min(texture.width - 1, std::max(uLow, high(a.u, b.u, c.u)));
        const int vLow = std::max(0, low(a.v, b.v, c.v)), vHigh = std::min(texture.height - 1, std::max(vLow, high(a.v, b.v, c.v)));
        const int brightness = static_cast<int>(std::min(light, 1.f) * 256);

        // Seen from far away, a pixel is the average of several ones of a fine texture
        int reach = 0;
        if (isMesh) {
            const float used = std::abs((b.u - a.u) * (c.v - a.v) - (b.v - a.v) * (c.u - a.u));
            reach = std::clamp(static_cast<int>(std::sqrt(used / std::abs(area)) / 2 + 0.3f), 0, 3);
        }

        // Everything changes by the same amount from a pixel to the next one
        const float stepB = (r.y - p.y) / area, stepC = -(q.y - p.y) / area;
        const float stepZ = stepB * (q.z - p.z) + stepC * (r.z - p.z);
        const float stepU = stepB * (b.u - a.u) + stepC * (c.u - a.u), stepV = stepB * (b.v - a.v) + stepC * (c.v - a.v);
        for (int y = top; y <= bottom; y++) {
            const float px = static_cast<float>(left) + 0.5f - p.x, py = static_cast<float>(y) + 0.5f - p.y;
            float wb = (px * (r.y - p.y) - py * (r.x - p.x)) / area;
            float wc = ((q.x - p.x) * py - (q.y - p.y) * px) / area;

            // The part of the line that is inside of the triangle
            float first = 0, last = static_cast<float>(right - left);
            const auto keep = [&](const float start, const float step) { // start + step × x ≥ 0
                if (step > 0) first = std::max(first, -start / step);
                else if (step < 0) last = std::min(last, -start / step);
                else if (start < 0) last = -1;
            };
            keep(wb, stepB);
            keep(wc, stepC);
            keep(1 - wb - wc, -stepB - stepC);
            const int begin = static_cast<int>(std::ceil(first)), end = static_cast<int>(std::floor(last));
            if (begin > end) continue;

            wb += stepB * static_cast<float>(begin);
            wc += stepC * static_cast<float>(begin);
            float depth = p.z + wb * (q.z - p.z) + wc * (r.z - p.z);
            float u = a.u + wb * (b.u - a.u) + wc * (c.u - a.u), v = a.v + wb * (b.v - a.v) + wc * (c.v - a.v);
            size_t index = static_cast<size_t>(y) * width + left + begin;
            for (int x = begin; x <= end; x++, index++, depth += stepZ, u += stepU, v += stepV) {
                if (depth <= depths[index]) continue;
                const int column = std::clamp(static_cast<int>(u), uLow, uHigh), row = std::clamp(static_cast<int>(v), vLow, vHigh);
                Rgba color = texture.pixels[static_cast<size_t>(row) * texture.width + column];
                if (reach > 0) {
                    int red = 0, green = 0, blue = 0, count = 0;
                    for (int i = -reach; i <= reach; i++)
                        for (int j = -reach; j <= reach; j++) {
                            const Rgba other = texture.get(column + i, row + j);
                            if (other.a == 0) continue;
                            red += other.r;
                            green += other.g;
                            blue += other.b;
                            count++;
                        }
                    if (count > 0) color = {static_cast<uint8_t>(red / count), static_cast<uint8_t>(green / count), static_cast<uint8_t>(blue / count), 255};
                }
                if (color.a == 0) continue;
                depths[index] = depth;
                const auto lit = [brightness](const uint8_t channel) { return static_cast<uint8_t>(channel * brightness >> 8); };
                colors[index] = {lit(color.r), lit(color.g), lit(color.b), 255};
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
        preview.look({0, 19, 0}, yaw, 8, static_cast<float>(std::min(height, width * 5 / 4)) / 58);
        preview.draw(mannequin());
        for (const Slot slot : wornSlots)
            if (const Item* item = selection.get(slot)) preview.draw(cachedModel(*item), time);
        if (const Item* knife = selection.get(Slot::Knife)) preview.draw(*cachedKnife(*knife, selection.get(Slot::Finish)), time, knifeInHand(*knife, selection.knifeSize));
        return preview.picture();
    }

    Image Preview::item(const Slot slot, const Item& item, const Selection& selection, const int size, const float yaw, const float time) {
        const bool isKnife = slot == Slot::Knife || slot == Slot::Finish;
        const Item* knife = slot == Slot::Knife ? &item : selection.get(Slot::Knife);
        if (isKnife && knife == nullptr) knife = &info(Slot::Knife).items.front();
        const auto knifeModel = isKnife ? cachedKnife(*knife, slot == Slot::Finish ? &item : selection.get(Slot::Finish)) : nullptr;
        const Model& model = isKnife ? *knifeModel : cachedModel(item);

        if (!isKnife) return fill(model, size, yaw, slot == Slot::Aura ? 28.f : 10.f, {0, 20, 0}, {}, time);
        return fill(model, size, 14, 0, {0, 8, 0}, Matrix::move({0, 8, 0}) * Matrix::turnZ(-40) * Matrix::move({0, -8, 0}), time);
    }

    Image Preview::alone(const Model& knife, const int size) {
        return fill(knife, size, 180, 0, {0, 8, 0}, Matrix::move({0, 8, 0}) * Matrix::turnZ(-135) * Matrix::move({0, -8, 0}), 0);
    }

    Image Preview::fill(const Model& model, const int size, const float yaw, const float pitch, Vec3 target, const Matrix& place, const float time) {
        float zoom = static_cast<float>(size) / 90;
        for (int attempt = 0;; attempt++) {
            Preview preview(size, size);
            preview.look(target, yaw, pitch, zoom);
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
            const Matrix back = Matrix::turnY(-180 - yaw) * Matrix::turnX(-pitch);
            const Vec3 shift = back * Vec3{shiftX, shiftY, 0};
            target = {target.x - shift.x, target.y + shift.y, target.z + shift.z};
            zoom *= static_cast<float>(size) * 0.92f / static_cast<float>(std::max(right - left, bottom - top) + 1);
        }
    }

    Image Preview::firstPerson(const Selection& selection, const int width, const int height, const float time) {
        Preview preview(width, height);
        const Item* knife = selection.get(Slot::Knife);
        if (knife == nullptr) return preview.picture();
        const auto model = cachedKnife(*knife, selection.get(Slot::Finish));
        preview.perspective = 1;
        preview.zoom = static_cast<float>(preview.height) / 2 / std::tan(static_cast<float>(selection.handFov) / 2 * 3.14159265f / 180);
        const Matrix eyes = Matrix::move({0, 0, 1}); // The distance of the camera is counted from there
        if (selection.holdsLikeCs) {
            const ArmMoves& moves = armMovesOf(knife->id, selection.handFov);
            const ArmPose pose = armDemonstration(moves, time);
            const Matrix right = armOnScreen(true, pose.right);
            preview.camera = eyes;
            preview.draw(mannequinArm(true), 0, right);
            preview.draw(mannequinArm(false), 0, armOnScreen(false, pose.left));
            preview.draw(*model, 0, right * knifeInFist(moves.grip.resized(selection.knifeSize)), &pose.knife);
        } else {
            const Pose pose = demonstration(movesOf(knife->id), time);
            preview.camera = eyes * knifeOnScreen(*knife, pose.screen(), selection.knifeSize);
            preview.draw(*model, 0, {}, &pose);
        }
        return preview.picture();
    }
}
