#include "Model.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <map>

namespace Cosmetics {
    namespace {
        constexpr int textureWidth = 128;
        constexpr float degrees = 3.14159265f / 180;

        std::string list(const Vec3& value) { return "[" + number(value.x) + ", " + number(value.y) + ", " + number(value.z) + "]"; }

        /// Each different value is written once, and the corners of the triangles give its number.
        std::string polygons(const Mesh& mesh) {
            struct List {
                std::map<std::string, size_t> known;
                std::string text;
                std::string numberOf(const std::string& value) {
                    const auto [place, isNew] = known.try_emplace(value, known.size());
                    if (isNew) text += (text.empty() ? "" : ",") + value;
                    return std::to_string(place->second);
                }
            } positions, normals, places;
            std::vector<std::string> corners;
            for (const Mesh::Point& point : mesh.points) {
                const auto list = [](const Vec3& value, const int digits) { return "[" + number(value.x, digits) + "," + number(value.y, digits) + "," + number(value.z, digits) + "]"; };
                // The texture is upside down here
                corners.push_back("[" + positions.numberOf(list(point.position, 3)) + "," + normals.numberOf(list(point.normal, 2)) + ","
                                  + places.numberOf("[" + number(point.u, 5) + "," + number(1 - point.v, 5) + "]") + "]");
            }
            std::string polygons;
            for (const auto& [a, b, c] : mesh.triangles) // The game makes holes in the ones of three corners: the last one is there twice
                polygons += (polygons.empty() ? "[" : ",\n[") + corners[a] + "," + corners[b] + "," + corners[c] + "," + corners[c] + "]";
            return "{\"normalized_uvs\": true,\n\"positions\": [" + positions.text + "],\n\"normals\": [" + normals.text + "],\n\"uvs\": [" + places.text + "],\n\"polys\": [" + polygons + "]}";
        }

        constexpr std::array<const char*, 6> faceNames{"north", "south", "east", "west", "up", "down"};
    }

    std::string number(const float value, const int digits) {
        const float power = std::pow(10.f, static_cast<float>(digits));
        const float rounded = std::round(value * power) / power;
        if (rounded == 0) return "0"; // And not -0
        char text[32];
        const auto end = std::to_chars(text, text + sizeof(text), rounded, std::chars_format::fixed).ptr;
        return {text, end};
    }

    float Wave::at(const float time) const {
        float value = base + amplitude * std::sin((speed * time + phase) * degrees);
        if (rate != 0) value += rate * (period > 0 ? std::fmod(time + offset, period) : time);
        return value;
    }

    std::string Wave::expression(const std::string& time) const {
        std::string text = number(base);
        if (amplitude != 0) text += " + math.sin(" + time + " * " + number(speed) + " + " + number(phase) + ") * " + number(amplitude);
        if (rate != 0) {
            text += " + " + number(rate) + " * ";
            text += period > 0 ? "math.mod(" + time + " + " + number(offset) + ", " + number(period) + ")" : time;
        }
        return text;
    }

    Model Model::worn() {
        Model model;
        model.add("root", "", {});
        model.add("waist", "root", {0, 12, 0});
        model.add("body", "waist", {0, 24, 0});
        model.add("head", "body", {0, 24, 0});
        return model;
    }

    Bone& Model::add(std::string name, std::string parent, const Vec3 pivot, const Vec3 rotation) {
        bones.push_back({.name = std::move(name), .parent = std::move(parent), .pivot = pivot, .rotation = rotation});
        return bones.back();
    }

    std::pair<int, int> Model::place(const Image& picture) {
        if (texture.width == 0) texture = Image(textureWidth, 0);
        if (rowX + picture.width > textureWidth) {
            rowX = 0;
            rowY += rowHeight;
            rowHeight = 0;
        }
        const std::pair corner(rowX, rowY);
        rowX += picture.width;
        rowHeight = std::max(rowHeight, picture.height);
        if (rowY + rowHeight > texture.height) {
            texture.height = rowY + rowHeight;
            texture.pixels.resize(static_cast<size_t>(texture.height) * textureWidth);
        }
        for (int y = 0; y < picture.height; y++)
            for (int x = 0; x < picture.width; x++) texture.set(corner.first + x, corner.second + y, picture.get(x, y));
        return corner;
    }

