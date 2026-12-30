#pragma once

#include <atomic>
#include <memory>
#include <string>

#include <cosmetics/Image.hpp>

#include "Overlay.hpp"

/// Covers a part of the screen: the coordinates or the chat, while the player films.
class HideBox : public Overlay {
public:
    HideBox() : Overlay(98, "Hide Box", "Covers a part of your screen while you film or stream: your\ncoordinates, the chat, the name of a server...", IDR_ICOGNITO_PNG, {"streamer", "privacy", "censor", "obs"}) {}

protected:
    Vec2<float> shape() override { return Vec2<float>(getOps<float>("width") / 100, getOps<float>("height") / 100); }
    bool isWanted() const override { return true; } // What must stay hidden must be so in the menus of the game as well
    void draw(const Area& area) override;
    void customConfig() override;
    void customSettings() override;
    void customColors() override;
};

/// A picture chosen by the player: a logo, the one of a team, a drawing.
class CustomPicture : public Overlay {
    struct File {
        Cosmetics::Image image; ///< Empty when there is no picture
        std::atomic<bool> isReady = false;
    };
    std::shared_ptr<File> file;
    std::string id; ///< Another one for each time that the picture is read

    void load();

public:
    CustomPicture() : Overlay(99, "Custom Picture", "Your own picture on the screen: a logo, your team...\nPut a file named picture.png in the folder of Rekaclient.", IDR_ANIMATIONS_PNG, {"image", "logo", "streamer", "watermark"}) {}

protected:
    Vec2<float> shape() override;
    void draw(const Area& area) override;
    void customConfig() override;
    void customSettings() override;
    void customInit() override { load(); }
    void customCleanup() override { file.reset(); }
};
