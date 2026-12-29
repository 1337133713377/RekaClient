// Rekaclient is a modified version of Flarial Client (https://github.com/flarialmc/dll-oss).
// Both are free software under the GNU Affero General Public License v3.0, see the LICENSE file.

#include <atomic>
#include <chrono>
#include <exception>
#include <optional>
#include <string>
#include <thread>

#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <shellapi.h>

#include "Drawing.hpp"
#include "Files.hpp"
#include "Game.hpp"
#include "GameSettings.hpp"
#include "Texts.hpp"
#include "resource.h"

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

namespace {
    constexpr const wchar_t* windowClass = L"RekaclientLauncher";
    constexpr UINT messageLoaded = WM_APP + 1; ///< The client has been loaded, or not (wParam)
    constexpr UINT_PTR refreshTimer = 1;
    constexpr const wchar_t* sourceUrl = L"" CLIENT_SOURCE_URL; // From CMakeLists.txt

    constexpr int windowWidth = 440; // In pixels at 100 %, like every size below
    constexpr int windowHeight = 486;

    enum Control { PlayButton = 100, LightBox, FolderLink, SourceLink, StatusLabel, NoticeLabel };

    const Texts& texts = Texts::get();

    HWND window = nullptr;
    int dpi = USER_DEFAULT_SCREEN_DPI;
    HFONT buttonFont = nullptr, textFont = nullptr, smallFont = nullptr;

    std::optional<Clock::time_point> askedToStart; ///< The player pressed the button, and the game is not ready yet
    std::optional<Clock::time_point> readySince;
    std::jthread loader;
    std::atomic<bool> loading{false};
    const wchar_t* problem = nullptr;        ///< Shown until something changes
    Game::State problemState{};
    const wchar_t* lightMessage = nullptr;   ///< Why the last change of the settings was refused
    Clock::time_point lightMessageEnd;

    int scaled(const int size) { return MulDiv(size, dpi, USER_DEFAULT_SCREEN_DPI); }
    HWND control(const Control id) { return GetDlgItem(window, id); }

    void setText(const HWND target, const std::wstring& text) {
        std::wstring current(GetWindowTextLengthW(target) + 1, L'\0');
        current.resize(GetWindowTextW(target, current.data(), static_cast<int>(current.size())));
        if (current != text) SetWindowTextW(target, text.c_str()); // Otherwise it would blink at each refresh
    }

    void writeError(const std::wstring& error) {
        try {
            const int size = WideCharToMultiByte(CP_UTF8, 0, error.c_str(), -1, nullptr, 0, nullptr, nullptr);
            std::string text(size, '\0');
            WideCharToMultiByte(CP_UTF8, 0, error.c_str(), -1, text.data(), size, nullptr, nullptr);
            text.pop_back();
            Files::write(Files::dataFolder() / L"logs" / L"launcher.log", text + "\r\n");
        } catch (const std::exception&) {
            // The window already says that something failed
        }
    }

    /// In a thread of its own, because the game may take a few seconds to answer.
    void loadClient() {
        std::optional<std::wstring> error;
        try {
            error = Game::inject(Files::extractClient());
        } catch (const std::exception& e) {
            const std::string text = e.what();
            error = std::wstring(text.begin(), text.end());
        }
        if (error) writeError(*error);
        PostMessageW(window, messageLoaded, !error.has_value(), 0);
    }

    void startLoading() {
        askedToStart.reset();
        problem = nullptr;
        loading = true;
        loader = std::jthread(&loadClient);
    }

    void showProblem(const wchar_t* text, const Game::State state) {
        askedToStart.reset();
        problem = text;
        problemState = state;
    }

    void refresh() {
        const Game::State state = Game::getState();
        const auto now = Clock::now();

        // The game opens its window a little before it is able to answer
        if (state != Game::State::Ready) readySince.reset();
        else if (!readySince) readySince = now;

        if (problem && state != problemState) problem = nullptr;
        if (askedToStart) {
            if (state == Game::State::Ready && now - *readySince > 2s) startLoading();
            else if (state == Game::State::Closed && now - *askedToStart > 60s) showProblem(texts.cannotStart, state);
            else if (state != Game::State::Closed && state != Game::State::Starting && state != Game::State::Ready) askedToStart.reset();
        }

        const wchar_t* status = texts.closed;
        const wchar_t* action = texts.play;
        bool canAct = true;
        if (loading) {
            status = texts.loading;
            canAct = false;
        } else if (askedToStart) {
            status = texts.waiting;
            canAct = false;
        } else {
            switch (state) {
                case Game::State::Closed: break;
                case Game::State::Starting: status = texts.waiting; action = texts.activate; break;
                case Game::State::Ready: status = texts.open; action = texts.activate; break;
                case Game::State::ClientInside: status = texts.inside; action = texts.activated; canAct = false; break;
                case Game::State::OtherClient: status = texts.otherClient; action = texts.activate; canAct = false; break;
                case Game::State::NoAccess: status = texts.noAccess; action = texts.activate; canAct = false; break;
            }
        }
        if (problem) status = problem;
        if (loading || askedToStart) action = texts.working;

        setText(control(StatusLabel), status);
        setText(control(PlayButton), action);
        EnableWindow(control(PlayButton), canAct);

        if (lightMessage && now > lightMessageEnd) {
            lightMessage = nullptr;
            InvalidateRect(control(LightBox), nullptr, FALSE);
        }
    }

