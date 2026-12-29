#include "getViewPerspective.hpp"

int getViewPerspectiveHook::callback(uintptr_t *a1) {
    const int perspective = getViewPerspectiveOriginal(a1);
    if (!eventMgr.hasListeners<PerspectiveEvent>()) return perspective;

    auto event = makeEvent<PerspectiveEvent>((Perspective)perspective);
    eventMgr.trigger(event);
    return (int)event->getPerspective();
}

void getViewPerspectiveHook::enableHook() {
    this->autoHook((void *) callback, (void **) &getViewPerspectiveOriginal);
}
