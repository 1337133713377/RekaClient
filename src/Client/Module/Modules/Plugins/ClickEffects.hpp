#pragma once

#include <atomic>
#include <vector>

#include "Decoration.hpp"
#include "Events/Input/MouseEvent.hpp"

/// Something small around the crosshair for each click.
class ClickEffects : public Decoration {
    struct Effect {
        float age; ///< From 0 to 1
        bool isLeft;
        int number; ///< So that they are not all the same
    };

    std::atomic<int> left = 0, right = 0; ///< Counted by the thread of the window
    int seenLeft = 0, seenRight = 0, number = 0;
    std::vector<Effect> effects;

    void onMouse(MouseEvent& event);

public:
    ClickEffects() : Decoration("Click Effects", "A ring, sparks or hearts around your crosshair each time\nyou click.", IDR_CURSOR_PNG, {"clicks", "ring", "sparks", "crosshair"}) {}

protected:
    void draw(ImVec2 screen, float passed) override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};
