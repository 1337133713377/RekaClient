#include "FpsTest.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <functional>
#include <numeric>

#include "Client.hpp"

using namespace std::chrono_literals;

void FpsTest::customConfig() {
    setDef("keybind-1", std::string("J"));
    setDef("duration", 20.f);
    setDef("lastAverage", 0.f);
    setDef("lastLow", 0.f);
}

void FpsTest::customSettings() {
    addHeader("Test");
    addKeybind("Start the Test", "", "keybind-1", true);
    addSlider("Duration", "In seconds. A longer test is more reliable.", "duration", 60.f, 5.f);
    extraPadding();
    addHeader("Main");
}

void FpsTest::customInit() { Listen(this, KeyEvent, &FpsTest::onKey) }

void FpsTest::customCleanup() {
    Deafen(this, KeyEvent, &FpsTest::onKey)
    isAsked = false;
    start.reset();
}

void FpsTest::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) isAsked = true;
}

std::string FpsTest::getDisplayValue() {
    if (isAsked.exchange(false)) {
        frames.clear();
        last = Clock::now();
        start = last + 1s; // The hand leaves the keyboard
    }
    if (!start) return result.empty() ? "FPS Test: press " + getOps<std::string>("keybind-1") + " to start" : result;

    // Called for each picture. A long pause means that a menu was open or that the window was hidden
    const auto now = Clock::now();
    const float passed = std::chrono::duration<float>(now - *start).count();
    const float frame = std::chrono::duration<float, std::milli>(now - last).count();
    last = now;
    if (SDK::getCurrentScreen() != "hud_screen" || frame > 1000) {
        start.reset();
        return result = "FPS Test stopped: stay in the world until the end";
    }
    if (passed < 0) return "FPS Test: get ready";

    frames.push_back(frame);
    const float duration = std::max(5.f, getOps<float>("duration"));
    if (passed < duration) return std::format("FPS Test: {} s", static_cast<int>(std::ceil(duration - passed)));
    finish();
    return result;
}

void FpsTest::finish() {
    start.reset();
    const float total = std::accumulate(frames.begin(), frames.end(), 0.f);
    if (frames.empty() || total <= 0) return;
    const float average = 1000 * static_cast<float>(frames.size()) / total;

    // The slowest pictures are the ones that the player feels
    const size_t slowest = std::max<size_t>(1, frames.size() / 100);
    std::ranges::partial_sort(frames, frames.begin() + static_cast<std::ptrdiff_t>(slowest), std::greater());
    const float low = 1000 * static_cast<float>(slowest) / std::accumulate(frames.begin(), frames.begin() + static_cast<std::ptrdiff_t>(slowest), 0.f);

    float& lastAverage = getOps<float>("lastAverage");
    float& lastLow = getOps<float>("lastLow");
    result = std::format("Average {:.0f} FPS, slowest 1%: {:.0f}", average, low);
    if (lastAverage > 0) result += std::format("\nLast test {:.0f} and {:.0f}: {:+.0f}% on average", lastAverage, lastLow, 100 * (average / lastAverage - 1));
    lastAverage = average;
    lastLow = low;
    Client::SaveSettings();
}
