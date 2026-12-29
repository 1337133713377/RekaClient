#pragma once

#include "MethodHook.hpp"

#include <dxgi1_6.h>

/// Notices the swapchains the game creates, in its versions with a classic window (GDK).
class CreateSwapChainForHwndHook {
public:
    static void hook(IDXGIFactory2* factory);

private:
    using Create = HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory2*, ::IUnknown*, HWND, const DXGI_SWAP_CHAIN_DESC1*,
                                               const DXGI_SWAP_CHAIN_FULLSCREEN_DESC*, IDXGIOutput*, IDXGISwapChain1**);

    static HRESULT STDMETHODCALLTYPE callback(IDXGIFactory2* factory, ::IUnknown* device, HWND window,
                                              const DXGI_SWAP_CHAIN_DESC1* description,
                                              const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreen, IDXGIOutput* output,
                                              IDXGISwapChain1** created);

    static inline Create original = nullptr;
    static inline MethodHook method{"CreateSwapChainForHwnd", reinterpret_cast<void*>(&callback),
                                    reinterpret_cast<void**>(&original)};
};
