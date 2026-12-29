#pragma once

#include <algorithm>
#include <chrono>
#include <deque>
#include <mutex>

#include <Client/Client.hpp>
#include <Client/Module/Manager.hpp>
#include <Events/Input/MouseEvent.hpp>

/// Clicks of the last second. The window thread adds them, the render thread counts them.
class ClickCounter {
    using Clock = std::chrono::steady_clock;

    std::mutex mutex;
    std::deque<Clock::time_point> clicks;

public:
    void add() {
        std::lock_guard lock(mutex);
        clicks.push_back(Clock::now());
    }

    int getClicksPerSecond() {
        std::lock_guard lock(mutex);
        const auto oneSecondAgo = Clock::now() - std::chrono::seconds(1);
        while (!clicks.empty() && clicks.front() < oneSecondAgo) clicks.pop_front();
        return static_cast<int>(clicks.size());
    }
};

/// Lets clicks through at a steady rate.
class RateLimiter {
    using Clock = std::chrono::steady_clock;

    double tokens = 1.0;
    Clock::time_point lastRefill = Clock::now();

public:
    bool allow(double clicksPerSecond) {
        if (clicksPerSecond <= 0.0) return true;

        const auto now = Clock::now();
        const double seconds = std::chrono::duration<double>(now - lastRefill).count();
        lastRefill = now;

        // A pause earns one click at most, otherwise a burst would follow it
        const double earned = std::min(seconds * clicksPerSecond, 1.0);
        tokens = std::min(tokens + earned, clicksPerSecond);

        if (tokens < 1.0) return false;
        tokens -= 1.0;
        return true;
    }
};

/// State of the mouse for the menu, and clicks per second for the HUD.
class GUIMouseListener {
    static inline ClickCounter leftClicks;
    static inline ClickCounter rightClicks;
    static inline RateLimiter leftLimiter;
    static inline RateLimiter rightLimiter;

public:
    static int GetLeftCPS() { return leftClicks.getClicksPerSecond(); }
    static int GetRightCPS() { return rightClicks.getClicksPerSecond(); }

    /// Remembers what the mouse does, for everything drawn on the screen.
    static void trackMouse(const MouseEvent& event) {
        const MouseButton button = event.getButton();
        const MouseAction action = event.getAction();

        if (event.getMouseX() != 0) MC::mousePos.x = event.getMouseX();
        if (event.getMouseY() != 0) MC::mousePos.y = event.getMouseY();
        MC::mouseButton = button;
        MC::mouseAction = action;
        if (button == MouseButton::None) return;

        MC::lastMouseButton = button;
        if (action != MouseAction::Press && action != MouseAction::Release) return;

        MC::held = action == MouseAction::Press;
        if (button == MouseButton::Left) MC::heldLeft = MC::held;
        if (button == MouseButton::Right) MC::heldRight = MC::held;
    }

    /// Counts a click made while playing, or cancels it when "CPS Limiter" finds it too early.
    static void countClick(MouseEvent& event) {
        const bool isLeft = event.getButton() == MouseButton::Left;
        if (event.getAction() != MouseAction::Press || (!isLeft && event.getButton() != MouseButton::Right)) return;

        const std::string& screen = SDK::getCurrentScreen();
        if (screen != "hud_screen" && screen != "f3_screen" && screen != "zoom_screen") return;

        if (const auto limiter = ModuleManager::getModule("CPS Limiter"); limiter && limiter->isEnabled()) {
            const int limit = limiter->getOps<int>(isLeft ? "Left" : "Right");
            if (!(isLeft ? leftLimiter : rightLimiter).allow(limit)) {
                event.cancel();
                return;
            }
        }
        (isLeft ? leftClicks : rightClicks).add();
    }
};
