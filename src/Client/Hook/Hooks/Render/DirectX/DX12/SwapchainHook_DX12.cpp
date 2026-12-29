#include "../DXGI/SwapchainHook.hpp"

#include <algorithm>

#include <imgui/imgui_impl_dx12.h>

#include "unknwnbase.h"
using ::IUnknown;

#include <Client/Client.hpp>

#include "../DXGI/CommandListHook.hpp"

using namespace std::chrono_literals;

namespace {
    D3D12_RESOURCE_BARRIER transition(ID3D12Resource* resource, const D3D12_RESOURCE_STATES before,
                                      const D3D12_RESOURCE_STATES after) {
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = resource;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = before;
        barrier.Transition.StateAfter = after;
        return barrier;
    }
}

bool SwapchainHook::initDX12() {
    if (!d3d12Device5 && FAILED(swapchain->GetDevice(IID_PPV_ARGS(d3d12Device5.put()))))
        return fail("The graphics driver is too old for the client");

    if (!queue) {
        static int attempts = 0;
        // The game gives its queue when it creates the swapchain. When the client starts later, the queue has to be
        // recognised among those in use, first by the thread that draws, then by any thread.
        if (announcedQueue) queue = announcedQueue;
        else queue = CommandListHook::findQueue(d3d12Device5.get(), ++attempts > 8);
        if (!queue) return fail("The command queue of the game has not been seen yet");

        attempts = 0;
        CommandListHook::watch(false);
    }

    return createDeviceObjects() && collectBuffers() && (initImgui || createInterface());
}

bool SwapchainHook::createDeviceObjects() {
    if (commandList) return true;

    d3d12DescriptorHeapImGuiRender = nullptr;
    D3D12_DESCRIPTOR_HEAP_DESC textures{};
    textures.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    textures.NumDescriptors = TOTAL_CONSOLIDATED_DESCRIPTORS;
    textures.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(d3d12Device5->CreateDescriptorHeap(&textures, IID_PPV_ARGS(d3d12DescriptorHeapImGuiRender.put()))))
        return fail("DirectX 12 refused the table of textures");

    fence = nullptr;
    fenceValue = 0;
    if (FAILED(d3d12Device5->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.put()))))
        return fail("DirectX 12 refused the fence");
    if (!fenceEvent) fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!fenceEvent) return fail("Windows refused an event");

    for (auto& slot : commandSlots) {
        slot = {};
        if (FAILED(d3d12Device5->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                        IID_PPV_ARGS(slot.allocator.put()))))
            return fail("DirectX 12 refused a command allocator");
    }

    frameNumber = 0;
    if (FAILED(d3d12Device5->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandSlots[0].allocator.get(),
                                               nullptr, IID_PPV_ARGS(commandList.put()))))
        return fail("DirectX 12 refused the command list");
    commandList->Close(); // It is created open
    return true;
}

bool SwapchainHook::collectBuffers() {
    if (!buffers.empty()) return true;

    rtvHeap = nullptr;
    D3D12_DESCRIPTOR_HEAP_DESC targets{};
    targets.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    targets.NumDescriptors = description.BufferCount;
    if (FAILED(d3d12Device5->CreateDescriptorHeap(&targets, IID_PPV_ARGS(rtvHeap.put()))))
        return fail("DirectX 12 refused the table of pictures");

    const UINT step = d3d12Device5->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap->GetCPUDescriptorHandleForHeapStart();

    std::vector<BackBuffer> collected(description.BufferCount);
    for (UINT i = 0; i < description.BufferCount; ++i) {
        BackBuffer& buffer = collected[i];
        if (FAILED(swapchain->GetBuffer(i, IID_PPV_ARGS(buffer.resource12.put()))))
            return fail("The picture of the game is not accessible");

        buffer.rtv12 = handle;
        d3d12Device5->CreateRenderTargetView(buffer.resource12.get(), nullptr, handle);
        handle.ptr += step;
    }
    buffers = std::move(collected);
    return true;
}

bool SwapchainHook::createBackendDX12() {
    ImGui_ImplDX12_InitInfo info;
    info.Device = d3d12Device5.get();
    info.CommandQueue = queue.get();
    info.NumFramesInFlight = framesInFlight;
    info.RTVFormat = description.Format;
    info.DSVFormat = DXGI_FORMAT_UNKNOWN;
    info.SrvDescriptorHeap = d3d12DescriptorHeapImGuiRender.get();
    info.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* self, D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle,
                                   D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle) {
        *cpuHandle = self->SrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart(); // Place reserved for the font
        *gpuHandle = self->SrvDescriptorHeap->GetGPUDescriptorHandleForHeapStart();
    };
    info.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE) {};
    return ImGui_ImplDX12_Init(&info);
}

