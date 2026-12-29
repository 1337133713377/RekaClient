#pragma once

#include "../Hook.hpp"
#include "../../../../SDK/Client/Render/Font.hpp"
#include "../../../../SDK/Client/Render/NameTagRenderObject.hpp"
#include "../../../../SDK/Client/Render/ScreenContext.hpp"
#include "../../../../SDK/Client/Render/ViewRenderData.hpp"

/// Lets the modules change the names above the players.
class BaseActorRendererRenderTextHook : public Hook {
    using RenderText = void(__fastcall*)(ScreenContext*, ViewRenderData*, NameTagRenderObject*, Font*, void* mesh);

    static void renderText(ScreenContext* screenContext, ViewRenderData* viewData, NameTagRenderObject* tagData, Font* font, void* mesh);

    static inline RenderText original = nullptr;

public:
    BaseActorRendererRenderTextHook();

    void enableHook() override;
};
