#pragma once

#include "MethodHook.hpp"

#include <dxgi1_6.h>

/// Notices the swapchains the game creates, in its versions for the Microsoft Store (UWP).
class CreateSwapchainForCoreWindowHook {
    // CREDIT @AETOPIA

public:
    static void hook(IDXGIFactory2* factory);

private:
    using Create = HRESULT(STDMETHODCALLTYPE*)(IDXGIFactory2*, ::IUnknown*, ::IUnknown*, const DXGI_SWAP_CHAIN_DESC1*,
                                               IDXGIOutput*, IDXGISwapChain1**);

    static HRESULT STDMETHODCALLTYPE callback(IDXGIFactory2* factory, ::IUnknown* device, ::IUnknown* window,
                                              const DXGI_SWAP_CHAIN_DESC1* description, IDXGIOutput* output,
                                              IDXGISwapChain1** created);

    static inline Create original = nullptr;
    static inline MethodHook method{"CreateSwapChainForCoreWindow", reinterpret_cast<void*>(&callback),
                                    reinterpret_cast<void**>(&original)};
};
