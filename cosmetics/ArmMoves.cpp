#include "ArmMoves.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>

#include "Catalog.hpp"
#include "Knives.hpp"

namespace Cosmetics {
    namespace {
        using enum Joint;
        using enum Channel;

        constexpr float toDegrees = 180 / 3.14159265f;

        Vec3 cross(const Vec3& a, const Vec3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
        float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
        Vec3 times(const Vec3& a, const float by) { return {a.x * by, a.y * by, a.z * by}; }
        Vec3 unit(const Vec3& v) { return times(v, 1 / std::sqrt(dot(v, v))); }

        // ---- From the screen to the bones

        /// The screen looks at the front of the player's model from behind: x and z are the other way round.
        Vec3 turnBack(const Vec3& v) { return {-v.x, v.y, -v.z}; }

        /// The axes of a frame: one of them is given, and the second one as near as possible to a direction.
        std::array<Vec3, 3> axes(const Vec3& first, const Vec3& second) {
            const Vec3 a = unit(first), b = unit(second + times(a, -dot(second, a)));
            return {a, b, cross(a, b)};
        }

        /// What turns the first frame into the second one: three rows.
        std::array<Vec3, 3> between(const std::array<Vec3, 3>& from, const std::array<Vec3, 3>& to) {
            const auto row = [&](const auto pick) {
                Vec3 result;
                for (size_t i = 0; i < 3; i++) result = result + times(from[i], pick(to[i]));
                return result;
            };
            return {row([](const Vec3& v) { return v.x; }), row([](const Vec3& v) { return v.y; }), row([](const Vec3& v) { return v.z; })};
        }

        Channels channelsOf(const bool isRight, const ArmKey& key, const Vec3& tipInFist) {
            const std::array<Vec3, 3> r = between(axes({0, 1, 0}, tipInFist), axes(turnBack(key.elbow), turnBack(key.tip)));
            const auto turned = [&](const Vec3& v) { return Vec3{dot(r[0], v), dot(r[1], v), dot(r[2], v)}; };
            const float side = isRight ? 1.f : -1.f;
            const Vec3 pivot{side * armPivot.x, armPivot.y, armPivot.z}, fist{side * fistMiddle.x, fistMiddle.y, fistMiddle.z};
            const Vec3 wanted = turnBack(key.fist) + Vec3{0, eyeHeight, 0};
            const Vec3 now = pivot + turned(fist + times(pivot, -1));
            const Vec3 shift = wanted + times(now, -1);
            // See Matrix::turnAround(): the turns around x and y, and the move along x, have the other sign in the game
            return {-std::atan2(r[2].y, r[2].z) * toDegrees, std::asin(std::clamp(r[2].x, -1.f, 1.f)) * toDegrees, std::atan2(r[1].x, r[0].x) * toDegrees,
                    -shift.x, shift.y, shift.z};
        }

        /// The same pose can be written in several ways: the nearest one to what comes before.
        Channels nearest(Channels value, const Channels& before) {
            const auto wrap = [](const float angle, const float reference) { return angle - 360 * std::round((angle - reference) / 360); };
            Channels other{value[0] + 180, 180 - value[1], value[2] + 180, value[3], value[4], value[5]};
            float distance = 0, otherDistance = 0;
            for (size_t i = 0; i < 3; i++) {
                value[i] = wrap(value[i], before[i]);
                other[i] = wrap(other[i], before[i]);
                distance += std::abs(value[i] - before[i]);
                otherDistance += std::abs(other[i] - before[i]);
            }
            return otherDistance < distance ? other : value;
        }

        /// Goes through all the keys without stopping at each of them.
        ArmKey between(const std::vector<ArmKey>& keys, const float time) {
            const auto next = std::ranges::find_if(keys, [&](const ArmKey& key) { return key.time > time; });
            if (next == keys.begin()) return keys.front();
            if (next == keys.end()) return keys.back();
            const ArmKey &b = *(next - 1), &c = *next;
            const ArmKey &a = next - 1 == keys.begin() ? b : *(next - 2), &d = next + 1 == keys.end() ? c : *(next + 1);
            const float length = c.time - b.time, t = (time - b.time) / length;
            const float h1 = 2 * t * t * t - 3 * t * t + 1, h2 = t * t * t - 2 * t * t + t, h3 = -2 * t * t * t + 3 * t * t, h4 = t * t * t - t * t;
            const auto smooth = [&](const Vec3& p, const Vec3& q, const Vec3& r, const Vec3& s) {
                const Vec3 leaving = &a == &b ? Vec3{} : times(r + times(p, -1), length / (c.time - a.time));
                const Vec3 arriving = &c == &d ? Vec3{} : times(s + times(q, -1), length / (d.time - b.time));
                return times(q, h1) + times(leaving, h2) + times(r, h3) + times(arriving, h4);
            };
            return {time, smooth(a.fist, b.fist, c.fist, d.fist), smooth(unit(a.elbow), unit(b.elbow), unit(c.elbow), unit(d.elbow)),
                    smooth(unit(a.tip), unit(b.tip), unit(c.tip), unit(d.tip))};
        }

        /// The arm of the player is short: seen with a large field of view, its other end could show up. It then comes nearer, just enough.
        ArmKey hideEnd(const ArmKey& key, const int fov) {
            const float limit = std::tan(std::min(static_cast<float>(fov) + 5, 110.f) / 2 / toDegrees);
            const auto moved = [&](const float by) {
                const Vec3 elbow = unit(key.elbow) + times(Vec3{0.36f, -0.5f, 0.79f} + times(unit(key.elbow), -1), by);
                return ArmKey{key.time, key.fist + times({0.8f, -2.4f, 5}, by), unit(elbow), key.tip};
            };
            const auto isHidden = [&](const ArmKey& arm) {
                const Vec3 end = arm.fist + times(unit(arm.elbow), 24 - fistMiddle.y);
                // The middle of the end, with some room for its width. A screen of 16 by 9 is the usual one
                return end.z > -1 || std::max(std::abs(end.y) - 2.2f, (std::abs(end.x) - 2.2f) * 9 / 16) > -end.z * limit;
            };
            if (isHidden(key)) return key;
            float low = 0, high = 1;
            for (int i = 0; i < 12; i++) {
                const float middle = (low + high) / 2;
                (isHidden(moved(middle)) ? high : low) = middle;
            }
            return moved(high);
        }

        std::array<Curve, 6> curves(const bool isRight, const std::vector<ArmKey>& keys, const Vec3& tipInFist, const Channels& rest, const bool isArrival, const float length, const int fov) {
            constexpr int perSecond = 60;
            const int count = std::max(24, static_cast<int>(std::ceil(length * perSecond)));
            std::vector<Channels> samples(static_cast<size_t>(count) + 1);
            // Followed from the end that is the pose at rest, so that the angles are the same there
            Channels before = rest;
            for (int i = 0; i <= count; i++) {
                const int index = isArrival ? count - i : i;
                const ArmKey key = hideEnd(between(keys, length * static_cast<float>(index) / static_cast<float>(count)), fov);
                samples[static_cast<size_t>(index)] = before = nearest(channelsOf(isRight, key, tipInFist), before);
            }
            std::array<Curve, 6> result;
            for (size_t channel = 0; channel < 6; channel++) {
                std::vector<std::pair<float, float>> points;
                for (int i = 0; i <= count; i++) points.emplace_back(length * static_cast<float>(i) / static_cast<float>(count), samples[static_cast<size_t>(i)][channel] - rest[channel]);
                result[channel] = Curve(points, channel < 3 ? 0.35f : 0.04f);
            }
            return result;
        }

        // ---- What each knife does

        struct Script {
            std::vector<ArmKey> right, left; ///< Without the pose at rest, which is added at the start or at the end, or at both
            std::vector<Track> knife;
            float length;
        };

        struct Style {
            Hold grip;
            ArmKey rest, leftRest;
            Script takeOut, inspect;
            std::array<Script, 2> slashes;
        };

        constexpr Vec3 leftTip{0, 0, -1}; ///< The front of the other hand

        ArmMoves make(const Style& style, const int fov) {
            ArmMoves moves{.grip = style.grip};
            const Channels start{95, -45, 115}; // What the game gives to an empty hand
            moves.rest = nearest(channelsOf(true, hideEnd(style.rest, fov), style.grip.tip), start);
            moves.leftRest = nearest(channelsOf(false, hideEnd(style.leftRest, fov), leftTip), {});
            const auto act = [&](const Script& script, const bool isArrival) {
                const auto keys = [&](std::vector<ArmKey> list, ArmKey rest) {
                    rest.time = script.length;
                    list.push_back(rest);
                    rest.time = 0;
                    if (!isArrival) list.insert(list.begin(), rest);
                    return list;
                };
                return ArmAct{.length = script.length, .arm = curves(true, keys(script.right, style.rest), style.grip.tip, moves.rest, isArrival, script.length, fov),
                              .left = curves(false, keys(script.left, style.leftRest), leftTip, moves.leftRest, isArrival, script.length, fov), .knife = script.knife, .isArrival = isArrival};
            };
            moves.takeOut = act(style.takeOut, true);
            moves.inspect = act(style.inspect, false);
            moves.slashes = {act(style.slashes[0], false), act(style.slashes[1], false)};
            return moves;
        }

        constexpr ArmKey leftHand{0, {-10.2f, -9.6f, -17}, {-0.42f, -0.5f, 0.76f}, {0.45f, 0.75f, -0.2f}};
        constexpr ArmKey leftAway(const float time) { return {time, {-11.5f, -18, -13}, {-0.35f, -0.6f, 0.7f}, {0.45f, 0.75f, -0.2f}}; }

        /// The first strike cuts from the right to the left, the second one comes back.
        std::array<Script, 2> slashes(const Vec3& high, const Vec3& low, const Vec3& back, const Vec3& away) {
            const std::vector<ArmKey> left{{0.22f, {-12, -13.5f, -16}, {-0.4f, -0.5f, 0.76f}, {0.45f, 0.75f, -0.2f}}, {0.6f, {-12, -13, -16}, {-0.4f, -0.5f, 0.76f}, {0.45f, 0.75f, -0.2f}}};
            return {{{.right = {{0.14f, {11.2f, -6, -19}, {0.35f, -0.72f, 0.6f}, high}, {0.4f, {0, -8.6f, -19.5f}, {0.66f, -0.5f, 0.56f}, low}, {0.62f, {3, -12.5f, -17.5f}, {0.58f, -0.5f, 0.64f}, low}},
                      .left = left, .length = 1},
                     {.right = {{0.16f, {0.5f, -9, -18.5f}, {0.68f, -0.52f, 0.52f}, back}, {0.46f, {11.6f, -6.6f, -19.5f}, {0.28f, -0.76f, 0.58f}, away}, {0.7f, {11.6f, -9.4f, -18}, {0.34f, -0.68f, 0.64f}, away}},
                      .left = left, .length = 1}}};
        }

        Style karambit() {
            // The finger is in the ring, on the left of the fist, and the blade comes out on the right. The palm looks down.
            // To look at the knife, the hand turns over: the palm looks at the eyes, the ring is above and the blade goes to the left
            constexpr Vec3 elbow{0.48f, -0.58f, 0.66f}, tip{0.95f, 0.2f, 0.25f}, lifted{0.42f, -0.8f, 0.42f}, turning{0.1f, -0.75f, -0.65f}, shown{-0.85f, -0.45f, 0};
            constexpr float above = 3.2f, beside = -3.2f, along = -2.4f, across = 2.2f; // It turns next to the arm, and not through it. The ring comes on the finger
            return {.grip = {{0, 0.5f, 1}, {0, -1, 0.5f}, {0, -1.2f, 1.6f}, 0.72f}, .rest = {0, {6.6f, -7.4f, -17.5f}, elbow, tip}, .leftRest = leftHand,
                    .takeOut = {.right = {{0, {10, -19, -14}, elbow, tip}, {0.4f, {5.6f, -6, -18.5f}, elbow, tip}, {0.8f, {6, -6.8f, -18}, elbow, tip}},
                                .left = {leftAway(0), leftAway(0.45f)},
                                .knife = {{Knife, TurnZ, {{0, 0.55f, 380}, {0.3f, 0.95f, 340}}}, {Knife, MoveZ, {{0.75f, 1.1f, -above}}}, {Knife, MoveX, {{0.75f, 1.1f, -along}}}, {Knife, MoveY, {{0.75f, 1.1f, -across}}}}, .length = 1.15f},
                    .inspect = {.right = {{0.35f, {6.2f, -6.2f, -18}, {0.45f, -0.7f, 0.55f}, turning}, {0.8f, {5.6f, -4.4f, -18.5f}, lifted, shown}, {1.3f, {5.4f, -4, -18.5f}, lifted, shown},
                                          {2, {6, -3, -20}, lifted, shown}, {3, {6, -3, -20}, lifted, shown},
                                          {3.7f, {5, -4.2f, -18}, {0.52f, -0.76f, 0.38f}, {-0.8f, -0.4f, 0.3f}}, {4.5f, {5.4f, -4.4f, -18}, lifted, shown}, {5.05f, {6.2f, -6.2f, -18}, {0.45f, -0.7f, 0.55f}, turning}},
                                .left = {leftAway(0.6f), leftAway(4.8f)},
                                .knife = {{Knife, MoveZ, {{0.45f, 0.95f, beside}, {4.4f, 5, -beside}}}, {Knife, MoveX, {{0.45f, 0.95f, along}, {4.4f, 5, -along}}}, {Knife, MoveY, {{0.45f, 0.95f, across}, {4.4f, 5, -across}}},
                                          {Knife, TurnZ, {{1.45f, 2.2f, 360}, {1.95f, 2.6f, 360}, {2.3f, 3.2f, 360}}}},
                                .length = 5.5f},
                    .slashes = slashes({0.95f, 0.25f, 0.1f}, {0.7f, 0.5f, 0.5f}, {0.75f, 0.45f, 0.5f}, {0.95f, 0, 0.1f})};
        }

        Style m9() {
            constexpr Vec3 elbow{0.2f, -0.77f, 0.6f}, tip{-0.88f, 0.42f, -0.22f}, raised{0.62f, -0.62f, 0.42f}, up{0.5f, 0.85f, -0.1f};
            return {.grip = {{0, -0.7f, -1}, {0, -1, 0.7f}, {0, 0.2f, 0.2f}, 0.76f}, .rest = {0, {9.4f, -8.2f, -17.5f}, elbow, tip}, .leftRest = leftHand,
                    .takeOut = {.right = {{0, {11, -20, -14}, elbow, {0.2f, 0.7f, -0.7f}}, {0.34f, {7, -6.4f, -18}, {0.55f, -0.6f, 0.6f}, {0.1f, 0.95f, -0.4f}}, {0.62f, {8.2f, -7.4f, -18}, elbow, {-0.95f, 0.36f, -0.25f}}},
                                .left = {leftAway(0), leftAway(0.35f)}, .knife = {{Grip, TurnX, {{0.05f, 0.55f, 360}}}}, .length = 1},
                    .inspect = {.right = {{0.7f, {4.8f, -6.6f, -17.5f}, raised, {0, 0.95f, -0.1f}}, {1.5f, {4.6f, -6.2f, -17}, {0.7f, -0.56f, 0.4f}, up}, {2.6f, {4.8f, -6.4f, -17}, {0.6f, -0.62f, 0.45f}, {0.2f, 0.95f, 0.1f}},
                                          {3.6f, {5, -6.4f, -17}, {0.66f, -0.58f, 0.42f}, {-0.1f, 0.95f, 0}}},
                                .left = {leftAway(0.6f), leftAway(4)}, .knife = {{Grip, TurnX, {{1.6f, 2.3f, 180}, {3.4f, 4.1f, 180}}}}, .length = 4.8f},
                    .slashes = slashes({-0.72f, 0.42f, -0.55f}, {-0.95f, -0.25f, -0.2f}, {-0.9f, 0.1f, -0.4f}, {-0.35f, 0.4f, -0.85f})};
        }

        Style butterfly() {
            constexpr Vec3 elbow{0.2f, -0.77f, 0.6f}, tip{-0.88f, 0.42f, -0.22f}, raised{0.5f, -0.7f, 0.5f}, up{-0.35f, 0.9f, -0.1f};
            return {.grip = {{0, -0.7f, -1}, {0, -1, 0.7f}, {0, 0.6f, 0.2f}, 0.78f}, .rest = {0, {9.4f, -8.2f, -17.5f}, elbow, tip}, .leftRest = leftHand,
                    // Closed at the start. The hand turns it flat, so that nothing goes through the arm
                    .takeOut = {.right = {{0, {11, -20, -14}, elbow, tip}, {0.35f, {6.4f, -6.2f, -18.5f}, raised, up}, {0.75f, {6.8f, -6.4f, -18.5f}, raised, up}},
                                .left = {leftAway(0), leftAway(0.5f)},
                                .knife = {{Grip, TurnX, {{0.75f, 1.2f, -90}}}, {Blade, TurnZ, {{0.05f, 0.38f, 180}, {0.42f, 0.65f, -165}, {0.7f, 1, 165}}},
                                          {Handle, TurnZ, {{0.12f, 0.5f, 180}, {0.48f, 0.75f, -170}, {0.78f, 1.15f, 170}}}},
                                .length = 1.25f},
                    .inspect = {.right = {{0.6f, {5.4f, -6.2f, -18}, raised, up}, {1.1f, {5.4f, -5.6f, -18.5f}, raised, {-0.2f, 0.95f, 0}}, {2.9f, {5.4f, -5.6f, -18.5f}, raised, {-0.2f, 0.95f, 0}},
                                          {3.8f, {4.8f, -6, -17.5f}, {0.66f, -0.6f, 0.4f}, {0.15f, 0.95f, 0}}, {4.6f, {5, -6, -17.5f}, {0.6f, -0.62f, 0.4f}, {-0.1f, 0.95f, 0}}},
                                .left = {leftAway(0.6f), leftAway(5)},
                                .knife = {{Grip, TurnX, {{0.6f, 1.05f, 90}, {2.95f, 3.5f, 90}, {4.6f, 5.3f, 180}}}, {Blade, TurnZ, {{1, 1.35f, -170}, {1.45f, 1.85f, 170}, {1.95f, 2.25f, -175}, {2.4f, 2.8f, 175}}},
                                          {Handle, TurnZ, {{1.08f, 1.45f, -175}, {1.55f, 2, 175}, {2.02f, 2.35f, -180}, {2.5f, 2.95f, 180}}}},
                                .length = 5.6f},
                    .slashes = slashes({-0.72f, 0.42f, -0.55f}, {-0.95f, -0.25f, -0.2f}, {-0.9f, 0.1f, -0.4f}, {-0.35f, 0.4f, -0.85f})};
        }
    }

