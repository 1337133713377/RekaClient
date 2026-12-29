#include "KnifeMoves.hpp"

#include <algorithm>
#include <cmath>
#include <map>

namespace Cosmetics {
    namespace {
        using enum Joint;
        using enum Channel;

        // As the camera sees it: x to the right, y up, z towards the player
        constexpr Hold usualOnScreen{{-0.5f, 0.55f, -0.55f}, {-0.5f, -0.75f, -0.25f}, {-0.4f, 2.4f, -0.4f}, 0.84f};
        // As a player with the arm down sees it: x to the right, y up, z backwards
        constexpr Hold usualInHand{{0, 0.25f, -1}, {0, -1, -0.25f}, {0, 0.4f, 0.4f}, 0.8f};

        /// The arm of the player already goes to the left and comes back: this only adds to it. The first strike cuts downwards, the
        /// second one comes back with the other side of the hand.
        const std::array<Act, 2> usualSlashes{{
            {.length = 1, .tracks = {{Screen, MoveX, {{0, 0.25f, 5}, {0.5f, 1, -5}}}, {Screen, MoveY, {{0, 0.22f, 2.5f}, {0.25f, 0.6f, -1.5f}, {0.6f, 1, -1}}},
                                     {Screen, MoveZ, {{0, 0.25f, -6}, {0.5f, 1, 6}}}, {Screen, TurnZ, {{0, 0.16f, -22}, {0.14f, 0.45f, 66}, {0.55f, 1, -44}}},
                                     {Grip, TurnX, {{0, 0.25f, -24}, {0.5f, 1, 24}}}}},
            {.length = 1, .tracks = {{Screen, MoveX, {{0, 0.2f, -1}, {0.2f, 0.55f, 11}, {0.6f, 1, -10}}}, {Screen, MoveY, {{0, 0.2f, -1}, {0.2f, 0.5f, 3.5f}, {0.6f, 1, -2.5f}}},
                                     {Screen, MoveZ, {{0, 0.2f, -7}, {0.6f, 1, 7}}}, {Screen, TurnZ, {{0, 0.2f, 38}, {0.2f, 0.52f, -84}, {0.6f, 1, 46}}},
                                     {Grip, TurnX, {{0, 0.2f, 150}, {0.55f, 1, -150}}}}},
        }};

        /// Rises while it turns in the palm.
        const Act rollOut{.length = 1, .isArrival = true, .tracks = {
            {Screen, MoveY, {{0, 0.45f, 13}, {0.35f, 0.6f, 1.2f}, {0.6f, 0.95f, -1.2f}}}, {Screen, MoveX, {{0, 0.5f, -3}}},
            {Screen, TurnX, {{0, 0.55f, -40}}}, {Knife, TurnZ, {{0.08f, 0.72f, -360}}}, {Grip, TurnX, {{0.1f, 0.85f, 90}}}}};

        /// One side, a throw in the air, the other side.
        const Act rollAround{.length = 4.4f, .tracks = {
            {Screen, MoveX, {{0, 0.7f, -5}, {3.6f, 4.4f, 5}}}, {Screen, MoveY, {{0, 0.7f, 1.6f}, {1.75f, 2.05f, 3.4f}, {2.05f, 2.45f, -3.4f}, {3.6f, 4.4f, -1.6f}}},
            {Screen, TurnZ, {{0, 0.8f, -14}, {0.8f, 1.8f, 8}, {2.4f, 3.4f, -10}, {3.5f, 4.4f, 16}}}, {Screen, TurnY, {{0, 0.8f, 22}, {0.7f, 1.8f, -10}, {3.5f, 4.4f, -12}}},
            {Grip, TurnX, {{0.05f, 0.75f, 38}, {0.9f, 1.7f, -16}, {2.3f, 3, 158}, {3.5f, 4.35f, 180}}},
            {Knife, TurnZ, {{1.7f, 2.45f, -360}}}}};