    void Model::addPicture(const size_t bone, const Image& picture, const Vec3 topLeft, const float pixelSize, const float depth) {
        const auto [u, v] = place(picture);
        const auto solid = [&](const int x, const int y) { return picture.get(x, y).a > 0; };
        std::vector<bool> done(picture.pixels.size());
        const auto isFree = [&](const int x, const int y) { return solid(x, y) && !done[static_cast<size_t>(y) * picture.width + x]; };

        // As few boxes as possible: each one takes the largest rectangle that starts at the first free pixel
        for (int y = 0; y < picture.height; y++) {
            for (int x = 0; x < picture.width; x++) {
                if (!isFree(x, y)) continue;
                int width = 1;
                while (isFree(x + width, y)) width++;
                const auto isRowFree = [&](const int row) {
                    for (int i = 0; i < width; i++) if (!isFree(x + i, row)) return false;
                    return true;
                };
                int height = 1;
                while (isRowFree(y + height)) height++;
                for (int row = 0; row < height; row++)
                    for (int i = 0; i < width; i++) done[static_cast<size_t>(y + row) * picture.width + x + i] = true;

                const auto isOpen = [&](const int fromX, const int fromY, const int stepX, const int stepY, const int count) {
                    for (int i = 0; i < count; i++) if (!solid(fromX + i * stepX, fromY + i * stepY)) return true;
                    return false;
                };
                const auto left = static_cast<float>(u + x);
                const auto top = static_cast<float>(v + y);
                const auto w = static_cast<float>(width);
                const auto h = static_cast<float>(height);
                Cube cube{.origin = {topLeft.x + static_cast<float>(x) * pixelSize, topLeft.y - static_cast<float>(y + height) * pixelSize, topLeft.z},
                          .size = {w * pixelSize, h * pixelSize, depth}};
                cube.faces[North] = {left, top, w, h};
                cube.faces[South] = {left + w, top, -w, h};
                if (depth > 0) { // The sides that nobody can see are left out
                    if (isOpen(x - 1, y, 0, 1, height)) cube.faces[East] = {left, top, 1, h};
                    if (isOpen(x + width, y, 0, 1, height)) cube.faces[West] = {left + w - 1, top, 1, h};
                    if (isOpen(x, y - 1, 1, 0, width)) cube.faces[Up] = {left, top, w, 1};
                    if (isOpen(x, y + height, 1, 0, width)) cube.faces[Down] = {left, top + h - 1, w, 1};
                }
                bones[bone].cubes.push_back(cube);
            }
        }
    }

