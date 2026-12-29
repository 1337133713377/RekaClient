#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>

#include "../HUDModule.hpp"

/// The music that Windows shows on its lock screen: Spotify, Deezer, a browser…
class NowPlaying : public HUDModule {
    struct Song {
        std::mutex mutex;
        std::string text;
        std::atomic<bool> isAsking = false;
    };
    std::shared_ptr<Song> song = std::make_shared<Song>(); ///< The question may still be running when the module goes away
    std::chrono::steady_clock::time_point nextQuestion;

public:
    NowPlaying() : HUDModule(82, "Now Playing", "Shows the music that is playing on your PC:\nSpotify, Deezer, YouTube in a browser...", IDR_CAPTIONS_PNG, "", {"music", "spotify", "song", "deezer"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
};
