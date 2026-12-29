#include "Engine.hpp"
#include "../../Client.hpp"
#include <charconv>
#include <utility>
#include <winrt/base.h>
#include <cmath>
#include <imgui/imgui_internal.h>
#include "Constraints.hpp"
#include "animations/fadeinout.hpp"
#include "Elements/Control/Tooltip/ToolTipStruct.hpp"
#include "Elements/Structs/HSV.hpp"
#include "Elements/Structs/Notification.hpp"
#include "Elements/Windows/WindowRect.hpp"
#include "Elements/Control/Slider/SliderRect.hpp"
#include "Elements/Control/TextBox/TextBoxStruct.hpp"
#include "Elements/Control/ColorPicker/ColorPicker.hpp"
#include "Elements/Control/Dropdown/DropdownStruct.hpp"
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>

#include "../../Module/Modules/ClickGUI/ClickGUI.hpp"

#define clickgui ModuleManager::getModule("ClickGUI")

// Static variables moved from header for better compilation performance
namespace FlarialGUI {
    std::stack<Dimensions> dimensionStack;
    std::vector<float> darkenAmounts(10000);
    std::vector<float> glowAlphas(10000);
    std::vector<float> opacityAmounts(100);
    std::vector<float> toggleSpacings(100);
    std::vector<float> rotationAngles(100, 0);
    std::vector<D2D1_COLOR_F> toggleColors(100, D2D1::ColorF(D2D1::ColorF::White));
    std::vector<D2D1_COLOR_F> buttonColors(100, D2D1::ColorF(D2D1::ColorF::Red));

    D2D1_COLOR_F rgbColor;
    float rgbHue = 0.0f;

    float frameFactor = 1;
    bool shouldAdditionalY = false;
    int additionalIndex = 0;
    int highestAddIndexes = 0;
    int activeColorPickerWindows = 0;
    int activeSliders = 0;

    bool isInScrollView = false;
    D2D1_RECT_F ScrollViewRect = D2D1::RectF();

    float scrollpos = 0;
    float scrollposmodifier = 0.f;
    float barscrollpos = 0;
    float barscrollposmodifier = 10.0f;

    std::string currentKeybind;

    std::vector<Notification> notifications;

    bool isInWindowRect = false;
    bool inMenu = false;
    bool resizing = false;

    int maxRect = 0;
}

std::unordered_map<std::string, ToolTipStruct> FlarialGUI::tooltips;
std::unordered_map<int, float> FlarialGUI::additionalY;
std::unordered_map<int, WindowRect> FlarialGUI::WindowRects;
std::unordered_map<int, SliderRect> FlarialGUI::SliderRects;
std::unordered_map<int, SliderIntRect> FlarialGUI::SliderIntRects;
std::unordered_map<int, RangeSliderRect> FlarialGUI::RangeSliderRects;
std::unordered_map<int, TextBoxStruct> FlarialGUI::TextBoxes;
std::unordered_map<int, ColorPicker> FlarialGUI::ColorPickers;
std::unordered_map<int, DropdownStruct> FlarialGUI::DropDownMenus;
std::unordered_map<int, KeybindSelector> FlarialGUI::KeybindSelectors;
std::unordered_map<int, bool> FlarialGUI::ToggleIsHovering;
std::unordered_map<int, bool> FlarialGUI::buttonsHovered;
std::unordered_map<int, bool> FlarialGUI::radioButtonsHovered;

void FlarialGUI::OverrideAlphaValues(float percent) {
	FlarialGUI::overriddenAlpha = percent;
}

void FlarialGUI::ResetOverrideAlphaValues() {
	FlarialGUI::overriddenAlpha = 1.f;
}

