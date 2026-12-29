#include "Blur.hpp"

#include <algorithm>

// CREDITS @MR CHIPS (@chyves)

// Diagonal sampling pattern: 4 corners and the centre. Diagonal offsets avoid the "boxy" look of a cross.
ScreenShader Blur::spread("Blur, spread", R"(
cbuffer BlurInput : register(b0)
{
    float2 resolution;
    float2 halfPixel;
    float intensity;
    float3 padding;
};

SamplerState linearSampler : register(s0);
Texture2D picture : register(t0);

float4 main(float4 position : SV_Position) : SV_Target
{
    float2 uv = position.xy / resolution;
    float2 d = halfPixel * intensity;

    float4 color = picture.SampleLevel(linearSampler, uv, 0) * 4.0;
    color += picture.SampleLevel(linearSampler, uv + float2(-d.x, -d.y), 0);
    color += picture.SampleLevel(linearSampler, uv + float2( d.x, -d.y), 0);
    color += picture.SampleLevel(linearSampler, uv + float2(-d.x,  d.y), 0);
    color += picture.SampleLevel(linearSampler, uv + float2( d.x,  d.y), 0);
    return color / 8.0;
}
)");

// 8 samples in a ring: the sides twice as far as the corners, the corners with twice the weight.
ScreenShader Blur::smooth("Blur, smooth", R"(
cbuffer BlurInput : register(b0)
{
    float2 resolution;
    float2 halfPixel;
    float intensity;
    float3 padding;
};

SamplerState linearSampler : register(s0);
Texture2D picture : register(t0);

float4 main(float4 position : SV_Position) : SV_Target
{
    float2 uv = position.xy / resolution;
    float2 d = halfPixel * intensity;

    float4 color = picture.SampleLevel(linearSampler, uv + float2(-d.x * 2.0, 0.0), 0);
    color += picture.SampleLevel(linearSampler, uv + float2(-d.x,  d.y), 0) * 2.0;
    color += picture.SampleLevel(linearSampler, uv + float2( 0.0,  d.y * 2.0), 0);
    color += picture.SampleLevel(linearSampler, uv + float2( d.x,  d.y), 0) * 2.0;
    color += picture.SampleLevel(linearSampler, uv + float2( d.x * 2.0, 0.0), 0);
    color += picture.SampleLevel(linearSampler, uv + float2( d.x, -d.y), 0) * 2.0;
    color += picture.SampleLevel(linearSampler, uv + float2( 0.0, -d.y * 2.0), 0);
    color += picture.SampleLevel(linearSampler, uv + float2(-d.x, -d.y), 0) * 2.0;
    return color / 12.0;
}
)");

void Blur::RenderBlur(const int iterations, float intensity) {
    if (intensity <= 0 || !SwapchainHook::copyScreen(screen)) return;
    if (!steps[0].prepareLike(screen.texture.get()) || !steps[1].prepareLike(screen.texture.get())) return;

    D3D11_TEXTURE2D_DESC size{};
    screen.texture->GetDesc(&size);
    const auto width = static_cast<float>(size.Width);
    const auto height = static_cast<float>(size.Height);

    struct {
        float resolution[2];
        float halfPixel[2];
        float intensity;
        float padding[3];
    } constants{{width, height}, {0.5f / width, 0.5f / height}};

    // A stronger blur takes a few more passes, otherwise the samples would be visible one by one.
    intensity *= 3.5f;
    const int passes = std::max(iterations, std::min(8, iterations + static_cast<int>(intensity * 0.3f)));
    const float radius = std::max(0.5f, intensity / static_cast<float>(passes));

    ID3D11ShaderResourceView* input = screen.view.get();
    for (int pass = 0; pass < passes; ++pass) {
        const ShaderTexture& output = steps[pass % 2];
        constants.intensity = (static_cast<float>(pass) + 0.5f) * radius;
        if (!spread.draw(output.target.get(), {input}, constants)) return;
        input = output.view.get();
    }

    constants.intensity = radius;
    smooth.draw(SwapchainHook::renderTarget(), {input}, constants);
}

void Blur::Cleanup() {
    screen.reset();
    for (auto& step : steps) step.reset();
}
