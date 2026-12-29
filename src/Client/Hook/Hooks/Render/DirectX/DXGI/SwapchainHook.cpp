#include "SwapchainHook.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <optional>
#include <thread>
#include <type_traits>

#include <imgui/imgui_impl_dx11.h>
#include <imgui/imgui_impl_dx12.h>
#include <imgui/imgui_impl_win32.h>
#include <imgui/imgui_internal.h>

#include "unknwnbase.h"
using ::IUnknown;

#include <Client/Client.hpp>
#include <Client/GUI/D2D.hpp>
#include <Client/GUI/Engine/Effects/Blur.hpp>
#include <Client/GUI/Engine/Effects/ScreenShader.hpp>
#include <Client/GUI/Engine/Engine.hpp>
#include <Client/Module/Manager.hpp>
#include <Client/Module/Modules/ClickGUI/ClickGUI.hpp>
#include <Client/Module/Modules/DepthOfField/DepthOfFieldHelper.hpp>
#include <Client/Module/Modules/MotionBlur/MotionBlur.hpp>
#include <Client/Module/Modules/TabList/TabList.hpp>
#include <Utils/GameSupport.hpp>
#include <Utils/SehGuard.hpp>

#include "CreateSwapChainForHwndHook.hpp"
#include "CreateSwapchainForCoreWindowHook.hpp"
#include "ResizeHook.hpp"
#include "UnderUIHooks.hpp"

using namespace std::chrono_literals;

namespace {
    // Positions in the interface of the swapchain
    constexpr size_t presentIndex = 8;
    constexpr size_t present1Index = 22;

    /// True while this thread is showing a picture. Some drivers and overlays implement one Present with the other.
    thread_local bool presenting = false;

    struct PresentScope {
        PresentScope() { presenting = true; }
        ~PresentScope() { presenting = false; }
    };

    /// Runs the function and survives a memory fault inside it. Returns false when there was one.
    template <typename Function>
    bool guarded(Function&& function) {
        using Plain = std::remove_reference_t<Function>;
        return SehGuard::run([](void* pointer) { (*static_cast<Plain*>(pointer))(); }, &function);
    }

    bool isDisplaySettingOn(const char* name) {
        const auto* setting = Client::settings.getSettingByName<bool>(name);
        return setting && setting->value;
    }
}

SwapchainHook::SwapchainHook() : Hook("swapchain_hook", 0) {}

// ---------------------------------------------------------------------------------------------------------------------
// Hooks
// ---------------------------------------------------------------------------------------------------------------------

void SwapchainHook::enableHook() {
    if (refuseIncompatibleOverlays()) return;

    present1Hook.attach(MethodHook::swapchainMethod(present1Index));
    if (!presentHook.attach(MethodHook::swapchainMethod(presentIndex)))
        Logger::error("[Display] The function that shows the picture was not found: nothing can be drawn");

    // The game creates another swapchain when it starts late or when a graphics setting changes.
    winrt::com_ptr<IDXGIFactory2> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(factory.put())))) {
        Logger::error("[Display] DirectX does not answer: a new swapchain of the game will not be noticed");
        return;
    }
    CreateSwapchainForCoreWindowHook::hook(factory.get());
    CreateSwapChainForHwndHook::hook(factory.get());
}

void SwapchainHook::attachTo(IDXGISwapChain1* created) {
    presentHook.attach(MethodHook::methodOf(created, presentIndex));
    present1Hook.attach(MethodHook::methodOf(created, present1Index));
    ResizeHook::attachTo(created);
}

bool SwapchainHook::refuseIncompatibleOverlays() {
    if (!GetModuleHandleW(L"RTSSHooks64.dll")) return false;

    Logger::error("[Display] MSI Afterburner / RivaTuner is active in the game and is not compatible");
    Utils::MessageDialogW(
        L"Rekaclient cannot run together with MSI Afterburner or RivaTuner (RTSS).\n"
        L"Close them, then start the game and the client again.",
        L"Rekaclient");
    ModuleManager::terminate();
    Client::disable = true;
    return true;
}

