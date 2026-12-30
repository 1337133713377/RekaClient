#pragma once

#include <string>
#include <vector>

#include "../Module.hpp"
#include "Events/Render/RenderEvent.hpp"

/// A plugin that draws over the whole screen. There is nothing to move: see Overlay for the ones that have a place.
class Decoration : public Module {
public:
    Decoration(const std::string& name, const std::string& description, int icon, const std::vector<std::string>& aliases = {})
        : Module(name, description, icon, "", false, aliases) {}

    void onEnable() override;
    void onDisable() override;
    void defaultConfig() override;
    void settingsRender(float settingsOffset) override;

protected:
    /// Called for each picture while the player is in the world, with the size of the screen and the seconds since the last one.
    virtual void draw(ImVec2 screen, float passed) = 0;
    virtual void customConfig() {}
    virtual void customSettings() {}
    virtual void customInit() {}
    virtual void customCleanup() {}

private:
    void onRender(RenderEvent& event);
};
