#include <chrono>

#include <Client/Client.hpp>
#include <Client/GUI/D2D.hpp>
#include <Client/GUI/Engine/Engine.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>

// Effects drawn by Direct2D over the picture of the game

namespace {
    struct ScreenEffectObjects {
        /// The screen, as the effects read it: an effect cannot read the picture it draws on.
        ScreenCopy screen;
        winrt::com_ptr<ID3D11Texture2D> bitmapSource;
        winrt::com_ptr<ID2D1Bitmap1> bitmap;

        winrt::com_ptr<ID2D1Effect> saturation;
        winrt::com_ptr<ID2D1Effect> morphology;
        winrt::com_ptr<ID2D1Effect> fewColors;
        winrt::com_ptr<ID2D1Effect> edges;

        winrt::com_ptr<ID2D1Effect> gaussianBlur;
        winrt::com_ptr<ID2D1ImageBrush> blurBrush;
        std::chrono::steady_clock::time_point blurTime;
    };
    ScreenEffectObjects screenEffects;

    /// Reads the screen as it is now. Returns nullptr when it is not possible.
    ID2D1Bitmap1* readScreenForEffects() {
        auto& effects = screenEffects;
        if (!SwapchainHook::useDirect2D() || !SwapchainHook::copyScreen(effects.screen)) return nullptr;
        if (effects.bitmap && effects.bitmapSource == effects.screen.texture) return effects.bitmap.get();

        const auto surface = effects.screen.texture.try_as<IDXGISurface>();
        if (!surface) return nullptr;
        D3D11_TEXTURE2D_DESC description{};
        effects.screen.texture->GetDesc(&description);

        // The game does not take care of the transparency of its picture, so it is ignored when that is possible.
        for (const auto alpha : {D2D1_ALPHA_MODE_IGNORE, D2D1_ALPHA_MODE_PREMULTIPLIED}) {
            const auto properties = D2D1::BitmapProperties1(
                D2D1_BITMAP_OPTIONS_NONE, D2D1::PixelFormat(description.Format, alpha), 96.f, 96.f);
            effects.bitmap = nullptr;
            if (SUCCEEDED(D2D::context->CreateBitmapFromDxgiSurface(surface.get(), &properties, effects.bitmap.put()))) {
                effects.bitmapSource = effects.screen.texture;
                return effects.bitmap.get();
            }
        }
        return nullptr;
    }

    /// Creates the effect at its first use and gives it the screen. Returns nullptr when it is not possible.
    ID2D1Effect* prepareScreenEffect(winrt::com_ptr<ID2D1Effect>& effect, const CLSID& type) {
        ID2D1Bitmap1* screen = readScreenForEffects();
        if (!screen) return nullptr;
        if (!effect && FAILED(D2D::context->CreateEffect(type, effect.put()))) return nullptr;
        effect->SetInput(0, screen);
        return effect.get();
    }

    template <typename T>
    T clientSettingOr(const char* name, const T fallback) {
        const auto* setting = Client::settings.getSettingByName<T>(name);
        return setting ? setting->value : fallback;
    }

    /// The blur of the interface follows the game less often when the game is slow.
    std::chrono::duration<float> hudBlurInterval() {
        float timesPerSecond = 15.f;
        if (MC::fps >= 120) timesPerSecond = 120.f;
        else if (MC::fps >= 60) timesPerSecond = 60.f;
        else if (MC::fps >= 50) timesPerSecond = 30.f;
        else if (MC::fps > 35) timesPerSecond = 20.f;
        return std::chrono::duration<float>(1.f / timesPerSecond);
    }

    D2D1_GAUSSIANBLUR_OPTIMIZATION hudBlurQuality() {
        const bool adapts = clientSettingOr("dynamicblurrquality", true);
        if (adapts && MC::fps < 55) return D2D1_GAUSSIANBLUR_OPTIMIZATION_SPEED;
        if (adapts && MC::fps <= 120) return D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED;
        return clientSettingOr("highqualityblur", false) ? D2D1_GAUSSIANBLUR_OPTIMIZATION_QUALITY
                                                         : D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED;
    }