HRESULT STDMETHODCALLTYPE SwapchainHook::presentCallback(IDXGISwapChain* target, const UINT syncInterval,
                                                         const UINT flags) {
    return aroundPresent(target, syncInterval, flags, [&](const UINT interval, const UINT options) {
        return originalPresent(target, interval, options);
    });
}

HRESULT STDMETHODCALLTYPE SwapchainHook::present1Callback(IDXGISwapChain1* target, const UINT syncInterval,
                                                          const UINT flags, const DXGI_PRESENT_PARAMETERS* parameters) {
    return aroundPresent(target, syncInterval, flags, [&](const UINT interval, const UINT options) {
        return originalPresent1(target, interval, options, parameters);
    });
}

template <typename Present>
HRESULT SwapchainHook::aroundPresent(IDXGISwapChain* target, const UINT syncInterval, const UINT flags,
                                     Present&& present) {
    if (presenting || (flags & DXGI_PRESENT_TEST)) return present(syncInterval, flags);
    const PresentScope scope;

    if (target == removed) {
        if (isRemoved(target)) return DXGI_ERROR_DEVICE_REMOVED;
        removed = nullptr; // Another swapchain, at the same address
    }

    const bool ours = draw(target);
    if (ours) restInBackground();
    if (removed && target == removed) return DXGI_ERROR_DEVICE_REMOVED;
    if (!ours || !isDisplaySettingOn("unlimitedfps")) return present(syncInterval, flags);

    // Without the wait for the screen, the game shows each picture as soon as it is ready.
    UINT options = flags;
    if (tearingWorks && (description.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING)) options |= DXGI_PRESENT_ALLOW_TEARING;
    const HRESULT result = present(0, options);
    if (result != DXGI_ERROR_INVALID_CALL || options == flags) return result;

    // DirectX refuses this option in exclusive full screen.
    tearingWorks = false;
    return present(syncInterval, flags);
}

void SwapchainHook::restInBackground() {
    static std::chrono::steady_clock::time_point last;
    const int limit = backgroundFps;
    if (limit <= 0) return;

    // The window of an application of the Store is inside of another one
    const HWND front = GetForegroundWindow();
    DWORD owner = 0;
    GetWindowThreadProcessId(front, &owner);
    if (!front || owner == GetCurrentProcessId() || isGameWindow(front) || IsChild(front, Client::window)) return;

    std::this_thread::sleep_until(last + std::chrono::milliseconds(1000 / limit));
    last = std::chrono::steady_clock::now();
}

// ---------------------------------------------------------------------------------------------------------------------
// One frame
// ---------------------------------------------------------------------------------------------------------------------

bool SwapchainHook::draw(IDXGISwapChain* target) {
    if (broken || pauses > 0) return false;

    // Another thread is resizing or releasing: one frame without the client is better than a blocked game.
    const std::unique_lock lock(renderMutex, std::try_to_lock);
    if (!lock || pauses > 0) return false;

    if (Client::disable) {
        if (!released) release(true);
        return false;
    }
    if (!Client::init) return false;

    bool ready = false;
    if (guarded([&] { ready = prepare(target); })) {
        if (!ready) return target == adopted;
        if (!isDX12 && eventMgr.hasListeners<RenderUnderUIEvent>()) UnderUIHooks::attachTo(context.get());

        // Outside of the guard, so that the game gets its state back in any case. DirectX 12 has no such state.
        std::optional<SavedState> saved;
        if (!isDX12) saved.emplace();
        if (guarded([] { drawFrame(); })) return true;
    }

    broken = true;
    Logger::error("[Display] The client stops drawing until its next start, after a memory fault: {}",
                  SehGuard::lastFault());
    frame = {};
    guarded([] { release(true); }); // What stays referenced would block the game's next resize
    return false;
}

