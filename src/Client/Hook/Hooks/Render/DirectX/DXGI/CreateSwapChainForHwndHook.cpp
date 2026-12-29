#include "CreateSwapChainForHwndHook.hpp"

#include "unknwnbase.h"
using ::IUnknown;

#include "SwapchainHook.hpp"

void CreateSwapChainForHwndHook::hook(IDXGIFactory2* factory) {
    constexpr size_t createSwapChainForHwndIndex = 15;
    method.attach(MethodHook::methodOf(factory, createSwapChainForHwndIndex));
}

HRESULT STDMETHODCALLTYPE CreateSwapChainForHwndHook::callback(IDXGIFactory2* factory, ::IUnknown* device,
                                                               const HWND window,
                                                               const DXGI_SWAP_CHAIN_DESC1* description,
                                                               const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreen,
                                                               IDXGIOutput* output, IDXGISwapChain1** created) {
    const auto create = [&] { return original(factory, device, window, description, fullscreen, output, created); };

    // Overlays and web views have swapchains of their own.
    if (!SwapchainHook::isGameWindow(window)) return create();
    return SwapchainHook::aroundCreation(device, created, create);
}
