#include "Knives.hpp"

#include <algorithm>
#include <deque>
#include <mutex>
#include <ranges>

#include "ArmMoves.hpp"
#include "KnifeMesh.hpp"
#include "KnifeMoves.hpp"
#include "Preview.hpp"

namespace Cosmetics {
    namespace {
        /// In the order of the numbers in the .knife files. Pin always shows what the sword is made of.
        enum class Part { Blade = 1, Handle, Grip, Metal, Pin };

        constexpr float gridStep = 0.5f; ///< The patterns of the finishes use a grid: its step, in units of the model

        // ---- Finishes

        struct Spot {
            float x, y;      ///< On the grid of the knife
            float along;     ///< From the handle (0) to the tip (1)
            float across;    ///< From the back (0) to the edge (1)

            /// A random number for each square of the given size.
            [[nodiscard]] float cell(const float size, const int seed) const {
                return noise(static_cast<int>(std::floor(x / size)), static_cast<int>(std::floor(y / size)), seed);
            }
        };

        struct Finish {
            const char* id;
            Rgba handle, grip, metal;
            std::function<Rgba(const Spot&)> blade;
            bool paintsHandle = false; ///< The pattern covers the handle as well
            bool glows = false;
        };

        const std::vector<Finish>& finishList() {
            static const auto gem = [](const uint32_t dark, const uint32_t middle, const uint32_t bright) {
                return [=](const Spot& spot) {
                    const float waves = smoothNoise(spot.x * 0.16f, spot.y * 0.24f, static_cast<int>(dark))
                                        + 0.35f * smoothNoise(spot.x * 0.5f, spot.y * 0.5f, 3);
                    return gradient({hex(dark), hex(middle), hex(bright), hex(middle)}, waves / 1.35f);
                };
            };
            static const std::vector<Finish> all{
                {"fade", hex(0x2a2a30), hex(0x17171b), hex(0xc9ccd6),
                 [](const Spot& s) { return gradient({hex(0xffc53d), hex(0xff7a3c), hex(0xe8439a), hex(0x8a4bff), hex(0x3a63ff)}, s.along * 0.9f + s.across * 0.15f); }},
                {"ruby", hex(0x24161a), hex(0x140b0e), hex(0x8d929e), gem(0x4a0010, 0xc4082c, 0xff5470)},
                {"sapphire", hex(0x151b2b), hex(0x0b0f1a), hex(0x8d929e), gem(0x030d4a, 0x0a42d8, 0x4fb4ff)},
                {"emerald", hex(0x13241b), hex(0x0a150f), hex(0x8d929e), gem(0x003a1c, 0x06a553, 0x7dffb0)},
                {"amethyst", hex(0x21172e), hex(0x130c1c), hex(0x9d95b5), gem(0x25064f, 0x7a2be0, 0xd79bff)},
                {"black_pearl", hex(0x17171d), hex(0x0c0c10), hex(0x6a6f7c), gem(0x08060f, 0x2b1a4a, 0x7a5cb8)},
                {"tiger", hex(0x2c2a26), hex(0x191714), hex(0xd8c9a0),
                 [](const Spot& s) {
                     const float stripe = std::sin((s.x + s.y * 0.55f + 2.6f * smoothNoise(s.x * 0.2f, s.y * 0.35f)) * 1.25f);
                     return stripe > 0.62f ? hex(0x8a5406) : mix(hex(0xffc02e), hex(0xffe58a), s.across);
                 }},
                {"web", hex(0x3a0c10), hex(0x1c0507), hex(0x5b5f6a),
                 [](const Spot& s) {
                     const float dx = s.x - 30, dy = s.y - 4;
                     const float angle = std::atan2(dy, dx) * 5.f;
                     const float ring = std::hypot(dx, dy) / 3.6f + 0.35f * std::abs(std::sin(angle));
                     const bool thread = std::abs(std::sin(angle)) < 0.24f || ring - std::floor(ring) < 0.26f;
                     return thread ? hex(0x120406) : mix(hex(0xb3131f), hex(0xe03038), s.across);
                 }, true},
                {"marble", hex(0x23242a), hex(0x141519), hex(0xb9bdc8),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.2f, s.y * 0.3f, 11);
                     return n < 0.36f ? hex(0x1f4bff) : n < 0.44f ? hex(0x7d2be0) : n < 0.6f ? hex(0xf02b3c) : n < 0.68f ? hex(0xff8a1f) : hex(0xffd23c);
                 }},
                {"galaxy", hex(0x181230), hex(0x0d0a1d), hex(0x8f86c4),
                 [](const Spot& s) {
                     if (s.cell(0.22f, 5) > 0.988f) return hex(0xffffff);
                     return gradient({hex(0x120a33), hex(0x3b1a8f), hex(0xb03bd0), hex(0x2aa9e0)}, smoothNoise(s.x * 0.17f, s.y * 0.22f, 21));
                 }, true},
                {"damascus", hex(0x4a3423), hex(0x2c1e13), hex(0xa9adb6),
                 [](const Spot& s) {
                     const float wave = std::sin(s.y * 1.7f + 5 * smoothNoise(s.x * 0.16f, s.y * 0.18f, 8));
                     return mix(hex(0x565b66), hex(0xc6cad4), wave * 0.5f + 0.5f);
                 }},
                {"gold", hex(0x5c3d12), hex(0x38240a), hex(0xffd75a),
                 [](const Spot& s) {
                     const bool engraved = std::abs(std::sin(s.x * 0.75f) * 2.2f - (s.across - 0.5f) * 5) < 0.6f;
                     return engraved ? hex(0xa8710f) : gradient({hex(0xffe98a), hex(0xf4b625), hex(0xd98c12)}, s.across);
                 }},
                {"ice", hex(0x2c4a63), hex(0x1b3044), hex(0xd8f3ff),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.45f, s.y * 0.45f, 31);
                     return n > 0.72f ? hex(0xffffff) : gradient({hex(0x5fbdf0), hex(0xa9e4ff), hex(0xe8faff)}, s.along * 0.6f + n * 0.5f);
                 }},
                {"lava", hex(0x201512), hex(0x100a08), hex(0x3a2a25),
                 [](const Spot& s) {
                     const float n = std::abs(smoothNoise(s.x * 0.3f, s.y * 0.34f, 41) - 0.5f);
                     return n < 0.07f ? hex(0xffd34a) : n < 0.13f ? hex(0xff7a1a) : n < 0.18f ? hex(0xc4310b) : hex(0x35211d);
                 }, true, true},
                {"neon", hex(0x14141c), hex(0x0a0a10), hex(0x22222e),
                 [](const Spot& s) {
                     constexpr float width = 0.35f;
                     const bool trace = s.across > 0.9f || s.across < 0.07f || (std::fmod(s.x, 7.f) < width && std::fmod(s.y, 4.f) >= 1) || std::fmod(s.y, 6.f) < width;
                     return trace ? mix(hex(0x1cf5ff), hex(0xff2bd6), s.along) : hex(0x101020);
                 }, true, true},
                {"rainbow", hex(0x26262c), hex(0x141418), hex(0xe4e6ee), [](const Spot& s) { return hue(s.along * 0.95f + s.across * 0.1f, 0.78f, 1); }, true},
                {"camo", hex(0x3d4229), hex(0x24281a), hex(0x4c5036),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.24f, s.y * 0.32f, 51);
                     return n < 0.32f ? hex(0x2b3020) : n < 0.52f ? hex(0x55603a) : n < 0.7f ? hex(0x7f8152) : hex(0xa39a6c);
                 }, true},
                {"blossom", hex(0x6b2c46), hex(0x431a2c), hex(0xffe3ee),
                 [](const Spot& s) {
                     const bool petal = smoothNoise(s.x * 0.9f, s.y * 0.9f, 61) > 0.74f;
                     return petal ? hex(0xff6ea6) : mix(hex(0xfff2f7), hex(0xffc4da), s.along);
                 }},
                {"carbon", hex(0x1b1c20), hex(0x101114), hex(0x7b1fe0),
                 [](const Spot& s) {
                     // The threads go over and under each other
                     const int x = static_cast<int>(std::floor(s.x * 3)), y = static_cast<int>(std::floor(s.y * 3));
                     return ((x / 2 + y / 2) % 2 == 0) == ((x + y) % 2 == 0) ? hex(0x2c2e35) : hex(0x1a1b20);
                 }, true},
                {"sunset", hex(0x2c1a2e), hex(0x180d1a), hex(0xffd9a0),
                 [](const Spot& s) { return gradient({hex(0xffe88a), hex(0xff9a4a), hex(0xe8446e), hex(0x6a2a9f), hex(0x1d1450)}, 1 - s.across * 0.75f - s.along * 0.25f); }},
                {"ocean", hex(0x0d2a3f), hex(0x071824), hex(0xbfe4f0),
                 [](const Spot& s) {
                     const float wave = std::sin(s.x * 0.55f + 2.4f * std::sin(s.y * 0.7f) + 3 * smoothNoise(s.x * 0.2f, s.y * 0.2f, 71));
                     return wave > 0.86f ? hex(0xf0fdff) : gradient({hex(0x0a2f7a), hex(0x0f7fc8), hex(0x3fd8e0)}, 0.5f + 0.5f * wave);
                 }},
                {"toxic", hex(0x1a2416), hex(0x0e150b), hex(0x9aff4a),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.36f, s.y * 0.36f, 73);
                     return n > 0.7f ? hex(0xf0ff9a) : n > 0.48f ? hex(0x8dff2a) : n > 0.42f ? hex(0x2f8a10) : hex(0x17261a);
                 }, true, true},
                {"plasma", hex(0x1a1030), hex(0x0e081c), hex(0xff8af0),
                 [](const Spot& s) {
                     const float n = std::abs(smoothNoise(s.x * 0.34f + 4, s.y * 0.4f, 75) - 0.5f);
                     return n < 0.03f ? hex(0xffffff) : n < 0.08f ? hex(0xff7af0) : n < 0.16f ? hex(0xa02aff) : hex(0x240a5a);
                 }, true, true},
                {"chrome", hex(0x3a3d46), hex(0x1d1f25), hex(0xf4f7ff),
                 [](const Spot& s) { return gradient({hex(0xffffff), hex(0x9aa6ba), hex(0xe8eef8), hex(0x5a6478), hex(0xc4cede), hex(0xffffff)}, s.across * 0.8f + 0.2f * smoothNoise(s.x * 0.12f, 1, 77)); }},
                {"patina", hex(0x4a3020), hex(0x2c1c12), hex(0xd08a5a),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.3f, s.y * 0.3f, 79);
                     return n > 0.62f ? hex(0x5fc4a4) : n > 0.5f ? hex(0x3f9a86) : gradient({hex(0xe08a52), hex(0xa85a30)}, s.across);
                 }},
                {"candy", hex(0xf4f0f2), hex(0xc8202f), hex(0xffffff),
                 [](const Spot& s) { return std::fmod(s.x + s.y * 0.8f + 40, 5.f) < 2.5f ? hex(0xe8283c) : hex(0xfff6f8); }, true},
                {"leopard", hex(0x3a2a18), hex(0x21170c), hex(0xd8b070),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.7f, s.y * 0.8f, 81);
                     return n > 0.76f ? hex(0x9a6424) : n > 0.6f ? hex(0x24160a) : mix(hex(0xe8b04a), hex(0xf6dca0), s.across);
                 }, true},
                {"zebra", hex(0x24222a), hex(0x131217), hex(0xd8d8e0),
                 [](const Spot& s) { return std::sin((s.x * 0.8f + 4 * smoothNoise(s.x * 0.18f, s.y * 0.3f, 83)) * 1.5f + s.y * 0.35f) > 0.1f ? hex(0xf6f4f2) : hex(0x17151b); }, true},
                {"hologram", hex(0x2a2c38), hex(0x16171f), hex(0xe8f4ff),
                 [](const Spot& s) { return hue(s.along * 1.6f + s.across * 0.7f + 0.25f * smoothNoise(s.x * 0.2f, s.y * 0.2f, 85), 0.32f, 1); }},
                {"circuit", hex(0x0d2417), hex(0x07150d), hex(0xffd23c),
                 [](const Spot& s) {
                     const float cell = s.cell(3, 87), px = std::fmod(s.x + 60, 3.f), py = std::fmod(s.y + 60, 3.f);
                     if (px < 0.55f && py < 0.55f) return hex(0xffe88a);
                     return (cell < 0.5f && px < 0.4f) || (cell > 0.35f && py < 0.4f) ? hex(0x3dff8a) : hex(0x0a3a22);
                 }, true, true},
                {"autumn", hex(0x4a2a16), hex(0x2c180c), hex(0xe0b060),
                 [](const Spot& s) {
                     if (std::abs(smoothNoise(s.x * 0.5f, s.y * 0.5f, 89) - 0.5f) < 0.03f) return hex(0x7a2a10);
                     return gradient({hex(0xb8281a), hex(0xe8641a), hex(0xffb52e), hex(0xd8c04a)}, smoothNoise(s.x * 0.22f, s.y * 0.26f, 90) * 1.2f - 0.1f);
                 }},
                {"lightning", hex(0x1a1a2e), hex(0x0d0d18), hex(0xd8e0ff),
                 [](const Spot& s) {
                     const float n = std::abs(smoothNoise(s.x * 0.24f, s.y * 0.6f, 101) - 0.5f);
                     return n < 0.025f ? hex(0xffffff) : n < 0.07f ? hex(0x7fb8ff) : gradient({hex(0x16163a), hex(0x3a2a7a)}, s.along);
                 }, true, true},
                {"aurora", hex(0x12202e), hex(0x0a121a), hex(0xbfe8e0),
                 [](const Spot& s) { return gradient({hex(0x0a1430), hex(0x1f8f7a), hex(0x5affb0), hex(0x7a4bff), hex(0x0a1430)}, smoothNoise(s.x * 0.14f, s.y * 0.1f, 103) * 0.7f + s.across * 0.35f); }, false, true},
                {"honey", hex(0x4a2c0c), hex(0x2c1a06), hex(0xffd36a),
                 [](const Spot& s) {
                     const int row = static_cast<int>((s.y + 60) / 1.8f);
                     const float x = std::fmod(s.x + 60 + (row % 2 ? 1.1f : 0.f), 2.2f), y = std::fmod(s.y + 60, 1.8f);
                     return x < 0.35f || y < 0.32f ? hex(0xb86a0c) : gradient({hex(0xffe08a), hex(0xffb41f), hex(0xe88a0c)}, s.across);
                 }},
                {"watermelon", hex(0x1f6a34), hex(0x0f3a1c), hex(0xd8f0c0),
                 [](const Spot& s) {
                     if (s.across > 0.86f) return hex(0x2a8f45);
                     if (s.across > 0.76f) return hex(0xe8f8d0);
                     return s.cell(1.3f, 105) > 0.9f ? hex(0x2a1214) : mix(hex(0xff5a6a), hex(0xe8283f), s.across);
                 }},
                {"obsidian", hex(0x1a1424), hex(0x0d0a14), hex(0x4a3a6a),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.55f, s.y * 0.6f, 107);
                     return n > 0.78f ? hex(0x9a5cff) : n > 0.66f ? hex(0x3a2460) : mix(hex(0x0e0a18), hex(0x1f1630), n);
                 }, true},
                {"matrix", hex(0x07140b), hex(0x030a05), hex(0x2bff6a),
                 [](const Spot& s) {
                     const float glyph = s.cell(0.6f, 109), column = noise(static_cast<int>(s.x / 1.2f) + 60, 0, 110);
                     return glyph > 0.45f + 0.4f * column ? mix(hex(0x0a7a30), hex(0xb8ffc8), glyph) : hex(0x041008);
                 }, true, true},
                {"frost_fire", hex(0x1c1c24), hex(0x101016), hex(0xd8dce8),
                 [](const Spot& s) { return gradient({hex(0xfff08a), hex(0xff7a1a), hex(0xc42a1a), hex(0x3a2a8f), hex(0x3f9bff), hex(0xd8f6ff)}, s.along + 0.25f * (smoothNoise(s.x * 0.3f, s.y * 0.4f, 111) - 0.5f)); }, false, true},
                {"starry", hex(0x101a3a), hex(0x0a1026), hex(0xffe88a),
                 [](const Spot& s) {
                     const float star = s.cell(0.8f, 113);
                     return star > 0.95f ? hex(0xfff3a0) : star > 0.92f ? hex(0xffffff) : gradient({hex(0x0c1440), hex(0x1f3a9a), hex(0x3a6ad8)}, s.along);
                 }, true, true},
                {"rust", hex(0x3a2a20), hex(0x221812), hex(0x8a6a50),
                 [](const Spot& s) {
                     const float n = smoothNoise(s.x * 0.4f, s.y * 0.45f, 115);
                     return n > 0.62f ? hex(0x9a4a1f) : n > 0.48f ? hex(0x6a3218) : mix(hex(0x7a7e88), hex(0xa8acb6), s.across);
                 }},
                {"bubblegum", hex(0xff9ad0), hex(0xd85fa0), hex(0xffffff),
                 [](const Spot& s) { return smoothNoise(s.x * 0.3f, s.y * 0.35f, 117) > 0.55f ? hex(0x8fe0ff) : mix(hex(0xff8ac8), hex(0xffc8e8), s.across); }, true},
                {"tropical", hex(0x0f3a34), hex(0x08231f), hex(0xffd23c),
                 [](const Spot& s) {
                     const float leaf = std::sin(s.x * 0.9f + 3 * smoothNoise(s.x * 0.2f, s.y * 0.3f, 119)) * std::cos(s.y * 1.1f);
                     return leaf > 0.55f ? hex(0xff5a8a) : leaf > 0.3f ? hex(0xffb03c) : leaf > -0.2f ? hex(0x1f9a5a) : hex(0x0f5a44);
                 }, true},
                {"checkers", hex(0x1c1b22), hex(0x101014), hex(0xe8e8ee),
                 [](const Spot& s) { return (static_cast<int>((s.x + 60) / 1.6f) + static_cast<int>((s.y + 60) / 1.6f)) % 2 ? hex(0xf2f2f6) : hex(0x18171d); }, true},
                {"cherry", hex(0x5a2a3a), hex(0x361822), hex(0xffd0dc),
                 [](const Spot& s) { return s.cell(1.1f, 141) > 0.88f ? hex(0xffffff) : gradient({hex(0xff9ab8), hex(0xf06a92), hex(0xc43a68)}, s.along); }, true},
                {"snakeskin", hex(0x2a3a1a), hex(0x18220f), hex(0xc8d890),
                 [](const Spot& s) {
                     const float a = std::sin((s.x + s.y) * 1.9f), b = std::sin((s.x - s.y) * 1.9f);
                     return a * b > 0.55f ? hex(0x24340f) : a * b < -0.55f ? hex(0xd8e08a) : hex(0x7a9a3a);
                 }, true},
                {"vaporwave", hex(0x2a1a4a), hex(0x180f2c), hex(0xffa0e0),
                 [](const Spot& s) {
                     if (std::fmod(s.y + 60, 2.4f) < 0.3f || std::fmod(s.x + 60, 4.f) < 0.3f) return hex(0x5affff);
                     return gradient({hex(0xff6ad5), hex(0xc774e8), hex(0x8795e8), hex(0x94d0ff)}, s.along);
                 }, false, true},
                {"white_marble", hex(0xe8e6ea), hex(0xb8b4be), hex(0xffd75a),
                 [](const Spot& s) {
                     const float vein = std::abs(smoothNoise(s.x * 0.22f, s.y * 0.4f, 143) - 0.5f);
                     return vein < 0.02f ? hex(0xd8a63a) : vein < 0.06f ? hex(0xb8b4be) : hex(0xf8f6fa);
                 }, true},
                {"deep_space", hex(0x0c0c14), hex(0x06060a), hex(0x7a7a9a),
                 [](const Spot& s) {
                     if (s.cell(0.35f, 145) > 0.975f) return hex(0xffffff);
                     const float n = smoothNoise(s.x * 0.15f, s.y * 0.25f, 146);
                     return n > 0.62f ? hex(0x3a2a7a) : n > 0.5f ? hex(0x1c1840) : hex(0x08080f);
                 }, true},
                {"coral", hex(0x1a4a5a), hex(0x0f2e38), hex(0xffe0d0),
                 [](const Spot& s) {
                     const float n = std::abs(smoothNoise(s.x * 0.5f, s.y * 0.5f, 147) - 0.5f);
                     return n < 0.06f ? hex(0xff7a6a) : n < 0.1f ? hex(0xffb8a0) : gradient({hex(0x3fd0d8), hex(0x1f7ab8)}, s.along);
                 }},
            };
            return all;
        }

        const Finish* finishOf(const Item* item) {
            if (item == nullptr) return nullptr;
            const auto found = std::ranges::find(finishList(), std::string_view(item->id), &Finish::id);
            return found != finishList().end() ? &*found : nullptr;
        }

        // ---- Drawing

        /// The shadows and the reflections come with the model, only the colors are missing.
        Image paintKnife(const KnifeMesh& mesh, const Finish* finish, const Tier& tier) {
            const Rgba steel = mix(hex(0xd5dae2), tier.color, 0.72f);
            Image texture(mesh.size, mesh.size);
            for (size_t i = 0; i < mesh.texels.size(); i++) {
                const KnifeMesh::Texel& texel = mesh.texels[i];
                if (texel.material == 0) continue;
                const Spot spot{texel.x / gridStep + 12, 12 - (texel.y - 8) / gridStep, texel.along, texel.across};
                Rgba color;
                float shade = texel.shade, shine = texel.shine;
                switch (static_cast<Part>(texel.material)) {
                    case Part::Blade: color = finish ? finish->blade(spot) : steel; break;
                    case Part::Handle: color = finish ? (finish->paintsHandle ? mix(finish->blade(spot), finish->handle, 0.5f) : finish->handle) : hex(0x35353a); break;
                    case Part::Grip: color = finish ? finish->grip : hex(0x1f1f23); break;
                    case Part::Metal: color = finish ? finish->metal : hex(0xaeb4bf); break;
                    case Part::Pin: color = tier.color; break;
                }
                if (finish && finish->glows) {
                    shade = 0.45f + 0.55f * shade;
                    shine *= 0.4f;
                }
                const auto lit = [&](const uint8_t channel) {
                    return static_cast<uint8_t>(std::clamp(static_cast<float>(channel) * (shade + 0.35f * shine) + 165 * shine, 0.f, 255.f));
                };
                texture.pixels[i] = {lit(color.r), lit(color.g), lit(color.b), 255};
            }
            return texture;
        }

        // ---- Place in the hand

        Vec3 unit(const Vec3& v) {
            const float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            return {v.x / length, v.y / length, v.z / length};
        }

        /// The turns around x, y and z that bring the knife from its drawing to the given directions.
        Vec3 anglesOf(const Hold& hold, const Matrix& frame = {}) {
            const Vec3 a = unit(hold.tip);
            const float along = hold.edge.x * a.x + hold.edge.y * a.y + hold.edge.z * a.z;
            const Vec3 b = unit({hold.edge.x - along * a.x, hold.edge.y - along * a.y, hold.edge.z - along * a.z});
            const Vec3 c{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
            // In the drawing, the point looks towards -x, the edge towards -y and their product towards +z
            const Matrix wanted{{-a.x, -b.x, c.x, 0, -a.y, -b.y, c.y, 0, -a.z, -b.z, c.z, 0}};
            const Matrix r = frame * wanted;
            constexpr float toDegrees = 180 / 3.14159265f;
            if (std::abs(r.m[2]) > 0.9999f) // Turned by 90° around y, the two other axes are the same one
                return {std::copysign(1.f, r.m[2]) * std::atan2(r.m[4], r.m[5]) * toDegrees, std::copysign(90.f, r.m[2]), 0};
            return {std::atan2(-r.m[6], r.m[10]) * toDegrees, std::asin(std::clamp(r.m[2], -1.f, 1.f)) * toDegrees, std::atan2(-r.m[1], r.m[0]) * toDegrees};
        }

        /// From the player to the axes that the game uses for the things they hold.
        Matrix inverseHandFrame() { return Matrix::turnX(90); }

        Matrix display(const Hold& hold, const Vec3& angles, const Vec3& position) {
            return Matrix::move(position) * Matrix::turnX(angles.x) * Matrix::turnY(angles.y) * Matrix::turnZ(angles.z) * Matrix::scale(hold.scale) * Matrix::move({0, -8, 0});
        }
    }

    std::span<const Item> knives() {
        static constexpr Item list[]{
            {"karambit", {"Karambit", "Karambit"}},
            {"butterfly", {"Butterfly", "Papillon"}},
            {"m9", {"M9 Bayonet", "Baïonnette M9"}},
        };
        return list;
    }

    std::span<const Item> finishes() {
        static constexpr Item list[]{
            {"fade", {"Fade", "Dégradé"}},
            {"ruby", {"Ruby", "Rubis"}},
            {"sapphire", {"Sapphire", "Saphir"}},
            {"emerald", {"Emerald", "Émeraude"}},
            {"amethyst", {"Amethyst", "Améthyste"}},
            {"black_pearl", {"Black Pearl", "Perle noire"}},
            {"tiger", {"Tiger", "Tigre"}},
            {"web", {"Red Web", "Toile rouge"}},
            {"marble", {"Marble", "Marbre"}},
            {"galaxy", {"Galaxy", "Galaxie"}},
            {"damascus", {"Damascus", "Damas"}},
            {"gold", {"Engraved Gold", "Or gravé"}},
            {"ice", {"Ice", "Glace"}},
            {"lava", {"Lava", "Lave"}},
            {"neon", {"Neon", "Néon"}},
            {"rainbow", {"Rainbow", "Arc-en-ciel"}},
            {"camo", {"Camouflage", "Camouflage"}},
            {"blossom", {"Blossom", "Cerisier"}},
            {"carbon", {"Carbon", "Carbone"}},
            {"sunset", {"Sunset", "Coucher de soleil"}},
            {"ocean", {"Ocean", "Océan"}},
            {"toxic", {"Toxic", "Toxique"}},
            {"plasma", {"Plasma", "Plasma"}},
            {"chrome", {"Chrome", "Chrome"}},
            {"patina", {"Old Copper", "Vieux cuivre"}},
            {"candy", {"Candy Cane", "Sucre d'orge"}},
            {"leopard", {"Leopard", "Léopard"}},
            {"zebra", {"Zebra", "Zèbre"}},
            {"hologram", {"Hologram", "Hologramme"}},
            {"circuit", {"Circuit", "Circuit"}},
            {"autumn", {"Autumn", "Automne"}},
            {"lightning", {"Lightning", "Foudre"}},
            {"aurora", {"Aurora", "Aurore boréale"}},
            {"honey", {"Honey", "Miel"}},
            {"watermelon", {"Watermelon", "Pastèque"}},
            {"obsidian", {"Obsidian", "Obsidienne"}},
            {"matrix", {"Code", "Code"}},
            {"frost_fire", {"Fire and Ice", "Feu et glace"}},
            {"starry", {"Starry Night", "Nuit étoilée"}},
            {"rust", {"Rust", "Rouille"}},
            {"bubblegum", {"Bubble Gum", "Chewing-gum"}},
            {"tropical", {"Tropical", "Tropical"}},
            {"checkers", {"Checkers", "Damier"}},
            {"cherry", {"Pink Petals", "Pétales roses"}},
            {"snakeskin", {"Snakeskin", "Peau de serpent"}},
            {"vaporwave", {"Vaporwave", "Vaporwave"}},
            {"white_marble", {"White and Gold", "Blanc et or"}},
            {"deep_space", {"Deep Space", "Espace profond"}},
            {"coral", {"Coral", "Corail"}},
        };
        return list;
    }

    std::span<const Tier> tiers() {
        static constexpr Tier list[]{
            {"minecraft:wooden_sword", "wood_sword", hex(0xa87b45)},   {"minecraft:stone_sword", "stone_sword", hex(0x9a9a9a)},
            {"minecraft:copper_sword", "copper_sword", hex(0xe08a5b)}, {"minecraft:iron_sword", "iron_sword", hex(0xdfe3e8)},
            {"minecraft:golden_sword", "gold_sword", hex(0xf7d047)},   {"minecraft:diamond_sword", "diamond_sword", hex(0x4fe3d8)},
            {"minecraft:netherite_sword", "netherite_sword", hex(0x5a5058)},
        };
        return list;
    }

    Model buildKnife(const Item& knife, const Item* finishItem, const Tier& tier) {
        const Finish* finish = finishOf(finishItem);
        const KnifeMesh& mesh = KnifeMesh::get(knife.id);
        constexpr Vec3 middle{0, 8, 0};

        Model model;
        model.glows = finish && finish->glows;
        for (const char* name : {"rekaclient", "rekaclient_screen", "rekaclient_x", "rekaclient_y", "rekaclient_z", "rekaclient_grip"})
            model.add(name, model.bones.empty() ? "" : model.bones.back().name, middle);
        model.bones.front().binding = "q.item_slot_to_bone_name(c.item_slot)"; // In the hand, like the trident of the game
        model.texture = paintKnife(mesh, finish, tier);
        constexpr std::array names{"rekaclient_knife", "rekaclient_blade", "rekaclient_handle"};
        for (size_t i = 0; i < mesh.parts.size(); i++) {
            const KnifeMesh::Part& part = mesh.parts[i];
            Bone& bone = model.add(names[i], part.parent < 0 ? "rekaclient_grip" : names[static_cast<size_t>(part.parent)], part.pivot);
            bone.mesh = part.mesh;
            bone.cubes = part.boxes;
        }
        return model;
    }

    std::shared_ptr<const Model> cachedKnife(const Item& knife, const Item* finish) {
        struct Entry {
            const Item *knife, *finish;
            std::shared_ptr<const Model> model;
        };
        static std::mutex mutex;
        static std::deque<Entry> known;
        const std::lock_guard lock(mutex);
        if (const auto found = std::ranges::find_if(known, [&](const Entry& entry) { return entry.knife == &knife && entry.finish == finish; }); found != known.end()) return found->model;
        if (known.size() >= 8) known.pop_front();
        known.push_back({&knife, finish, std::make_shared<const Model>(buildKnife(knife, finish, tiers()[previewTier]))});
        return known.back().model;
    }

    Image knifeIcon(const Item& knife, const Item* finish, const Tier& tier) {
        Image icon = Preview::alone(buildKnife(knife, finish, tier), 64);
        icon.recolor([](int, int, Rgba color) { // The game shows a pixel or not
            color.a = color.a > 100 ? 255 : 0;
            return color;
        });
        return icon;
    }

    // The game draws what the player holds in the frame of a bone. These two rotations bring that frame back to the axes of the
    // camera and of the arm; they are the ones that the converters of 3D items use.
    std::string knifeAnimations(const Item& knife, const bool isInFist, const int size) {
        const KnifeMoves& moves = movesOf(knife.id);
        const auto pose = [](const char* name, const Hold& hold, const Matrix& frame, const std::string& hand) {
            const Vec3 angles = anglesOf(hold, frame);
            const Vec3 position = frame * hold.position;
            const auto turn = [](const float x, const float y, const float z) { return "\"rotation\": [" + number(x) + ", " + number(y) + ", " + number(z) + "]"; };
            return std::string("\"animation.rekaclient.knife.") + name + R"(": {"loop": true, "bones": {
"rekaclient": {)" + hand + R"(},
"rekaclient_x": {)" + turn(-angles.x, 0, 0) + ", \"position\": [" + number(-position.x) + ", " + number(position.y) + ", " + number(position.z)
                   + "], \"scale\": " + number(hold.scale) + R"(},
"rekaclient_y": {)" + turn(0, -angles.y, 0) + R"(},
"rekaclient_z": {)" + turn(0, 0, angles.z) + "}}}";
        };

        // The axes of the game are the other way round for x: these signs are the ones of Matrix::turnAround()
        const auto act = [](const char* name, const Act& what, const std::string& time, const std::string& condition) {
            constexpr std::array bones{"rekaclient_screen", "rekaclient_grip", "rekaclient_knife", "rekaclient_blade", "rekaclient_handle"};
            std::array<std::array<std::string, 6>, bones.size()> channels;
            for (const Track& track : what.tracks) {
                const bool isReversed = track.channel == Channel::TurnX || track.channel == Channel::TurnY || track.channel == Channel::MoveX;
                channels[static_cast<size_t>(track.joint)][static_cast<size_t>(track.channel)] =
                    "\"" + condition + " ? " + (isReversed ? "-(" : "(") + what.expression(track, time) + ") : 0\"";
            }
            std::string json = std::string("\"animation.rekaclient.knife.") + name + R"(": {"loop": true, "bones": {)";
            bool isFirst = true;
            for (size_t bone = 0; bone < bones.size(); bone++) {
                const auto list = [&](const char* kind, const size_t start) -> std::string {
                    const auto& all = channels[bone];
                    if (all[start].empty() && all[start + 1].empty() && all[start + 2].empty()) return {};
                    std::string text = std::string("\"") + kind + "\": [";
                    for (size_t axis = 0; axis < 3; axis++) text += (axis ? ", " : "") + (all[start + axis].empty() ? "0" : all[start + axis]);
                    return text + "]";
                };
                const std::string turn = list("rotation", 0), move = list("position", 3);
                if (turn.empty() && move.empty()) continue;
                json += (isFirst ? "\n\"" : ",\n\"") + std::string(bones[bone]) + "\": {" + turn + (turn.empty() || move.empty() ? "" : ", ") + move + "}";
                isFirst = false;
            }
            return json + "}}";
        };
        const auto during = [](const char* time, const Act& what) { return std::string(time) + " < " + number(what.length); };

        std::string json = R"({"format_version": "1.8.0", "animations": {)";
        json += "\n" + pose("first_person", moves.onScreen.resized(size), {}, R"("rotation": [90, 60, -40], "position": [4, 10, 4], "scale": 1.5)");
        json += ",\n" + pose("third_person", moves.inHand.resized(size), inverseHandFrame(), R"("rotation": [90, 0, 0], "position": [0, 13, -3])");
        json += ",\n" + act("take_out", moves.takeOut, "v.reka_age", during("v.reka_age", moves.takeOut));
        json += ",\n" + act("inspect", moves.inspect, "v.reka_look", during("v.reka_look", moves.inspect));
        json += ",\n" + act("slash_1", moves.slashes[0], "v.reka_hit", "v.reka_hit > 0");
        json += ",\n" + act("slash_2", moves.slashes[1], "v.reka_hit", "v.reka_hit > 0");
        if (isInFist) {
            // The hand of the game is 14.5 under the middle of the fist, where the knife goes
            const ArmMoves& arm = armMovesOf(knife.id, Selection::usualHandFov); // The knife does the same in the hand whatever the field of view
            json += ",\n" + pose("in_fist", arm.grip.resized(size), {}, R"("position": [0, 14.5, 0])");
            json += ",\n" + act("arm_take_out", arm.takeOut.knifeAct(), "v.reka_age", during("v.reka_age", arm.takeOut.knifeAct()));
            json += ",\n" + act("arm_inspect", arm.inspect.knifeAct(), "v.reka_look", during("v.reka_look", arm.inspect.knifeAct()));
        }
        return json + "\n}}\n";
    }

    std::string knifeAttachable(const Item& knife, const Tier& tier, const bool inspects, const bool isInFist) {
        const KnifeMoves& moves = movesOf(knife.id);
        const ArmMoves& arm = armMovesOf(knife.id, Selection::usualHandFov); // Only for the lengths
        const std::string sword = tier.sword;
        const std::string name = sword.substr(sword.find(':') + 1);
        const auto animation = [](const char* id) { return std::string("\"") + id + "\": \"animation.rekaclient.knife." + id + "\""; };
        std::string animations, script, animate;
        const auto add = [&](const char* id, const std::string& condition) {
            animations += (animations.empty() ? "" : ",\n") + animation(id);
            animate += (animate.empty() ? "{\"" : ",\n{\"") + std::string(id) + "\": \"" + condition + "\"}";
        };
        add("third_person", "!c.is_first_person");
        if (isInFist) { // The strikes are the ones of the arm
            add("in_fist", "c.is_first_person");
            add("take_out", "!c.is_first_person");
            add("arm_take_out", "c.is_first_person");
            add("arm_inspect", "c.is_first_person ? v.reka_calm : 0");
        } else {
            add("first_person", "c.is_first_person");
            add("take_out", "1");
            add("inspect", "c.is_first_person ? v.reka_calm : 0");
            add("slash_1", "c.is_first_person && v.reka_side < 0.5");
            add("slash_2", "c.is_first_person && v.reka_side >= 0.5");
        }

        // The game keeps no trace of when the player took the knife: a pause in the drawing tells it. The frames are counted so
        // that the knife stays in place, without this movement, if the game ever forgets the variables from a frame to the next.
        script = R"("v.reka_since = q.life_time - (v.reka_seen ?? -10) > 0.3 ? q.life_time : (v.reka_since ?? 0);",
"v.reka_seen = q.life_time;",
"v.reka_frames = (v.reka_frames ?? 0) + 1;",
"v.reka_age = v.reka_frames > 1 ? q.life_time - v.reka_since : 99;",
"v.reka_strike = c.owning_entity -> v.attack_time;",
)" + movesScript(isInFist ? arm.takeOut.length : moves.takeOut.length, isInFist ? arm.inspect.length : moves.inspect.length, "v.reka_strike ?? 0", inspects ? "q.is_sneaking" : "0", "c.is_first_person")
                 + ",\n\"v.reka_look = v.reka_frames > 1 ? v.reka_look : 99;\"";
        return std::string(R"({"format_version": "1.10.0", "minecraft:attachable": {"description": {
"identifier": ")") + sword + R"(",
"materials": {"default": "entity_alphatest", "enchanted": "entity_alphatest_glint"},
"textures": {"default": "textures/rekaclient/knife/)" + name + R"(", "enchanted": "textures/misc/enchanted_item_glint"},
"geometry": {"default": "geometry.rekaclient.knife"},
"animations": {
)" + animations + R"(},
"scripts": {
"pre_animation": [
)" + script + R"(],
"animate": [
)" + animate + R"(]},
"render_controllers": ["controller.render.rekaclient.knife"]
}}}
)";
    }

    Matrix knifeInHand(const Item& knife, const int size) {
        // The arm of the mannequin, a little raised, then the place of the hand
        const Hold hold = movesOf(knife.id).inHand.resized(size);
        const Matrix hand = Matrix::move({5, 22, 0}) * Matrix::turnX(18) * Matrix::move({1, -10, -2}) * Matrix::turnX(-90);
        const Matrix frame = inverseHandFrame();
        return hand * display(hold, anglesOf(hold, frame), frame * hold.position);
    }

    Matrix knifeOnScreen(const Item& knife, const Matrix& screen, const int size) {
        // Where the bones of the right arm bring an item, from the eyes of the player: larger, and turned by a few degrees
        constexpr Matrix hand{{1.492f, -0.046f, -0.145f, 16.008f, 0.039f, 1.498f, -0.073f, -11.659f, 0.147f, 0.069f, 1.491f, -23.032f}};
        const Hold hold = movesOf(knife.id).onScreen.resized(size);
        return hand * screen * display(hold, anglesOf(hold), hold.position);
    }

    Matrix knifeInFist(const Hold& grip) {
        // The axes of the fist are the ones of the model of the player, whose front is at -z
        return Matrix::move(fistMiddle) * display(grip, anglesOf(grip), grip.position);
    }
}