void SwapchainHook::drawFrame() {
    try {
        measureFps();
        detectScreen();
        ModuleManager::processPendingToggles();
        updateFonts();
        updateCamera();

        const ActiveFrame active(isDX12 ? swapchain->GetCurrentBackBufferIndex() : 0);
        if (frame.buffer >= buffers.size()) return;

        {
            const std::lock_guard lock(imguiInputMutex);
            if (isDX12) ImGui_ImplDX12_NewFrame();
            else ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::GetIO().DisplaySize = ImVec2(MC::windowSize.x, MC::windowSize.y); // May differ from the window
            ImGui::NewFrame();
        }

        ImGui::Begin("t", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground);
        auto event = makeEvent<RenderEvent>();
        eventMgr.trigger(event);
        welcome();
        finishDirect3D11(); // The interface goes over the effects
        ImGui::End();
        ImGui::EndFrame();
        ImGui::Render();

        if (isDX12) renderDX12();
        else renderDX11();
    } catch (const winrt::hresult_error& error) {
        fail("DirectX error while drawing: " + winrt::to_string(error.message()));
    } catch (const std::exception& error) {
        fail(std::string("Error while drawing: ") + error.what());
    }

    if (const auto* imgui = ImGui::GetCurrentContext(); imgui && imgui->WithinFrameScope) ImGui::EndFrame();
}

void SwapchainHook::measureFps() {
    using Clock = std::chrono::steady_clock;
    static Clock::time_point measureStart = Clock::now();
    static Clock::time_point previousFrame = measureStart;

    const auto now = Clock::now();
    const float seconds = std::chrono::duration<float>(now - previousFrame).count();
    previousFrame = now;

    MC::frameTime = seconds * 1000.f;
    FlarialGUI::frameFactor = std::min(60.f * seconds, 1.f); // The animations are written for 60 frames per second

    ++MC::frames;
    const float elapsed = std::chrono::duration<float>(now - measureStart).count();
    if (elapsed < 0.5f) return;

    MC::fps = static_cast<int>(std::lround(static_cast<float>(MC::frames) / elapsed));
    MC::frames = 0;
    measureStart = now;
}

void SwapchainHook::detectScreen() {
    GameSupport::checkInterface();

    // The other levels read the name of the screen in the game. Here the mouse tells enough: the game hides it while
    // the player is playing. Our own menu shows the mouse too, so nothing can be learnt while it is open.
    if (GameSupport::level() != SupportLevel::Basic) return;
    if (ClickGUI::menuOpen || ClickGUI::editmenu) return;
    if (GetForegroundWindow() != gameWindow) return;

    CURSORINFO cursor{};
    cursor.cbSize = sizeof(cursor);
    const bool playing = GetCursorInfo(&cursor) && !(cursor.flags & CURSOR_SHOWING);
    SDK::setCurrentScreen(playing ? "hud_screen" : "menu_screen");
}

void SwapchainHook::updateFonts() {
    if (!FlarialGUI::LoadRequestedFonts()) return;

    waitForGpu(); // The previous texture may still be in use
    if (isDX12) {
        ImGui_ImplDX12_InvalidateDeviceObjects();
        ImGui_ImplDX12_CreateDeviceObjects();
    } else {
        ImGui_ImplDX11_InvalidateDeviceObjects();
        ImGui_ImplDX11_CreateDeviceObjects();
    }
}

void SwapchainHook::updateCamera() {
    // The game prepares its frames in advance: the picture that comes on screen shows the camera of a few frames ago.
    constexpr size_t framesInAdvance = 3;

    const std::lock_guard lock(frameTransformsMtx);
    while (FrameTransforms.size() > framesInAdvance) {
        MC::Transform = FrameTransforms.front();
        FrameTransforms.pop();
    }
}

void SwapchainHook::welcome() {
    static bool done = false;
    if (done) return;
    done = true;

    if (const auto menu = ModuleManager::getModule("ClickGUI"))
        FlarialGUI::Notify("Click " + menu->getOps<std::string>("keybind") + " to open the menu in-game.");
    if (!adapterAdvice.empty()) FlarialGUI::Notify(adapterAdvice);
}

