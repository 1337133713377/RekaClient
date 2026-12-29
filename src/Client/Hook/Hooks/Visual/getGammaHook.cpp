#include "getGammaHook.hpp"

float getGammaHook::getGammaCallback(uintptr_t a1)
{
    // The options are not laid out the same way in 1.26.7x: there, only the gamma itself is used.
    if (!Options::isInitialized() && GameSupport::has(SupportLevel::Full)) {
        Options::initialize(a1);
    }

    const float gamma = funcOriginal(a1);
    if (!eventMgr.hasListeners<GammaEvent>()) return gamma;

    auto event = makeEvent<GammaEvent>(gamma);
    eventMgr.trigger(event);

    return event->getGamma();
}

getGammaHook::getGammaHook(): Hook("getGammaHook", GET_SIG_ADDRESS("Options::getGamma"))
{}

void getGammaHook::enableHook()
{
    this->autoHook((void *) getGammaCallback, (void **) &funcOriginal);
}
