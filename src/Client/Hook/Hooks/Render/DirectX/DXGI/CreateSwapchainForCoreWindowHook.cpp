#include "CreateSwapchainForCoreWindowHook.hpp"

#include "unknwnbase.h"
using ::IUnknown;

#include "SwapchainHook.hpp"

void CreateSwapchainForCoreWindowHook::hook(IDXGIFactory2* factory) {
    constexpr size_t createSwapChainForCoreWindowIndex = 16;
    method.attach(MethodHook::methodOf(factory, createSwapChainForCoreWindowIndex));
}

HRESULT STDMETHODCALLTYPE CreateSwapchainForCoreWindowHook::callback(IDXGIFactory2* factory, ::IUnknown* device,
                                                                     ::IUnknown* window,
                                                                     const DXGI_SWAP_CHAIN_DESC1* description,
                                                                     IDXGIOutput* output, IDXGISwapChain1** created) {
    return SwapchainHook::aroundCreation(
        device, created, [&] { return original(factory, device, window, description, output, created); });
}