void FlarialGUI::resetColorPicker(size_t index) {
	FlarialGUI::ColorPickers[index].oldHex = "";
	FlarialGUI::ColorPickers[index].oldOpac = 0.0f;
	FlarialGUI::ColorPickers[index].newHex = "";
	FlarialGUI::ColorPickers[index].isActive = false;
	FlarialGUI::ColorPickers[index].hueX = 0.0f;
	FlarialGUI::ColorPickers[index].oldHueX = 0.0f;
	FlarialGUI::ColorPickers[index].movingHueX = false;
	FlarialGUI::ColorPickers[index].opacX = 0.0f;
	FlarialGUI::ColorPickers[index].movingOpacX = false;
	FlarialGUI::ColorPickers[index].shade = Vec2<float>{ -1, -1 };
	FlarialGUI::ColorPickers[index].movingShade = false;

	/*clickgui->color_pickers[index].value = nullptr;
	clickgui->color_pickers[index].opacity = nullptr;
	clickgui->color_pickers[index].rgb = nullptr;*/
}

bool FlarialGUI::CursorInRect(float rectX, float rectY, float width, float height) {
	if (MC::mousePos.x >= rectX && MC::mousePos.x <= rectX + width && MC::mousePos.y >= rectY &&
		MC::mousePos.y <= rectY + height) {
		return true;
	}
	return false;
}

bool FlarialGUI::isRectInRect(const D2D1_RECT_F& outer, const D2D1_RECT_F& inner) {
	return (inner.left <= outer.right &&
		inner.right >= outer.left &&
		inner.top <= outer.bottom &&
		inner.bottom >= outer.top);
}

void FlarialGUI::PushSize(float x, float y, float width, float height) {
	Dimensions size;
	size.x = x;
	size.y = y;
	size.width = width;
	size.height = height;

	dimensionStack.push(size);
}

void FlarialGUI::PopSize() {
	dimensionStack.pop();
}

void FlarialGUI::PopAllStack() {
	if (!dimensionStack.empty()) {
		dimensionStack.pop();
	}
}

static bool areAnimationsOn() {
	const auto* disabled = Client::settings.getSettingByName<bool>("disableanims");
	return !disabled || !disabled->value;
}

D2D_COLOR_F FlarialGUI::LerpColor(D2D_COLOR_F color1, D2D_COLOR_F color2, float t) {
	if (areAnimationsOn()) {
		// Interpolate each color channel separately
		float r = color1.r + (color2.r - color1.r) * t;
		float g = color1.g + (color2.g - color1.g) * t;
		float b = color1.b + (color2.b - color1.b) * t;
		float a = color1.a + (color2.a - color1.a) * t;

		return D2D1::ColorF(r, g, b, a);
	}
	else return color2;
}

void FlarialGUI::HSLToRGB(float h, float s, float l, float& r, float& g, float& b) {
	if (s == 0.0f) {
		r = g = b = l;
	}
	else {
		float q = (l < 0.5f) ? l * (1.0f + s) : l + s - l * s;
		float p = 2.0f * l - q;

		r = HueToRGB(p, q, h + 1.0f / 3.0f);
		g = HueToRGB(p, q, h);
		b = HueToRGB(p, q, h - 1.0f / 3.0f);
	}
}

float FlarialGUI::HueToRGB(float p, float q, float t) {
	if (t < 0.0f) t += 1.0f;
	if (t > 1.0f) t -= 1.0f;

	if (t < 1.0f / 6.0f) return p + (q - p) * 6.0f * t;
	if (t < 1.0f / 2.0f) return q;
	if (t < 2.0f / 3.0f) return p + (q - p) * (2.0f / 3.0f - t) * 6.0f;

	return p;
}

ImColor FlarialGUI::D2DColorToImColor(D2D1_COLOR_F color) {
	return ImColor(color.r, color.g, color.b, color.a);
}

