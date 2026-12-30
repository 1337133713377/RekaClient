#include "MusicVisualizer.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>

#include <miniaudio.h>

#include "Client.hpp"
#include "Spectrum.hpp"
#include "Utils/BackgroundTasks.hpp"

using namespace std::chrono_literals;

/// Listens to what goes to the speakers. Only the last moment is kept, in memory.
class MusicVisualizer::Listener {
    std::mutex deviceMutex;
    ma_device device{};
    bool isOpen = false;
    std::atomic<bool> isWanted = true;

    std::mutex samplesMutex;
    std::array<float, Spectrum::length> samples{};
    size_t next = 0;
    std::chrono::steady_clock::time_point lastSound;

    void hear(const float* sound, const size_t count) {
        const std::lock_guard lock(samplesMutex);
        for (size_t i = 0; i < count; i++) {
            samples[next] = sound[i];
            next = (next + 1) % samples.size();
        }
        lastSound = std::chrono::steady_clock::now();
    }

public:
    /// Slow: never on a thread of the game. Does nothing when it is open already.
    void open() {
        const std::lock_guard lock(deviceMutex);
        if (!isWanted || isOpen) return;
        ma_device_config config = ma_device_config_init(ma_device_type_loopback);
        config.capture.format = ma_format_f32;
        config.capture.channels = 1;
        config.sampleRate = Spectrum::rate;
        config.pUserData = this;
        config.dataCallback = [](ma_device* source, void*, const void* input, const ma_uint32 count) {
            if (input) static_cast<Listener*>(source->pUserData)->hear(static_cast<const float*>(input), count);
        };
        constexpr ma_backend backend = ma_backend_wasapi; // The only one that can do it
        if (ma_device_init_ex(&backend, 1, nullptr, &config, &device) != MA_SUCCESS) return;
        if (ma_device_start(&device) == MA_SUCCESS) isOpen = true;
        else ma_device_uninit(&device);
    }

    void close() {
        isWanted = false;
        const std::lock_guard lock(deviceMutex);
        if (isOpen) ma_device_uninit(&device);
        isOpen = false;
    }

    std::vector<float> loudness(const size_t bands) {
        std::array<float, Spectrum::length> sound;
        {
            const std::lock_guard lock(samplesMutex);
            if (std::chrono::steady_clock::now() - lastSound > 150ms) return std::vector<float>(bands); // Windows sends nothing when nothing plays
            std::ranges::rotate_copy(samples, samples.begin() + static_cast<std::ptrdiff_t>(next), sound.begin());
        }
        return Spectrum::of(sound, bands);
    }
};

MusicVisualizer::MusicVisualizer()
    : Overlay(100, "Music Visualizer", "Bars that dance with the music and the sounds of your PC.\nNothing is recorded.", IDR_CAPTIONS_PNG, {"spectrum", "equalizer", "audio", "spotify"}) {}

void MusicVisualizer::customConfig() {
    setDef("style", std::string("Bars"));
    setDef("bars", 32.f);
    setDef("strength", 100.f);
    setDef("tops", true);
    setDef("showBg", false);
    setDef("low", std::string("7c4dff"), 1.f, false);
    setDef("high", std::string("4de1ff"), 1.f, false);
}

void MusicVisualizer::customSettings() {
    addHeader("Music");
    addDropdown("Style", "", {"Bars", "Mirror", "Line", "Blocks"}, "style", true);
    addSlider("Number of Bars", "", "bars", 64.f, 8.f);
    addSlider("Sensitivity", "Higher when your music is quiet.", "strength", 200.f, 30.f);
    addToggle("Falling Tops", "A small line stays above each bar for a moment.", "tops");
    extraPadding();
}

void MusicVisualizer::customColors() {
    addColorPicker("Low Pitches", "", "low");
    addColorPicker("High Pitches", "", "high");
}

void MusicVisualizer::customInit() {
    if (!listener) listener = std::make_shared<Listener>();
    nextTry = {};
}

void MusicVisualizer::customCleanup() {
    if (listener) listener->close();
    listener.reset();
    bars.clear();
}

