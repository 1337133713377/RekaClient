#include "MotionBlur.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>

#include <Client/Client.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/UnderUIHooks.hpp>
#include <Client/Module/Modules/ClickGUI/ClickGUI.hpp>
#include <Utils/GameSupport.hpp>

#include "RealMotionBlurHelper.hpp"

// Mixes up to 8 pictures at once: much less work for the graphics card than drawing them one over the other.
ScreenShader MotionBlur::mixer("Motion blur", R"(
cbuffer MixInput : register(b0)
{
    float4 weights[2];
    float2 resolution;
    float2 padding;
};

SamplerState pointSampler : register(s1);
Texture2D pictures[8] : register(t0);

float4 main(float4 position : SV_Position) : SV_Target
{
    float2 uv = position.xy / resolution;
    float3 color = 0.0;
    float total = 0.0;

    [unroll]
    for (int i = 0; i < 8; ++i) {
        float weight = weights[i / 4][i % 4];
        color += pictures[i].SampleLevel(pointSampler, uv, 0).rgb * weight;
        total += weight;
    }
    return float4(color, total);
}
)", ScreenShader::Mix);

void MotionBlur::onEnable() {
    ListenOrdered(this, RenderUnderUIEvent, &MotionBlur::onRenderUnderUI, EventOrder::IMMEDIATE)
    ListenOrdered(this, RenderEvent, &MotionBlur::onRender, EventOrder::IMMEDIATE)
    Module::onEnable();
}

void MotionBlur::onDisable() {
    Deafen(this, RenderUnderUIEvent, &MotionBlur::onRenderUnderUI)
    Deafen(this, RenderEvent, &MotionBlur::onRender)
    releaseResources();
    Module::onDisable();
}

void MotionBlur::releaseResources() {
    const std::lock_guard lock(historyMutex);
    history.clear();
    RealMotionBlurHelper::Reset();
}

void MotionBlur::defaultConfig() {
    Module::defaultConfig("core");
    setDef("intensity2", 6.0f);
    setDef("intensity_ghost", 6.0f);
    setDef("intensity_bleed", 0.8f);
    setDef("intensity_real", 6.0f);
    setDef("intensity_onix", 6.0f);
    setDef("blurType", (std::string)"Average Pixel Blur");
    setDef("dynamic", false);
    setDef("samples", 64.f);
    setDef("renderUnderUI", false);
    // Time Aware Blur settings
    setDef("blurTimeConstant", 0.0667f);  // T = 4/60s for Vegas 240fps->60fps look
    setDef("maxHistoryFrames", 8.0f);     // Performance cap for frame history
}

void MotionBlur::settingsRender(float settingsOffset) {
    initSettingsPage();

    if (!SwapchainHook::isDX12)
        addToggle("Render Under UI", "When enabled, renders motion blur under the UI. When disabled, renders over the UI.", "renderUnderUI");

    std::vector<std::string> types{"Average Pixel Blur"};
    if (!SwapchainHook::isDX12 && GameSupport::has(SupportLevel::Full)) types.emplace_back(realBlur);
    types.insert(types.end(), {"Ghost Frames", "Time Aware Blur", "V4"});
    addDropdown("Blur Type", "", types, "blurType", true);

    const std::string type = blurType();
    addConditionalToggle(type == "Average Pixel Blur", "Dynamic Mode", "Automatically adjusts intensity according to FPS", "dynamic");
    addConditionalSlider(type == "Average Pixel Blur" && !getOps<bool>("dynamic"), "Intensity", "Amount of previous frames to render.", "intensity2", 30, 0, true);

    addConditionalSlider(type == "Ghost Frames", "Intensity", "Amount of previous frames to render.", "intensity_ghost", 30, 0, true);
    addConditionalSlider(type == "Ghost Frames", "Bleed Factor", "Lower = lighter ghosts.", "intensity_bleed", 1, 0, true);

    addConditionalSlider(type == realBlur, "Intensity", "Length of the trails.", "intensity_real", 30, 0, true);
    addConditionalSlider(type == realBlur, "Samples", "More samples = smoother but slower.", "samples", 64, 8, true);

    addConditionalSlider(type == "V4", "Intensity", "Amount of previous frames to render.", "intensity_onix", 30, 0, true);

    addConditionalSlider(type == "Time Aware Blur", "Blur Time Constant", "Higher = longer trails. 0.067 = Vegas 240fps->60fps look.", "blurTimeConstant", 0.2f, 0.01f, false);
    addConditionalSlider(type == "Time Aware Blur", "Max History Frames", "Performance limit. More frames = smoother but slower.", "maxHistoryFrames", 16, 4, true);

    FlarialGUI::UnsetScrollView();

    resetPadding();
}

