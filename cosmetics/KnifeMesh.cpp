#include "KnifeMesh.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>

#include <miniz/miniz.h>

namespace Cosmetics {
    /// Made by CMake from the .knife files.
    struct KnifeFile {
        const char* name;
        const unsigned char* data;
        size_t size;
    };
    extern const KnifeFile knifeFiles[];
    extern const size_t knifeFileCount;

    namespace {
        class Reader {
        public:
            explicit Reader(std::vector<unsigned char> content) : content(std::move(content)) {}

            template <typename T> T read() {
                T value;
                std::memcpy(&value, take(sizeof(T)), sizeof(T));
                return value;
            }

            template <typename T> std::vector<T> read(const size_t count) {
                std::vector<T> values(count);
                std::memcpy(values.data(), take(count * sizeof(T)), count * sizeof(T));
                return values;
            }

        private:
            const unsigned char* take(const size_t size) {
                if (size > content.size() - place) throw std::runtime_error("The model of a knife is too short");
                place += size;
                return content.data() + place - size;
            }

            std::vector<unsigned char> content;
            size_t place = 0;
        };

        /// Tells each pixel where it is on the knife. The ones just around the triangles follow too: they hide the seams.
        void locate(KnifeMesh& knife, const Mesh& mesh) {
            constexpr float around = 3.5f;
            const auto size = static_cast<float>(knife.size);
            for (const bool isInside : {false, true}) { // The pixels that are really on a triangle have the last word
                for (const auto& triangle : mesh.triangles) {
                    const Mesh::Point &a = mesh.points[triangle[0]], &b = mesh.points[triangle[1]], &c = mesh.points[triangle[2]];
                    const float ax = a.u * size, ay = a.v * size, bx = b.u * size, by = b.v * size, cx = c.u * size, cy = c.v * size;
                    const float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
                    if (std::abs(area) < 1e-4f) continue;
                    const float margin = isInside ? 0.5f : around;
                    const auto limit = [&](const float value) { return static_cast<int>(std::clamp(value, 0.f, size)); };
                    for (int y = limit(std::min({ay, by, cy}) - margin); y < limit(std::max({ay, by, cy}) + margin + 1); y++) {
                        for (int x = limit(std::min({ax, bx, cx}) - margin); x < limit(std::max({ax, bx, cx}) + margin + 1); x++) {
                            KnifeMesh::Texel& texel = knife.texels[static_cast<size_t>(y) * knife.size + x];
                            const float px = static_cast<float>(x) + 0.5f - ax, py = static_cast<float>(y) + 0.5f - ay;
                            const float wb = (px * (cy - ay) - py * (cx - ax)) / area, wc = ((bx - ax) * py - (by - ay) * px) / area;
                            if (isInside && (wb < -0.01f || wc < -0.01f || wb + wc > 1.01f)) continue;
                            texel.x = a.position.x + wb * (b.position.x - a.position.x) + wc * (c.position.x - a.position.x);
                            texel.y = a.position.y + wb * (b.position.y - a.position.y) + wc * (c.position.y - a.position.y);
                        }
                    }
                }
            }
        }

        KnifeMesh load(const KnifeFile& file) {
            uint32_t length = 0;
            std::memcpy(&length, file.data, sizeof(length));
            std::vector<unsigned char> content(length);
            if (tinfl_decompress_mem_to_mem(content.data(), content.size(), file.data + sizeof(length), file.size - sizeof(length),
                                            TINFL_FLAG_PARSE_ZLIB_HEADER) != length)
                throw std::runtime_error("The model of a knife is damaged");

            Reader reader(std::move(content));
            KnifeMesh knife;
            reader.read<uint32_t>(); // The kind of file
            knife.parts.resize(reader.read<uint16_t>());
            knife.size = reader.read<uint16_t>();
            for (KnifeMesh::Part& part : knife.parts) {
                const auto parent = reader.read<uint8_t>();
                part.parent = parent == 255 ? -1 : parent;
                part.pivot = {reader.read<float>(), reader.read<float>(), reader.read<float>()};
                const auto points = reader.read<uint32_t>(), triangles = reader.read<uint32_t>();
                const auto positions = reader.read<int16_t>(points * 3);
                const auto normals = reader.read<int8_t>(points * 3);
                const auto places = reader.read<uint16_t>(points * 2);
                const auto corners = reader.read<uint16_t>(triangles * 3);
                part.mesh.points.resize(points);
                for (size_t i = 0; i < points; i++) {
                    const auto position = [&](const size_t axis) { return static_cast<float>(positions[i * 3 + axis]) / 1000; };
                    const auto normal = [&](const size_t axis) { return static_cast<float>(normals[i * 3 + axis]) / 127; };
                    part.mesh.points[i] = {{position(0), position(1), position(2)}, {normal(0), normal(1), normal(2)},
                                           static_cast<float>(places[i * 2]) / 65535, static_cast<float>(places[i * 2 + 1]) / 65535};
                }
                part.mesh.triangles.resize(triangles);
                const auto side = reader.read<float>();
                const auto boxes = reader.read<uint32_t>();
                for (uint32_t i = 0; i < boxes; i++) {
                    const auto [x, y, z, depth] = reader.read<std::array<float, 4>>();
                    const auto places = reader.read<std::array<uint16_t, 4>>();
                    const auto color = [&](const size_t way) { return FaceUv{static_cast<float>(places[way * 2]), static_cast<float>(places[way * 2 + 1]), 1, 1}; };
                    part.boxes.push_back({.origin = {x, y, z}, .size = {side, side, depth}, .faces = {color(0), color(1), color(0), color(0), color(0), color(1)}});
                }
                for (size_t i = 0; i < triangles; i++) part.mesh.triangles[i] = {corners[i * 3], corners[i * 3 + 1], corners[i * 3 + 2]};
            }

            const size_t pixels = static_cast<size_t>(knife.size) * knife.size;
            knife.texels.resize(pixels);
            const auto plane = [&](const auto& use) {
                const auto differences = reader.read<uint8_t>(pixels);
                uint8_t value = 0;
                for (size_t i = 0; i < pixels; i++) {
                    value = i % static_cast<size_t>(knife.size) == 0 ? differences[i] : static_cast<uint8_t>(value + differences[i]);
                    use(knife.texels[i], static_cast<float>(value));
                }
            };
            plane([](KnifeMesh::Texel& texel, const float value) { texel.material = static_cast<int>(value); });
            plane([](KnifeMesh::Texel& texel, const float value) { texel.shade = value / 128; });
            plane([](KnifeMesh::Texel& texel, const float value) { texel.shine = value / 255; });
            plane([](KnifeMesh::Texel& texel, const float value) { texel.along = value / 255; });
            plane([](KnifeMesh::Texel& texel, const float value) { texel.across = value / 255; });
            for (const KnifeMesh::Part& part : knife.parts) locate(knife, part.mesh);
            return knife;
        }
    }

    const KnifeMesh& KnifeMesh::get(const std::string_view knife) {
        static std::mutex mutex;
        static std::map<std::string_view, std::unique_ptr<const KnifeMesh>> known;
        const auto file = std::find_if(knifeFiles, knifeFiles + knifeFileCount, [&](const KnifeFile& other) { return knife == other.name; });
        if (file == knifeFiles + knifeFileCount) throw std::runtime_error("This knife has no model");
        const std::lock_guard lock(mutex);
        std::unique_ptr<const KnifeMesh>& place = known[file->name];
        if (!place) place = std::make_unique<const KnifeMesh>(load(*file));
        return *place;
    }
}
