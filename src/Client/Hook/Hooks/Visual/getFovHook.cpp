#include "getFovHook.hpp"

float getFovHook::getFovCallback(void* a1, float f, void* a3, void* a4)
{
    const float fov = funcOriginal(a1, f, a3, a4);
    if (!eventMgr.hasListeners<FOVEvent>()) return fov;

    auto event = makeEvent<FOVEvent>(fov);
    eventMgr.trigger(event);

    return event->getFOV();
}

getFovHook::getFovHook(): Hook("getFovHook", GET_SIG_ADDRESS("LevelRendererPlayer::getFov"))
{}

void getFovHook::enableHook()
{
    this->autoHook((void *) getFovCallback, (void **) &funcOriginal);
}