    // ---- Curves

    Curve::Curve(const std::vector<std::pair<float, float>>& all, const float tolerance) {
        // The farthest point from the line is kept, then the same on both sides of it
        std::vector<bool> isKept(all.size());
        isKept.front() = isKept.back() = true;
        const auto split = [&](const auto& self, const size_t first, const size_t last) -> void {
            float worst = tolerance;
            size_t place = 0;
            for (size_t i = first + 1; i < last; i++) {
                const float part = (all[i].first - all[first].first) / (all[last].first - all[first].first);
                const float distance = std::abs(all[i].second - all[first].second - part * (all[last].second - all[first].second));
                if (distance > worst) worst = distance, place = i;
            }
            if (place == 0) return;
            isKept[place] = true;
            self(self, first, place);
            self(self, place, last);
        };
        split(split, 0, all.size() - 1);
        for (size_t i = 0; i < all.size(); i++) if (isKept[i]) points.push_back(all[i]);
    }

    float Curve::at(const float time) const {
        if (points.empty()) return 0;
        const auto next = std::ranges::find_if(points, [&](const auto& point) { return point.first > time; });
        if (next == points.begin()) return points.front().second;
        if (next == points.end()) return points.back().second;
        const auto& [t0, v0] = *(next - 1);
        const auto& [t1, v1] = *next;
        return v0 + (v1 - v0) * (time - t0) / (t1 - t0);
    }

