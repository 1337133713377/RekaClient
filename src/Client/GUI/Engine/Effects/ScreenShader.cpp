#include "ScreenShader.hpp"

#include <array>
#include <cstring>

#include <d3dcompiler.h>

#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>
#include <Utils/Logger/Logger.hpp>

namespace {
    // One triangle, larger than the screen, that covers it entirely.
    constexpr auto wholeScreenShader = R"(
float4 main(uint corner : SV_VertexID) : SV_Position
{
    return float4(corner == 1 ? 3.0 : -1.0, corner == 2 ? -3.0 : 1.0, 0.0, 1.0);
}
)";

    /// Objects that are the same for every shader.
    struct SharedShaderObjects {
        winrt::com_ptr<ID3DBlob> vertexCode;
        winrt::com_ptr<ID3D11VertexShader> vertexShader;
        winrt::com_ptr<ID3D11SamplerState> linearSampler;
        winrt::com_ptr<ID3D11SamplerState> pointSampler;
        winrt::com_ptr<ID3D11DepthStencilState> noDepth;
        winrt::com_ptr<ID3D11RasterizerState> rasterizer;
        winrt::com_ptr<ID3D11BlendState> mix;
        bool ready = false;
    };
    SharedShaderObjects sharedShaderObjects;

    bool compileShader(const char* name, const char* source, const char* target, winrt::com_ptr<ID3DBlob>& code) {
        winrt::com_ptr<ID3DBlob> errors;
        code = nullptr;
        if (SUCCEEDED(D3DCompile(source, std::strlen(source), name, nullptr, nullptr, "main", target, 0, 0, code.put(),
                                 errors.put())))
            return true;

        Logger::error("[Display] The shader \"{}\" does not compile: {}", name,
                      errors ? static_cast<const char*>(errors->GetBufferPointer()) : "unknown reason");
        return false;
    }
}

ScreenShader::ScreenShader(const char* name, const char* source, const Blend blend)
    : name(name), source(source), blend(blend) {
    all.push_back(this);
}

bool ScreenShader::prepareShared() {
    auto& shared = sharedShaderObjects;
    if (shared.ready) return true;

    if (!shared.vertexCode && !compileShader("Whole screen", wholeScreenShader, "vs_4_0", shared.vertexCode))
        return false;

    auto* device = SwapchainHook::d3d11Device.get();
    shared.vertexShader = nullptr;
    if (FAILED(device->CreateVertexShader(shared.vertexCode->GetBufferPointer(), shared.vertexCode->GetBufferSize(),
                                          nullptr, shared.vertexShader.put())))
        return false;

    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    shared.linearSampler = nullptr;
    if (FAILED(device->CreateSamplerState(&sampler, shared.linearSampler.put()))) return false;
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    shared.pointSampler = nullptr;
    if (FAILED(device->CreateSamplerState(&sampler, shared.pointSampler.put()))) return false;

    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthFunc = D3D11_COMPARISON_ALWAYS;
    depth.FrontFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_COMPARISON_ALWAYS};
    depth.BackFace = depth.FrontFace;
    shared.noDepth = nullptr;
    if (FAILED(device->CreateDepthStencilState(&depth, shared.noDepth.put()))) return false;

    D3D11_RASTERIZER_DESC rasterizer{};
    rasterizer.FillMode = D3D11_FILL_SOLID;
    rasterizer.CullMode = D3D11_CULL_NONE;
    rasterizer.DepthClipEnable = TRUE;
    shared.rasterizer = nullptr;
    if (FAILED(device->CreateRasterizerState(&rasterizer, shared.rasterizer.put()))) return false;

    D3D11_BLEND_DESC blend{};
    auto& target = blend.RenderTarget[0];
    target.BlendEnable = TRUE;
    target.SrcBlend = target.SrcBlendAlpha = D3D11_BLEND_ONE;
    target.DestBlend = target.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    target.BlendOp = target.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    target.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    shared.mix = nullptr;
    if (FAILED(device->CreateBlendState(&blend, shared.mix.put()))) return false;

    shared.ready = true;
    return true;
}

bool ScreenShader::prepare(const UINT constantsSize) {
    if (failed) return false;
    if (shader && buffer) return true;
    failed = true; // Unless everything below works

    if (!prepareShared()) return false;
    if (!code && !compileShader(name, source, "ps_5_0", code)) return false;

    auto* device = SwapchainHook::d3d11Device.get();
    shader = nullptr;
    if (FAILED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, shader.put()))) {
        Logger::error("[Display] The graphics card refused the shader \"{}\"", name);
        return false;
    }

    const D3D11_BUFFER_DESC description{constantsSize, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    buffer = nullptr;
    if (FAILED(device->CreateBuffer(&description, nullptr, buffer.put()))) return false;

    failed = false;
    return true;
}

