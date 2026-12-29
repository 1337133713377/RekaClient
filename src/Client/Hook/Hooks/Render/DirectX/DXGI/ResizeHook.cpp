#include "ResizeHook.hpp"

#include "unknwnbase.h"
using ::IUnknown;

#include <Client/Module/Modules/GuiScale/GuiScale.hpp>

#include "SwapchainHook.hpp"

namespace {
    // Positions in the interface of the swapchain
    constexpr size_t resizeBuffersIndex = 13;
    constexpr size_t resizeBuffers1Index = 39;
}

ResizeHook::ResizeHook() : Hook("ResizeBuffers", 0) {}

void ResizeHook::enableHook() {
    resizeHook.attach(MethodHook::swapchainMethod(resizeBuffersIndex));
    resize1Hook.attach(MethodHook::swapchainMethod(resizeBuffers1Index));
}

void ResizeHook::attachTo(IDXGISwapChain1* created) {
    resizeHook.attach(MethodHook::methodOf(created, resizeBuffersIndex));

    winrt::com_ptr<IDXGISwapChain3> recent;
    if (SUCCEEDED(created->QueryInterface(IID_PPV_ARGS(recent.put()))))
        resize1Hook.attach(MethodHook::methodOf(recent.get(), resizeBuffers1Index));
}

HRESULT STDMETHODCALLTYPE ResizeHook::resizeCallback(IDXGISwapChain* target, const UINT count, const UINT width,
                                                     const UINT height, const DXGI_FORMAT format, const UINT flags) {
    if (!SwapchainHook::isGameSwapchain(target)) return originalResize(target, count, width, height, format, flags);

    const SwapchainHook::Pause pause(SwapchainHook::Pause::Screen);
    GuiScale::fixResize = true;
    return originalResize(target, count, width, height, format, flags);
}

HRESULT STDMETHODCALLTYPE ResizeHook::resize1Callback(IDXGISwapChain3* target, const UINT count, const UINT width,
                                                      const UINT height, const DXGI_FORMAT format, const UINT flags,
                                                      const UINT* nodeMasks, ::IUnknown* const* queues) {
    if (!SwapchainHook::isGameSwapchain(target))
        return originalResize1(target, count, width, height, format, flags, nodeMasks, queues);

    // The game may give another command queue at the same time.
    ::IUnknown* queue = queues ? queues[0] : nullptr;
    const bool queueChanges = queue && !SwapchainHook::isCurrentQueue(queue);

    const SwapchainHook::Pause pause(queueChanges ? SwapchainHook::Pause::Everything : SwapchainHook::Pause::Screen);
    if (queueChanges) SwapchainHook::rememberQueue(queue);
    GuiScale::fixResize = true;
    return originalResize1(target, count, width, height, format, flags, nodeMasks, queues);
}
