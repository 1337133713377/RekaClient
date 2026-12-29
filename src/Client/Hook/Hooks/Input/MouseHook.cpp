#include "MouseHook.hpp"

#include <cstdint>
#include <vector>

#include "../../../Client.hpp"
#include "../../../../Utils/GameSupport.hpp"
#include "../../../../Utils/Memory/Game/SignatureAndOffsetManager.hpp"
#include "../../../Module/Modules/ClickGUI/ClickGUI.hpp"

namespace {
    bool isMenuOpen() {
        return ClickGUI::menuOpen || ClickGUI::editmenu;
    }

    /// Tells once, each time the menu opens, that the game has to let go of the buttons it believes are held.
    /// Without this it would keep breaking a block or eating behind the menu.
    bool hasMenuJustOpened() {
        static bool wasOpen = false;
        const bool open = isMenuOpen();
        const bool justOpened = open && !wasOpen;
        wasOpen = open;
        return justOpened;
    }

    struct MouseInputPacket {
        int16_t x;
        int16_t y;
        int32_t unknown;
        int8_t type;
        int8_t state;
        char unknown2[8];
    };
}

MouseHook::MouseHook() : Hook("MouseHook", 0) {
    if (GameSupport::isVerifiedBuild()) {
        address = GET_SIG_ADDRESS("MouseDevice::feedDirect");
        mainDevice = Memory::getOffsetFromSig<void *>(GET_SIG_ADDRESS("MouseDevice::mouse"), 3);
        // Clicks arrive once per device: they cannot be counted without knowing which device is the mouse.
        if (mainDevice == nullptr) address = 0;
    } else if (VersionUtils::checkAboveOrEqual(21, 120)) {
        address = Memory::offsetFromSig(GET_SIG_ADDRESS("InputHandler::tick"), 1);
    } else {
        address = Memory::offsetFromSig(GET_SIG_ADDRESS("MouseDevice::feed"), 1);
    }
}

void MouseHook::enableHook() {
    if (GameSupport::isVerifiedBuild())
        installed = this->autoHook((void *) feedCallback, (void **) &feedOriginal);
    else if (VersionUtils::checkAboveOrEqual(21, 120))
        installed = this->autoHook((void *) inputHandlerTickCallback, (void **) &inputHandlerTickOriginal);
    else
        installed = this->autoHook((void *) feedLegacyCallback, (void **) &feedLegacyOriginal);
}

bool MouseHook::isActive() {
    return installed && GameSupport::has(SupportLevel::Verified);
}

void MouseHook::feedLegacyCallback(void *device, char button, char state, short x, short y, short movementX,
                                   short movementY, char a8) {
    if (!Client::disable) {
        auto event = makeEvent<MouseEvent>(button, state, x, y, movementX, movementY);
        eventMgr.trigger(event);
        if (event->isCancelled()) return;
    }

    feedLegacyOriginal(device, button, state, x, y, movementX, movementY, a8);
}

void *MouseHook::inputHandlerTickCallback(void *self, void *a2, void *a3, void *a4) {
    static auto *packets =
        Memory::getOffsetFromSig<std::vector<MouseInputPacket> *>(GET_SIG_ADDRESS("MouseInputVector"), 3);

    if (Client::disable || packets == nullptr) return inputHandlerTickOriginal(self, a2, a3, a4);

    static short lastX = 0;
    static short lastY = 0;

    std::erase_if(*packets, [](const MouseInputPacket &packet) {
        auto event = makeEvent<MouseEvent>(packet.type, packet.state, packet.x, packet.y,
                                           static_cast<short>(packet.x - lastX), static_cast<short>(packet.y - lastY));
        lastX = packet.x;
        lastY = packet.y;
        eventMgr.trigger(event);
        return event->isCancelled();
    });

    // Added after the events, so that the menu cannot cancel them.
    if (hasMenuJustOpened()) {
        for (const auto button : {MouseButton::Left, MouseButton::Right}) {
            MouseInputPacket release{};
            release.type = static_cast<int8_t>(button);
            packets->push_back(release);
        }
    }

    return inputHandlerTickOriginal(self, a2, a3, a4);
}

void MouseHook::feedCallback(void *device, char button, char state, short x, short y, short movementX,
                             short movementY, int a8, char a9) {
    if (Client::disable || !isActive()) {
        feedOriginal(device, button, state, x, y, movementX, movementY, a8, a9);
        return;
    }

    // The game repeats what the mouse did on the device of the first finger. The copy follows the original at once,
    // and shares its fate: no second event, and nothing for the game when the event was cancelled.
    struct LastInput {
        char button;
        char state;
        bool cancelled;
    };
    static LastInput last{};

    if (device != mainDevice) {
        // A release always goes through, otherwise a button held before the menu opened would stay held.
        const bool isRelease = button != MouseButton::None && state == 0;
        const bool isCancelledCopy = last.cancelled && button == last.button && state == last.state;
        if (!isRelease && (isCancelledCopy || isMenuOpen())) return;

        feedOriginal(device, button, state, x, y, movementX, movementY, a8, a9);
        return;
    }

    if (hasMenuJustOpened()) {
        for (const auto held : {MouseButton::Left, MouseButton::Right})
            feedOriginal(device, static_cast<char>(held), 0, x, y, 0, 0, 0, 0);
    }

    auto event = makeEvent<MouseEvent>(button, state, x, y, movementX, movementY);
    eventMgr.trigger(event);
    last = {button, state, event->isCancelled()};

    if (!last.cancelled) feedOriginal(device, button, state, x, y, movementX, movementY, a8, a9);
}
