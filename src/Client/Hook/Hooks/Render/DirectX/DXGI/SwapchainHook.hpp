#pragma once

#include "../../../Hook.hpp"
#include "MethodHook.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <queue>
#include <string>
#include <utility>
#include <vector>

#include <dxgi1_6.h>
#include <d2d1_3.h>
#include <d3d11_1.h>
#include <d3d11on12.h>
#include <d3d12.h>
#include <winrt/base.h>

#include <imgui/imgui.h>

#include <SDK/Client/Render/FrameTransform.hpp>

/// A copy of the picture on screen that shaders can read. See SwapchainHook::copyScreen().
struct ScreenCopy {
    winrt::com_ptr<ID3D11Texture2D> texture;
    winrt::com_ptr<ID3D11ShaderResourceView> view;

    void reset() {
        view = nullptr;
        texture = nullptr;
    }
};

/// Draws the client over the picture of the game, with DirectX 11 and DirectX 12.
///
/// The interface goes through ImGui, which draws directly with the DirectX version of the game. The effects that need to
/// read the screen (blur, colours...) use Direct3D 11 and Direct2D. With DirectX 12 those are a translation layer that
/// costs time, so they only start in the frames where something asks for them: see useDirect3D11() and useDirect2D().
///
/// Everything runs on the thread that presents the picture, under one lock. The lock is never held while a function of
/// the game or of DirectX is waiting for us, and a frame is skipped rather than waited for.
class SwapchainHook : public Hook {
public:
    SwapchainHook();

    void enableHook() override;

    // --- State ------------------------------------------------------------------------------------------------------

    static inline std::atomic<bool> init{false};      ///< The client is ready to draw
    static inline std::atomic<bool> initImgui{false}; ///< ImGui exists. Input goes through feedImGui()
    static inline bool isDX12 = false;
    static inline std::atomic<int> backgroundFps{0};  ///< No more than this while another window is in front. 0 for no limit
    static inline IDXGISwapChain3* swapchain = nullptr; ///< Belongs to the game, no reference is held

    /// The device of the game with DirectX 11. With DirectX 12, a layer that only exists after useDirect3D11().
    static inline winrt::com_ptr<ID3D11Device> d3d11Device;
    static inline winrt::com_ptr<ID3D11DeviceContext> context;

    static inline winrt::com_ptr<ID3D12Device5> d3d12Device5;
    static inline winrt::com_ptr<ID3D12CommandQueue> queue;

    // --- Drawing effects, only while the client draws a frame -------------------------------------------------------

    /// Makes d3d11Device, context and renderTarget() usable until the end of the frame.
    static bool useDirect3D11();

    /// Makes D2D::context usable until the end of the frame. It draws on the screen.
    static bool useDirect2D();

    /// The screen, as a Direct2D picture. Needs useDirect2D().
    static ID2D1Bitmap1* screenBitmap();

    /// The screen, as a Direct3D 11 target. Needs useDirect3D11().
    static ID3D11RenderTargetView* renderTarget();

    /// Copies the screen as it is now, with everything drawn so far except ImGui, which comes last.
    /// The texture is created or resized when needed. The picture of the game can come from a multisampled texture.
    static bool copyScreen(ScreenCopy& copy, ID3D11Texture2D* multisampled = nullptr);

    /// Submits what Direct2D and Direct3D 11 have drawn. The next call to use...() starts them again.
    static void finishDirect3D11();

    /// Waits until the graphics card has finished everything sent so far, at most two seconds.
    static void waitForGpu();

    /// Runs draw() between two frames of the game, with the state of its Direct3D 11 context saved and restored.
    /// Does nothing when the client cannot draw at that moment. DirectX 11 only.
    template <typename Draw>
    static void drawInsideFrame(Draw&& draw);

    // --- Input ------------------------------------------------------------------------------------------------------

    /// Gives input to ImGui from any thread. Does nothing while ImGui does not exist.
    template <typename Feed>
    static void feedImGui(Feed&& feed) {
        if (!initImgui || broken) return;
        const std::unique_lock lock(imguiInputMutex, std::chrono::milliseconds(50));
        if (!lock || !initImgui || !ImGui::GetCurrentContext()) return;
        feed(ImGui::GetIO());
    }

    // --- Texture descriptors, DirectX 12 only -----------------------------------------------------------------------
    // One table shared by everybody, because only one can be active: [font of ImGui][images][heads of the players]

    static constexpr UINT IMGUI_FONT_DESCRIPTORS = 1;
    static constexpr UINT MAX_IMAGE_DESCRIPTORS = 300;
    static constexpr UINT MAX_PLAYERHEAD_DESCRIPTORS = 2000; // Same value as TabList::MAX_PLAYERHEAD_DESCRIPTORS
    static constexpr UINT TOTAL_CONSOLIDATED_DESCRIPTORS =
        IMGUI_FONT_DESCRIPTORS + MAX_IMAGE_DESCRIPTORS + MAX_PLAYERHEAD_DESCRIPTORS;

