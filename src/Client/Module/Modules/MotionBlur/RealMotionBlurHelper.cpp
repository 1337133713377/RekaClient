#include "RealMotionBlurHelper.hpp"

#include <algorithm>

#include <Client/GUI/D2D.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/UnderUIHooks.hpp>
#include <Client/Module/Modules/DepthOfField/DepthOfFieldHelper.hpp>
#include <SDK/Client/Render/Matrix.hpp>
#include <SDK/SDK.hpp>

// GPU Gems 3, Chapter 27: Motion Blur as a Post-Processing Effect
// https://developer.nvidia.com/gpugems/gpugems3/part-iv-image-effects/chapter-27-motion-blur-post-processing-effect
ScreenShader RealMotionBlurHelper::shader("Real motion blur", R"(
cbuffer CameraData : register(b0)
{
    row_major matrix previousViewProjection;
    row_major matrix inverseViewProjection;
    float intensity;
    int samples;
    float2 resolution;
};

SamplerState linearSampler : register(s0);
SamplerState pointSampler : register(s1);
Texture2D picture : register(t0);
Texture2D<float> depthTexture : register(t1);

float4 main(float4 position : SV_Position) : SV_Target
{
    float2 uv = position.xy / resolution;

    // From the screen to the world with the camera of this frame, then back with the camera of the previous one.
    // Clip space goes from -1 to 1, upwards.
    float depth = depthTexture.SampleLevel(pointSampler, uv, 0);
    float4 clip = float4(uv.x * 2.0 - 1.0, (1.0 - uv.y) * 2.0 - 1.0, depth, 1.0);
    float4 world = mul(clip, inverseViewProjection);
    world /= world.w;
    float4 previous = mul(world, previousViewProjection);
    previous /= previous.w;

    float2 velocity = (clip.xy - previous.xy) * 0.5 * intensity / samples;
    float4 color = picture.SampleLevel(pointSampler, uv, 0);
    float total = 1.0;

    [loop]
    for (int i = 1; i < samples; ++i) {
        float2 place = uv + velocity * i;
        if (all(place >= 0.0) && all(place <= 1.0)) {
            color += picture.SampleLevel(pointSampler, place, 0);
            total += 1.0;
        }
    }
    return color / total;
}
)");

namespace {
    glm::mat4 currentViewProjection() {
        if (SDK::clientInstance) {
            if (auto* game = SDK::clientInstance->getMinecraftGame()) {
                if (auto* renderer = game->getGameRenderer())
                    return renderer->getLastProjectionMatrix() * renderer->getLastViewMatrix();
            }
        }
        return Matrix::getMatrixCorrection(MC::Transform.modelView);
    }
}

void RealMotionBlurHelper::render(const float intensity, const int samples, const bool underUI) {
    // A multisampled depth buffer would need another shader.
    if (!DepthOfFieldHelper::depthView || DepthOfFieldHelper::isMultisampled) return;

    const glm::mat4 camera = currentViewProjection();
    const glm::mat4 previous = std::exchange(previousCamera, camera);
    if (!std::exchange(hasPreviousCamera, true)) return; // Nothing to compare with yet

    if (!SwapchainHook::copyScreen(screen, underUI ? UnderUIHooks::multisampledScreen() : nullptr)) return;

    struct Constants {
        glm::mat4 previousViewProjection;
        glm::mat4 inverseViewProjection;
        float intensity;
        int samples;
        float resolution[2];
    };

    D3D11_TEXTURE2D_DESC size{};
    screen.texture->GetDesc(&size);
    const Constants constants{
        glm::transpose(previous),
        glm::transpose(glm::inverse(camera)),
        intensity,
        std::clamp(samples, 1, 64), // More would only slow the graphics card down
        {static_cast<float>(size.Width), static_cast<float>(size.Height)},
    };
    shader.draw(SwapchainHook::renderTarget(), {screen.view.get(), DepthOfFieldHelper::depthView.get()}, constants);
}

void RealMotionBlurHelper::Reset() {
    hasPreviousCamera = false;
    screen.reset();
}