        KnifeMoves makeMoves(const std::string_view knife) {
            if (knife == "karambit") // The finger stays in the ring, and the knife turns around it
                return {.onScreen = {{-0.6f, 0.52f, -0.6f}, {-0.6f, -0.72f, 0.05f}, {-1.1f, 2.2f, -0.6f}, 0.88f},
                        .inHand = usualInHand,
                        .takeOut = {.length = 1.15f, .isArrival = true, .tracks = {
                            {Screen, MoveY, {{0, 0.35f, 9}, {0.1f, 0.4f, 5}, {0.65f, 1.1f, -5}}}, {Screen, MoveX, {{0.1f, 0.4f, -3}, {0.65f, 1.1f, 3}}},
                            {Screen, MoveZ, {{0, 0.3f, -6}, {0.65f, 1.1f, 6}}}, {Screen, TurnX, {{0, 0.5f, -20}}}, {Grip, TurnX, {{0.55f, 1.15f, 24}}},
                            {Knife, TurnZ, {{0, 0.6f, -400}, {0.35f, 1.1f, -320}}}}},
                        .inspect = {.length = 5.4f, .tracks = {
                            {Screen, MoveX, {{0, 0.7f, -4.5f}, {1.3f, 1.8f, -2}, {3, 3.5f, 2}, {4.6f, 5.4f, 4.5f}}},
                            {Screen, MoveY, {{0, 0.7f, 1.5f}, {1.3f, 1.8f, 5.5f}, {3, 3.5f, -5.5f}, {4.6f, 5.4f, -1.5f}}}, {Screen, MoveZ, {{1.3f, 1.8f, -7}, {3, 3.5f, 7}}},
                            {Screen, TurnY, {{0, 0.8f, 26}, {0.8f, 1.5f, -14}, {4.5f, 5.4f, -12}}}, {Screen, TurnZ, {{0, 0.8f, -18}, {3.6f, 4.4f, 10}, {4.5f, 5.4f, 8}}},
                            {Grip, TurnX, {{0.05f, 0.8f, 30}, {0.9f, 1.5f, -30}, {3.3f, 4, 172}, {4.5f, 5.3f, 188}}},
                            {Knife, TurnZ, {{1.4f, 2.2f, -360}, {1.9f, 2.6f, -360}, {2.3f, 3.3f, -360}}}}},
                        .slashes = usualSlashes};
            if (knife == "butterfly")
                return {.onScreen = {{-0.55f, 0.5f, -0.62f}, {-0.55f, -0.75f, -0.15f}, {-0.6f, 2.4f, -0.4f}, 0.92f},
                        .inHand = usualInHand,
                        // Closed at the start: the blade swings out, then the other handle comes back against the first one
                        .takeOut = {.length = 1.25f, .isArrival = true, .tracks = {
                            {Screen, MoveY, {{0, 0.35f, 12}, {0.4f, 0.65f, 1.4f}, {0.7f, 1.1f, -1.4f}}}, {Screen, TurnX, {{0, 0.45f, -25}}},
                            {Grip, TurnX, {{0.15f, 0.55f, 180}, {0.6f, 1.05f, 180}}}, {Screen, TurnZ, {{0.05f, 0.4f, 40}, {0.45f, 0.8f, -60}, {0.8f, 1.2f, 20}}},
                            {Blade, TurnZ, {{0.05f, 0.38f, 180}, {0.42f, 0.65f, -165}, {0.7f, 1, 165}}},
                            {Handle, TurnZ, {{0.12f, 0.5f, 180}, {0.48f, 0.75f, -170}, {0.78f, 1.15f, 170}}}}},
                        .inspect = {.length = 5.6f, .tracks = {
                            {Screen, MoveX, {{0, 0.7f, -5}, {4.8f, 5.6f, 5}}}, {Screen, MoveY, {{0, 0.7f, 2}, {1.9f, 2.3f, 1.6f}, {2.5f, 3, -1.6f}, {4.8f, 5.6f, -2}}},
                            {Screen, TurnY, {{0, 0.8f, 24}, {4.7f, 5.6f, -24}}}, {Screen, TurnZ, {{0, 0.8f, -16}, {1, 1.4f, 34}, {1.5f, 2, -44}, {2.1f, 2.7f, 36}, {3, 3.6f, -20}, {4.7f, 5.5f, 10}}},
                            {Grip, TurnX, {{0.05f, 0.8f, 32}, {1.1f, 1.6f, 148}, {1.9f, 2.5f, 180}, {3.3f, 4, 180}, {4.7f, 5.5f, 180}}},
                            {Blade, TurnZ, {{1, 1.35f, -170}, {1.45f, 1.85f, 170}, {1.95f, 2.25f, -175}, {2.4f, 2.8f, 175}}},
                            {Handle, TurnZ, {{1.08f, 1.45f, -175}, {1.55f, 2, 175}, {2.02f, 2.35f, -180}, {2.5f, 2.95f, 180}}},
                            {Knife, TurnZ, {{2.05f, 2.75f, -360}}}}},
                        .slashes = usualSlashes};
            if (knife == "m9")
                return {.onScreen = {{-0.55f, 0.5f, -0.62f}, {-0.5f, -0.78f, -0.18f}, {-0.4f, 2.2f, -0.4f}, 0.92f},
                        .inHand = usualInHand, .takeOut = rollOut, .inspect = rollAround, .slashes = usualSlashes};

            KnifeMoves moves{.onScreen = usualOnScreen, .inHand = usualInHand, .takeOut = rollOut, .inspect = rollAround, .slashes = usualSlashes};
            if (knife == "kunai" || knife == "talon" || knife == "skeleton") // By their ring
                moves.takeOut.tracks = {{Screen, MoveY, {{0, 0.4f, 12}}}, {Knife, TurnZ, {{0, 0.6f, -400}, {0.35f, 1, -320}}}};
            if (knife == "flip" || knife == "stiletto" || knife == "falchion") // The blade comes out of the handle
                moves.takeOut.tracks = {{Screen, MoveY, {{0, 0.4f, 12}}}, {Screen, TurnZ, {{0.2f, 0.45f, 30}, {0.45f, 0.9f, -30}}}, {Blade, TurnZ, {{0.2f, 0.55f, 180}}}};
            return moves;
        }