    static inline winrt::com_ptr<ID3D12DescriptorHeap> d3d12DescriptorHeapImGuiRender;

    /// Gives the place of an image in the table. Images are numbered from 100.
    static bool AllocateImageDescriptor(UINT imageId, D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle,
                                        D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle);

    // --- Camera -----------------------------------------------------------------------------------------------------

    /// Cameras of the frames the game has prepared but not shown yet. Read into MC::Transform when they are shown.
    static inline std::mutex frameTransformsMtx;
    static inline std::queue<FrameTransform> FrameTransforms;

    // --- Life of the swapchain --------------------------------------------------------------------------------------

    /// Stops the drawing and lets go of the game's picture for as long as it exists.
    /// Needed around everything that resizes or replaces the swapchain, which fails while somebody holds a reference.
    class Pause {
    public:
        enum Scope { Screen, Everything };

        explicit Pause(Scope scope);
        ~Pause();

        Pause(const Pause&) = delete;
        Pause& operator=(const Pause&) = delete;
    };

    [[nodiscard]] static bool isGameWindow(HWND window);

    /// True for the Direct3D 11 context of the game.
    [[nodiscard]] static bool isDrawnWith(const ID3D11DeviceContext* other) {
        return !isDX12 && other && other == context.get();
    }

    /// True for the swapchain the client draws on.
    [[nodiscard]] static bool isGameSwapchain(const IDXGISwapChain* target) { return target && target == adopted; }

    /// Wraps the creation of a swapchain for the game's window.
    /// With DirectX 12 the "device" the game gives is the queue that will present the picture.
    template <typename Create>
    static HRESULT aroundCreation(::IUnknown* device, IDXGISwapChain1** created, Create&& create) {
        const Pause pause(Pause::Everything);
        rememberQueue(device);
        const HRESULT result = create();
        if (SUCCEEDED(result) && created && *created) attachTo(*created);
        return result;
    }

    [[nodiscard]] static bool isCurrentQueue(::IUnknown* other);

    /// Remembers the queue the game announced for its swapchain.
    static void rememberQueue(::IUnknown* queueOrDevice);