HSV FlarialGUI::RGBtoHSV(D2D1_COLOR_F rgb) {
	float r = rgb.r;
	float g = rgb.g;
	float b = rgb.b;

	HSV out{};
	double min, max, delta;

	min = r < g ? r : g;
	min = min < b ? min : b;

	max = r > g ? r : g;
	max = max > b ? max : b;

	out.value = (float)max;                                // v
	delta = max - min;
	if (delta < 0.00001) {
		out.saturation = 0;
		out.hue = 0; // undefined, maybe nan?
		return out;
	}
	if (max > 0.0) { // NOTE: if Max is == 0, this divide would cause a crash
		out.saturation = (float)(delta / max);                  // s
	}
	else {
		// if max is 0, then r = g = b = 0
		// s = 0, h is undefined
		out.saturation = 0.0;
		out.hue = NAN;                            // its now undefined
		return out;
	}
	if (r >= max)                           // > is bogus, just keeps compilor happy
		out.hue = (float)((g - b) / delta);        // between yellow & magenta
	else if (g >= max)
		out.hue = 2.0f + (b - r) / delta;  // between cyan & yellow
	else
		out.hue = 4.0f + (r - g) / delta;  // between magenta & cyan

	out.hue *= 60.0;                              // degrees

	if (out.hue < 0.0)
		out.hue += 360.0;

	return out;
}

D2D1::ColorF FlarialGUI::HSVtoColorF(float H, float s, float v) {
	if (H > 360 || H < 0 || s > 1 || s < 0 || v > 1 || v < 0) {
		return { 0, 0, 0 };
	}
	float C = s * v;
	float X = C * (1 - abs(fmod(H / 60.0f, 2) - 1));
	float m = v - C;
	float r, g, b;
	if (H >= 0 && H < 60) {
		r = C, g = X, b = 0;
	}
	else if (H >= 60 && H < 120) {
		r = X, g = C, b = 0;
	}
	else if (H >= 120 && H < 180) {
		r = 0, g = C, b = X;
	}
	else if (H >= 180 && H < 240) {
		r = 0, g = X, b = C;
	}
	else if (H >= 240 && H < 300) {
		r = X, g = 0, b = C;
	}
	else {
		r = C, g = 0, b = X;
	}

	return { r + m, g + m, b + m };
}

D2D1::ColorF FlarialGUI::HexToColorF(const std::string_view hexString) {
	uint32_t color = 0; // Black when the text is not a color
	if (hexString.size() == 6) std::from_chars(hexString.data(), hexString.data() + hexString.size(), color, 16);
	return {color};
}


std::string FlarialGUI::ColorFToHex(const D2D1_COLOR_F& color) {
	// Convert the color components from the range [0.0, 1.0] to [0, 255]
	auto red = static_cast<uint8_t>(color.r * 255.0f);
	auto green = static_cast<uint8_t>(color.g * 255.0f);
	auto blue = static_cast<uint8_t>(color.b * 255.0f);

	// Combine the color components into a hex string
	char hexString[7];
	sprintf(hexString, "%02x%02x%02x", red, green, blue);

	return { hexString };
}


void FlarialGUI::ExtractResource(int id, const std::string& fileName, LPCTSTR type) {
	HRSRC resource = FindResource(Client::currentModule, MAKEINTRESOURCE(id), type);
	HGLOBAL handle = resource ? LoadResource(Client::currentModule, resource) : nullptr;
	const void* bytes = handle ? LockResource(handle) : nullptr;
	if (!bytes) return;

	std::ofstream file(Utils::getAssetsPath() + "\\" + fileName, std::ios::binary);
	file.write(static_cast<const char*>(bytes), SizeofResource(Client::currentModule, resource));
}

void FlarialGUI::SetScrollView(float x, float y, float width, float height) {
	FlarialGUI::isInScrollView = true;
	D2D1_RECT_F clipRect = D2D1::RectF(x, y, x + width, y + height);
	ScrollViewRect = clipRect;
	PushImClipRect(clipRect);
}

void FlarialGUI::UnsetScrollView() {
	FlarialGUI::isInScrollView = false;
	PopImClipRect();
}

