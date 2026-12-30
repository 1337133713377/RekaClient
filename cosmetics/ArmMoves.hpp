#pragma once

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "KnifeMoves.hpp"

/// The arms of the player, when they hold a knife like in CS2. The game hides them behind the items: we show them, in our own pose.
namespace Cosmetics {
    /// Where an arm is on the screen: x goes to the right, y up and z towards the eyes, which are at 0. One unit is a sixteenth of a block.
    struct ArmKey {
        float time;   ///< In seconds, or from 0 to 1 for a strike
        Vec3 fist;
        Vec3 elbow;   ///< The direction of the elbow from the fist
        Vec3 tip;     ///< Where the thing in the hand points: it gives the last angle
    };

    /// A line through some points, that the game can follow too.
    class Curve {
    public:
        Curve() = default;
        /// Leaves out the points that do not change the line by more than the tolerance.
        Curve(const std::vector<std::pair<float, float>>& points, float tolerance);

        [[nodiscard]] float at(float time) const;
        [[nodiscard]] std::string expression(const std::string& time) const; ///< In Molang
        [[nodiscard]] bool isZero() const;

    private:
        std::vector<std::pair<float, float>> points;
    };

    /// The turns and then the moves of a bone of the game, with the signs of the game.
    using Channels = std::array<float, 6>;

    /// A movement of the arm, and of the knife in the hand.
    struct ArmAct {
        float length;
        std::array<Curve, 6> arm;     ///< What is added to the pose at rest
        std::array<Curve, 6> left;    ///< The same for the other arm
        std::vector<Track> knife;     ///< Only the joints of the knife
        bool isArrival = false;       ///< See Act

        [[nodiscard]] Act knifeAct() const { return {.length = length, .isArrival = isArrival, .tracks = knife}; }
    };

    struct ArmMoves {
        Hold grip;             ///< In the fist: y goes to the elbow, the front of the arm is at -z
        Channels rest, leftRest;
        ArmAct takeOut, inspect;
        std::array<ArmAct, 2> slashes;
    };

    const ArmMoves& armMovesOf(std::string_view knife, int handFov);

    // ---- For the game. The player has these animations, and the knife has its own ones: both follow the same script, each on its own
    // side. When the player sneaks or runs, the game draws them twice: in first person, then as the small character of the screen, with the
    // same variables. So the knife does not ask the player where it is, and only the first person changes what these scripts remember.

    std::string armAnimations(std::string_view knife, int handFov); ///< Without the ones of the arms when there is no knife
    std::string armScript(std::string_view knife, const std::string& inspection);  ///< Runs before each picture
    std::string armRenderController();                             ///< Shows the arms with the knife

    /// When a knife moves: since when the player looks at it or strikes. "isFirstPerson" is how to know which of the two is drawn.
    std::string movesScript(float takeOutLength, float inspectLength, const std::string& hit, const std::string& wants, const std::string& isFirstPerson);

    /// The player is drawn in first person, and not as the small character of the screen.
    constexpr auto playerInFirstPerson = "v.is_first_person && !v.is_paperdoll";

    /// Everything on the screen at some moment.
    struct ArmPose {
        Channels right{}, left{};
        Pose knife;
    };
    ArmPose armDemonstration(const ArmMoves& moves, float time);

    /// From the model of the player to the screen, for an arm that is turned and moved like this.
    Matrix armOnScreen(bool isRight, const Channels& channels);
    /// From the model of a knife to the one of the player, in the right fist.
    Matrix knifeInFist(const Hold& grip);

    constexpr Vec3 armPivot{5, 22, 0};           ///< x is negative for the right arm
    constexpr Vec3 fistMiddle{6, 13.5f, 0};      ///< The same
    constexpr float eyeHeight = 27.65f;
}