// ---------------------------------------------------------------------------------------------------------------------
// Direct3D 11 and Direct2D, for the effects
// ---------------------------------------------------------------------------------------------------------------------

bool SwapchainHook::useDirect3D11() {
    if (!frame.active) return false;
    if (frame.direct3D11) {
        if (frame.direct2D) D2D::context->Flush(); // Keeps the drawings in the order they were asked for
        return true;
    }
    if (direct3D11Failed) return false;

    if (isDX12 && !acquireDirect3D11On12()) {
        direct3D11Failed = true;
        Logger::warn("[Display] Direct3D 11 is not available above DirectX 12: blur and colour effects are off");
        return false;
    }

    frame.direct3D11 = true;
    return true;
}

bool SwapchainHook::useDirect2D() {
    if (frame.direct2D) return true;
    if (direct2DFailed || !useDirect3D11()) return false;

    BackBuffer& buffer = buffers[frame.buffer];
    if ((!D2D::context && !startDirect2D()) || (!buffer.bitmap && !createScreenBitmap(buffer))) {
        direct2DFailed = true;
        Logger::warn("[Display] Direct2D is not available for this picture: some effects are off");
        return false;
    }

    D2D::context->SetTarget(buffer.bitmap.get());
    D2D::context->BeginDraw();
    frame.direct2D = true;
    return true;
}

bool SwapchainHook::startDirect2D() {
    const auto device = d3d11Device.try_as<IDXGIDevice>();
    if (!device) return false;

    const D2D1_CREATION_PROPERTIES properties{D2D1_THREADING_MODE_SINGLE_THREADED, D2D1_DEBUG_LEVEL_NONE,
                                              D2D1_DEVICE_CONTEXT_OPTIONS_NONE};
    d2dDevice = nullptr;
    if (FAILED(D2D1CreateDevice(device.get(), properties, d2dDevice.put()))) return false;
    return SUCCEEDED(d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, D2D::context.put()));
}

bool SwapchainHook::createScreenBitmap(BackBuffer& buffer) {
    const auto surface = buffer.resource11.try_as<IDXGISurface>();
    if (!surface) return false;

    // 96 DPI makes one unit of Direct2D equal to one pixel, whatever the scale chosen in Windows.
    const auto properties = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(description.Format, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.f, 96.f);
    return SUCCEEDED(D2D::context->CreateBitmapFromDxgiSurface(surface.get(), &properties, buffer.bitmap.put()));
}

ID2D1Bitmap1* SwapchainHook::screenBitmap() {
    return frame.direct2D ? buffers[frame.buffer].bitmap.get() : nullptr;
}

ID3D11RenderTargetView* SwapchainHook::renderTarget() {
    return frame.direct3D11 ? buffers[frame.buffer].rtv11.get() : nullptr;
}

bool SwapchainHook::copyScreen(ScreenCopy& copy, ID3D11Texture2D* multisampled) {
    if (!useDirect3D11()) return false;

    const auto screen = buffers[frame.buffer].resource11.try_as<ID3D11Texture2D>();
    if (!screen) return false;

    D3D11_TEXTURE2D_DESC wanted{};
    screen->GetDesc(&wanted);
    if (!multisampled && wanted.SampleDesc.Count > 1) multisampled = screen.get();

    if (copy.texture) {
        D3D11_TEXTURE2D_DESC existing{};
        copy.texture->GetDesc(&existing);
        if (existing.Width != wanted.Width || existing.Height != wanted.Height || existing.Format != wanted.Format)
            copy.reset();
    }

    if (!copy.texture) {
        wanted.MipLevels = 1;
        wanted.ArraySize = 1;
        wanted.SampleDesc = {1, 0};
        wanted.Usage = D3D11_USAGE_DEFAULT;
        wanted.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        wanted.CPUAccessFlags = 0;
        wanted.MiscFlags = 0;

        copy.reset();
        if (FAILED(d3d11Device->CreateTexture2D(&wanted, nullptr, copy.texture.put())) ||
            FAILED(d3d11Device->CreateShaderResourceView(copy.texture.get(), nullptr, copy.view.put()))) {
            copy.reset();
            return false;
        }
    }

    if (multisampled) context->ResolveSubresource(copy.texture.get(), 0, multisampled, 0, wanted.Format);
    else context->CopyResource(copy.texture.get(), screen.get());
    return true;
}