    bool Curve::isZero() const { return std::ranges::all_of(points, [](const auto& point) { return std::abs(point.second) < 0.01f; }); }

    std::string Curve::expression(const std::string& time) const {
        std::string text = number(points.empty() ? 0 : points.front().second);
        for (size_t i = 1; i < points.size(); i++) {
            const auto& [t0, v0] = points[i - 1];
            const auto& [t1, v1] = points[i];
            if (std::abs(v1 - v0) < 0.0005f) continue;
            const float slope = (v1 - v0) / (t1 - t0);
            text += (slope < 0 ? " - " : " + ") + std::string("math.clamp(") + time + " - " + number(t0, 4) + ", 0, " + number(t1 - t0, 4) + ") * " + number(std::abs(slope));
        }
        return text;
    }

    // ---- Places

    Matrix armOnScreen(const bool isRight, const Channels& c) {
        const Matrix screen{{-1, 0, 0, 0, 0, 1, 0, -eyeHeight, 0, 0, -1, 0}};
        return screen * Matrix::turnAround({isRight ? -armPivot.x : armPivot.x, armPivot.y, armPivot.z}, {c[0], c[1], c[2]}, {c[3], c[4], c[5]});
    }

    ArmPose armDemonstration(const ArmMoves& moves, float time) {
        constexpr float slash = 0.4f, rest = 0.5f;
        ArmPose pose{moves.rest, moves.leftRest, {}};
        const auto add = [&](const ArmAct& act, const float when) {
            for (size_t i = 0; i < 6; i++) {
                pose.right[i] += act.arm[i].at(when);
                pose.left[i] += act.left[i].at(when);
            }
            pose.knife.add(act.knifeAct(), when);
        };
        time = std::fmod(time, moves.takeOut.length + moves.inspect.length + 2 * slash + 4 * rest);
        if (time < moves.takeOut.length) {
            add(moves.takeOut, time);
            return pose;
        }
        time -= moves.takeOut.length + rest;
        for (const ArmAct& act : moves.slashes) {
            if (time < 0) return pose;
            if (time < slash) {
                add(act, time / slash);
                return pose;
            }
            time -= slash + rest;
        }
        if (time > 0 && time < moves.inspect.length) add(moves.inspect, time);
        return pose;
    }

