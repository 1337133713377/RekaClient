#pragma once

#include "EngineCore.hpp"
#include "../D2D.hpp"
#include <wincodec.h>
#include <winrt/base.h>

#include <d3d11.h>
#include <d2d1.h>
#include <dwrite.h>

using namespace DirectX;

namespace FlarialGUI {
	// Effects on the whole picture
	void ApplyPaintEffect(float intensity);
	void ApplyHue(float saturation);
	void ApplyCombinedDeepFry();

	/// Blurs the screen behind a rounded rectangle.
	void BlurRect(D2D1_ROUNDED_RECT rect);

	/// Forgets what the effects keep on the graphics card. They start again when they are needed.
	void ReleaseEffects();
}