void SwapchainHook::finishDirect3D11() {
    if (frame.direct2D) {
        frame.direct2D = false;
        const HRESULT result = D2D::context->EndDraw();
        D2D::context->SetTarget(nullptr);

        if (FAILED(result)) {
            // Everything made by this context is lost. It is created again at the next use, unless it keeps failing.
            fail("Direct2D: " + Logger::getHRESULTError(result));
            if (++direct2DErrors >= 5) direct2DFailed = true;
            releaseDirect2D();
        }
    }

    if (frame.direct3D11) {
        frame.direct3D11 = false;
        if (isDX12) releaseDirect3D11On12();
    }
}

SwapchainHook::SavedState::SavedState() {
    context1 = context.try_as<ID3D11DeviceContext1>();
    if (context1 && !ownState) {
        if (const auto device = d3d11Device.try_as<ID3D11Device1>()) {
            const D3D_FEATURE_LEVEL level = d3d11Device->GetFeatureLevel();
            const bool singleThreaded = d3d11Device->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED;
            device->CreateDeviceContextState(singleThreaded ? D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED : 0,
                                             &level, 1, D3D11_SDK_VERSION, __uuidof(ID3D11Device1), nullptr,
                                             ownState.put());
        }
    }

    if (context1 && ownState) {
        context1->SwapDeviceContextState(ownState.get(), gameState.put());
        return;
    }

    context1 = nullptr;
    context->OMGetRenderTargets(static_cast<UINT>(targets.size()), targets.data(), &depth);
}

SwapchainHook::SavedState::~SavedState() {
    if (context1) {
        context1->ClearState(); // Ours: a screen that stays bound could not be resized by the game
        context1->SwapDeviceContextState(gameState.get(), nullptr);
        return;
    }

    context->OMSetRenderTargets(static_cast<UINT>(targets.size()), targets.data(), depth);
    for (auto* target : targets)
        if (target) target->Release();
    if (depth) depth->Release();
}

// ---------------------------------------------------------------------------------------------------------------------
// Preparation
// ---------------------------------------------------------------------------------------------------------------------

bool SwapchainHook::prepare(IDXGISwapChain* target) {
    if (target != adopted && !adopt(target)) return false;

    DXGI_SWAP_CHAIN_DESC1 current{};
    if (FAILED(swapchain->GetDesc1(&current)) || current.Width == 0 || current.Height == 0) return false;

    // ResizeHook normally sees these changes first.
    if (initImgui && current.Format != description.Format) {
        release(true);
        return false;
    }
    if (init && (current.Width != description.Width || current.Height != description.Height ||
                 current.BufferCount != description.BufferCount))
        release(false);

    description = current;
    MC::windowSize = Vec2<float>(static_cast<float>(current.Width), static_cast<float>(current.Height));
    if (init) return true;

    // The reason of a failure may go away, but trying again at each frame would slow the game down.
    const auto now = std::chrono::steady_clock::now();
    if (now < nextAttempt) return false;

    released = false;
    if (isDX12 ? initDX12() : initDX11()) {
        Logger::info("[Display] Ready: {}x{}, DirectX {}", current.Width, current.Height, isDX12 ? 12 : 11);
        lastFailure.clear();
        init = true;
        return true;
    }

    release(false);
    nextAttempt = now + 250ms;
    return false;
}

