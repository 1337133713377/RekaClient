#pragma once

#include <atomic>
#include <random>

#include "Decoration.hpp"
#include "Events/Input/KeyEvent.hpp"
#include "Events/Input/MouseEvent.hpp"

/// A small animal that lives at the bottom of the screen.
class ScreenPet : public Decoration {
    enum class Mood { Walk, Sit, Sleep };

    std::minstd_rand random{std::random_device{}()};
    std::atomic<int> clicks = 0, keys = 0; ///< Counted by the thread of the window
    int seenClicks = 0, seenKeys = 0;
    Mood mood = Mood::Sit;
    float moodLeft = 1;     ///< In seconds
    float place = 0.5f;     ///< From the left to the right of where it lives
    float jump = 1;         ///< From 0 to 1
    float quiet = 0;        ///< Since the last click or key
    float walked = 0, time = 0;
    bool looksLeft = false;

    void onMouse(MouseEvent& event);
    void onKey(KeyEvent& event);
    void live(float passed, float room);

public:
    ScreenPet() : Decoration("Screen Pet", "A small animal at the bottom of your screen. It walks, jumps\nwhen you click and sleeps when you do nothing.", IDR_TWERK_PNG, {"cat", "dog", "animal", "companion"}) {}

protected:
    void draw(ImVec2 screen, float passed) override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override;
    void customCleanup() override;
};
