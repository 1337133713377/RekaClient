#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "Audio.hpp"

#include <mutex>

#include <Utils/BackgroundTasks.hpp>
#include <Utils/Logger/Logger.hpp>

namespace {
    std::mutex engineMutex;
    ma_engine engine;
    bool isReady = false;

    /// The engine keeps a thread busy, even in silence, so it only starts with the first sound.
    bool start() {
        if (isReady) return true;

        const ma_result result = ma_engine_init(nullptr, &engine);
        if (result != MA_SUCCESS) {
            LOG_ERROR("Failed to start the sound engine: {}", ma_result_description(result));
            return false;
        }
        return isReady = true;
    }
}

void Audio::play(std::string file) {
    BackgroundTasks::run([file = std::move(file)] {
        const std::lock_guard lock(engineMutex);
        if (!start()) return;

        const ma_result result = ma_engine_play_sound(&engine, file.c_str(), nullptr);
        if (result != MA_SUCCESS) LOG_ERROR("Failed to play {}: {}", file, ma_result_description(result));
    });
}

void Audio::cleanup() {
    const std::lock_guard lock(engineMutex);
    if (isReady) ma_engine_uninit(&engine);
    isReady = false;
}