void FlarialGUI::SetWindowRect(float x, float y, float width, float height, int currentNum, std::string modname) {
	if (MC::mouseButton == MouseButton::Right) return;
	float fixer = 0;
	isInWindowRect = true;

	D2D1_COLOR_F c = D2D1::ColorF(D2D1::ColorF::White);
	c.a = 0.5f;
	FlarialGUI::RoundedRect(x, y, c, width, height, 0, 0);
	c.a = 1.f;
	FlarialGUI::RoundedHollowRect(x, y, Constraints::RelativeConstraint(0.003f, "height", true), c, width, height, 0, 0);
	FlarialGUI::FlarialTextWithFont(x, y + 0.005f * MC::windowSize.y, FlarialGUI::to_wide(modname).c_str(), 0, 0, DWRITE_TEXT_ALIGNMENT_LEADING, Constraints::RelativeConstraint(0.1f, "height", true), DWRITE_FONT_WEIGHT_NORMAL, false);

	if (currentNum > maxRect) maxRect = currentNum;

	int i = 0;
	bool isOtherElementMoving = false;
	for (const auto& [key, rect] : WindowRects) {
		if (rect.isMovingElement && key != currentNum) {
			isOtherElementMoving = true;
			break;
		}
	}

	WindowRects[currentNum].width = width;
	WindowRects[currentNum].height = height;

	if (CursorInRect(x, y + (isInScrollView ? scrollpos : 0), width, height) && !WindowRects[currentNum].isHovering) {
		WindowRects[currentNum].isHovering = true;
		WinrtUtils::setCursorTypeThreaded(winrt::Windows::UI::Core::CoreCursorType::SizeAll);
	}
	else if (!CursorInRect(x, y + (isInScrollView ? scrollpos : 0), width, height) && WindowRects[currentNum].isHovering) {
		WindowRects[currentNum].isHovering = false;
		WinrtUtils::setCursorTypeThreaded(winrt::Windows::UI::Core::CoreCursorType::Arrow);
	}

	// If a drag is active but the mouse button was released outside the window,
	// the release event is never received and MC::held stays true. Poll the
	// actual OS button state to catch this and cancel the stale drag.
	// This function reads the real buttons: on a left-handed mouse, the main one is on the right.
	const int mainButton = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
	if (WindowRects[currentNum].isMovingElement && !(GetAsyncKeyState(mainButton) & 0x8000)) {
		WindowRects[currentNum].isMovingElement = false;
		WindowRects[currentNum].oriMouseX = -1;
		WindowRects[currentNum].oriMouseY = -1;
		MC::held = false;
	}

	if (!isOtherElementMoving) {
		if ((CursorInRect(x, y, width, height) || WindowRects[currentNum].isMovingElement) && MC::held) {
			if (!WindowRects[currentNum].isMovingElement) {
				//WindowRects[currentNum].oriMouseX = (MC::mousePos.x);
				//WindowRects[currentNum].oriMouseY = (MC::mousePos.y);
				WindowRects[currentNum].oriMouseX = (MC::mousePos.x - ((x + width / 2.0f)));
				WindowRects[currentNum].oriMouseY = (MC::mousePos.y - ((y + height / 2.0f)));
				WindowRects[currentNum].isMovingElement = true;
			}
			WindowRects[currentNum].hasBeenMoved = true;


			//WindowRects[currentNum].movedX = MC::mousePos.x + fixer;
			//WindowRects[currentNum].movedY = MC::mousePos.y;

			WindowRects[currentNum].movedX = ((MC::mousePos.x - WindowRects[currentNum].oriMouseX) - width / 2.0f) + fixer;
			WindowRects[currentNum].movedY = ((MC::mousePos.y - WindowRects[currentNum].oriMouseY) - height / 2.0f);
		}

		if (MC::mouseButton == MouseButton::None && !MC::held || MC::mouseButton == MouseButton::Left && !MC::held) {
			WindowRects[currentNum].isMovingElement = false;
			WindowRects[currentNum].oriMouseX = -1;
			WindowRects[currentNum].oriMouseY = -1;
		}
	}


	// Check if outside of screen and constrain window
	WindowRects[currentNum].fixer = fixer;
	if (WindowRects[currentNum].movedX - fixer < 0) WindowRects[currentNum].movedX = 0.001f + fixer;
	if (WindowRects[currentNum].movedY < 0) WindowRects[currentNum].movedY = 0;

	if (WindowRects[currentNum].movedX + width - fixer > MC::windowSize.x) WindowRects[currentNum].movedX = MC::windowSize.x - width + fixer;
	if (WindowRects[currentNum].movedY + height > MC::windowSize.y) WindowRects[currentNum].movedY = MC::windowSize.y - height;

	WindowRects[currentNum].percentageX = WindowRects[currentNum].movedX / MC::windowSize.x;
	WindowRects[currentNum].percentageY = WindowRects[currentNum].movedY / MC::windowSize.y;

	if (WindowRects[currentNum].isMovingElement && Client::settings.getSettingByName<bool>("snappinglines")->value && !MC::holdingCTRL) {
		const float alignmentThreshold = 10.0f;
		const ImColor pink(1.0f, 0.0f, 1.0f, 1.0f);


		for (int j = 0; j <= maxRect; j++) {
			if (j == currentNum) continue;

			auto it = WindowRects.find(j);
			if (it != WindowRects.end()) {
				auto& otherRect = it->second;

				// Snap to the left edge of another rectangle
				if (fabs(WindowRects[currentNum].movedX - otherRect.movedX - fixer) < alignmentThreshold) {
					ImGui::GetBackgroundDrawList()->AddLine(ImVec2(otherRect.movedX, 0), ImVec2(otherRect.movedX, MC::windowSize.y), pink, 2.0f);
					WindowRects[currentNum].movedX = otherRect.movedX + fixer;
				}

				// Snap to the right edge of another rectangle
				if (fabs(WindowRects[currentNum].movedX + width - (otherRect.movedX + otherRect.width) - fixer) < alignmentThreshold) {
					ImGui::GetBackgroundDrawList()->AddLine(ImVec2(otherRect.movedX + otherRect.width, 0), ImVec2(otherRect.movedX + otherRect.width, MC::windowSize.y), pink, 2.0f);
					WindowRects[currentNum].movedX = otherRect.movedX + otherRect.width - width + fixer;
				}

				// Snap to the top edge of another rectangle
				if (fabs(WindowRects[currentNum].movedY - otherRect.movedY) < alignmentThreshold) {
					ImGui::GetBackgroundDrawList()->AddLine(ImVec2(0, otherRect.movedY), ImVec2(MC::windowSize.x, otherRect.movedY), pink, 2.0f);
					WindowRects[currentNum].movedY = otherRect.movedY;
				}

				// Snap to the bottom edge of another rectangle
				if (fabs(WindowRects[currentNum].movedY + height - (otherRect.movedY + otherRect.height)) < alignmentThreshold) {
					ImGui::GetBackgroundDrawList()->AddLine(ImVec2(0, otherRect.movedY + otherRect.height), ImVec2(MC::windowSize.x, otherRect.movedY + otherRect.height), pink, 2.0f);
					WindowRects[currentNum].movedY = otherRect.movedY + otherRect.height - height;
				}

				// Snap to the center alignment with another rectangle horizontally
				if (fabs((WindowRects[currentNum].movedX + width / 2.0f) - (otherRect.movedX + otherRect.width / 2.0f) - fixer) < alignmentThreshold) {
					ImGui::GetBackgroundDrawList()->AddLine(ImVec2(otherRect.movedX + otherRect.width / 2.0f, 0), ImVec2(otherRect.movedX + otherRect.width / 2.0f, MC::windowSize.y), pink, 2.0f);
					WindowRects[currentNum].movedX = otherRect.movedX + otherRect.width / 2.0f - width / 2.0f + fixer;
				}

				// Snap to the center alignment with another rectangle vertically (no `fixer` on y-axis)
				if (fabs((WindowRects[currentNum].movedY + height / 2.0f) - (otherRect.movedY + otherRect.height / 2.0f)) < alignmentThreshold) {
					ImGui::GetBackgroundDrawList()->AddLine(ImVec2(0, otherRect.movedY + otherRect.height / 2.0f), ImVec2(MC::windowSize.x, otherRect.movedY + otherRect.height / 2.0f), pink, 2.0f);
					WindowRects[currentNum].movedY = otherRect.movedY + otherRect.height / 2.0f - height / 2.0f;
				}
			}
		}

		// Snap to the screen edges and center alignment with `fixer` adjustments on x-axis only
		if (fabs(WindowRects[currentNum].movedX - fixer) < alignmentThreshold) {
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(WindowRects[currentNum].movedX, 0),
				ImVec2(WindowRects[currentNum].movedX, MC::windowSize.y), pink, 2.0f);
			WindowRects[currentNum].movedX = fixer; // Snap to left edge with `fixer`
		}

		if (fabs(WindowRects[currentNum].movedX + width - MC::windowSize.x - fixer) < alignmentThreshold) {
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(WindowRects[currentNum].movedX + width, 0),
				ImVec2(WindowRects[currentNum].movedX + width, MC::windowSize.y), pink, 2.0f);
			WindowRects[currentNum].movedX = MC::windowSize.x - width + fixer; // Snap to right edge with `fixer`
		}

		// Snap to the vertical edges without fixer
		if (fabs(WindowRects[currentNum].movedY) < alignmentThreshold) {
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(0, WindowRects[currentNum].movedY),
				ImVec2(MC::windowSize.x, WindowRects[currentNum].movedY), pink, 2.0f);
			WindowRects[currentNum].movedY = 0.0f;
		}

		if (fabs(WindowRects[currentNum].movedY + height - MC::windowSize.y) < alignmentThreshold) {
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(0, WindowRects[currentNum].movedY + height),
				ImVec2(MC::windowSize.x, WindowRects[currentNum].movedY + height), pink, 2.0f);
			WindowRects[currentNum].movedY = MC::windowSize.y - height;
		}

		// Center align horizontally with fixer applied
		if (fabs((WindowRects[currentNum].movedX + width / 2.0f - MC::windowSize.x / 2.0f) - fixer) < alignmentThreshold) {
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(MC::windowSize.x / 2.0f, 0),
				ImVec2(MC::windowSize.x / 2.0f, MC::windowSize.y), pink, 2.0f);
			WindowRects[currentNum].movedX = MC::windowSize.x / 2.0f - width / 2.0f + fixer;
		}

		// Center align vertically without fixer
		if (fabs(WindowRects[currentNum].movedY + height / 2.0f - MC::windowSize.y / 2.0f) < alignmentThreshold) {
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(0, MC::windowSize.y / 2.0f),
				ImVec2(MC::windowSize.x, MC::windowSize.y / 2.0f), pink, 2.0f);
			WindowRects[currentNum].movedY = MC::windowSize.y / 2.0f - height / 2.0f;
		}
	}
}