    const ArmMoves& armMovesOf(const std::string_view knife, const int handFov) {
        static std::mutex mutex;
        static std::map<std::pair<std::string, int>, ArmMoves> known;
        const std::lock_guard lock(mutex);
        const auto [place, isNew] = known.try_emplace({std::string(knife), handFov});
        if (isNew) place->second = make(knife == "karambit" ? karambit() : knife == "butterfly" ? butterfly() : m9(), handFov);
        return place->second;
    }

    // ---- For the game

    std::string armAnimations(const std::string_view knife, const int handFov) {
        std::string json = R"({"format_version": "1.8.0", "animations": {)";
        const auto bone = [](const char* name, const std::array<std::string, 6>& channels) {
            const auto list = [&](const size_t start) {
                const auto text = [&](const size_t i) { return channels[i].empty() ? std::string("0") : "\"" + channels[i] + "\""; };
                return "[" + text(start) + ", " + text(start + 1) + ", " + text(start + 2) + "]";
            };
            return std::string("\"") + name + R"(": {"rotation": )" + list(0) + ", \"position\": " + list(3) + "}";
        };
        std::string separator = "\n";
        const auto add = [&](const std::string& name, const std::string& bones) {
            json += separator + "\"animation.rekaclient." + name + R"(": {"loop": true, "bones": {)" + bones + "}}";
            separator = ",\n";
        };

