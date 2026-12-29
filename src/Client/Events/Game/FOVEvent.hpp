#pragma once

#include "../Event.hpp"
#include "../Cancellable.hpp"

/// Fired when the game needs its vertical field of view, in degrees.
class FOVEvent : public Event, public Cancellable {
private:
    /// Up to 1.26.6x the game also asks for the field of view of the held item, which is always this one.
    static constexpr float handFov = 70.0f;

    float fov;
    bool handPass;

public:
    /// fromCamera: the value was read from the camera of the world, so it cannot be about the held item.
    explicit FOVEvent(float fov, bool fromCamera = false) : fov(fov), handPass(!fromCamera && fov == handFov) {}

    [[nodiscard]] float getFOV() const {
        return this->fov;
    }

    void setFOV(float e) {
        this->fov = e;
    }

    /// True when the value is used to draw the held item instead of the world.
    [[nodiscard]] bool isHandPass() const {
        return this->handPass;
    }
};
