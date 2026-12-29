#include "DimensionFogColorHook.hpp"

MCCColor& DimensionFogColorHook::DimensionFogColorCallback(Dimension* _this, MCCColor& result,
    MCCColor const& baseColor, float brightness)
{
    MCCColor& color = funcOriginal(_this, result, baseColor, brightness);
    if (!eventMgr.hasListeners<FogColorEvent>()) return color;

    auto event = makeEvent<FogColorEvent>(color);
    eventMgr.trigger(event);

    // The game keeps the reference: it must lead to its own memory, not to the event, which ends here.
    color = event->getFogColor();
    return color;
}

DimensionFogColorHook::DimensionFogColorHook(): Hook("Fog Color Hook", GET_SIG_ADDRESS("Dimension::getBrightnessDependentFogColor"))
{}

void DimensionFogColorHook::enableHook()
{

    this->autoHook( (void *) DimensionFogColorCallback, (void **) &funcOriginal);

}
