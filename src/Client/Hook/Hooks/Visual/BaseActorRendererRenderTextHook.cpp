#include "BaseActorRendererRenderTextHook.hpp"

#include "Events/Render/DrawNameTagEvent.hpp"
#include "Utils/Memory/Memory.hpp"
#include "Utils/VersionUtils.hpp"

void BaseActorRendererRenderTextHook::renderText(ScreenContext* screenContext, ViewRenderData* viewData, NameTagRenderObject* tagData, Font* font, void* mesh) {
    auto event = makeEvent<DrawNameTagEvent>(tagData);
    eventMgr.trigger(event);
    original(screenContext, viewData, tagData, font, mesh);
}

BaseActorRendererRenderTextHook::BaseActorRendererRenderTextHook()
    : Hook("BaseActorRenderer renderText Hook", GET_SIG_ADDRESS("BaseActorRenderer::renderText")) {}

void BaseActorRendererRenderTextHook::enableHook() {
    // The last parameter was something else before
    if (address == 0 || !VersionUtils::checkAboveOrEqual(20, 40)) return;

    void* function = reinterpret_cast<void*>(Memory::offsetFromSig(address, 1));
    manualHook(function, reinterpret_cast<void*>(&renderText), reinterpret_cast<void**>(&original));
}