        if (!knife.empty()) {
            const ArmMoves& moves = armMovesOf(knife, handFov);
            // The movements of the game are added to ours: what we do not want is taken away here. See player_firstperson.animation.json
            // in the vanilla pack. What it does to an empty hand, to strike, to breathe and to change the item of the other hand:
            const std::string hit = "v.attack_time", factor = "v.first_person_item_rotation_factor", back = "(1 - v.attack_time) * (1 - v.attack_time)";
            const std::string sweep = "math.sin(" + factor + " * " + hit + " * 112)", turn = "math.sin(" + factor + " * " + back + " * 280)";
            const std::array<std::string, 6> strike{
                turn + " * -60", turn + " * 40", turn + " * 20", "math.clamp(-15.5 * " + sweep + ", -7, 999) * " + sweep,
                "math.sin(" + factor + " * " + back + " * 200) * 7.5 - " + factor + " * " + hit + " * 15 + v.short_arm_offset_right", "math.sin(" + factor + " * " + hit + " * 120) * 1.75"};
            constexpr Channels empty{95, -45, 115, 13.5f, -10, 12};
            const std::string breath = "v.bob_animation * math.sin(q.life_time * 45)";
            std::array<std::string, 6> right, left;
            for (size_t i = 0; i < 6; i++) {
                right[i] = number(moves.rest[i] - empty[i]) + " - (" + hit + " > 0 ? (" + strike[i] + ") : 0)";
                left[i] = number(moves.leftRest[i]);
            }
            right[4] += " + " + breath + " * 0.2";
            left[4] += " + 10 * (1 - c.player_offhand_arm_height) + " + breath + " * -0.2";
            add("arm.rest", bone("rightarm", right) + ",\n" + R"("rightitem": {"position": [0, "-)" + breath + R"( * 0.5", 0]})");
            add("arm.left", bone("leftarm", left));

            const auto act = [&](const char* name, const ArmAct& what, const std::string& time) {
                std::array<std::string, 6> arm, other;
                bool isOtherStill = true;
                for (size_t i = 0; i < 6; i++) {
                    if (!what.arm[i].isZero()) arm[i] = what.arm[i].expression(time);
                    if (!what.left[i].isZero()) other[i] = what.left[i].expression(time), isOtherStill = false;
                }
                add(std::string("arm.") + name, bone("rightarm", arm) + (isOtherStill ? "" : ",\n" + bone("leftarm", other)));
            };
            act("take_out", moves.takeOut, "v.reka_age");
            act("inspect", moves.inspect, "v.reka_look");
            act("slash_1", moves.slashes[0], "v.reka_hit");
            act("slash_2", moves.slashes[1], "v.reka_hit");
        }

