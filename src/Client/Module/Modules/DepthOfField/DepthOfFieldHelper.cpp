#include "DepthOfFieldHelper.hpp"

#include <Client/Hook/Hooks/Render/DirectX/DXGI/UnderUIHooks.hpp>
#include <Client/Module/Manager.hpp>
#include <Client/Module/Modules/MotionBlur/MotionBlur.hpp>

// Blurs in one direction. It runs twice: horizontally, then vertically on the result.
ScreenShader DepthOfFieldHelper::shader("Depth of field", R"(
cbuffer DepthOfFieldInput : register(b0)
{
    float2 resolution;
    float2 direction;
    float intensity;
    float focusRange;
    float focusDistance;
    float autoFocus;
    float useMultisampledDepth;
    float quality;
    float2 padding;
};

SamplerState linearSampler : register(s0);
SamplerState pointSampler : register(s1);

Texture2D<float4> picture : register(t0);
Texture2D<float> depthTexture : register(t1);
Texture2DMS<float> multisampledDepth : register(t2);

float linearDepth(float2 uv)
{
    float depth;
    if (useMultisampledDepth < 0.5) {
        depth = depthTexture.SampleLevel(pointSampler, uv, 0);
    } else {
        // One sample is precise enough here
        int2 pixel = clamp(int2(uv * resolution), int2(0, 0), int2(resolution) - 1);
        depth = multisampledDepth.Load(pixel, 0);
    }

    static const float nearPlane = 0.1;
    static const float farPlane = 2000.0;
    return 100.0 * (2.0 * nearPlane) / (farPlane + nearPlane - depth * (farPlane - nearPlane));
}

float4 main(float4 position : SV_Position) : SV_Target
{
    float2 uv = position.xy / resolution;
    float focus = autoFocus > 0.5 ? linearDepth(float2(0.5, 0.5)) : focusDistance;
    float radius = smoothstep(0.0, 1.0, abs(linearDepth(uv) - focus) / focusRange) * intensity;
    if (radius < 0.01) return picture.SampleLevel(linearSampler, uv, 0);

    int samples = (int)(clamp(radius * 4.0 + 1.5, 1.0, 7.0) * quality);
    float2 spacing = direction * radius / quality;

    float4 color = 0.0;
    float total = 0.0;
    for (int i = -samples; i <= samples; ++i) {
        float weight = 1.0 - abs(i) / (float)(samples + 1);
        color += picture.SampleLevel(linearSampler, uv + spacing * i, 0) * weight;
        total += weight;
    }
    return color / total;
}
)");

namespace {
    bool isDepthUsed() {
        const auto depthOfField = ModuleManager::getModule("Depth Of Field");
        if (depthOfField && depthOfField->isEnabled()) return true;

        const auto motionBlur = ModuleManager::getModule("Motion Blur");
        return motionBlur && motionBlur->isEnabled() &&
               motionBlur->getOps<std::string>("blurType") == MotionBlur::realBlur;
    }

    struct DepthFormats {
        DXGI_FORMAT texture; ///< Common to the depth buffer and to what shaders read
        DXGI_FORMAT view;
    };

    DepthFormats readableDepthFormats(const DXGI_FORMAT format) {
        switch (format) {
            case DXGI_FORMAT_D32_FLOAT:
            case DXGI_FORMAT_R32_TYPELESS: return {DXGI_FORMAT_R32_TYPELESS, DXGI_FORMAT_R32_FLOAT};
            case DXGI_FORMAT_D16_UNORM:
            case DXGI_FORMAT_R16_TYPELESS: return {DXGI_FORMAT_R16_TYPELESS, DXGI_FORMAT_R16_UNORM};
            case DXGI_FORMAT_D32_FLOAT_S8X24_UINT:
            case DXGI_FORMAT_R32G8X24_TYPELESS:
                return {DXGI_FORMAT_R32G8X24_TYPELESS, DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS};
            default: return {DXGI_FORMAT_R24G8_TYPELESS, DXGI_FORMAT_R24_UNORM_X8_TYPELESS};
        }
    }
}