void MusicVisualizer::update() {
    const auto now = std::chrono::steady_clock::now();
    if (listener && now > nextTry) { // Again and again, as headphones may be plugged later
        nextTry = now + 5s;
        BackgroundTasks::run([listener = listener] { listener->open(); });
    }

    const float passed = std::chrono::duration<float>(now - last).count();
    if (!listener || passed < 0.015f) return; // The eye does not need more
    last = now;
    const size_t count = static_cast<size_t>(std::clamp(getOps<float>("bars"), 8.f, 64.f));
    if (bars.size() != count) bars.assign(count, 0), tops.assign(count, 0);
    const std::vector<float> loudness = listener->loudness(count);
    const float strength = getOps<float>("strength") / 100, time = std::min(passed, 0.1f);
    for (size_t i = 0; i < count; i++) {
        const float wanted = std::min(1.f, loudness[i] * strength);
        bars[i] = wanted > bars[i] ? bars[i] + (wanted - bars[i]) * std::min(1.f, time * 28) : std::max(wanted, bars[i] - time * 1.6f);
        tops[i] = std::max(bars[i], tops[i] - time * 0.45f);
    }
}

void MusicVisualizer::draw(const Area& area) {
    if (bars.empty()) return;
    auto* list = ImGui::GetBackgroundDrawList();
    const std::string& style = getOps<std::string>("style");
    const D2D1_COLOR_F low = getColor("low"), high = getColor("high");
    const float margin = getOps<bool>("showBg") ? area.height * 0.12f : 0;
    const float left = area.x + margin, bottom = area.y + area.height - margin, height = area.height - 2 * margin;
    const float step = (area.width - 2 * margin) / static_cast<float>(bars.size()), thin = std::max(1.f, height * 0.025f);

    const auto colorOf = [&](const size_t i) {
        const float share = static_cast<float>(i) / static_cast<float>(bars.size() - 1);
        const auto between = [&](const float a, const float b) { return a + (b - a) * share; };
        return static_cast<ImU32>(FlarialGUI::D2DColorToImColor({between(low.r, high.r), between(low.g, high.g), between(low.b, high.b), between(low.a, high.a)}));
    };
    if (style == "Line") {
        const auto point = [&](const size_t i) { return ImVec2(left + step * (static_cast<float>(i) + 0.5f), bottom - std::max(thin, height * bars[i])); };
        for (size_t i = 0; i + 1 < bars.size(); i++) {
            const ImVec2 a = point(i), b = point(i + 1);
            const std::array surface{a, b, ImVec2(b.x, bottom), ImVec2(a.x, bottom)};
            list->AddConvexPolyFilled(surface.data(), static_cast<int>(surface.size()), (colorOf(i) & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 70));
            list->AddLine(a, b, colorOf(i), 2 * thin);
        }
        return;
    }
    for (size_t i = 0; i < bars.size(); i++) {
        const ImU32 color = colorOf(i);
        const float x = left + step * static_cast<float>(i), end = x + std::max(1.f, step * 0.72f), size = std::max(thin, height * bars[i]);
        if (style == "Mirror") {
            const float middle = bottom - height / 2;
            list->AddRectFilled(ImVec2(x, middle - size / 2), ImVec2(end, middle + size / 2), color, step * 0.3f);
            continue;
        }
        if (style == "Blocks") {
            constexpr int blocks = 10;
            const float block = height / blocks;
            const int lit = std::max(1, static_cast<int>(std::lround(bars[i] * blocks)));
            for (int k = 0; k < lit; k++) list->AddRectFilled(ImVec2(x, bottom - block * (static_cast<float>(k) + 0.8f)), ImVec2(end, bottom - block * static_cast<float>(k)), color);
        } else list->AddRectFilled(ImVec2(x, bottom - size), ImVec2(end, bottom), color, step * 0.2f, ImDrawFlags_RoundCornersTop);
        if (getOps<bool>("tops") && tops[i] > 0.03f) list->AddRectFilled(ImVec2(x, bottom - height * tops[i] - 1.5f * thin), ImVec2(end, bottom - height * tops[i] - 0.5f * thin), color);
    }
}
