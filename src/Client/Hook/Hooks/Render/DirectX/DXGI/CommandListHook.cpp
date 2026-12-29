#include "CommandListHook.hpp"

#include <algorithm>

#include <kiero/kiero.h>

#include "unknwnbase.h"
using ::IUnknown;

namespace {
    /// Position of ID3D12CommandQueue::ExecuteCommandLists in the methods found by kiero.
    constexpr size_t executeCommandListsIndex = 54;

    /// Two pointers to the same COM object may differ, except for their IUnknown.
    winrt::com_ptr<::IUnknown> comIdentity(::IUnknown* object) {
        winrt::com_ptr<::IUnknown> identity;
        if (object) object->QueryInterface(IID_PPV_ARGS(identity.put()));
        return identity;
    }
}

CommandListHook::CommandListHook() : Hook("ExecuteCommandLists", 0) {}

void CommandListHook::enableHook() {
    if (kiero::getRenderType() != kiero::RenderType::D3D12) return;

    const auto* methods = kiero::getMethodsTable();
    if (!methods) return;

    this->manualHook(reinterpret_cast<void*>(methods[executeCommandListsIndex]),
                     reinterpret_cast<void*>(&executeCallback), reinterpret_cast<void**>(&original));
}

void CommandListHook::watch(const bool enabled) {
    if (enabled) {
        ++round;
        watching = true;
        return;
    }

    watching = false;
    const std::lock_guard lock(seenMutex);
    seenQueues.clear();
}

winrt::com_ptr<ID3D12CommandQueue> CommandListHook::findQueue(ID3D12Device* device, const bool anyThread) {
    const auto wanted = comIdentity(device);
    winrt::com_ptr<ID3D12CommandQueue> candidate;

    const std::lock_guard lock(seenMutex);
    for (const auto& seen : seenQueues) {
        winrt::com_ptr<ID3D12Device> owner;
        if (FAILED(seen.queue->GetDevice(IID_PPV_ARGS(owner.put())))) continue;
        if (comIdentity(owner.get()) != wanted) continue;

        if (seen.thread == GetCurrentThreadId()) return seen.queue;
        if (anyThread) candidate = seen.queue;
    }
    return candidate;
}

void STDMETHODCALLTYPE CommandListHook::executeCallback(ID3D12CommandQueue* queue, const UINT count,
                                                        ID3D12CommandList* const* lists) {
    if (watching.load(std::memory_order_relaxed)) remember(queue);
    original(queue, count, lists);
}

void CommandListHook::remember(ID3D12CommandQueue* queue) {
    // Only compared, never used: the queue may be gone by the next call.
    thread_local const void* lastQueue = nullptr;
    thread_local unsigned lastRound = 0;

    const unsigned currentRound = round.load(std::memory_order_relaxed);
    if (!queue || (queue == lastQueue && currentRound == lastRound)) return;
    lastQueue = queue;
    lastRound = currentRound;

    if (queue->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT) return;

    const std::lock_guard lock(seenMutex);
    if (!watching) return; // Stopped in the meantime: nobody would release the queue

    const DWORD thread = GetCurrentThreadId();
    auto seen = std::ranges::find(seenQueues, thread, &SeenQueue::thread);
    if (seen == seenQueues.end()) seen = seenQueues.insert(seenQueues.end(), SeenQueue{thread, nullptr});
    seen->queue.copy_from(queue);
}