void FlarialGUI::UnsetWindowRect() {
	isInWindowRect = false;
}

Vec2<float> FlarialGUI::CalculateMovedXY(float x, float y, int num, float rectWidth, float rectHeight) {
	if (isInWindowRect && WindowRects[num].hasBeenMoved) {

		WindowRects[num].percentageX = WindowRects[num].movedX / MC::windowSize.x;
		WindowRects[num].percentageY = WindowRects[num].movedY / MC::windowSize.y;

		x = (WindowRects[num].percentageX * MC::windowSize.x);
		y = (WindowRects[num].percentageY * MC::windowSize.y);

	}

	if (x - WindowRects[num].fixer < 0) x = 0.001f - WindowRects[num].fixer;
	if (y < 0) y = 0;

	if (x + rectWidth - WindowRects[num].fixer > MC::windowSize.x) x = MC::windowSize.x - rectWidth + WindowRects[num].fixer;
	if (y + rectHeight > MC::windowSize.y) y = MC::windowSize.y - rectHeight;

	if (x == 0) x = 0.0001f;
	if (y == 0) y = 0.0001f;


	return Vec2<float>{x, y};
}

Vec2<float> FlarialGUI::GetCenterXY(float rectWidth, float rectHeight) {
	return Vec2<float>{(MC::windowSize.x - rectWidth) / 2.0f, (MC::windowSize.y - rectHeight) / 2.0f};
}

