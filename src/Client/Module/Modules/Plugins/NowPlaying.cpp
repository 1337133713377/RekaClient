#include "NowPlaying.hpp"

#include <algorithm>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>

#include "Client.hpp"
#include "Client/Language/Language.hpp"
#include "Modules/ClickGUI/ClickGUI.hpp"
#include "Utils/BackgroundTasks.hpp"

using namespace std::chrono_literals;

// Compiled on its own: see CMakeLists.txt

namespace {
    /// WinRT is only there during a question: nothing stays behind when the client leaves the game.
    struct Apartment {
        Apartment() { winrt::init_apartment(winrt::apartment_type::multi_threaded); }
        ~Apartment() {
            winrt::clear_factory_cache();
            winrt::uninit_apartment();
        }
    };

    std::string shortened(const winrt::hstring& text, const size_t longest) {
        std::wstring wide(text);
        if (wide.size() > longest) wide = wide.substr(0, longest) + L"...";
        return winrt::to_string(wide);
    }

    /// Empty when nothing is playing. Windows answers slowly: never on a thread of the game.
    std::string askWindows() {
        using namespace winrt::Windows::Media::Control;
        const auto manager = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
        const auto session = manager.GetCurrentSession();
        if (!session) return {};
        if (const auto info = session.GetPlaybackInfo(); !info || info.PlaybackStatus() != GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing) return {};
        const auto song = session.TryGetMediaPropertiesAsync().get();
        if (!song || song.Title().empty()) return {};
        const std::string title = shortened(song.Title(), 42);
        return song.Artist().empty() ? title : title + " - " + shortened(song.Artist(), 28);
    }
}

void NowPlaying::customConfig() { setDef("always", false); }

void NowPlaying::customSettings() {
    addHeader("Main");
    addToggle("Always Visible", "Says it when nothing is playing.", "always");
}

std::string NowPlaying::getDisplayValue() {
    const auto now = std::chrono::steady_clock::now();
    if (now > nextQuestion && !song->isAsking.exchange(true)) {
        nextQuestion = now + 2s;
        BackgroundTasks::run([song = song] {
            std::string text;
            try {
                const Apartment apartment;
                text = askWindows();
            } catch (...) {
                // An old Windows, or a version of the game that is not allowed to ask
            }
            {
                const std::lock_guard lock(song->mutex);
                song->text = std::move(text);
            }
            song->isAsking = false;
        });
    }

    const std::lock_guard lock(song->mutex);
    if (song->text.empty() && (ClickGUI::editmenu || getOps<bool>("always"))) return Language::pick("Nothing is playing", "Pas de musique");
    return song->text;
}