    /// Releases everything before the client is unloaded. The hooks must still be active and Client::disable set.
    static void shutdown();

private:
    using PresentFunction = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
    using Present1Function = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);

    /// One picture of the swapchain. With DirectX 11 there is only one, which always is the current one.
    struct BackBuffer {
        winrt::com_ptr<ID3D12Resource> resource12;
        D3D12_CPU_DESCRIPTOR_HANDLE rtv12{};
        winrt::com_ptr<ID3D11Resource> resource11; ///< The picture itself, or its translation with DirectX 12
        winrt::com_ptr<ID3D11RenderTargetView> rtv11;
        winrt::com_ptr<ID2D1Bitmap1> bitmap;
    };

    /// Commands of one frame. They can only be reused once the graphics card has executed them.
    struct CommandSlot {
        winrt::com_ptr<ID3D12CommandAllocator> allocator;
        UINT64 fenceValue = 0;
    };

    /// Frames the processor may prepare while the graphics card is still busy with the previous ones.
    static constexpr UINT framesInFlight = 4;

    /// What is in use in the frame being drawn.
    struct FrameState {
        bool active = false;
        size_t buffer = 0;
        bool direct3D11 = false;
        bool direct2D = false;
    };

    // Hooks
    static HRESULT STDMETHODCALLTYPE presentCallback(IDXGISwapChain* target, UINT syncInterval, UINT flags);
    static HRESULT STDMETHODCALLTYPE present1Callback(IDXGISwapChain1* target, UINT syncInterval, UINT flags,
                                                      const DXGI_PRESENT_PARAMETERS* parameters);
    template <typename Present>
    static HRESULT aroundPresent(IDXGISwapChain* target, UINT syncInterval, UINT flags, Present&& present);
    static void restInBackground();
    static void attachTo(IDXGISwapChain1* created);
    static bool refuseIncompatibleOverlays();

    // One frame
    static bool draw(IDXGISwapChain* target); ///< Returns true when the picture belongs to the game
    static void drawFrame();
    static void measureFps();
    static void detectScreen();
    static void updateFonts();
    static void updateCamera();
    static void welcome();

    // Preparation and release
    static bool prepare(IDXGISwapChain* target);
    static bool adopt(IDXGISwapChain* target);
    static bool fail(const std::string& reason);
    static void release(bool everything, bool onRenderThread = true);
    static void describeAdapter();
    static bool createInterface();
    static void destroyInterface();
    static bool startDirect2D();
    static bool createScreenBitmap(BackBuffer& buffer);
    static void releaseDirect2D();

    // Better Frames: makes the game believe its DirectX 12 device is lost, so that it goes on with DirectX 11
    static void removeDevice();
    static bool isRemoved(IDXGISwapChain* target);

    // DirectX 11, in SwapchainHook_DX11.cpp
    static bool initDX11();
    static bool createBackendDX11();
    static void renderDX11();
    static void releaseDX11(bool everything, bool onRenderThread);

    // DirectX 12, in SwapchainHook_DX12.cpp
    static bool initDX12();
    static bool createDeviceObjects();
    static bool collectBuffers();
    static bool createBackendDX12();
    static bool startDirect3D11On12();
    static bool acquireDirect3D11On12();
    static void releaseDirect3D11On12();
    static void renderDX12();
    static void releaseDX12(bool everything);
    static bool waitForFence(UINT64 value, std::chrono::milliseconds timeout);

    static inline PresentFunction originalPresent = nullptr;
    static inline Present1Function originalPresent1 = nullptr;
    static inline MethodHook presentHook{"Present", reinterpret_cast<void*>(&presentCallback),
                                         reinterpret_cast<void**>(&originalPresent)};
    static inline MethodHook present1Hook{"Present1", reinterpret_cast<void*>(&present1Callback),
                                          reinterpret_cast<void**>(&originalPresent1)};

    static inline std::recursive_timed_mutex renderMutex; ///< Protects everything below
    static inline std::recursive_timed_mutex imguiInputMutex; ///< Protects ImGui from the threads that give it input
    static inline std::atomic<int> pauses{0};
    static inline std::atomic<bool> broken{false};  ///< A memory fault happened: nothing is drawn any more
    static inline std::atomic<bool> released{true}; ///< Nothing is held

    static inline FrameState frame;
    static inline IDXGISwapChain* adopted = nullptr;
    static inline IDXGISwapChain* refused = nullptr; ///< Last foreign swapchain seen
    static inline IDXGISwapChain* removed = nullptr; ///< Swapchain whose device was removed on purpose
    static inline DXGI_SWAP_CHAIN_DESC1 description{};
    static inline HWND gameWindow = nullptr;
    static inline bool tearingWorks = true;
    static inline std::chrono::steady_clock::time_point nextAttempt;
    static inline std::string lastFailure;
    static inline std::string adapterAdvice; ///< Shown once when the game does not use the fastest graphics card

    static inline std::vector<BackBuffer> buffers;

    static inline winrt::com_ptr<ID2D1Device> d2dDevice;
    static inline bool direct3D11Failed = false;
    static inline bool direct2DFailed = false;
    static inline int direct2DErrors = 0;

    static inline winrt::com_ptr<ID3D12CommandQueue> announcedQueue; ///< Given by the game when it created the swapchain
    static inline winrt::com_ptr<ID3D11On12Device> d3d11On12Device;
    static inline winrt::com_ptr<ID3D12DescriptorHeap> rtvHeap;
    static inline winrt::com_ptr<ID3D12GraphicsCommandList> commandList;
    static inline std::array<CommandSlot, framesInFlight> commandSlots;
    static inline UINT64 frameNumber = 0;
    static inline winrt::com_ptr<ID3D12Fence> fence;
    static inline UINT64 fenceValue = 0;
    static inline HANDLE fenceEvent = nullptr;

    /// Marks the frame as active until the end of the scope.
    class ActiveFrame {
    public:
        explicit ActiveFrame(size_t buffer) { frame = {true, buffer, false, false}; }
        ~ActiveFrame() {
            finishDirect3D11();
            frame = {};
        }

        ActiveFrame(const ActiveFrame&) = delete;
        ActiveFrame& operator=(const ActiveFrame&) = delete;
    };

    /// Gives the client its own Direct3D 11 state, and gives the game its state back at the end of the scope.
    class SavedState {
    public:
        SavedState();
        ~SavedState();

        SavedState(const SavedState&) = delete;
        SavedState& operator=(const SavedState&) = delete;

    private:
        winrt::com_ptr<ID3D11DeviceContext1> context1;
        winrt::com_ptr<ID3DDeviceContextState> gameState;

        // Without Direct3D 11.1 only the targets are kept
        std::array<ID3D11RenderTargetView*, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT> targets{};
        ID3D11DepthStencilView* depth = nullptr;
    };

    static inline winrt::com_ptr<ID3DDeviceContextState> ownState;
};

template <typename Draw>
void SwapchainHook::drawInsideFrame(Draw&& draw) {
    if (isDX12 || broken || pauses > 0 || !init || frame.active) return;

    const std::unique_lock lock(renderMutex, std::try_to_lock);
    if (!lock || pauses > 0 || !init || frame.active) return;

    const SavedState saved;
    const ActiveFrame active(0);
    draw();
}