/// Resets all GUI element states (windows, sliders, text boxes, color pickers, dropdowns)
void FlarialGUI::ResetUIState() {
	for (auto& i : WindowRects) {
		i.second = WindowRect();
	}

	for (auto& i : SliderRects) {
		i.second = SliderRect();
	}

	for (auto& i : TextBoxes) {
		i.second.reset();
	}

	for (auto& i : ColorPickers) {
		i.second = ::ColorPicker();
	}

	for (auto& i : DropDownMenus) {
		i.second = DropdownStruct();
	}

	activeColorPickerWindows = 0;

}

/* rotation stuff */

static int rotation_start_index;
void FlarialGUI::ImRotateStart()
{
	rotation_start_index = ImGui::GetBackgroundDrawList()->VtxBuffer.Size;
}

ImVec2 FlarialGUI::ImRotationCenter()
{
	ImVec2 l(FLT_MAX, FLT_MAX), u(-FLT_MAX, -FLT_MAX); // bounds

	const auto& buf = ImGui::GetBackgroundDrawList()->VtxBuffer;
	for (int i = rotation_start_index; i < buf.Size; i++)
		l = ImMin(l, buf[i].pos), u = ImMax(u, buf[i].pos);

	return ImVec2((l.x + u.x) / 2, (l.y + u.y) / 2); // or use _ClipRectStack?
}


