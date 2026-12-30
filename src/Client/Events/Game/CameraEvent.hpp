#pragma once

#include <array>

#include "../Event.hpp"

/// Raised each time that the game prepares the camera of the world, on 1.26.7x. What the modules write is only lent to the game
/// for this picture.
class CameraEvent : public Event {
public:
    std::array<float, 4>& orientation; ///< As the game writes it: see FreeCamera
    std::array<float, 3>& position;

    CameraEvent(std::array<float, 4>& orientation, std::array<float, 3>& position) : orientation(orientation), position(position) {}
};
