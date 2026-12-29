#pragma once

#include <mutex>
#include <stop_token>
#include <string>
#include <thread>

#include "../Module.hpp"
#include "Assets/Assets.hpp"
#include "Events/Game/TickEvent.hpp"

/// Gives the position of the player to the proximity chat plugin of Mumble, a program of this computer.
class MumbleLink : public Module {
public:
    MumbleLink() : Module("Mumble Link", "Use proximity chat in Minecraft with the help of Mumble", IDR_MUMBLE_PNG, "") {}

    void onEnable() override;
    void onDisable() override;
    void defaultConfig() override;
    void settingsRender(float settingsOffset) override;

    void onTick(TickEvent& event);

private:
    struct State {
        Vec3<float> position{};
        float yaw = 0;
        float pitch = 0;
        std::string player;
        std::string room;
    };

    /// Stays connected to the plugin until the module is disabled.
    void run(const std::stop_token& stop);
    void sendState(uintptr_t connection, const std::stop_token& stop);

    std::mutex mutex;
    State state;
    std::jthread sender; // The last member: it has to end before the others disappear
};
