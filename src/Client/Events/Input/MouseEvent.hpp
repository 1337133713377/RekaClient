#pragma once

#include "../Event.hpp"
#include "../Cancellable.hpp"

enum MouseAction {
    Press = 1,
    Release = 2,
    ScrollUp = 3,
    ScrollDown = 4
};

enum MouseButton {
    None = 0, Left = 1, Right = 2, Middle = 3, Scroll = 4, Button5 = 5, Button6 = 6
};

class MouseEvent : public Event, public Cancellable {
private:
    MouseButton button;
    MouseAction action;
    short mouseX;
    short mouseY;
    short movementX;
    short movementY;

    /// The game describes a button with 1 (down) or 0 (up), and the wheel with the signed distance it turned.
    static MouseAction toAction(MouseButton button, char state) {
        if (button == MouseButton::Scroll) return state > 0 ? MouseAction::ScrollUp : MouseAction::ScrollDown;
        return state != 0 ? MouseAction::Press : MouseAction::Release;
    }

public:
    MouseEvent(char button, char state, short mouseX, short mouseY, short movementX, short movementY)
        : button(static_cast<MouseButton>(button)), action(toAction(static_cast<MouseButton>(button), state)),
          mouseX(mouseX), mouseY(mouseY), movementX(movementX), movementY(movementY) {}

    [[nodiscard]] MouseButton getButton() const { return this->button; }

    [[nodiscard]] MouseAction getAction() const { return this->action; }

    [[nodiscard]] short getMouseX() const { return this->mouseX; }

    [[nodiscard]] short getMouseY() const { return this->mouseY; }

    [[nodiscard]] short getMouseMovementX() const { return this->movementX; }

    [[nodiscard]] short getMouseMovementY() const { return this->movementY; }
};
