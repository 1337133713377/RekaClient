#include <winsock2.h>
#include <ws2tcpip.h>

#include "MumbleLink.hpp"

#include <chrono>
#include <condition_variable>

#include "Client.hpp"
#include "GUI/Engine/Engine.hpp"
#include "SDK/SDK.hpp"

#pragma comment(lib, "Ws2_32.lib")

using namespace std::chrono_literals;

namespace {
    constexpr u_short pluginPort = 5080;

    /// Waits, but not longer than the module stays enabled.
    void waitFor(std::chrono::milliseconds duration, const std::stop_token& stop) {
        std::mutex mutex;
        std::unique_lock lock(mutex);
        std::condition_variable_any().wait_for(lock, stop, duration, [] { return false; });
    }

    void append(std::string& message, const std::string& text) {
        const auto length = static_cast<uint32_t>(text.length());
        message.append(reinterpret_cast<const char*>(&length), sizeof(length));
        message += text;
    }

    void append(std::string& message, float value) {
        message.append(reinterpret_cast<const char*>(&value), sizeof(value));
    }
}

void MumbleLink::onEnable() {
    Listen(this, TickEvent, &MumbleLink::onTick)
    Module::onEnable();
    sender = std::jthread([this](const std::stop_token& stop) { run(stop); });
}

void MumbleLink::onDisable() {
    sender.request_stop();
    Deafen(this, TickEvent, &MumbleLink::onTick)
    Module::onDisable();
}

void MumbleLink::defaultConfig() {
    Module::defaultConfig("core");
    setDef("context", (std::string) "");
}

void MumbleLink::settingsRender(float settingsOffset) {
    initSettingsPage();

    addTextBox("Channel/Room", "Keep empty to use the Server IP.", getOps<std::string>("context"));

    FlarialGUI::UnsetScrollView();
    resetPadding();
}

void MumbleLink::onTick(TickEvent& event) {
    auto* player = SDK::clientInstance->getLocalPlayer();
    if (player == nullptr) return;

    State current;
    if (const auto* position = player->getPosition()) current.position = *position;
    if (const auto* rotation = player->getActorRotationComponent()) {
        current.yaw = rotation->rot.x;
        current.pitch = rotation->rot.y;
    }
    current.player = player->getPlayerName();
    current.room = getOps<std::string>("context");
    if (current.room.empty()) current.room = SDK::getServerIP();

    const std::lock_guard lock(mutex);
    state = std::move(current);
}

void MumbleLink::run(const std::stop_token& stop) {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return;

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(pluginPort);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    while (!stop.stop_requested()) {
        const SOCKET connection = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (connection != INVALID_SOCKET) {
            if (connect(connection, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0) {
                Logger::info("Connected to the plugin of Mumble");
                sendState(connection, stop);
            }
            closesocket(connection);
        }
        waitFor(5s, stop); // Mumble may start later
    }
    WSACleanup();
}

void MumbleLink::sendState(uintptr_t connection, const std::stop_token& stop) {
    while (!stop.stop_requested()) {
        State current;
        {
            const std::lock_guard lock(mutex);
            current = state;
        }

        std::string message;
        for (const float value : {current.position.x, current.position.y, current.position.z, current.yaw, current.pitch}) append(message, value);
        append(message, current.player);
        append(message, current.room);

        for (size_t sent = 0; sent < message.size();) {
            const int count = send(connection, message.data() + sent, static_cast<int>(message.size() - sent), 0);
            if (count <= 0) return;
            sent += count;
        }
        waitFor(20ms, stop);
    }
}
