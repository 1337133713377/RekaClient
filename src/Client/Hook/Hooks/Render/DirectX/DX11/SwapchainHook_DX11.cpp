#include "../DXGI/SwapchainHook.hpp"

#include <imgui/imgui_impl_dx11.h>

#include "unknwnbase.h"
using ::IUnknown;

bool SwapchainHook::initDX11() {
    if (!d3d11Device) {
        if (FAILED(swapchain->GetDevice(IID_PPV_ARGS(d3d11Device.put()))))
            return fail("The game uses a version of DirectX the client does not know");
        context = nullptr;
        d3d11Device->GetImmediateContext(context.put());
    }

    if (buffers.empty()) {
        // The first picture always is the one being drawn, whatever their number.
        BackBuffer buffer;
        winrt::com_ptr<ID3D11Texture2D> screen;
        if (FAILED(swapchain->GetBuffer(0, IID_PPV_ARGS(screen.put()))) ||
            FAILED(d3d11Device->CreateRenderTargetView(screen.get(), nullptr, buffer.rtv11.put())))
            return fail("The picture of the game is not accessible");
        buffer.resource11 = screen;
        buffers.push_back(std::move(buffer));
    }

    return initImgui || createInterface();
}

bool SwapchainHook::createBackendDX11() {
    return ImGui_ImplDX11_Init(d3d11Device.get(), context.get());
}

void SwapchainHook::renderDX11() {
    ID3D11RenderTargetView* target = buffers[frame.buffer].rtv11.get();
    context->OMSetRenderTargets(1, &target, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void SwapchainHook::releaseDX11(const bool everything, const bool onRenderThread) {
    buffers.clear();

    // DirectX destroys views when it has time, unless it is asked to do so. A resize would fail in the meantime.
    // Only the thread of the game that draws may use its context.
    if (context && onRenderThread) context->Flush();

    if (!everything) return;
    context = nullptr;
    d3d11Device = nullptr;
}