    void play() {
        const Game::State state = Game::getState();
        problem = nullptr;
        askedToStart = Clock::now(); // The client is loaded by refresh(), once the game is ready
        if (state == Game::State::Closed && !Game::start()) showProblem(texts.cannotStart, state);
        refresh();
    }

    void toggleLightSettings() {
        const bool wanted = !GameSettings::areLight();
        const GameSettings::Result result = wanted ? GameSettings::useLight() : GameSettings::restore();

        using enum GameSettings::Result;
        lightMessage = result == Done           ? nullptr
                       : result == GameOpen     ? texts.lightGameOpen
                       : result == NeverStarted ? texts.lightNeverStarted
                                                : texts.lightFailed;
        lightMessageEnd = Clock::now() + 6s;
        SendMessageW(control(LightBox), BM_SETCHECK, GameSettings::areLight() ? BST_CHECKED : BST_UNCHECKED, 0);
        InvalidateRect(control(LightBox), nullptr, FALSE);
    }

    void openFolder() {
        std::error_code ignored;
        const std::filesystem::path folder = Files::dataFolder();
        std::filesystem::create_directories(folder, ignored);
        ShellExecuteW(window, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    /// Everything is a control of Windows with our own look: the keyboard and the screen readers work with them.
    LRESULT drawControl(const NMCUSTOMDRAW& draw) {
        if (draw.dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;

        const auto id = static_cast<Control>(draw.hdr.idFrom);
        const Drawing::ButtonState state{
            .hovered = (draw.uItemState & CDIS_HOT) != 0,
            .pressed = (draw.uItemState & CDIS_SELECTED) != 0,
            .disabled = (draw.uItemState & CDIS_DISABLED) != 0 || !IsWindowEnabled(draw.hdr.hwndFrom),
            .focused = GetFocus() == draw.hdr.hwndFrom
                       && (SendMessageW(draw.hdr.hwndFrom, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS) == 0,
        };

        wchar_t text[128]{};
        GetWindowTextW(draw.hdr.hwndFrom, text, static_cast<int>(std::size(text)));

        Drawing::Buffer buffer(draw.hdc, draw.hdr.hwndFrom);
        if (id == PlayButton) {
            Drawing::button(buffer, text, buttonFont, state, scaled(12));
        } else if (id == LightBox) {
            const bool checked = SendMessageW(draw.hdr.hwndFrom, BM_GETCHECK, 0, 0) == BST_CHECKED;
            const wchar_t* details = lightMessage ? lightMessage : checked ? texts.lightOn : texts.lightOff;
            Drawing::option(buffer, text, details, textFont, smallFont, checked, state, dpi);
        } else {
            Drawing::link(buffer, text, smallFont, state);
        }
        return CDRF_SKIPDEFAULT;
    }

    void createFonts() {
        for (const HFONT font : {buttonFont, textFont, smallFont}) if (font) DeleteObject(font);
        const auto create = [](const int size, const int weight) {
            return CreateFontW(-scaled(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        };
        buttonFont = create(18, FW_SEMIBOLD);
        textFont = create(14, FW_SEMIBOLD);
        smallFont = create(12, FW_NORMAL);
    }

    void layout() {
        createFonts();
        const auto place = [](const Control id, const int x, const int y, const int width, const int height, const HFONT font) {
            SetWindowPos(control(id), nullptr, scaled(x), scaled(y), scaled(width), scaled(height), SWP_NOZORDER | SWP_NOACTIVATE);
            SendMessageW(control(id), WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        };
        place(StatusLabel, 32, 186, windowWidth - 64, 40, textFont);
        place(PlayButton, 70, 236, windowWidth - 140, 54, buttonFont);
        place(LightBox, 24, 318, windowWidth - 48, 78, textFont);
        place(FolderLink, 24, 414, (windowWidth - 48) / 2, 24, smallFont);
        place(SourceLink, windowWidth / 2, 414, (windowWidth - 48) / 2, 24, smallFont);
        place(NoticeLabel, 12, 446, windowWidth - 24, 32, smallFont);
        InvalidateRect(window, nullptr, TRUE);
    }

    void createControls() {
        const auto create = [](const wchar_t* type, const wchar_t* text, const DWORD style, const Control id) {
            CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0, window,
                            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
        };
        create(L"STATIC", texts.closed, SS_CENTER | SS_NOPREFIX, StatusLabel);
        create(L"BUTTON", texts.play, WS_TABSTOP | BS_DEFPUSHBUTTON, PlayButton);
        create(L"BUTTON", texts.lightTitle, WS_TABSTOP | BS_CHECKBOX, LightBox);
        create(L"BUTTON", texts.folder, WS_TABSTOP | BS_PUSHBUTTON, FolderLink);
        if (*sourceUrl) create(L"BUTTON", texts.source, WS_TABSTOP | BS_PUSHBUTTON, SourceLink);
        create(L"STATIC", texts.notice, SS_CENTER | SS_NOPREFIX, NoticeLabel);
        SendMessageW(control(LightBox), BM_SETCHECK, GameSettings::areLight() ? BST_CHECKED : BST_UNCHECKED, 0);
    }

    LRESULT CALLBACK procedure(const HWND target, const UINT message, const WPARAM wParam, const LPARAM lParam) {
        switch (message) {
            case WM_CREATE:
                window = target;
                dpi = static_cast<int>(GetDpiForWindow(window));
                createControls();
                layout();
                refresh();
                SetTimer(window, refreshTimer, 500, nullptr);
                return 0;

            case WM_TIMER:
                refresh();
                return 0;

            case messageLoaded:
                loading = false;
                if (wParam == FALSE) showProblem(texts.failed, Game::getState());
                refresh();
                return 0;

            case WM_COMMAND:
                if (HIWORD(wParam) != BN_CLICKED) break;
                switch (LOWORD(wParam)) {
                    case PlayButton: play(); return 0;
                    case LightBox: toggleLightSettings(); return 0;
                    case FolderLink: openFolder(); return 0;
                    case SourceLink: ShellExecuteW(window, L"open", sourceUrl, nullptr, nullptr, SW_SHOWNORMAL); return 0;
                    default: break;
                }
                break;

            case WM_NOTIFY:
                if (const auto* header = reinterpret_cast<const NMHDR*>(lParam); header->code == NM_CUSTOMDRAW)
                    return drawControl(*reinterpret_cast<const NMCUSTOMDRAW*>(lParam));
                break;

            case WM_CTLCOLORSTATIC:
                SetBkColor(reinterpret_cast<HDC>(wParam), Drawing::background);
                SetTextColor(reinterpret_cast<HDC>(wParam),
                             reinterpret_cast<HWND>(lParam) == control(NoticeLabel) ? Drawing::faintText : Drawing::text);
                return reinterpret_cast<LRESULT>(Drawing::backgroundBrush());

            case WM_ERASEBKGND:
                return TRUE;

            case WM_PAINT: {
                PAINTSTRUCT paint;
                BeginPaint(window, &paint);
                {
                    Drawing::Buffer buffer(paint.hdc, window);
                    Drawing::header(buffer, dpi);
                }
                EndPaint(window, &paint);
                return 0;
            }

            case WM_DPICHANGED: {
                dpi = HIWORD(wParam);
                const RECT& area = *reinterpret_cast<const RECT*>(lParam);
                SetWindowPos(window, nullptr, area.left, area.top, area.right - area.left, area.bottom - area.top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
                layout();
                return 0;
            }

            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;

            default:
                break;
        }
        return DefWindowProcW(target, message, wParam, lParam);
    }

    bool createWindow(const HINSTANCE instance, const int show) {
        WNDCLASSEXW type{.cbSize = sizeof(type)};
        type.lpfnWndProc = &procedure;
        type.hInstance = instance;
        type.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_REKACLIENT));
        type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        type.lpszClassName = windowClass;
        RegisterClassExW(&type);

        constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
        const UINT screenDpi = GetDpiForSystem();
        RECT area{0, 0, MulDiv(windowWidth, screenDpi, USER_DEFAULT_SCREEN_DPI), MulDiv(windowHeight, screenDpi, USER_DEFAULT_SCREEN_DPI)};
        AdjustWindowRectExForDpi(&area, style, FALSE, 0, screenDpi);
        const int width = area.right - area.left;
        const int height = area.bottom - area.top;

        RECT screen{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &screen, 0);
        if (!CreateWindowExW(0, windowClass, L"Rekaclient", style, (screen.left + screen.right - width) / 2,
                             (screen.top + screen.bottom - height) / 2, width, height, nullptr, nullptr, instance, nullptr))
            return false;

        const BOOL dark = TRUE;
        const COLORREF caption = Drawing::background;
        DwmSetWindowAttribute(window, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
        DwmSetWindowAttribute(window, DWMWA_CAPTION_COLOR, &caption, sizeof(caption)); // From Windows 11
        ShowWindow(window, show);
        return true;
    }

    /// Returns true when the launcher was already open: its window comes to the front instead.
    bool isAlreadyOpen() {
        CreateMutexW(nullptr, FALSE, L"Rekaclient-Launcher"); // Freed with the process
        if (GetLastError() != ERROR_ALREADY_EXISTS) return false;
        if (const HWND other = FindWindowW(windowClass, nullptr)) {
            ShowWindow(other, SW_RESTORE);
            SetForegroundWindow(other);
        }
        return true;
    }
}

int WINAPI wWinMain(const HINSTANCE instance, HINSTANCE, wchar_t*, const int show) {
    if (isAlreadyOpen()) return 0;

    const INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    const Drawing::Library drawing;
    if (!createWindow(instance, show)) return 1;

    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (IsDialogMessageW(window, &message)) continue; // Tab, Enter and Space
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return 0;
}