    void Model::addBox(const size_t bone, const Vec3 origin, const Vec3 size, const BoxPainter& paint, const Vec3 rotation) {
        Cube cube{.origin = origin, .size = size,
                  .pivot = {origin.x + size.x / 2, origin.y + size.y / 2, origin.z + size.z / 2}, .rotation = rotation};
        const auto pixels = [](const float length) { return std::max(1, static_cast<int>(std::ceil(length - 0.01f))); };
        const int width = pixels(size.x);
        const int height = pixels(size.y);
        const int depth = pixels(size.z);
        const std::array<std::pair<int, int>, 6> sizes{{{width, height}, {width, height}, {depth, height}, {depth, height}, {width, depth}, {width, depth}}};

        // One picture for all the sides, so that the texture is filled without holes
        const int rowHeight = std::max(height, depth);
        Image sheet(2 * width + 2 * depth + 2 * width, rowHeight);
        int left = 0;
        for (int face = 0; face < 6; face++) {
            const auto [w, h] = sizes[face];
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) sheet.set(left + x, y, paint(static_cast<Face>(face), x, y, w, h));
            cube.faces[face] = {static_cast<float>(left), 0, static_cast<float>(w), static_cast<float>(h)};
            left += w;
        }
        const auto [u, v] = place(sheet);
        for (FaceUv& face : cube.faces) {
            face.u += static_cast<float>(u);
            face.v += static_cast<float>(v);
        }
        bones[bone].cubes.push_back(cube);
    }

    void Model::addBox(const size_t bone, const Vec3 origin, const Vec3 size, const Rgba color, const Vec3 rotation) {
        addBox(bone, origin, size, [&](const Face face, const int x, const int y, int, const int height) {
            const float light = face == Up ? 1.08f : face == Down ? 0.8f : 1.02f - 0.14f * static_cast<float>(y) / static_cast<float>(height);
            return shade(color, light + (noise(x, y, static_cast<int>(face) + static_cast<int>(origin.x * 7)) - 0.5f) * 0.08f);
        }, rotation);
    }

    void Model::addArms() {
        const bool hasBody = std::ranges::any_of(bones, [](const Bone& bone) { return bone.name == "body"; });
        for (const float side : {-1.f, 1.f}) {
            const std::string name = side < 0 ? "right" : "left";
            add(name + "Arm", hasBody ? "body" : "", {side * 5, 22, 0});
            add(name + "Item", name + "Arm", {side * 6, 15, 1});
        }
    }

    void Model::finish() {
        if (texture.width == 0) texture = Image(textureWidth, 1);
        int height = 16;
        while (height < texture.height) height *= 2;
        texture.height = height;
        texture.pixels.resize(static_cast<size_t>(height) * textureWidth);
    }

    std::string Model::geometry(const std::string& name) const {
        std::string json = R"({"format_version": "1.16.0", "minecraft:geometry": [{"description": {"identifier": ")" + name + R"(", "texture_width": )"
                           + std::to_string(texture.width) + ", \"texture_height\": " + std::to_string(texture.height)
                           + R"(, "visible_bounds_width": 6, "visible_bounds_height": 6, "visible_bounds_offset": [0, 1, 0]}, "bones": [)";
        for (size_t i = 0; i < bones.size(); i++) {
            const Bone& bone = bones[i];
            json += (i ? ",\n" : "\n") + std::string(R"({"name": ")") + bone.name + "\"";
            if (!bone.parent.empty()) json += R"(, "parent": ")" + bone.parent + "\"";
            if (!bone.binding.empty()) json += R"(, "binding": ")" + bone.binding + "\"";
            json += ", \"pivot\": " + list(bone.pivot);
            if (bone.rotation != Vec3{}) json += ", \"rotation\": " + list(bone.rotation);
            if (!bone.cubes.empty()) {
                json += ", \"cubes\": [";
                for (size_t c = 0; c < bone.cubes.size(); c++) {
                    const Cube& cube = bone.cubes[c];
                    json += (c ? ",\n" : "\n") + std::string("{\"origin\": ") + list(cube.origin) + ", \"size\": " + list(cube.size);
                    if (cube.rotation != Vec3{}) json += ", \"pivot\": " + list(cube.pivot) + ", \"rotation\": " + list(cube.rotation);
                    json += ", \"uv\": {";
                    bool first = true;
                    for (int face = 0; face < 6; face++) {
                        const FaceUv& uv = cube.faces[face];
                        if (uv.width == 0 && uv.height == 0) continue;
                        json += (first ? "\"" : ", \"") + std::string(faceNames[face]) + "\": {\"uv\": [" + number(uv.u) + ", " + number(uv.v)
                                + "], \"uv_size\": [" + number(uv.width) + ", " + number(uv.height) + "]}";
                        first = false;
                    }
                    json += "}}";
                }
                json += "]";
            }
            if (!bone.mesh.triangles.empty()) json += ", \"poly_mesh\": " + polygons(bone.mesh);
            json += "}";
        }
        return json + "\n]}]}\n";
    }

    bool Model::isAnimated() const {
        return std::ranges::any_of(bones, [](const Bone& bone) {
            const auto moves = [](const Wave& wave) { return !wave.isZero(); };
            return bone.staysLevel || std::ranges::any_of(bone.turn, moves) || std::ranges::any_of(bone.move, moves);
        });
    }

    std::string Model::animation(const std::string& name, const std::string& time) const {
        std::string json = R"({"format_version": "1.8.0", "animations": {")" + name + R"(": {"loop": true, "bones": {)";
        bool first = true;
        for (const Bone& bone : bones) {
            const auto channel = [&](const char* type, const std::array<Wave, 3>& waves) -> std::string {
                if (std::ranges::all_of(waves, &Wave::isZero)) return {};
                std::string text = std::string("\"") + type + "\": [";
                for (size_t axis = 0; axis < 3; axis++) {
                    const Wave& wave = waves[axis];
                    const bool isConstant = wave.amplitude == 0 && wave.rate == 0;
                    text += (axis ? ", " : "") + (isConstant ? number(wave.base) : "\"" + wave.expression(time) + "\"");
                }
                return text + "]";
            };
            std::string turn = channel("rotation", bone.turn);
            const std::string move = channel("position", bone.move);
            if (bone.staysLevel) turn = R"("rotation": ["-query.target_x_rotation", 0, 0])";
            if (turn.empty() && move.empty()) continue;

            json += (first ? "\n\"" : ",\n\"") + bone.name + "\": {" + turn + (turn.empty() || move.empty() ? "" : ", ") + move + "}";
            first = false;
        }
        return json + "\n}}}}\n";
    }
}
