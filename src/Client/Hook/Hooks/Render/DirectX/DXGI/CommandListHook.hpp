#pragma once

#include "../../../Hook.hpp"

#include <atomic>
#include <mutex>
#include <vector>

#include <d3d12.h>
#include <winrt/base.h>

/// Finds the command queue the game draws with, which DirectX 12 offers no way to ask for.
class CommandListHook : public Hook {
public:
    CommandListHook();

    void enableHook() override;

    /// Starts or stops the observation. It costs a little at each submission, so it only runs while a queue is needed.
    static void watch(bool enabled);

    /// Returns a queue of this device, or nullptr when none was seen yet.
    /// The queue used by the calling thread comes first: the game submits its last commands and presents the picture
    /// from the same thread. The queues of the other threads are only considered with anyThread.
    static winrt::com_ptr<ID3D12CommandQueue> findQueue(ID3D12Device* device, bool anyThread);

private:
    using ExecuteCommandLists = void(STDMETHODCALLTYPE*)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);

    /// The last queue a thread submitted commands to.
    struct SeenQueue {
        DWORD thread;
        winrt::com_ptr<ID3D12CommandQueue> queue;
    };

    static void STDMETHODCALLTYPE executeCallback(ID3D12CommandQueue* queue, UINT count, ID3D12CommandList* const* lists);
    static void remember(ID3D12CommandQueue* queue);

    static inline ExecuteCommandLists original = nullptr;
    static inline std::atomic<bool> watching{true};
    static inline std::atomic<unsigned> round{1}; // Changes each time the observation starts
    static inline std::mutex seenMutex;
    static inline std::vector<SeenQueue> seenQueues;
};
