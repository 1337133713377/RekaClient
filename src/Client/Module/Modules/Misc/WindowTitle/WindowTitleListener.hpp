#pragma once

#include <chrono>
#include <string>

#include "Client.hpp"
#include "Utils/Threading.hpp"

/// Keeps the game window title in sync with the server the player is on.
class WindowTitleListener : public Listener {
    std::string shownTitle;
    std::chrono::steady_clock::time_point nextCheck{};

public:
    WindowTitleListener() {
        Listen(this, RenderEvent, &WindowTitleListener::onRender)
    }

    ~WindowTitleListener() {
        Deafen(this, RenderEvent, &WindowTitleListener::onRender)
        SetWindowTextW(Client::window, L"Minecraft");
    }

    void onRender(RenderEvent&) {
        const auto now = std::chrono::steady_clock::now();
        if (now < nextCheck) return;
        nextCheck = now + std::chrono::seconds(1);

        std::string title = "Minecraft " + Client::version + " - Rekaclient";
        if (auto& player = Client::getPlayerState(); player.isInWorld()) title += " - " + describe(player.getServerIP());
        if (title == shownTitle) return;
        shownTitle = title;

        // Setting the title waits for the window's own thread, so it must not happen while rendering.
        ThreadingUtils::getInstance().queueInMainThread([title] {
            SetWindowTextW(Client::window, String::utf8_to_utf16(title).c_str());
        });
    }

private:
    static std::string describe(const std::string& ip) {
        if (ip == "world") return "Singleplayer";
        if (ip == "realm") return "Realm";
        if (ip.find("hive") != std::string::npos) return "The Hive";
        if (ip.find("cubecraft") != std::string::npos) return "CubeCraft";
        if (ip.find("nethergames") != std::string::npos) return "NetherGames";
        if (ip.find("zeqa") != std::string::npos) return "Zeqa";
        return "Multiplayer";
    }
};