void FlarialGUI::ImRotateEnd(float angle, ImVec2 center)
{
	float rad = angle * IM_PI / 180.0f;  // Convert angle from degrees to radians
	float s = sin(rad), c = cos(rad);
	center = ImRotate(center, s, c) - center;

	auto& buf = ImGui::GetBackgroundDrawList()->VtxBuffer;
	for (int i = rotation_start_index; i < buf.Size; i++)
		buf[i].pos = ImRotate(buf[i].pos, s, c) - center;
}

/* rotation stuff end */


std::vector<D2D_RECT_F> PreviousClippingRects = {};

void FlarialGUI::PushImClipRect(ImVec2 pos, ImVec2 size, bool overridePreviousClipping) {
	//lp;
	ImVec2 max(pos.x + size.x, pos.y + size.y);

    if (!overridePreviousClipping and !PreviousClippingRects.empty())
    {
        ImVec2 ClippedPos(PreviousClippingRects.back().left, PreviousClippingRects.back().top);
        ImVec2 ClippedSize(PreviousClippingRects.back().right, PreviousClippingRects.back().bottom);

        if (ClippedPos.x >= pos.x) pos.x = ClippedPos.x + 1;
        if (ClippedPos.y >= pos.y) pos.y = ClippedPos.y + 1;
        if (ClippedSize.x <= max.x) max.x = ClippedSize.x - 1;
        if (ClippedSize.y <= max.y) max.y = ClippedSize.y - 1;
    }

	PreviousClippingRects.push_back(D2D_RECT_F(pos.x, pos.y, max.x, max.y));


	ImGui::GetBackgroundDrawList()->PushClipRect(pos, max);

}

void FlarialGUI::PushImClipRect(D2D_RECT_F rect, bool overridePreviousClipping) {
    ImVec2 pos(rect.left, rect.top);
    ImVec2 size(rect.right - rect.left, rect.bottom - rect.top);

	ImVec2 max(pos.x + size.x, pos.y + size.y);

    if (!overridePreviousClipping and !PreviousClippingRects.empty())
    {
        ImVec2 ClippedPos(PreviousClippingRects.back().left, PreviousClippingRects.back().top);
        ImVec2 ClippedSize(PreviousClippingRects.back().right, PreviousClippingRects.back().bottom);

        if (ClippedPos.x >= pos.x) pos.x = ClippedPos.x + 1;
        if (ClippedPos.y >= pos.y) pos.y = ClippedPos.y + 1;
        if (ClippedSize.x <= max.x) max.x = ClippedSize.x - 1;
        if (ClippedSize.y <= max.y) max.y = ClippedSize.y - 1;
    }

    PreviousClippingRects.push_back(D2D_RECT_F(pos.x, pos.y, max.x, max.y));

	ImGui::GetBackgroundDrawList()->PushClipRect(pos, max);

}

