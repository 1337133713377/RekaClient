// UnicodeWndProcHack.cpp
#include "UnicodeWndProcHack.hpp"

#include <algorithm>

#include "Client.hpp"
#include "Hook/Hooks/Input/CursorHandler.hpp"
#include "Hook/Hooks/Input/KeyHook.hpp"
#include "Hook/Hooks/Input/MouseHook.hpp"
#include "Module/Modules/ClickGUI/ClickGUI.hpp"
#include "Utils/GameSupport.hpp"
#include "Utils/WinrtUtils.hpp"

namespace {
    /// Turns a mouse message into a MouseEvent. Returns true when the game must not see it.
    bool handleMouse(UINT message, WPARAM wParam, LPARAM lParam) {
        MouseButton button = MouseButton::None;
        char state = 0;

        switch (message) {
            case WM_MOUSEMOVE:
                break;
            case WM_LBUTTONDOWN:
            case WM_LBUTTONDBLCLK:
                state = 1;
                [[fallthrough]];
            case WM_LBUTTONUP:
                button = MouseButton::Left;
                break;
            case WM_RBUTTONDOWN:
            case WM_RBUTTONDBLCLK:
                state = 1;
                [[fallthrough]];
            case WM_RBUTTONUP:
                button = MouseButton::Right;
                break;
            case WM_MBUTTONDOWN:
            case WM_MBUTTONDBLCLK:
                state = 1;
                [[fallthrough]];
            case WM_MBUTTONUP:
                button = MouseButton::Middle;
                break;
            case WM_XBUTTONDOWN:
            case WM_XBUTTONDBLCLK:
                state = 1;
                [[fallthrough]];
            case WM_XBUTTONUP:
                button = GET_XBUTTON_WPARAM(wParam) == XBUTTON1 ? MouseButton::Button5 : MouseButton::Button6;
                break;
            case WM_MOUSEWHEEL:
                button = MouseButton::Scroll;
                state = static_cast<char>(std::clamp<int>(GET_WHEEL_DELTA_WPARAM(wParam), -127, 127));
                if (state == 0) return false;
                break;
            default:
                return false;
        }

        // The wheel gives a position on the screen instead of one in the window. Like the game, report none.
        const bool isWheel = button == MouseButton::Scroll;
        const auto x = isWheel ? short{0} : static_cast<short>(LOWORD(lParam));
        const auto y = isWheel ? short{0} : static_cast<short>(HIWORD(lParam));

        static short lastX = 0;
        static short lastY = 0;
        const auto movementX = isWheel ? short{0} : static_cast<short>(x - lastX);
        const auto movementY = isWheel ? short{0} : static_cast<short>(y - lastY);
        if (!isWheel) {
            lastX = x;
            lastY = y;
        }

        auto event = makeEvent<MouseEvent>(static_cast<char>(button), state, x, y, movementX, movementY);
        eventMgr.trigger(event);

        // The game must see the end of every press it was shown.
        return event->isCancelled() && event->getAction() != MouseAction::Release;
    }

    /// Without access to the game, only its window can keep the cursor of the menu visible.
    bool isMenuCursorOurs() {
        return !Client::disable && !GameSupport::has(SupportLevel::Verified)
            && (ClickGUI::menuOpen || ClickGUI::editmenu);
    }
}

LRESULT CALLBACK UnicodeWndProcHack::MasterWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_SETTEXT && !IsWindowUnicode(window)) return TRUE;

    if (!Client::disable) {
        if (KeyHook::handle(message, wParam, lParam)) return 0;
        if (!MouseHook::isActive() && handleMouse(message, wParam, lParam)) return 0;

        if (message == WM_SETCURSOR && LOWORD(lParam) == HTCLIENT && isMenuCursorOurs()) {
            SetCursor(ClickGUI::getGdkCursorFromType(WinrtUtils::currentCursorType));
            return TRUE;
        }
    }

    const LRESULT result = g_realWndProc != nullptr
                               ? CallWindowProcW(g_realWndProc, window, message, wParam, lParam)
                               : DefWindowProcW(window, message, wParam, lParam);

    // The game locks the cursor again each time it gets the focus back.
    if ((message == WM_SETFOCUS || message == WM_ACTIVATE) && isMenuCursorOurs()) CursorHandler::releaseCursor();
    return result;
}

void UnicodeWndProcHack::enableHook() {
    if (g_realWndProc != nullptr || Client::window == nullptr) return;

    // Already in place: calling ourselves as the real procedure would never end.
    const auto ours = reinterpret_cast<LONG_PTR>(MasterWndProc);
    const LONG_PTR current = GetWindowLongPtrW(Client::window, GWLP_WNDPROC);
    if (current == 0 || current == ours) return;

    // Stored first: messages can arrive as soon as the procedure is replaced.
    g_realWndProc = reinterpret_cast<WNDPROC>(current);
    if (SetWindowLongPtrW(Client::window, GWLP_WNDPROC, ours) == 0) {
        g_realWndProc = nullptr;
        Logger::error("The messages of the game window are not available: error {}", GetLastError());
    }
}

bool UnicodeWndProcHack::restore() {
    if (g_realWndProc == nullptr || !IsWindow(Client::window)) return true;
    if (GetWindowLongPtrW(Client::window, GWLP_WNDPROC) != reinterpret_cast<LONG_PTR>(MasterWndProc)) return false;

    SetWindowLongPtrW(Client::window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_realWndProc));

    // A window handles its messages one after the other: once it has answered this one, it is done with ours.
    DWORD_PTR ignored = 0;
    return SendMessageTimeoutW(Client::window, WM_NULL, 0, 0, SMTO_NORMAL, 2000, &ignored) != 0;
}
