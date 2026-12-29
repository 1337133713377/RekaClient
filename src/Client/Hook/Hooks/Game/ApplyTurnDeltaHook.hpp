#pragma once

#include "../Hook.hpp"
#include "../../../Client.hpp"
#include "../../../../Utils/Memory/Game/SignatureAndOffsetManager.hpp"
#include "../../../Events/Game/TurnDeltaEvent.hpp"
#include "../../../Events/Input/SensitivityEvent.hpp"

/// Lets modules change how far the player turns when the mouse moves.
class ApplyTurnDeltaHook : public Hook {
private:
    static void ApplyTurnDelta(void* a1, Vec2<float>& delta) {
        if (Client::disable) {
            funcOriginal(a1, delta);
            return;
        }

        // The game only lends us its value, it may even be a constant: the modules work on a copy.
        Vec2<float> turn = delta;

        if (eventMgr.hasListeners<SensitivityEvent>()) {
            auto event = makeEvent<SensitivityEvent>(1.0f);
            eventMgr.trigger(event);
            turn.x *= event->getSensitivity();
            turn.y *= event->getSensitivity();
        }

        // For the other changes: smoothing of the cinematic camera, etc.
        if (eventMgr.hasListeners<TurnDeltaEvent>()) {
            auto event = makeEvent<TurnDeltaEvent>(a1, turn);
            eventMgr.trigger(event);
        }

        funcOriginal(a1, turn);
    }

public:
    typedef void(__thiscall* original)(void* a1, Vec2<float>& delta);

    static inline original funcOriginal = nullptr;

    ApplyTurnDeltaHook() : Hook("ApplyTurnDeltaHook", GET_SIG_ADDRESS("LocalPlayer::applyTurnDelta")) {}

    void enableHook() override {
        this->autoHook((void*)ApplyTurnDelta, (void**)&funcOriginal);
    }
};
