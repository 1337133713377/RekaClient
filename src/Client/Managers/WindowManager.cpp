#include "WindowManager.hpp"

#include <chrono>
#include <string_view>
#include <thread>
#include <utility>

#include <Client/Client.hpp>
#include <Config/Settings.hpp>
#include <SDK/SDK.hpp>
#include <Utils/Logger/Logger.hpp>
#include <Utils/PlatformUtils.hpp>

namespace {
    struct Search {
        HWND named = nullptr;    ///< Window of the class that Minecraft uses
        HWND biggest = nullptr;  ///< In case a new version renames it
        LONG biggestArea = 0;
    };

    BOOL CALLBACK inspectWindow(const HWND window, const LPARAM context) {
        auto& search = *reinterpret_cast<Search*>(context);

        DWORD process = 0;
        GetWindowThreadProcessId(window, &process);
        if (process != GetCurrentProcessId()) return TRUE;

        wchar_t name[64] = {};
        GetClassNameW(window, name, static_cast<int>(std::size(name)));
        if (std::wstring_view(name) == L"Bedrock") {
            search.named = window;
            return FALSE;
        }

        RECT area;
        if (IsWindowVisible(window) && GetWindow(window, GW_OWNER) == nullptr && window != GetConsoleWindow()
            && GetClientRect(window, &area) && area.right * area.bottom > search.biggestArea) {
            search.biggest = window;
            search.biggestArea = area.right * area.bottom;
        }
        return TRUE;
    }

    Search searchWindow() {
        Search search;
        EnumWindows(&inspectWindow, reinterpret_cast<LPARAM>(&search));
        return search;
    }
}

WindowManager& WindowManager::instance() {
    static WindowManager instance;
    return instance;
}

void WindowManager::findGameWindow() {
    using namespace std::chrono_literals;

    if (PlatformUtils::isUWP()) {
        // The window belongs to another process there, only its title identifies it
        window = FindWindowW(nullptr, L"Minecraft");
        return;
    }

    constexpr int attempts = 600; // One minute
    for (int i = 0; i < attempts && !Client::disable; ++i) {
        const Search search = searchWindow();
        // The expected window may just be late, so another one is only accepted after a while
        window = search.named != nullptr || i < 50 ? search.named : search.biggest;
        if (window != nullptr) return;
        std::this_thread::sleep_for(100ms);
    }
    Logger::error("The window of the game was not found");
}

void WindowManager::centerCursor() {
    const bool isPlaying = SDK::getCurrentScreen() == "hud_screen";
    if (std::exchange(wasPlaying, isPlaying) == isPlaying) return;

    const auto* setting = Client::settings.getSettingByName<bool>("centreCursor");
    if (setting == nullptr || !setting->value) return;

    RECT area;
    if (window == nullptr || !GetClientRect(window, &area)) return;

    POINT center{area.right / 2, area.bottom / 2};
    ClientToScreen(window, &center);
    SetCursorPos(center.x, center.y);
}
