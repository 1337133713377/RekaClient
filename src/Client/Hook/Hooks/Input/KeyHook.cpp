#include "KeyHook.hpp"

#include <utility>

#include "../../../../SDK/SDK.hpp"
#include "../../../../Utils/GameSupport.hpp"
#include "../../../../Utils/Memory/Game/SignatureAndOffsetManager.hpp"
#include "../../../Client.hpp"

KeyHook::KeyHook() : Hook("KeyHook", GET_SIG_ADDRESS("Keyboard::feed")) {}

void KeyHook::enableHook() {
    if (GameSupport::has(SupportLevel::Full) && !VersionUtils::checkAboveOrEqual(21, 120))
        this->autoHook((void *) feedCallback, (void **) &funcOriginal);
}

bool KeyHook::dispatch(int key, bool held) {
    keys[key] = held;

    auto event = makeEvent<KeyEvent>(key, held, keys);
    eventMgr.trigger(event);
    return event->isCancelled();
}

void KeyHook::feedCallback(int key, bool held) {
    const bool isKnownKey = key >= 0 && key < static_cast<int>(keys.size());
    if (!Client::disable && isKnownKey && dispatch(key, held)) return;

    funcOriginal(key, held);
}

bool KeyHook::handle(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYUP:
            break;
        case WM_KILLFOCUS:
            // Another window will be told when the keys go up: without this they would stay held here (alt-tab).
            keys.fill(false);
            hidden.fill(false);
            return false;
        default:
            return false;
    }

    if (wParam >= keys.size()) return false;
    const int key = static_cast<int>(wParam);
    const bool held = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;

    constexpr LPARAM wasAlreadyDown = 1 << 30;
    if (held && (lParam & wasAlreadyDown)) return hidden[key]; // Automatic repeat

    const bool cancelled = dispatch(key, held);
    if (held) {
        hidden[key] = cancelled;
        return cancelled;
    }

    // The game must see the end of every press it was shown. Otherwise it believes that the key is still held, and the
    // player keeps walking after the menu is closed.
    const bool wasHidden = std::exchange(hidden[key], false);
    return wasHidden && cancelled;
}
