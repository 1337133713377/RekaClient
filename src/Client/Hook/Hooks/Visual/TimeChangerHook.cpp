#include "TimeChangerHook.hpp"

#include "../../../Client.hpp"
#include "../../../../Utils/Memory/Game/SignatureAndOffsetManager.hpp"

namespace {
    float applyEvent(float gameTime) {
        if (!eventMgr.hasListeners<TimeEvent>()) return gameTime;

        auto event = makeEvent<TimeEvent>(gameTime);
        eventMgr.trigger(event);
        return event->getTime();
    }
}

float TimeChangerHook::dimensionCallback(void *dimension, int time, float alpha) {
    return applyEvent(dimensionOriginal(dimension, time, alpha));
}

float TimeChangerHook::overworldCallback(void *dimension, int time, float alpha) {
    return applyEvent(overworldOriginal(dimension, time, alpha));
}

TimeChangerHook::TimeChangerHook() : Hook("TimeChanger", GET_SIG_ADDRESS("TimeChanger")) {}

void TimeChangerHook::enableHook() {
    this->autoHook((void *) dimensionCallback, (void **) &dimensionOriginal);

    // Since 1.26.7x the Overworld has its own version of the function.
    if (const uintptr_t overworld = GET_SIG_ADDRESS("OverworldDimension::getTimeOfDay"); overworld != 0)
        this->manualHook((void *) overworld, (void *) overworldCallback, (void **) &overworldOriginal);
}