void FlarialGUI::PopImClipRect() {
    if (!PreviousClippingRects.empty()) {
        PreviousClippingRects.pop_back();
    }
    ImGui::GetBackgroundDrawList()->PopClipRect();
}

// Notify() is called from game, network and script threads. The render thread collects the texts on its next frame.
static std::mutex pendingNotificationsMutex;
static std::vector<std::string> pendingNotifications;

void FlarialGUI::Notify(const std::string& text) {
	std::lock_guard lock(pendingNotificationsMutex);
	pendingNotifications.push_back(text);
}

void FlarialGUI::NotifyHeartbeat() {
	{
		std::lock_guard lock(pendingNotificationsMutex);
		for (const std::string& text : pendingNotifications) notifications.push_back({.text = to_wide(text)});
		pendingNotifications.clear();
	}
	if (notifications.empty()) return;

	// Everything is measured again at each frame, because the size of the window may have changed.
	const Vec2<float> round = Constraints::RoundingConstraint(20, 20);
	const float height = Constraints::RelativeConstraint(0.035f, "height", true);
	const float gap = Constraints::RelativeConstraint(0.01f, "height", true);
	const float margin = Constraints::RelativeConstraint(0.0345f, "height", true);
	const float fontSize = Constraints::RelativeConstraint(0.128f, "height", true);
	const float distance = MC::windowSize.y * 0.08f;
	const D2D_COLOR_F color = ClickGUI::getColor("primary1");
	const auto now = std::chrono::steady_clock::now();

	float y = MC::windowSize.y;
	for (Notification& n : notifications) {
		const float width = getFlarialTextSize(n.text.c_str(), 0, 0, DWRITE_TEXT_ALIGNMENT_CENTER, fontSize,
											   DWRITE_FONT_WEIGHT_NORMAL).x + margin;
		const float x = (MC::windowSize.x - width) / 2;
		RoundedRect(x, y - n.shown * distance, color, width, height, round.x, round.x);
		FlarialTextWithFont(x, y - n.shown * distance, n.text.c_str(), width, height, DWRITE_TEXT_ALIGNMENT_CENTER, fontSize,
							DWRITE_FONT_WEIGHT_NORMAL);
		y -= height + gap;

		// The targets are beyond the ends, otherwise the movement would never finish.
		if (!n.arrival) {
			lerp(n.shown, 1.25f, frameFactor * 0.067f);
			if (n.shown >= 1) n.arrival = now;
		} else if (now - *n.arrival > std::chrono::seconds(5)) {
			lerp(n.shown, -6.f, frameFactor * 0.052f);
		}
	}

	std::erase_if(notifications, [](const Notification& n) { return n.arrival && n.shown <= 0; });
}

template<typename T>
void FlarialGUI::lerp(T& a, const T& b, float t) {
	if (areAnimationsOn()) {
		float interpolatedValue = a + (b - a) * t;
		float roundedValue = std::ceilf(interpolatedValue * 1000.0f) / 1000.0f;
		a = roundedValue;
	}
	else a = b;
}

// Used by other translation units; without this the symbol disappears once every call here is inlined.
template void FlarialGUI::lerp<float>(float& a, const float& b, float t);

void FlarialGUI::SetIsInAdditionalYMode() {
	shouldAdditionalY = true;
}

void FlarialGUI::UnSetIsInAdditionalYMode() {
	shouldAdditionalY = false;
}
