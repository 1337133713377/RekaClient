#pragma once

#include <string>
#include <vector>

#include "../Module.hpp"
#include "Events/Render/RenderEvent.hpp"

/// A plugin that draws something else than a line of text, in a rectangle that the player moves like the other elements of the
/// screen. The position, the size and the background are done here.
class Overlay : public Module {
public:
    struct Area {
        float x, y, width, height;
    };

    /// The index is a number that no other element of the screen uses.
    Overlay(int index, const std::string& name, const std::string& description, int icon, const std::vector<std::string>& aliases = {});

    void onEnable() override;
    void onDisable() override;
    void defaultConfig() override;
    void settingsRender(float settingsOffset) override;

protected:
    /// Its width and its height, where 1 is the height of the screen. The size chosen by the player comes on top.
    [[nodiscard]] virtual Vec2<float> shape() = 0;
    virtual void draw(const Area& area) = 0;
    virtual void update() {}                          ///< For every picture of the game, even when nothing is drawn
    [[nodiscard]] virtual bool isWanted() const;      ///< Only in the world, unless the plugin says otherwise

    virtual void customConfig() {}
    virtual void customSettings() {}
    virtual void customColors() {}
    virtual void customInit() {}
    virtual void customCleanup() {}

private:
    int index;

    void onRender(RenderEvent& event);
};
