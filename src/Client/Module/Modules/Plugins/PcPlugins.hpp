#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <optional>

#include "../HUDModule.hpp"

/// What goes through the network of the PC, with everything that runs on it.
class NetworkSpeed : public HUDModule {
    struct Answer {
        std::atomic<unsigned long long> received = 0, sent = 0; ///< In bytes, since the PC started
        std::atomic<bool> isAsking = false, isNew = false;
    };
    std::shared_ptr<Answer> answer = std::make_shared<Answer>(); ///< The question may still be running when the module goes away
    std::chrono::steady_clock::time_point nextQuestion, lastAnswer;
    unsigned long long lastReceived = 0, lastSent = 0;
    float down = 0, up = 0; ///< In bytes per second

public:
    NetworkSpeed() : HUDModule(94, "Network Speed", "What your PC receives and sends. A download in the background\nmakes the game lag.", IDR_PING_PNG, "", {"internet", "download", "lag", "stats"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override { setDef("text", std::string("Down {value}")); }
    void customCleanup() override { lastReceived = 0; }
};

/// How long a message takes to go to a large server and to come back. It does not depend on the server of the game.
class InternetPing : public HUDModule {
    struct Answer {
        std::atomic<int> time = -1; ///< In milliseconds, or less than 0 without an answer
        std::atomic<bool> isAsking = false;
    };
    std::shared_ptr<Answer> answer = std::make_shared<Answer>();
    std::chrono::steady_clock::time_point nextQuestion;

public:
    InternetPing() : HUDModule(114, "Internet Ping", "The delay of your Internet connection. If it is high, the lag\ncomes from your side and not from the server.", IDR_PING_PNG, "", {"latency", "lag", "connection", "wifi"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override { setDef("text", std::string("Internet: {value}")); }
};

/// The memory of the graphics card that the game uses.
class VideoMemory : public HUDModule {
    struct Answer {
        std::atomic<unsigned long long> used = 0, available = 0; ///< In bytes
        std::atomic<bool> isAsking = false;
    };
    std::shared_ptr<Answer> answer = std::make_shared<Answer>();
    std::chrono::steady_clock::time_point nextQuestion;

public:
    VideoMemory() : HUDModule(95, "Video Memory", "The memory of your graphics card that the game uses. When it\nis full, the game stutters.", IDR_MEMORY_PNG, "", {"vram", "gpu", "stats"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override { setDef("text", std::string("VRAM: {value}")); }
};

/// The time in another country, to play with friends who live far away.
class WorldClock : public HUDModule {
    std::string loaded;                               ///< The city whose zone is below
    std::optional<DYNAMIC_TIME_ZONE_INFORMATION> zone; ///< With the summer time. Empty when Windows does not know it

public:
    WorldClock() : HUDModule(97, "World Clock", "The time in another country, for your friends who live far\naway.", IDR_TIME_PNG, "", {"timezone", "hour", "country", "time"}) {}

protected:
    std::string getDisplayValue() override;
    void customConfig() override;
    void customSettings() override;
};