void SwapchainHook::renderDX12() {
    ImDrawData* drawData = ImGui::GetDrawData();
    // ImGui has its own ring of buffers, which advances at each call: it has to stay in step with ours.
    if (!drawData || drawData->TotalVtxCount == 0 || drawData->DisplaySize.x <= 0 || drawData->DisplaySize.y <= 0)
        return;

    // The graphics card is rarely that late: with a single slot, the processor would wait for it at each frame.
    CommandSlot& slot = commandSlots[frameNumber % framesInFlight];
    if (!waitForFence(slot.fenceValue, 1s)) return;
    if (FAILED(slot.allocator->Reset()) || FAILED(commandList->Reset(slot.allocator.get(), nullptr))) return;

    const BackBuffer& buffer = buffers[frame.buffer];
    const auto begin =
        transition(buffer.resource12.get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &begin);
    commandList->OMSetRenderTargets(1, &buffer.rtv12, FALSE, nullptr);

    ID3D12DescriptorHeap* heaps[] = {d3d12DescriptorHeapImGuiRender.get()};
    commandList->SetDescriptorHeaps(1, heaps);
    ImGui_ImplDX12_RenderDrawData(drawData, commandList.get());

    const auto end =
        transition(buffer.resource12.get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &end);
    ++frameNumber;
    if (FAILED(commandList->Close())) return;

    ID3D12CommandList* lists[] = {commandList.get()};
    queue->ExecuteCommandLists(1, lists);
    if (SUCCEEDED(queue->Signal(fence.get(), fenceValue + 1))) slot.fenceValue = ++fenceValue;
}

bool SwapchainHook::startDirect3D11On12() {
    d3d11Device = nullptr;
    context = nullptr;
    ::IUnknown* queues[] = {queue.get()};
    if (FAILED(D3D11On12CreateDevice(d3d12Device5.get(), D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, queues, 1, 0,
                                     d3d11Device.put(), context.put(), nullptr)))
        return false;

    d3d11On12Device = d3d11Device.try_as<ID3D11On12Device>();
    return d3d11On12Device != nullptr;
}

bool SwapchainHook::acquireDirect3D11On12() {
    if (!d3d11On12Device && !startDirect3D11On12()) return false;

    BackBuffer& buffer = buffers[frame.buffer];
    if (!buffer.rtv11) {
        D3D11_RESOURCE_FLAGS flags{};
        flags.BindFlags = D3D11_BIND_RENDER_TARGET;
        buffer.resource11 = nullptr;
        if (FAILED(d3d11On12Device->CreateWrappedResource(buffer.resource12.get(), &flags, D3D12_RESOURCE_STATE_PRESENT,
                                                          D3D12_RESOURCE_STATE_PRESENT,
                                                          IID_PPV_ARGS(buffer.resource11.put()))) ||
            FAILED(d3d11Device->CreateRenderTargetView(buffer.resource11.get(), nullptr, buffer.rtv11.put())))
            return false;
    }

    ID3D11Resource* resource = buffer.resource11.get();
    d3d11On12Device->AcquireWrappedResources(&resource, 1);
    return true;
}

void SwapchainHook::releaseDirect3D11On12() {
    context->OMSetRenderTargets(0, nullptr, nullptr);
    ID3D11Resource* resource = buffers[frame.buffer].resource11.get();
    d3d11On12Device->ReleaseWrappedResources(&resource, 1);
    context->Flush(); // Sends these commands to the queue of the game now, before those of ImGui
}

void SwapchainHook::releaseDX12(const bool everything) {
    // The layer goes with the pictures: whatever it kept for later would prevent the game from resizing them.
    if (context) context->ClearState();
    buffers.clear();
    if (context) context->Flush();
    d3d11On12Device = nullptr;
    context = nullptr;
    d3d11Device = nullptr;
    rtvHeap = nullptr;
    if (!everything) return;

    commandList = nullptr;
    for (auto& slot : commandSlots) slot = {};
    fence = nullptr;
    d3d12DescriptorHeapImGuiRender = nullptr;
    queue = nullptr;
    d3d12Device5 = nullptr;
    if (!Client::disable) CommandListHook::watch(true);
}

bool SwapchainHook::isCurrentQueue(::IUnknown* other) {
    winrt::com_ptr<ID3D12CommandQueue> otherQueue;
    return other && SUCCEEDED(other->QueryInterface(IID_PPV_ARGS(otherQueue.put()))) && otherQueue == queue;
}

void SwapchainHook::waitForGpu() {
    if (!isDX12 || !queue || !fence) return;
    if (SUCCEEDED(queue->Signal(fence.get(), fenceValue + 1))) waitForFence(++fenceValue, 2s);
}

bool SwapchainHook::waitForFence(const UINT64 value, const std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (fence->GetCompletedValue() < value) {
        const auto left = std::chrono::ceil<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        if (left <= 0ms || FAILED(fence->SetEventOnCompletion(value, fenceEvent))) return false;
        WaitForSingleObject(fenceEvent, static_cast<DWORD>(left.count()));
    }
    return true;
}

bool SwapchainHook::AllocateImageDescriptor(const UINT imageId, D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle,
                                            D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle) {
    constexpr UINT firstImage = 100;
    if (!cpuHandle || !gpuHandle || !d3d12Device5 || !d3d12DescriptorHeapImGuiRender) return false;
    if (imageId < firstImage || imageId - firstImage >= MAX_IMAGE_DESCRIPTORS) return false;

    const SIZE_T step = d3d12Device5->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    const SIZE_T offset = (IMGUI_FONT_DESCRIPTORS + imageId - firstImage) * step;
    cpuHandle->ptr = d3d12DescriptorHeapImGuiRender->GetCPUDescriptorHandleForHeapStart().ptr + offset;
    gpuHandle->ptr = d3d12DescriptorHeapImGuiRender->GetGPUDescriptorHandleForHeapStart().ptr + offset;
    return true;
}
