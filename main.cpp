// Rekaclient is a modified version of Flarial Client (https://github.com/flarialmc/dll-oss).
// Both are free software under the GNU Affero General Public License v3.0, see the LICENSE file.

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <chrono>
#include <exception>
#include <string>
#include <thread>

#include <kiero/kiero.h>
#include <minhook/MinHook.h>

#include <Client/Client.hpp>
#include <Client/Command/CommandManager.hpp>
#include <Client/Hook/Hooks/Game/UnicodeWndProcHack.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>
#include <Client/Hook/Manager.hpp>
#include <Client/Module/Manager.hpp>
#include <Scripting/ScriptManager.hpp>
#include <Utils/Audio.hpp>
#include <Utils/BackgroundTasks.hpp>
#include <Utils/GamePriority.hpp>
#include <Utils/Logger/CrashReporter.hpp>
#include <Utils/Logger/Logger.hpp>
#include <Utils/SehGuard.hpp>
#include <Utils/Threading.hpp>

using namespace std::chrono_literals;

namespace {
    /// Exists for as long as the library is in the game. The launcher looks for it to know whether the client is loaded.
    HANDLE instanceMutex = nullptr;

    bool isAnotherClientLoaded() {
        // Two clients would hook the same functions of the game
        if (const HANDLE flarial = OpenMutexW(SYNCHRONIZE, FALSE, L"Flarial")) {
            CloseHandle(flarial);
            return true;
        }

        const std::wstring name = L"Rekaclient-" + std::to_wstring(GetCurrentProcessId());
        instanceMutex = CreateMutexW(nullptr, FALSE, name.c_str());
        if (instanceMutex == nullptr || GetLastError() != ERROR_ALREADY_EXISTS) return false;

        CloseHandle(instanceMutex);
        instanceMutex = nullptr;
        return true;
    }

    /// Runs a step that must not take the game down with it.
    template <typename Step>
    void attempt(const char* name, Step step) {
        const auto run = [](void* context) {
            auto& [name, step] = *static_cast<std::pair<const char*, Step>*>(context);
            try {
                step();
            } catch (const winrt::hresult_error& e) {
                Logger::error("{} failed: {}", name, winrt::to_string(e.message()));
            } catch (const std::exception& e) {
                Logger::error("{} failed: {}", name, e.what());
            }
        };

        std::pair<const char*, Step> context{name, step};
        if (!SehGuard::run(run, &context)) Logger::error("{} failed: {}", name, SehGuard::lastFault());
    }

    /// Returns false when something of the game still leads to this library, which then has to stay in memory.
    bool shutDown() {
        Logger::info("Shutting down");

        // Hooks only call the game from now on. The ones that were already running need a moment to end.
        std::this_thread::sleep_for(100ms);

        GamePriority::raise(false);
        attempt("Stopping the background tasks", &BackgroundTasks::stop);
        attempt("Saving the settings", [] {
            if (!Client::init) return; // They may not have been read
            Client::SaveSettings();
            Client::SavePrivate();
        });
        attempt("Stopping the modules", &ModuleManager::terminate);
        attempt("Stopping the scripts", &ScriptManager::shutdown);
        attempt("Stopping the commands", &CommandManager::terminate);

        bool canUnload = false;
        attempt("Giving the window back", [&canUnload] { canUnload = UnicodeWndProcHack::restore(); });

        // The display is released by the thread that draws, so its hooks have to be the last ones to go
        attempt("Releasing the display", &SwapchainHook::shutdown);
        attempt("Removing the hooks", [] {
            HookManager::terminate();
            MH_DisableHook(MH_ALL_HOOKS);
        });
        std::this_thread::sleep_for(200ms);

        attempt("Freeing the hooks", [] {
            kiero::shutdown();
            MH_Uninitialize();
        });
        attempt("Stopping the sound", &Audio::cleanup);

        if (!canUnload) Logger::warn("Another program still uses the client, so it stays in memory");
        CrashReporter::stop();
        Logger::shutdown();
        return canUnload;
    }

    bool runClient() {
        const auto start = std::chrono::steady_clock::now();
        Logger::initialize();
        CrashReporter::start();

        attempt("Starting the client", &Client::initialize);
        if (Client::init) {
            const std::chrono::duration<float> elapsed = std::chrono::steady_clock::now() - start;
            Logger::success("Rekaclient started in {:.2f} s", elapsed.count());
        } else {
            Client::disable = true;
        }

        while (!Client::disable) {
            attempt("Running the delayed tasks", [] { ThreadingUtils::getInstance().executeMainThreadQueue(); });
            attempt("Updating the modules", &ModuleManager::syncState);
            GamePriority::raise(Client::settings.getSettingByName<bool>("highPriority")->value);
            std::this_thread::sleep_for(10ms);
        }
        return shutDown();
    }

    DWORD WINAPI clientThread(void*) {
        // Everything C++ must be over before the library leaves the memory: nothing is destroyed after that call
        if (!runClient()) return 0;

        if (instanceMutex != nullptr) CloseHandle(instanceMutex);
        FreeLibraryAndExitThread(Client::currentModule, 0);
    }
}

BOOL APIENTRY DllMain(const HMODULE module, const DWORD reason, void*) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    if (isAnotherClientLoaded()) return FALSE;

    Client::currentModule = module;
    const HANDLE thread = CreateThread(nullptr, 0, &clientThread, nullptr, 0, nullptr);
    if (thread == nullptr) return FALSE;
    CloseHandle(thread);
    return TRUE;
}

extern "C" BOOL WINAPI _DllMainCRTStartup(HINSTANCE module, DWORD reason, void* reserved);

/// Called by Windows, see /ENTRY in CMakeLists.txt.
/// When the game closes, Windows ends every other thread first, wherever it is. Destroying our objects after that could
/// wait for one of them for ever, and the game would never close. Windows frees everything by itself anyway.
extern "C" BOOL WINAPI clientEntry(const HINSTANCE module, const DWORD reason, void* reserved) {
    const bool gameIsClosing = reason == DLL_PROCESS_DETACH && reserved != nullptr;
    return gameIsClosing || _DllMainCRTStartup(module, reason, reserved);
}