void DepthOfFieldHelper::captureDepth(ID3D11DepthStencilView* view) {
    if (!isDepthUsed()) {
        depthView = nullptr;
        depthCopy = nullptr;
        return;
    }

    winrt::com_ptr<ID3D11Resource> resource;
    view->GetResource(resource.put());
    const auto depth = resource.try_as<ID3D11Texture2D>();
    if (!depth) return;

    D3D11_TEXTURE2D_DESC wanted{};
    depth->GetDesc(&wanted);
    const auto formats = readableDepthFormats(wanted.Format);

    if (depthCopy) {
        D3D11_TEXTURE2D_DESC current{};
        depthCopy->GetDesc(&current);
        if (current.Width != wanted.Width || current.Height != wanted.Height || current.Format != formats.texture ||
            current.SampleDesc.Count != wanted.SampleDesc.Count)
            depthCopy = nullptr;
    }

    if (!depthCopy || !depthView) {
        wanted.Format = formats.texture;
        wanted.Usage = D3D11_USAGE_DEFAULT;
        wanted.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        wanted.CPUAccessFlags = 0;
        wanted.MiscFlags = 0;
        isMultisampled = wanted.SampleDesc.Count > 1;

        D3D11_SHADER_RESOURCE_VIEW_DESC description{};
        description.Format = formats.view;
        description.ViewDimension = isMultisampled ? D3D11_SRV_DIMENSION_TEXTURE2DMS : D3D11_SRV_DIMENSION_TEXTURE2D;
        if (!isMultisampled) description.Texture2D.MipLevels = 1;

        depthView = nullptr;
        depthCopy = nullptr;
        auto* device = SwapchainHook::d3d11Device.get();
        if (FAILED(device->CreateTexture2D(&wanted, nullptr, depthCopy.put())) ||
            FAILED(device->CreateShaderResourceView(depthCopy.get(), &description, depthView.put()))) {
            depthCopy = nullptr;
            return;
        }
    }

    SwapchainHook::context->CopyResource(depthCopy.get(), depth.get());
}

void DepthOfFieldHelper::render(const Options& options) {
    if (options.intensity <= 0 || !depthView || !SwapchainHook::copyScreen(screen, UnderUIHooks::multisampledScreen()) ||
        !halfway.prepareLike(screen.texture.get()))
        return;

    struct Constants {
        float resolution[2];
        float direction[2];
        float intensity;
        float focusRange;
        float focusDistance;
        float autoFocus;
        float useMultisampledDepth;
        float quality;
        float padding[2];
    };

    D3D11_TEXTURE2D_DESC size{};
    screen.texture->GetDesc(&size);
    const auto width = static_cast<float>(size.Width);
    const auto height = static_cast<float>(size.Height);
    Constants constants{{width, height},
                        {0.5f / width, 0.f},
                        options.intensity,
                        options.focusRange,
                        options.focusDistance,
                        options.autoFocus ? 1.f : 0.f,
                        isMultisampled ? 1.f : 0.f,
                        options.quality};

    ID3D11ShaderResourceView* depth = isMultisampled ? nullptr : depthView.get();
    ID3D11ShaderResourceView* multisampled = isMultisampled ? depthView.get() : nullptr;
    if (!shader.draw(halfway.target.get(), {screen.view.get(), depth, multisampled}, constants)) return;

    constants.direction[0] = 0.f;
    constants.direction[1] = 0.5f / height;
    shader.draw(SwapchainHook::renderTarget(), {halfway.view.get(), depth, multisampled}, constants);
}

void DepthOfFieldHelper::Cleanup() {
    depthView = nullptr;
    depthCopy = nullptr;
    screen.reset();
    halfway.reset();
}