bool SwapchainHook::adopt(IDXGISwapChain* target) {
    if (target == refused) return false;

    winrt::com_ptr<IDXGISwapChain3> chain;
    if (FAILED(target->QueryInterface(IID_PPV_ARGS(chain.put())))) {
        refused = target;
        Logger::error("[Display] This version of Windows is too old for the client to draw");
        return false;
    }

    HWND window = nullptr;
    bool belongsToGame;
    if (SUCCEEDED(chain->GetHwnd(&window))) {
        belongsToGame = isGameWindow(window);
    } else {
        window = Client::window;
        winrt::com_ptr<::IUnknown> coreWindow;
        belongsToGame = SUCCEEDED(chain->GetCoreWindow(IID_PPV_ARGS(coreWindow.put())));
    }
    if (!belongsToGame) {
        refused = target;
        Logger::debug("[Display] Ignored the picture of another window");
        return false;
    }

    release(true);

    // No reference is kept: it would prevent the game from replacing its swapchain.
    swapchain = chain.get();
    adopted = target;
    gameWindow = window;

    winrt::com_ptr<ID3D12Device> device12;
    isDX12 = SUCCEEDED(chain->GetDevice(IID_PPV_ARGS(device12.put())));
    describeAdapter();

    if (isDX12 && GameSupport::has(SupportLevel::Full) && isDisplaySettingOn("killdx")) removeDevice();
    return adopted != nullptr;
}

bool SwapchainHook::isGameWindow(const HWND window) {
    return !Client::window || window == Client::window || IsChild(Client::window, window);
}

bool SwapchainHook::fail(const std::string& reason) {
    // The preparation is tried again regularly: the same reason is only written once.
    if (reason != lastFailure) Logger::error("[Display] {}", reason);
    lastFailure = reason;
    return false;
}

void SwapchainHook::describeAdapter() {
    winrt::com_ptr<IDXGIFactory4> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(factory.put())))) return;

    winrt::com_ptr<IDXGIAdapter> adapter;
    if (isDX12) {
        winrt::com_ptr<ID3D12Device> device;
        if (SUCCEEDED(swapchain->GetDevice(IID_PPV_ARGS(device.put()))))
            factory->EnumAdapterByLuid(device->GetAdapterLuid(), IID_PPV_ARGS(adapter.put()));
    } else {
        winrt::com_ptr<IDXGIDevice> device;
        if (SUCCEEDED(swapchain->GetDevice(IID_PPV_ARGS(device.put())))) device->GetAdapter(adapter.put());
    }

    DXGI_ADAPTER_DESC used{};
    if (!adapter || FAILED(adapter->GetDesc(&used))) return;
    MC::GPU = winrt::to_string(used.Description);
    Logger::info("[Display] Graphics card: {}", MC::GPU);

    const auto factory6 = factory.try_as<IDXGIFactory6>();
    winrt::com_ptr<IDXGIAdapter> fastest;
    DXGI_ADAPTER_DESC best{};
    if (!factory6 || FAILED(factory6->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                                 IID_PPV_ARGS(fastest.put()))) ||
        FAILED(fastest->GetDesc(&best)))
        return;

    if (best.AdapterLuid.LowPart == used.AdapterLuid.LowPart && best.AdapterLuid.HighPart == used.AdapterLuid.HighPart)
        return;
    adapterAdvice = "The game uses " + MC::GPU + ", but " + winrt::to_string(best.Description) +
                    " is faster. You can choose it in the graphics settings of Windows.";
    Logger::warn("[Display] {}", adapterAdvice);
}

bool SwapchainHook::createInterface() {
    const std::lock_guard lock(imguiInputMutex);

    IMGUI_CHECKVERSION();
    if (!ImGui::GetCurrentContext()) ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;                                // Nothing worth remembering between two starts
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange; // The mouse pointer belongs to the game

    if (!io.BackendPlatformUserData && !ImGui_ImplWin32_Init(gameWindow)) return fail("ImGui refused the window");
    if (!io.BackendRendererUserData && !(isDX12 ? createBackendDX12() : createBackendDX11()))
        return fail("ImGui could not start with DirectX");

    initImgui = true;
    return true;
}

