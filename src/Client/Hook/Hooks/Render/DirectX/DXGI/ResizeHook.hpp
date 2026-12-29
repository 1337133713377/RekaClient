#pragma once

#include "../../../Hook.hpp"
#include "MethodHook.hpp"

#include <dxgi1_6.h>

/// Lets go of the picture of the game while the game resizes it: DirectX refuses as long as somebody holds it.
class ResizeHook : public Hook {
public:
    ResizeHook();

    void enableHook() override;

    /// Follows the swapchain the game has just created.
    static void attachTo(IDXGISwapChain1* created);

private:
    using ResizeBuffers = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
    using ResizeBuffers1 = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT,
                                                       const UINT*, ::IUnknown* const*);

    static HRESULT STDMETHODCALLTYPE resizeCallback(IDXGISwapChain* target, UINT count, UINT width, UINT height,
                                                    DXGI_FORMAT format, UINT flags);
    /// Used by the DirectX 12 versions of the game since 1.21.120.
    static HRESULT STDMETHODCALLTYPE resize1Callback(IDXGISwapChain3* target, UINT count, UINT width, UINT height,
                                                     DXGI_FORMAT format, UINT flags, const UINT* nodeMasks,
                                                     ::IUnknown* const* queues);

    static inline ResizeBuffers originalResize = nullptr;
    static inline ResizeBuffers1 originalResize1 = nullptr;
    static inline MethodHook resizeHook{"ResizeBuffers", reinterpret_cast<void*>(&resizeCallback),
                                        reinterpret_cast<void**>(&originalResize)};
    static inline MethodHook resize1Hook{"ResizeBuffers1", reinterpret_cast<void*>(&resize1Callback),
                                         reinterpret_cast<void**>(&originalResize1)};
};