        /// About what the arm of the player does in the game when they strike.
        const Act arm{.length = 1, .tracks = {{Screen, MoveX, {{0, 0.24f, -14}, {0.35f, 1, 14}}}, {Screen, MoveY, {{0, 0.16f, 6}, {0.2f, 0.65f, -11}, {0.65f, 1, 5}}}}};

        float ease(const Step& step, const float time) {
            const float part = std::clamp((time - step.start) / (step.end - step.start), 0.f, 1.f);
            return 0.5f - 0.5f * std::cos(part * 3.14159265f);
        }
    }

    float Act::at(const Track& track, const float time) const {
        float value = 0;
        for (const Step& step : track.steps) value += step.amount * (ease(step, time) - (isArrival ? 1.f : 0.f));
        return value;
    }

    std::string Act::expression(const Track& track, const std::string& time) const {
        // step.amount × (0.5 - 0.5 × cos), with all the constants together
        float constant = 0;
        std::string text;
        for (const Step& step : track.steps) {
            constant += step.amount * (isArrival ? -0.5f : 0.5f);
            text += (step.amount > 0 ? " - " : " + ") + number(std::abs(step.amount) / 2) + " * math.cos(180 * math.clamp((" + time + " - " + number(step.start)
                    + ") * " + number(1 / (step.end - step.start)) + ", 0, 1))";
        }
        return number(constant) + text;
    }

    void Pose::add(const Act& act, const float time) {
        for (const Track& track : act.tracks) values[static_cast<size_t>(track.joint)][static_cast<size_t>(track.channel)] += act.at(track, time);
    }

    Matrix Pose::screen() const {
        const auto& s = (*this)[Screen];
        return Matrix::move({s[3], s[4], s[5]}) * Matrix::turnZ(s[2]) * Matrix::turnY(s[1]) * Matrix::turnX(s[0]);
    }

    Pose demonstration(const KnifeMoves& moves, float time) {
        constexpr float slash = 0.4f, rest = 0.5f;
        Pose pose;
        time = std::fmod(time, moves.takeOut.length + moves.inspect.length + 2 * slash + 4 * rest);
        if (time < moves.takeOut.length) {
            pose.add(moves.takeOut, time);
            return pose;
        }
        time -= moves.takeOut.length + rest;
        for (const Act& act : moves.slashes) {
            if (time < 0) return pose;
            if (time < slash) {
                pose.add(act, time / slash);
                pose.add(arm, time / slash);
                return pose;
            }
            time -= slash + rest;
        }
        if (time > 0 && time < moves.inspect.length) pose.add(moves.inspect, time);
        return pose;
    }

    const KnifeMoves& movesOf(const std::string_view knife) {
        static const auto known = [] {
            std::map<std::string, KnifeMoves, std::less<>> all;
            for (const char* id : {"karambit", "butterfly", "m9", "kunai", "talon", "skeleton", "flip", "stiletto", "falchion", ""}) all.emplace(id, makeMoves(id));
            return all;
        }();
        const auto found = known.find(knife);
        return found != known.end() ? found->second : known.at("");
    }
}