    /// Prepares the blurred picture the modules show behind them. Returns nullptr when there is none.
    ID2D1ImageBrush* prepareHudBlur() {
        auto& effects = screenEffects;
        const auto now = std::chrono::steady_clock::now();

        // Behind the menu, the last picture is enough.
        const bool recent = FlarialGUI::inMenu ||
                            (clientSettingOr("limitblurfps", true) && now - effects.blurTime < hudBlurInterval());
        if (effects.blurBrush && recent) return SwapchainHook::useDirect2D() ? effects.blurBrush.get() : nullptr;

        const float intensity = clientSettingOr("blurintensity", 2.0f);
        if (intensity <= 1.f) return nullptr;

        ID2D1Effect* blur = prepareScreenEffect(effects.gaussianBlur, CLSID_D2D1GaussianBlur);
        if (!blur) return nullptr;
        blur->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD);
        blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, intensity);
        blur->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, hudBlurQuality());

        winrt::com_ptr<ID2D1Image> blurred;
        blur->GetOutput(blurred.put());
        if (effects.blurBrush) {
            effects.blurBrush->SetImage(blurred.get());
        } else {
            const auto properties =
                D2D1::ImageBrushProperties(D2D1::RectF(0, 0, MC::windowSize.x, MC::windowSize.y));
            if (FAILED(D2D::context->CreateImageBrush(blurred.get(), properties, effects.blurBrush.put())))
                return nullptr;
        }

        effects.blurTime = now;
        return effects.blurBrush.get();
    }
}

void FlarialGUI::BlurRect(const D2D1_ROUNDED_RECT rect) {
    if (ID2D1ImageBrush* brush = prepareHudBlur()) D2D::context->FillRoundedRectangle(rect, brush);
}

void FlarialGUI::ApplyHue(const float saturation) {
    if (ID2D1Effect* effect = prepareScreenEffect(screenEffects.saturation, CLSID_D2D1Saturation)) {
        effect->SetValue(D2D1_SATURATION_PROP_SATURATION, saturation);
        D2D::context->DrawImage(effect);
    }
}

void FlarialGUI::ApplyPaintEffect(const float intensity) {
    if (ID2D1Effect* effect = prepareScreenEffect(screenEffects.morphology, CLSID_D2D1Morphology)) {
        effect->SetValue(D2D1_MORPHOLOGY_PROP_MODE, D2D1_MORPHOLOGY_MODE_ERODE);
        effect->SetValue(D2D1_MORPHOLOGY_PROP_WIDTH, static_cast<UINT32>(intensity)); // Direct2D refuses a float here
        D2D::context->DrawImage(effect);
    }
}

void FlarialGUI::ApplyCombinedDeepFry() {
    auto& edges = screenEffects.edges;
    ID2D1Effect* colors = prepareScreenEffect(screenEffects.fewColors, CLSID_D2D1DiscreteTransfer);
    if (!colors || (!edges && FAILED(D2D::context->CreateEffect(CLSID_D2D1EdgeDetection, edges.put())))) return;

    constexpr float table[] = {0.0f, 0.5f, 1.0f};
    colors->SetValue(D2D1_DISCRETETRANSFER_PROP_RED_TABLE, table);
    colors->SetValue(D2D1_DISCRETETRANSFER_PROP_GREEN_TABLE, table);
    colors->SetValue(D2D1_DISCRETETRANSFER_PROP_BLUE_TABLE, table);

    edges->SetInputEffect(0, colors);
    edges->SetValue(D2D1_EDGEDETECTION_PROP_STRENGTH, 0.5f);
    edges->SetValue(D2D1_EDGEDETECTION_PROP_BLUR_RADIUS, 0.0f);
    edges->SetValue(D2D1_EDGEDETECTION_PROP_MODE, D2D1_EDGEDETECTION_MODE_SOBEL);
    edges->SetValue(D2D1_EDGEDETECTION_PROP_OVERLAY_EDGES, FALSE);
    edges->SetValue(D2D1_EDGEDETECTION_PROP_ALPHA_MODE, D2D1_ALPHA_MODE_PREMULTIPLIED);
    D2D::context->DrawImage(edges.get());
}

void FlarialGUI::ReleaseEffects() { screenEffects = {}; }
