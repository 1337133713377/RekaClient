#pragma once

#include <glm/glm/glm.hpp>

#include <Client/GUI/Engine/Effects/ScreenShader.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>

/// Blurs each pixel along the path it has followed since the previous frame.
/// Needs the depth buffer and the camera of the game.
class RealMotionBlurHelper {
public:
    static void render(float intensity, int samples, bool underUI);

    /// Forgets the previous frame.
    static void Reset();

private:
    static ScreenShader shader;
    static inline ScreenCopy screen;
    static inline glm::mat4 previousCamera{1.f};
    static inline bool hasPreviousCamera = false;
};
