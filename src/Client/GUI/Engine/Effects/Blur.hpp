#pragma once

#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>

#include "ScreenShader.hpp"

/// Blurs the whole screen, behind the menu.
class Blur {
public:
    /// Several light passes, each one further from the pixel than the previous one, give a wide and smooth blur.
    static void RenderBlur(int iterations, float intensity);
    static void Cleanup();

private:
    static ScreenShader spread;
    static ScreenShader smooth;

    static inline ScreenCopy screen;
    static inline ShaderTexture steps[2];
};
