#include "OverworldFogColorHook.hpp"

MCCColor& OverworldFogColorHook::OverworldFogColorCallback(Dimension* _this, MCCColor& result,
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

OverworldFogColorHook::OverworldFogColorHook(): Hook("Overworld Fog Color Hook", GET_SIG_ADDRESS("OverworldDimension::getBrightnessDependentFogColor"))
{}

void OverworldFogColorHook::enableHook()
{

    this->autoHook((void *) OverworldFogColorCallback, (void **) &funcOriginal);

}