std::string MotionBlur::blurType() {
    const std::string& chosen = getOps<std::string>("blurType");
    if (chosen == realBlur && (SwapchainHook::isDX12 || !GameSupport::has(SupportLevel::Full))) return "Average Pixel Blur";
    return chosen;
}

size_t MotionBlur::pictureCount(const std::string& type) {
    if (type == "Average Pixel Blur" && getOps<bool>("dynamic")) {
        if (MC::fps > 450) return 5;
        if (MC::fps > 300) return 4;
        if (MC::fps >= 100) return 3;
        return MC::fps >= 75 ? 2 : 1;
    }

    const char* setting = "intensity2";
    if (type == "Ghost Frames") setting = "intensity_ghost";
    else if (type == "Time Aware Blur") setting = "maxHistoryFrames";
    else if (type == "V4") setting = "intensity_onix";
    return static_cast<size_t>(std::clamp(std::round(getOps<float>(setting)), 0.f, 30.f));
}

std::vector<float> MotionBlur::opacities(const std::string& type, const double now) {
    std::vector<float> result(history.size());

    if (type == "Time Aware Blur") {
        // The trail lasts as long at any frame rate.
        const double constant = std::max(getOps<float>("blurTimeConstant"), 0.001f);
        std::ranges::transform(history, result.begin(), [&](const StoredPicture& picture) {
            return static_cast<float>(std::exp((picture.time - now) / constant));
        });
        const float total = std::accumulate(result.begin(), result.end(), 0.f);
        for (float& opacity : result) opacity /= total;
        return result;
    }

    float opacity = 0.25f;
    float bleed = 0.95f;
    if (type == "Ghost Frames") {
        opacity = 0.3f;
        // Configurations of the original client contain 6 here, by mistake, and it had no effect.
        const float chosen = getOps<float>("intensity_bleed");
        bleed = chosen <= 1.f ? std::max(chosen, 0.f) : 0.8f;
    } else if (type == "V4") {
        opacity = 0.35f;
        bleed = 0.85f;
    }
    for (float& value : result) {
        value = opacity;
        opacity *= bleed;
    }
    return result;
}

void MotionBlur::onRender(RenderEvent& event) { render(false); }

void MotionBlur::onRenderUnderUI(RenderUnderUIEvent& event) { render(true); }

void MotionBlur::render(const bool underUI) {
    if (!isEnabled()) return;

    const std::string type = blurType();
    const bool wantsUnderUI = !SwapchainHook::isDX12 && type != "Ghost Frames" && getOps<bool>("renderUnderUI");
    if (underUI != wantsUnderUI) return;

    const std::lock_guard lock(historyMutex);
    const size_t wanted = type == realBlur ? 0 : pictureCount(type);
    if (SDK::getCurrentScreen() != "hud_screen" || ClickGUI::menuOpen || wanted == 0) history.clear();
    if (SDK::getCurrentScreen() != "hud_screen" || ClickGUI::menuOpen) return;

    if (type == realBlur) {
        RealMotionBlurHelper::render(getOps<float>("intensity_real"), static_cast<int>(getOps<float>("samples")), underUI);
        return;
    }
    if (wanted == 0) return;

    // The oldest texture receives the new picture: creating one at each frame would be slow.
    StoredPicture newest;
    while (history.size() >= wanted) {
        newest = std::move(history.front());
        history.pop_front();
    }
    if (!SwapchainHook::copyScreen(newest.copy, underUI ? UnderUIHooks::multisampledScreen() : nullptr)) return;
    newest.time = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    history.push_back(std::move(newest));

    drawHistory(opacities(type, history.back().time));
}

void MotionBlur::drawHistory(const std::vector<float>& opacities) {
    constexpr size_t picturesPerPass = 8;
    struct Constants {
        float weights[picturesPerPass];
        float resolution[2];
        float padding[2];
    };

    D3D11_TEXTURE2D_DESC size{};
    history.back().copy.texture->GetDesc(&size);

    for (size_t first = 0; first < history.size(); first += picturesPerPass) {
        Constants constants{{}, {static_cast<float>(size.Width), static_cast<float>(size.Height)}};
        ID3D11ShaderResourceView* pictures[picturesPerPass]{};

        // Weight of each picture in the result, as if they were drawn one over the other: each one hides a part of
        // those under it.
        float visible = 1.f;
        for (size_t i = std::min(picturesPerPass, history.size() - first); i-- > 0;) {
            pictures[i] = history[first + i].copy.view.get();
            constants.weights[i] = opacities[first + i] * visible;
            visible *= 1.f - opacities[first + i];
        }
        mixer.draw(SwapchainHook::renderTarget(), pictures, &constants, sizeof(constants));
    }
}
