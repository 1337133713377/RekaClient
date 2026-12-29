#pragma once

#include "MethodHook.hpp"

#include <d3d11.h>

#include <SDK/Client/Render/bgfx/d3d11/RendererContext.hpp>

/// Lets modules draw between the world and the interface of the game, through RenderUnderUIEvent. DirectX 11 only.
///
/// Once the world is drawn, the game clears its depth buffer to draw its interface: that is the moment.
class UnderUIHooks {
public:
    /// Starts watching the context of the game. Cheap when it is already the case.
    static void attachTo(ID3D11DeviceContext* context);

    /// The multisampled texture the game is drawing in, or nullptr when it draws directly on the screen.
    [[nodiscard]] static ID3D11Texture2D* multisampledScreen();

private:
    using ClearDepth = void(STDMETHODCALLTYPE*)(ID3D11DeviceContext*, ID3D11DepthStencilView*, UINT, FLOAT, UINT8);
    using Submit = void(__fastcall*)(bgfx::d3d11::RendererContextD3D11*, void*, void*, void*);

    static void STDMETHODCALLTYPE clearDepthCallback(ID3D11DeviceContext* context, ID3D11DepthStencilView* view,
                                                     UINT flags, FLOAT depth, UINT8 stencil);
    static void __fastcall submitCallback(bgfx::d3d11::RendererContextD3D11* renderer, void* a2, void* a3, void* a4);

    static inline ClearDepth originalClearDepth = nullptr;
    static inline Submit originalSubmit = nullptr;
    static inline MethodHook clearDepthHook{"ClearDepthStencilView", reinterpret_cast<void*>(&clearDepthCallback),
                                            reinterpret_cast<void**>(&originalClearDepth)};
    static inline MethodHook submitHook{"RendererContextD3D11::submit", reinterpret_cast<void*>(&submitCallback),
                                        reinterpret_cast<void**>(&originalSubmit)};

    /// The renderer of the game, known from its first frame on.
    static inline bgfx::d3d11::RendererContextD3D11* gameRenderer = nullptr;
};
