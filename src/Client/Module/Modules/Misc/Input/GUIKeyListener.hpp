#pragma once

#include <algorithm>
#include <cctype>
#include <chrono>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include <windows.h>

#include <Client/Client.hpp>
#include <Events/Input/KeyEvent.hpp>
#include <Events/Render/RenderEvent.hpp>
#include <Hook/Hooks/Input/KeyHook.hpp>
#include <Modules/ClickGUI/ClickGUI.hpp>

/// Types into the text boxes of the menu, and scrolls it with the keyboard.
///
/// Keys come from the thread of the window but the menu belongs to the render thread, so presses wait in a queue
/// until the next frame.
class GUIKeyListener : public Listener {
    using Clock = std::chrono::steady_clock;

    static constexpr auto repeatDelay = std::chrono::milliseconds(400);
    static constexpr auto repeatInterval = std::chrono::milliseconds(50);

    struct Press {
        int key = 0;
        bool control = false;
        std::string text;
    };

    std::mutex mutex;
    std::vector<Press> presses;
    /// The last key that went down, which repeats itself until it goes up.
    Press repeating;
    Clock::time_point nextRepeat;
    /// Every key held at the moment, or "no". Empty when nothing changed since the last frame.
    std::string heldKeys;

public:
    GUIKeyListener() {
        Listen(this, KeyEvent, &GUIKeyListener::onKey)
        Listen(this, RenderEvent, &GUIKeyListener::onRender)
    }

    ~GUIKeyListener() {
        Deafen(this, KeyEvent, &GUIKeyListener::onKey)
        Deafen(this, RenderEvent, &GUIKeyListener::onRender)
    }

    void onKey(KeyEvent& event) {
        if (Client::disable || !ClickGUI::menuOpen) return;

        std::lock_guard lock(mutex);
        heldKeys = event.getPressedKeysAsString();

        if (event.getAction() == ActionType::Pressed) {
            repeating = {event.getKey(), event.keys[VK_CONTROL], getTypedText(event)};
            nextRepeat = Clock::now() + repeatDelay;
            presses.push_back(repeating);
        }
    }

    void onRender(RenderEvent&) {
        std::vector<Press> newPresses;
        std::string newHeldKeys;
        {
            std::lock_guard lock(mutex);

            if (!ClickGUI::menuOpen || !KeyHook::isHeld(repeating.key)) {
                repeating = {};
            } else if (const auto now = Clock::now(); now >= nextRepeat) {
                nextRepeat = now + repeatInterval;
                presses.push_back(repeating);
            }

            newPresses.swap(presses);
            newHeldKeys.swap(heldKeys);
        }

        if (!newHeldKeys.empty()) {
            FlarialGUI::currentKeybind = newHeldKeys == "no" ? "nothing" : newHeldKeys;
            for (auto& [index, selector] : FlarialGUI::KeybindSelectors) selector.currentOnKeyTime = Clock::now();
        }
        for (const Press& press : newPresses) apply(press);
    }

    /// What the key writes with the keyboard layout of the player. Empty for arrows, function keys, accents...
    static std::string getTypedText(const KeyEvent& event) {
        const int key = event.getKey();

        if (PlatformUtils::isUWP()) {
            const bool isSymbol = (key >= VK_OEM_1 && key <= VK_OEM_3) || (key >= VK_OEM_4 && key <= VK_OEM_7);
            if (!std::isalnum(key) && !isSymbol && key != VK_SPACE) return {};

            const bool isCapsLocked = (GetKeyState(VK_CAPITAL) & 1) != 0;
            return event.getKeyAsString(event.keys[VK_SHIFT] != isCapsLocked);
        }

        BYTE state[256];
        if (!GetKeyboardState(state)) return {};

        // Without this flag, asking what a dead key such as ^ writes would swallow it
        constexpr UINT keepKeyboardState = 1 << 2;
        wchar_t typed[8];
        const int length = ToUnicode(key, MapVirtualKeyW(key, MAPVK_VK_TO_VSC), state, typed, std::size(typed),
                                     keepKeyboardState);

        return length == 1 && isPrintable(typed[0]) ? std::string(1, static_cast<char>(typed[0])) : std::string();
    }

private:
    static bool isPrintable(wchar_t character) {
        return character >= L' ' && character <= L'~';
    }

    static void apply(const Press& press) {
        if (press.key == VK_ESCAPE) {
            for (auto& [index, box] : FlarialGUI::TextBoxes) box.isActive = false;
            return;
        }

        bool isTyping = false;
        for (auto& [index, box] : FlarialGUI::TextBoxes) {
            if (!box.isActive) continue;
            isTyping = true;
            edit(box.text, press);
        }
        if (!isTyping) scroll(press.key);
    }

    static void edit(std::string& text, const Press& press) {
        // The menu counts the position of the cursor from the end of the text
        int& fromEnd = FlarialGUI::TextCursorPosition;
        const int length = static_cast<int>(text.length());
        fromEnd = std::clamp(fromEnd, 0, length);
        const int cursor = length - fromEnd;

        switch (press.key) {
            case VK_LEFT:
                fromEnd = length - (press.control ? findWordStart(text, cursor) : std::max(cursor - 1, 0));
                break;
            case VK_RIGHT:
                fromEnd = length - (press.control ? findNextWord(text, cursor) : std::min(cursor + 1, length));
                break;
            case VK_HOME:
            case VK_UP:
                fromEnd = length;
                break;
            case VK_END:
            case VK_DOWN:
                fromEnd = 0;
                break;
            case VK_BACK: {
                const int start = press.control ? findWordStart(text, cursor) : std::max(cursor - 1, 0);
                text.erase(start, cursor - start);
                break;
            }
            case VK_DELETE: {
                const int end = press.control ? findNextWord(text, cursor) : std::min(cursor + 1, length);
                text.erase(cursor, end - cursor);
                fromEnd = length - end;
                break;
            }
            default:
                text.insert(cursor, press.control && press.key == 'V' ? readClipboard() : press.text);
        }
    }

    static int findWordStart(const std::string& text, int position) {
        while (position > 0 && isSpace(text[position - 1])) --position;
        while (position > 0 && !isSpace(text[position - 1])) --position;
        return position;
    }

    static int findNextWord(const std::string& text, int position) {
        const int length = static_cast<int>(text.length());
        while (position < length && !isSpace(text[position])) ++position;
        while (position < length && isSpace(text[position])) ++position;
        return position;
    }

    static bool isSpace(char character) {
        return std::isspace(static_cast<unsigned char>(character)) != 0;
    }

    static std::string readClipboard() {
        if (!OpenClipboard(nullptr)) return {};

        std::string text;
        if (const HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
            if (const auto* content = static_cast<const wchar_t*>(GlobalLock(data))) {
                for (; *content != L'\0'; ++content) if (isPrintable(*content)) text += static_cast<char>(*content);
                GlobalUnlock(data);
            }
        }
        CloseClipboard();
        return text;
    }

    static void scroll(int key) {
        if (key != VK_PRIOR && key != VK_NEXT) return;

        const float amount = Client::settings.getSettingByName<float>("pageScrollMultiplier")->value * (key == VK_PRIOR ? 1.f : -1.f);
        ClickGUI::accumilatedPos += FlarialGUI::scrollposmodifier * amount;
        ClickGUI::accumilatedBarPos += FlarialGUI::barscrollposmodifier * amount;
    }
};
