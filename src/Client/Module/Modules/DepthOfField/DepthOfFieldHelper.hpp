#pragma once

#include <d3d11.h>
#include <winrt/base.h>

#include <Client/GUI/Engine/Effects/ScreenShader.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>

/// Reads the depth buffer of the game, and blurs what is far from the focus distance. DirectX 11 only.
class DepthOfFieldHelper {
public:
    /// Copies the depth of the world before the game clears it, if a module uses it.
    static void captureDepth(ID3D11DepthStencilView* view);

    struct Options {
        float intensity;     ///< Size of the blur
        float focusRange;    ///< Width of the area that stays sharp
        float focusDistance; ///< Ignored with autoFocus
        float quality;       ///< Number of samples, from 1 to 5
        bool autoFocus;      ///< Focuses on what is in the middle of the screen
    };
    static void render(const Options& options);

    static void Cleanup();

    /// Depth of the current frame, or nullptr. Distances are between 0 (near) and 1 (far).
    static inline winrt::com_ptr<ID3D11ShaderResourceView> depthView;
    static inline bool isMultisampled = false;

private:
    static ScreenShader shader;

    static inline winrt::com_ptr<ID3D11Texture2D> depthCopy;
    static inline ScreenCopy screen;
    static inline ShaderTexture halfway;
};
