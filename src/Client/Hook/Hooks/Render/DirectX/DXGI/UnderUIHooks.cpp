#include "UnderUIHooks.hpp"

#include "unknwnbase.h"
using ::IUnknown;

#include <Client/Module/Modules/DepthOfField/DepthOfFieldHelper.hpp>
#include <Utils/Memory/Game/SignatureAndOffsetManager.hpp>

#include "SwapchainHook.hpp"

void UnderUIHooks::attachTo(ID3D11DeviceContext* context) {
    constexpr size_t clearDepthStencilViewIndex = 53;
    clearDepthHook.attach(MethodHook::methodOf(context, clearDepthStencilViewIndex));

    static const auto submit = reinterpret_cast<void*>(GET_SIG_ADDRESS("bgfx::rendercontextd3d11::submit"));
    submitHook.attach(submit);
}

ID3D11Texture2D* UnderUIHooks::multisampledScreen() {
    return gameRenderer ? gameRenderer->m_msaart : nullptr;
}

void __fastcall UnderUIHooks::submitCallback(bgfx::d3d11::RendererContextD3D11* renderer, void* a2, void* a3,
                                             void* a4) {
    gameRenderer = renderer;
    originalSubmit(renderer, a2, a3, a4);
}

void STDMETHODCALLTYPE UnderUIHooks::clearDepthCallback(ID3D11DeviceContext* context, ID3D11DepthStencilView* view,
                                                        const UINT flags, const FLOAT depth, const UINT8 stencil) {
    if (flags == D3D11_CLEAR_DEPTH && view && SwapchainHook::isDrawnWith(context) &&
        eventMgr.hasListeners<RenderUnderUIEvent>()) {
        SwapchainHook::drawInsideFrame([&] {
            DepthOfFieldHelper::captureDepth(view);
            auto event = makeEvent<RenderUnderUIEvent>();
            eventMgr.trigger(event);
        });
    }

    originalClearDepth(context, view, flags, depth, stencil);
}