bool ScreenShader::draw(ID3D11RenderTargetView* target, const std::span<ID3D11ShaderResourceView* const> inputs,
                        const void* constants, const UINT constantsSize) {
    constexpr size_t maxInputs = 8;
    if (!target || inputs.size() > maxInputs || !SwapchainHook::d3d11Device || !prepare(constantsSize)) return false;

    winrt::com_ptr<ID3D11Resource> resource;
    target->GetResource(resource.put());
    const auto texture = resource.try_as<ID3D11Texture2D>();
    if (!texture) return false;
    D3D11_TEXTURE2D_DESC size{};
    texture->GetDesc(&size);
    const D3D11_VIEWPORT viewport{0, 0, static_cast<float>(size.Width), static_cast<float>(size.Height), 0, 1};

    auto* context = SwapchainHook::context.get();
    auto& shared = sharedShaderObjects;
    context->UpdateSubresource(buffer.get(), 0, nullptr, constants, 0, 0);

    context->IASetInputLayout(nullptr);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(shared.vertexShader.get(), nullptr, 0);
    context->HSSetShader(nullptr, nullptr, 0);
    context->DSSetShader(nullptr, nullptr, 0);
    context->GSSetShader(nullptr, nullptr, 0);
    context->RSSetState(shared.rasterizer.get());
    context->RSSetViewports(1, &viewport);

    ID3D11Buffer* buffers[] = {buffer.get()};
    ID3D11SamplerState* samplers[] = {shared.linearSampler.get(), shared.pointSampler.get()};
    context->PSSetShader(shader.get(), nullptr, 0);
    context->PSSetConstantBuffers(0, 1, buffers);
    context->PSSetSamplers(0, 2, samplers);

    // The target comes first: a texture that is still a target cannot be read.
    context->OMSetRenderTargets(1, &target, nullptr);
    context->OMSetDepthStencilState(shared.noDepth.get(), 0);
    context->OMSetBlendState(blend == Mix ? shared.mix.get() : nullptr, nullptr, 0xffffffff);
    context->PSSetShaderResources(0, static_cast<UINT>(inputs.size()), inputs.data());

    context->Draw(3, 0);

    // The next pass may use these textures the other way round.
    constexpr std::array<ID3D11ShaderResourceView*, maxInputs> nothing{};
    context->PSSetShaderResources(0, static_cast<UINT>(nothing.size()), nothing.data());
    context->OMSetRenderTargets(0, nullptr, nullptr);
    return true;
}

void ScreenShader::releaseAll() {
    for (auto* screenShader : all) {
        screenShader->shader = nullptr;
        screenShader->buffer = nullptr;
        screenShader->failed = false;
    }

    auto vertexCode = sharedShaderObjects.vertexCode;
    sharedShaderObjects = {};
    sharedShaderObjects.vertexCode = std::move(vertexCode);
}

bool ShaderTexture::prepareLike(ID3D11Texture2D* model) {
    D3D11_TEXTURE2D_DESC wanted{};
    model->GetDesc(&wanted);

    if (texture) {
        D3D11_TEXTURE2D_DESC current{};
        texture->GetDesc(&current);
        if (current.Width == wanted.Width && current.Height == wanted.Height && current.Format == wanted.Format)
            return true;
    }

    reset();
    wanted.MipLevels = 1;
    wanted.ArraySize = 1;
    wanted.SampleDesc = {1, 0};
    wanted.Usage = D3D11_USAGE_DEFAULT;
    wanted.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    wanted.CPUAccessFlags = 0;
    wanted.MiscFlags = 0;

    auto* device = SwapchainHook::d3d11Device.get();
    if (SUCCEEDED(device->CreateTexture2D(&wanted, nullptr, texture.put())) &&
        SUCCEEDED(device->CreateRenderTargetView(texture.get(), nullptr, target.put())) &&
        SUCCEEDED(device->CreateShaderResourceView(texture.get(), nullptr, view.put())))
        return true;

    reset();
    return false;
}

void ShaderTexture::reset() {
    view = nullptr;
    target = nullptr;
    texture = nullptr;
}
