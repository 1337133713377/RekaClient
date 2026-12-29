#include "NullMovement.hpp"

#include <algorithm>

#include "SDK/Client/Options/OptionsParser.hpp"

void NullMovement::onEnable() {
    OptionsParser options;
    options.parseOptionsFile();
    forwardKey = options.getKey("key.forward", 'W');
    backKey = options.getKey("key.back", 'S');
    leftKey = options.getKey("key.left", 'A');
    rightKey = options.getKey("key.right", 'D');

    Listen(this, KeyEvent, &NullMovement::onKey)
    Listen(this, TickEvent, &NullMovement::onTick)
    Module::onEnable();
}

void NullMovement::onDisable() {
    Deafen(this, KeyEvent, &NullMovement::onKey)
    Deafen(this, TickEvent, &NullMovement::onTick)
    Module::onDisable();

    std::lock_guard lock(mutex);
    heldKeys.clear();
}

void NullMovement::defaultConfig() {
    Module::defaultConfig("core");
    setDef("horizontal", true);
    setDef("vertical", false);
}

void NullMovement::settingsRender(float settingsOffset) {
    initSettingsPage();

    addHeader("Misc");
    addToggle("Vertical Nulling", "Forward & back keys", "vertical");
    addToggle("Horizontal Nulling", "Left & right keys", "horizontal");

    FlarialGUI::UnsetScrollView();

    resetPadding();
}

int NullMovement::getDirection(int firstKey, int secondKey) {
    std::lock_guard lock(mutex);
    const auto last = std::find_if(heldKeys.rbegin(), heldKeys.rend(),
                                   [&](int key) { return key == firstKey || key == secondKey; });
    if (last == heldKeys.rend()) return 0;
    return *last == firstKey ? 1 : -1;
}

void NullMovement::onTick(TickEvent&) {
    if (!this->isEnabled()) return;

    const std::string& screen = SDK::getCurrentScreen();
    if (screen != "hud_screen" && screen != "zoom_screen" && screen != "f3_screen") return;

    LocalPlayer* player = SDK::localPlayer.load();
    if (!player) return;
    auto handler = player->getHandler();

    // Both axes are written once more after their last key goes up, so that nothing stays pressed
    if (getOps<bool>("vertical")) {
        const int direction = getDirection(forwardKey, backKey);
        if (direction != 0 || wasMovingVertically) {
            handler.setForward(direction > 0);
            handler.setRawForward(direction > 0);
            handler.setBackward(direction < 0);
            handler.setRawBackward(direction < 0);
        }
        wasMovingVertically = direction != 0;
    }

    if (getOps<bool>("horizontal")) {
        const int direction = getDirection(leftKey, rightKey);
        if (direction != 0 || wasMovingHorizontally) {
            handler.setLeft(direction > 0);
            handler.setRawLeft(direction > 0);
            handler.setRight(direction < 0);
            handler.setRawRight(direction < 0);
        }
        wasMovingHorizontally = direction != 0;
    }
}

void NullMovement::onKey(KeyEvent& event) {
    const int key = event.getKey();
    if (key != forwardKey && key != backKey && key != leftKey && key != rightKey) return;

    std::lock_guard lock(mutex);
    std::erase(heldKeys, key);
    if (event.getAction() == ActionType::Pressed) heldKeys.push_back(key);
}
