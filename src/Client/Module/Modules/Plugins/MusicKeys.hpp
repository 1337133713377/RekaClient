#pragma once

#include <array>

#include "../Module.hpp"
#include "Client.hpp"
#include "Events/Input/KeyEvent.hpp"

/// Changes the music without leaving the game, with the media keys that many keyboards do not have.
class MusicKeys : public Module {
    struct Action {
        const char *setting, *title, *usual;
        WORD key;
    };
    static constexpr std::array<Action, 5> actions{{
        {"keybind-1", "Play or Pause", "F8", VK_MEDIA_PLAY_PAUSE},
        {"keybind-2", "Next", "F9", VK_MEDIA_NEXT_TRACK},
        {"keybind-3", "Previous", "F7", VK_MEDIA_PREV_TRACK},
        {"keybind-4", "Louder", "", VK_VOLUME_UP},
        {"keybind-5", "Quieter", "", VK_VOLUME_DOWN},
    }};

    void onKey(KeyEvent& event) {
        if (!isEnabled() || event.getAction() != ActionType::Pressed) return;
        for (int i = 0; i < static_cast<int>(actions.size()); i++) {
            if (getKeybind(i + 1).empty() || !isKeybind(event.keys, i + 1) || !isKeyPartOfKeybind(event.key, i + 1)) continue;
            std::array<INPUT, 2> inputs{}; // Down, then up
            for (INPUT& input : inputs) {
                input.type = INPUT_KEYBOARD;
                input.ki.wVk = actions[static_cast<size_t>(i)].key;
            }
            inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
            SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
            return;
        }
    }

public:
    MusicKeys() : Module("Music Keys", "Pause your music or go to the next one without leaving the\ngame. Works with Spotify, Deezer, a browser...", IDR_KEYBOARD_PNG, "", false, {"media", "spotify", "next", "volume"}) {}

    void onEnable() override {
        Listen(this, KeyEvent, &MusicKeys::onKey)
        Module::onEnable();
    }
    void onDisable() override {
        Deafen(this, KeyEvent, &MusicKeys::onKey)
        Module::onDisable();
    }
    void defaultConfig() override {
        Module::defaultConfig("core");
        for (const Action& action : actions) setDef(action.setting, std::string(action.usual));
    }
    void settingsRender(float settingsOffset) override {
        initSettingsPage();
        addHeader("Keys");
        for (const Action& action : actions) addKeybind(action.title, "", action.setting, true);
        FlarialGUI::UnsetScrollView();
        resetPadding();
    }
};