void SwapchainHook::destroyInterface() {
    const std::lock_guard lock(imguiInputMutex);
    if (!ImGui::GetCurrentContext()) return;
    initImgui = false;

    const ImGuiIO& io = ImGui::GetIO();
    if (io.BackendRendererUserData) {
        if (isDX12) ImGui_ImplDX12_Shutdown();
        else ImGui_ImplDX11_Shutdown();
    }
    if (io.BackendPlatformUserData) ImGui_ImplWin32_Shutdown();

    FlarialGUI::ForgetFonts(); // They belong to the context
    ImGui::DestroyContext();
}

// ---------------------------------------------------------------------------------------------------------------------
// Release
// ---------------------------------------------------------------------------------------------------------------------

void SwapchainHook::release(const bool everything, const bool onRenderThread) {
    init = false;
    frame = {};
    nextAttempt = {};
    tearingWorks = true;
    direct3D11Failed = false;
    direct2DFailed = false;
    direct2DErrors = 0;

    waitForGpu();

    ScreenShader::releaseAll();
    Blur::Cleanup();
    DepthOfFieldHelper::Cleanup();
    MotionBlur::releaseResources();
    releaseDirect2D();
    ownState = nullptr;

    if (everything) {
        FlarialGUI::ReleaseImages();
        TabList::CleanupDX12Uploader();
        TabList::CleanupPlayerHeadTextures();
        TabList::ResetDescriptorState();
        destroyInterface();
    }

    if (isDX12) releaseDX12(everything);
    else releaseDX11(everything, onRenderThread);

    if (!everything) return;
    swapchain = nullptr;
    adopted = nullptr;
    refused = nullptr;
    description = {};
    released = true;
}

void SwapchainHook::releaseDirect2D() {
    FlarialGUI::ReleaseEffects();
    for (auto& buffer : buffers) buffer.bitmap = nullptr;
    if (D2D::context) D2D::context->SetTarget(nullptr);
    D2D::context = nullptr;
    d2dDevice = nullptr;
}

SwapchainHook::Pause::Pause(const Scope scope) {
    ++pauses;
    const std::unique_lock lock(renderMutex, 2s);
    if (lock) release(scope == Everything);
    else Logger::error("[Display] The game replaces its picture while the client is still drawing on it");
}

SwapchainHook::Pause::~Pause() { --pauses; }

void SwapchainHook::rememberQueue(::IUnknown* queueOrDevice) {
    announcedQueue = nullptr;
    if (queueOrDevice) queueOrDevice->QueryInterface(IID_PPV_ARGS(announcedQueue.put()));
}

void SwapchainHook::shutdown() {
    // The best place to release everything is the thread that draws. It does so at its next frame, because
    // Client::disable is set, but a minimised game may not show anything any more.
    for (int i = 0; i < 50 && !released; ++i) std::this_thread::sleep_for(10ms);

    ++pauses; // For good
    const std::unique_lock lock(renderMutex, 2s);
    if (lock && !released) release(true, false);
    announcedQueue = nullptr;
}

// ---------------------------------------------------------------------------------------------------------------------
// Better Frames
// ---------------------------------------------------------------------------------------------------------------------

void SwapchainHook::removeDevice() {
    static bool done = false;
    if (done) return;
    done = true;

    winrt::com_ptr<ID3D12Device5> device;
    if (FAILED(swapchain->GetDevice(IID_PPV_ARGS(device.put())))) return;

    Logger::info("[Display] Better Frames: the DirectX 12 device is removed, the game should go on with DirectX 11");
    removed = adopted;
    release(true);
    device->RemoveDevice();
}

bool SwapchainHook::isRemoved(IDXGISwapChain* target) {
    winrt::com_ptr<ID3D12Device> device;
    return SUCCEEDED(target->GetDevice(IID_PPV_ARGS(device.put()))) && device->GetDeviceRemovedReason() != S_OK;
}