        if (handFov != Selection::usualHandFov) {
            // Seen from the eyes, another field of view is the same as things that are larger or smaller across the screen, but not
            // nearer. The body turns with the head in this view, and it does not turn around the eyes: they must stay where they are.
            const auto half = [](const int angle) { return std::tan(static_cast<float>(angle) / 2 / toDegrees); };
            const float size = half(Selection::usualHandFov) / half(handFov);
            const std::string up = number((1 - size) * (eyeHeight - 24)), x = "q.target_x_rotation", y = "q.target_y_rotation";
            add("hand_fov", R"("body": {"scale": [)" + number(size) + ", " + number(size) + R"(, 1], "position": ["-)" + up + " * math.sin(" + x + ") * math.sin(" + y + ")\", \"" + up
                                + " * math.cos(" + x + ")\", \"-" + up + " * math.sin(" + x + ") * math.cos(" + y + R"~()"]})~");
        }
        return json + "\n}}\n";
    }

    std::string movesScript(const float takeOutLength, const float inspectLength, const std::string& hit, const std::string& wants, const std::string& isFirstPerson) {
        std::string script;
        const auto remember = [&](const std::string& name, const std::string& value, const std::string& start) {
            script += (script.empty() ? "" : ",\n") + std::string("\"v.reka_") + name + " = " + isFirstPerson + " ? (" + value + ") : (v.reka_" + name + " ?? " + start + ");\"";
        };
        remember("before", "v.reka_hit ?? 0", "0");
        remember("hit", hit, "0");
        remember("side", "(v.reka_hit > 0 && (v.reka_before <= 0 || v.reka_hit < v.reka_before)) ? 1 - (v.reka_side ?? 1) : (v.reka_side ?? 1)", "1");
        remember("calm", "math.clamp((v.reka_calm ?? 1) + (v.reka_hit > 0 ? -12 : 4) * q.delta_time, 0, 1)", "1");
        // Sneaking starts the inspection, which goes on until its end or the next strike
        remember("from", wants + " && !(v.reka_wanted ?? 0) && v.reka_age > " + number(takeOutLength) + " && q.life_time - (v.reka_from ?? -99) > " + number(inspectLength)
                             + " ? q.life_time : (v.reka_calm <= 0 ? -99 : (v.reka_from ?? -99))", "-99");
        remember("wanted", wants, "0");
        return script + ",\n\"v.reka_look = q.life_time - v.reka_from;\"";
    }

    std::string armScript(const std::string_view knife, const bool inspects) {
        std::string swords;
        for (const Tier& tier : tiers()) {
            const std::string_view name = tier.sword;
            swords += (swords.empty() ? "" : " || ") + std::string("q.get_equipped_item_name('main_hand') == '") + std::string(name.substr(name.find(':') + 1)) + "'";
        }
        const ArmMoves& moves = armMovesOf(knife, Selection::usualHandFov); // Only for the lengths
        // The arm goes down and up again when the player takes something else: that is when the knife comes out
        const std::string isFirstPerson = playerInFirstPerson;
        return "\"v.reka_sword = " + swords + R"(;",
"v.reka_cs = v.reka_sword && !v.is_using_vr;",
"v.reka_left = v.reka_cs && q.get_equipped_item_name('off_hand') == '';",
"v.reka_since = )" + isFirstPerson + R"( && v.reka_sword && (!(v.reka_had ?? 0) || (v.player_arm_height ?? 1) < 0.15) ? q.life_time : (v.reka_since ?? 0);",
"v.reka_had = )" + isFirstPerson + R"( ? v.reka_sword : (v.reka_had ?? 0);",
"v.reka_age = q.life_time - v.reka_since;",
)" + movesScript(moves.takeOut.length, moves.inspect.length, "v.attack_time", inspects ? "(v.reka_sword && q.is_sneaking)" : "0", isFirstPerson);
    }

    std::string armRenderController() {
        // The one of the game, where the arms are only shown when the hand is empty or holds a map
        return R"~({"format_version": "1.8.0", "render_controllers": {"controller.render.player.first_person": {
"geometry": "Geometry.default",
"materials": [{"*": "Material.default"}],
"textures": ["Texture.default"],
"part_visibility": [
{"*": false},
{"rightArm": "query.get_equipped_item_name(0, 1) == '' || v.mainhand_map_or_photo || v.reka_cs"},
{"rightSleeve": "query.get_equipped_item_name(0, 1) == '' || v.mainhand_map_or_photo || v.reka_cs"},
{"leftArm": "v.reka_left || v.two_handed_map || (!query.item_is_charged && (v.offhand_map_or_photo || (variable.item_use_normalized > 0 && variable.item_use_normalized < 1.0)))"},
{"leftSleeve": "v.reka_left || v.two_handed_map || (!query.item_is_charged && (v.offhand_map_or_photo || (variable.item_use_normalized > 0 && variable.item_use_normalized < 1.0)))"}]
}}}
)~";
    }
}
