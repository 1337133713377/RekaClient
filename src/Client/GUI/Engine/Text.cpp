#include "Engine.hpp"

#include <array>
#include <cmath>
#include <optional>
#include <span>
#include <unordered_map>
#include <utility>

#include <dwrite.h>
#include <winrt/base.h>

#include <imgui/imgui_freetype.h>

#include <Client/Client.hpp>
#include <Client/Module/Modules/ClickGUI/ClickGUI.hpp>
#include <Utils/Memory/Memory.hpp>

#include "TextFormat.hpp"

std::unordered_map<std::string, float> FlarialGUI::TextSizes;
std::unordered_map<std::string, Vec2<float>> FlarialGUI::TextSizesXY;

// ---------------------------------------------------------------------------------------------------------------------
// Conversions. They are called from several threads, so they keep nothing.
// ---------------------------------------------------------------------------------------------------------------------

std::string FlarialGUI::WideToNarrow(const std::wstring& wide) {
	if (std::ranges::all_of(wide, [](const wchar_t letter) { return letter < 0x80; })) {
		std::string narrow(wide.size(), '\0');
		std::ranges::transform(wide, narrow.begin(), [](const wchar_t letter) { return static_cast<char>(letter); });
		return narrow;
	}

	const int length = static_cast<int>(wide.size());
	std::string narrow(WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, nullptr, 0, nullptr, nullptr), '\0');
	WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, narrow.data(), static_cast<int>(narrow.size()), nullptr, nullptr);
	return narrow;
}

std::wstring FlarialGUI::to_wide(const std::string& narrow) {
	if (std::ranges::all_of(narrow, [](const char letter) { return static_cast<unsigned char>(letter) < 0x80; }))
		return {narrow.begin(), narrow.end()};

	// The game and our files use UTF-8. Some functions of Windows still give texts in the older encoding of the computer.
	const int length = static_cast<int>(narrow.size());
	UINT encoding = CP_UTF8;
	int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, narrow.data(), length, nullptr, 0);
	if (size == 0) {
		encoding = CP_ACP;
		size = MultiByteToWideChar(CP_ACP, 0, narrow.data(), length, nullptr, 0);
	}
	std::wstring wide(size, L'\0');
	MultiByteToWideChar(encoding, 0, narrow.data(), length, wide.data(), size);
	return wide;
}

DWRITE_FONT_WEIGHT FlarialGUI::GetFontWeightFromString(const std::string& name) {
	if (name == "Bold") return DWRITE_FONT_WEIGHT_BOLD;
	if (name == "SemiBold") return DWRITE_FONT_WEIGHT_SEMI_BOLD;
	if (name == "ExtraBold") return DWRITE_FONT_WEIGHT_EXTRA_BOLD;
	if (name == "Medium") return DWRITE_FONT_WEIGHT_MEDIUM;
	if (name == "Light") return DWRITE_FONT_WEIGHT_LIGHT;
	if (name == "ExtraLight") return DWRITE_FONT_WEIGHT_EXTRA_LIGHT;
	return DWRITE_FONT_WEIGHT_NORMAL;
}

// ---------------------------------------------------------------------------------------------------------------------
// Fonts
// ---------------------------------------------------------------------------------------------------------------------

namespace {
	// ImGui draws the letters from pictures prepared for one of these sizes.
	constexpr std::array fontSizes{16, 32, 64, 128, 256};
	// The larger ones take up to 60 MB of video memory, so they are only prepared when a text needs them.
	constexpr int largestUsualFontSize = 64;

	// The fonts that come with the client
	constexpr auto defaultFontName = "Space Grotesk";
	constexpr auto minecraftFontName = "minecraft";

	/// The fonts ImGui knows. A null pointer means that the font cannot be used.
	std::unordered_map<FontKey, ImFont*> loadedFonts;
	std::vector<FontKey> requestedFonts;

	struct FontFile {
		std::vector<std::byte> bytes;
		int face = 0; ///< Some files contain several fonts
	};

	bool comesWithClient(const FontKey& font) {
		return font.name == defaultFontName || font.name == minecraftFontName;
	}

	FontFile readFontResource(const int id) {
		HRSRC resource = FindResource(Client::currentModule, MAKEINTRESOURCE(id), RT_RCDATA);
		HGLOBAL handle = resource ? LoadResource(Client::currentModule, resource) : nullptr;
		const auto* bytes = handle ? static_cast<const std::byte*>(LockResource(handle)) : nullptr;
		if (!bytes) return {};
		return {std::vector(bytes, bytes + SizeofResource(Client::currentModule, resource))};
	}

	/// Finds the file of a font installed in Windows. The closest weight is used when the exact one does not exist.
	FontFile readWindowsFont(const std::string& name, const DWRITE_FONT_WEIGHT weight) {
		winrt::com_ptr<IDWriteFactory> factory;
		winrt::com_ptr<IDWriteFontCollection> fonts;
		if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
									   reinterpret_cast<::IUnknown**>(factory.put()))) ||
			FAILED(factory->GetSystemFontCollection(fonts.put())))
			return {};

		UINT32 index = 0;
		BOOL exists = FALSE;
		winrt::com_ptr<IDWriteFontFamily> family;
		winrt::com_ptr<IDWriteFont> font;
		winrt::com_ptr<IDWriteFontFace> face;
		if (FAILED(fonts->FindFamilyName(FlarialGUI::to_wide(name).c_str(), &index, &exists)) || !exists ||
			FAILED(fonts->GetFontFamily(index, family.put())) ||
			FAILED(family->GetFirstMatchingFont(weight, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, font.put())) ||
			FAILED(font->CreateFontFace(face.put())))
			return {};

		UINT32 count = 1;
		winrt::com_ptr<IDWriteFontFile> file;
		winrt::com_ptr<IDWriteFontFileLoader> loader;
		const void* key = nullptr;
		UINT32 keySize = 0;
		if (FAILED(face->GetFiles(&count, file.put())) || !file || FAILED(file->GetReferenceKey(&key, &keySize)) ||
			FAILED(file->GetLoader(loader.put())))
			return {};

		const auto localLoader = loader.try_as<IDWriteLocalFontFileLoader>();
		UINT32 length = 0;
		if (!localLoader || FAILED(localLoader->GetFilePathLengthFromKey(key, keySize, &length))) return {};
		std::wstring path(length, L'\0');
		if (FAILED(localLoader->GetFilePathFromKey(key, keySize, path.data(), length + 1))) return {};

		return {Memory::readFile(path), static_cast<int>(face->GetIndex())};
	}

	FontFile readFont(const FontKey& font) {
		if (font.name == minecraftFontName) return readFontResource(IDR_MINECRAFTIA_TTF);
		if (font.name == defaultFontName)
			return readFontResource(font.weight == DWRITE_FONT_WEIGHT_BOLD ? IDR_FONT_BOLD_TTF : IDR_FONT_TTF);
		return readWindowsFont(font.name, font.weight);
	}

	/// The letters of the languages written in the Latin alphabet, and the punctuation that goes with them.
	const ImWchar* usualLetters() {
		static constexpr ImWchar ranges[] = {0x0020, 0x00FF, 0x0100, 0x017F, 0x2010, 0x2027, 0x20AC, 0x20AC, 0};
		return ranges;
	}

	/// What the settings say about texts. Read once per frame, because the interface draws up to a few hundred texts.
	struct TextOptions {
		struct Font {
			std::string name;
			float scale = 1.f;
		};

		struct Choice {
			bool known = false;
			ImFont* font = nullptr;
		};

		int frame = -1;
		bool pixelated = false;
		std::optional<DWRITE_FONT_WEIGHT> weight;
		Font fonts[2];							   ///< Of the menu, then of the modules
		Choice choices[2][10][fontSizes.size()]{}; ///< The fonts already looked for: [menu or modules][weight][size]
	};

	template <typename T>
	T textSetting(const char* name, T fallback) {
		const auto* setting = Client::settings.getSettingByName<T>(name);
		return setting ? setting->value : fallback;
	}

	TextOptions::Font readTextFont(const char* fontSetting, const char* scaleSetting) {
		TextOptions::Font font{textSetting<std::string>(fontSetting, defaultFontName), textSetting(scaleSetting, 1.f)};
		if (font.name.contains(minecraftFontName)) font.name = minecraftFontName;

		if (font.scale < 0.5f || font.scale > 2.0f) {
			font.scale = 1.f;
			if (auto* setting = Client::settings.getSettingByName<float>(scaleSetting)) setting->value = 1.f;
		}
		return font;
	}

	TextOptions& currentTextOptions() {
		static TextOptions options;
		const int frame = ImGui::GetFrameCount();
		if (options.frame == frame) return options;

		options = {};
		options.frame = frame;
		options.pixelated = textSetting("pixelateFonts", false);
		if (textSetting("overrideFontWeight", false))
			options.weight = FlarialGUI::GetFontWeightFromString(textSetting<std::string>("fontWeight", "Normal"));
		options.fonts[0] = readTextFont("fontname", "gui_font_scale");
		options.fonts[1] = readTextFont("mod_fontname", "modules_font_scale");
		return options;
	}

	/// Returns nullptr when the font is not usable, or not yet. In that case it will be loaded for the next frame.
	ImFont* findLoadedFont(FontKey font) {
		// The fonts that come with the client do not exist in every weight.
		if (comesWithClient(font) && (font.weight != DWRITE_FONT_WEIGHT_BOLD || font.name == minecraftFontName))
			font.weight = DWRITE_FONT_WEIGHT_NORMAL;

		const auto known = loadedFonts.find(font);
		if (known != loadedFonts.end()) return known->second;
		if (std::ranges::find(requestedFonts, font) == requestedFonts.end()) requestedFonts.push_back(std::move(font));
		return nullptr;
	}

	/// The font of a text, or nullptr during the short time when no font is loaded.
	ImFont* chooseFont(TextOptions& options, const bool moduleFont, const DWRITE_FONT_WEIGHT weight, const size_t size) {
		auto& choice = options.choices[moduleFont][std::clamp(weight / 100, 0, 9)][size];
		if (choice.known) return choice.font;

		const DWRITE_FONT_WEIGHT wanted = options.weight.value_or(weight);
		choice.known = true;
		choice.font = findLoadedFont({options.fonts[moduleFont].name, wanted, fontSizes[size]});
		if (!choice.font) choice.font = findLoadedFont({defaultFontName, wanted, fontSizes[size]});
		return choice.font;
	}
}

bool FlarialGUI::LoadRequestedFonts() {
	ImFontAtlas* atlas = ImGui::GetIO().Fonts;

	static bool pixelated = false;
	if (std::exchange(pixelated, textSetting("pixelateFonts", false)) != pixelated) ForgetFonts();
	if (requestedFonts.empty()) return false;

	std::vector<FontKey> added;
	for (const FontKey& request : std::exchange(requestedFonts, {})) {
		const FontFile file = readFont(request);
		if (file.bytes.size() < 100) {
			Logger::warn("The font \"{}\" was not found", request.name);
			loadedFonts[request] = nullptr;
			continue;
		}

		for (const int size : fontSizes) {
			if (size != request.size && size > largestUsualFontSize) continue;

			FontKey font{request.name, request.weight, size};
			if (loadedFonts.contains(font)) continue;

			ImFontConfig config;
			config.FontNo = file.face;
			config.FontDataOwnedByAtlas = false; // ImGui makes a copy
			config.FontBuilderFlags =
				pixelated ? ImGuiFreeTypeBuilderFlags_Monochrome : ImGuiFreeTypeBuilderFlags_MonoHinting;
			loadedFonts[font] = atlas->AddFontFromMemoryTTF(const_cast<std::byte*>(file.bytes.data()),
															static_cast<int>(file.bytes.size()), static_cast<float>(size),
															&config, usualLetters());
			added.push_back(std::move(font));
		}
	}
	if (added.empty()) return false;

	atlas->Flags |= ImFontAtlasFlags_NoPowerOfTwoHeight;
	if (atlas->Build()) return true;

	// One of the new fonts is damaged, and it prevents the others from being used. Everything starts again without it.
	Logger::warn("A font cannot be used, the default one replaces it");
	ForgetFonts();
	for (const FontKey& font : added)
		if (!comesWithClient(font)) loadedFonts[font] = nullptr;
	return true;
}

void FlarialGUI::ForgetFonts() {
	loadedFonts.clear();
	requestedFonts.clear();
	currentTextOptions() = {};
	ImGui::GetIO().Fonts->Clear();
}

// ---------------------------------------------------------------------------------------------------------------------
// Texts
// ---------------------------------------------------------------------------------------------------------------------

namespace {
	struct PreparedText {
		ImFont* font = nullptr; ///< Null when nothing can be drawn
		float size = 0;
		bool pixelated = false;
		std::string text;
		ImVec2 area{0, 0};
	};

	PreparedText prepareText(const wchar_t* text, const float fontSize, const DWRITE_FONT_WEIGHT weight,
							 const bool moduleFont) {
		TextOptions& options = currentTextOptions();

		PreparedText prepared;
		prepared.pixelated = options.pixelated;
		prepared.size = fontSize * options.fonts[moduleFont].scale * 0.18f;
		if (prepared.pixelated && prepared.size > 1.f) prepared.size = std::floor(prepared.size);

		size_t closest = 0;
		while (closest + 1 < fontSizes.size() && prepared.size > static_cast<float>(fontSizes[closest])) ++closest;
		prepared.font = chooseFont(options, moduleFont, weight, closest);
		if (!prepared.font || !prepared.font->IsLoaded()) return {};

		prepared.text = FlarialGUI::WideToNarrow(text);
		prepared.area = prepared.font->CalcTextSizeA(prepared.size, FLT_MAX, 0.f, prepared.text.data(),
													 prepared.text.data() + prepared.text.size());
		prepared.area.x = std::floor(prepared.area.x + 0.99999f); // As ImGui::CalcTextSize does
		return prepared;
	}
}

ImVec2 FlarialGUI::getFlarialTextSize(const wchar_t* text, const float width, const float height,
	const DWRITE_TEXT_ALIGNMENT alignment, const float fontSize,
	const DWRITE_FONT_WEIGHT weight, bool moduleFont, bool skipOpacityOverride) {
	return prepareText(text, fontSize, weight, moduleFont).area;
}

std::string FlarialGUI::FlarialTextWithFont(float x, float y, const wchar_t* text, const float width, const float height,
	const DWRITE_TEXT_ALIGNMENT alignment, const float fontSize,
	const DWRITE_FONT_WEIGHT weight, bool moduleFont, bool skipOpacityOverride) {

	D2D1_COLOR_F color = ClickGUI::getColor("globalText");
	color.a *= FlarialGUI::overriddenAlpha;

	if (FlarialGUI::inMenu && !skipOpacityOverride && ClickGUI::settingsOpacity != 1 && ClickGUI::curr != "modules" && !ClickGUI::editmenu) color.a = ClickGUI::settingsOpacity;

	return FlarialTextWithFont(x, y, text, width, height, alignment, fontSize, weight, color, moduleFont);
}

std::string FlarialGUI::FlarialTextWithFont(float x, float y, const wchar_t* text, const float width, const float height,
	const DWRITE_TEXT_ALIGNMENT alignment, const float fontSize,
	const DWRITE_FONT_WEIGHT weight, D2D1_COLOR_F color, bool moduleFont) {

	if (isInScrollView) y += scrollpos;
	if (shouldAdditionalY) {
		for (int i = 0; i < highestAddIndexes + 1; i++) {
			if (i <= additionalIndex && additionalY[i] > 0.0f) {
				y += additionalY[i];
			}
		}
	}
	if (isInScrollView && !isRectInRect(ScrollViewRect, D2D1::RectF(x, y, x + width, y + height))) return "no";

	const PreparedText prepared = prepareText(text, fontSize, weight, moduleFont);
	if (!prepared.font) return "";

	if (alignment == DWRITE_TEXT_ALIGNMENT_CENTER) x += (width - prepared.area.x) / 2;
	else if (alignment == DWRITE_TEXT_ALIGNMENT_TRAILING) x += width - prepared.area.x;
	y += (height - prepared.area.y) / 2;

	if (prepared.pixelated) {
		x = std::floor(x);
		y = std::floor(y);
	}
	ImGui::GetBackgroundDrawList()->AddText(prepared.font, prepared.size, ImVec2(x, y), D2DColorToImColor(color),
		prepared.text.data(), prepared.text.data() + prepared.text.size());

	// The caller finds the size of the text with this name. Animated texts use many different sizes.
	if (TextSizes.size() > 1000) {
		TextSizes.clear();
		TextSizesXY.clear();
	}
	std::string name = fmt::format("{}{}{:.3f}", moduleFont ? 'm' : 'g', static_cast<int>(weight) / 100, prepared.size);
	TextSizes[name] = prepared.area.x;
	TextSizesXY[name] = Vec2<float>(prepared.area.x, prepared.area.y);
	return name;
}

ImVec2 FlarialGUI::getFlarialTextSizeFormatted(const std::string& text, float width, float height,
	DWRITE_TEXT_ALIGNMENT alignment, float fontSize,
	DWRITE_FONT_WEIGHT weight, bool moduleFont) {

	if (!text.contains('{')) return getFlarialTextSize(to_wide(text).c_str(), width, height, alignment, fontSize, weight, moduleFont);

	// Strip format tags and measure the plain text
	std::string strippedText = TextFormat::stripFormatTags(text);
	return getFlarialTextSize(to_wide(strippedText).c_str(), width, height, alignment, fontSize, weight, moduleFont);
}

void FlarialGUI::FlarialTextWithFontFormatted(float x, float y, const std::string& text, float width, float height,
	DWRITE_TEXT_ALIGNMENT alignment, float fontSize,
	DWRITE_FONT_WEIGHT weight, D2D1_COLOR_F defaultColor, bool moduleFont) {

	if (!text.contains('{')) { // Most of the texts
		if (!text.empty()) FlarialTextWithFont(x, y, to_wide(text).c_str(), width, height, alignment, fontSize, weight, defaultColor, moduleFont);
		return;
	}

	// Parse the text into color segments
	auto segments = TextFormat::parseFormattedText(text, [](const std::string& colorName) -> D2D1_COLOR_F {
		return ClickGUI::getFormatColor(colorName);
	});

	// If no segments or empty, nothing to render
	if (segments.empty()) {
		return;
	}

	// If only one segment with no color changes, use normal rendering
	if (segments.size() == 1 && segments[0].useReset && !segments[0].color.has_value()) {
		FlarialTextWithFont(x, y, to_wide(segments[0].text).c_str(), width, height, alignment, fontSize, weight, defaultColor, moduleFont);
		return;
	}

	// Calculate total text width for alignment
	std::string strippedText = TextFormat::stripFormatTags(text);
	ImVec2 totalSize = getFlarialTextSize(to_wide(strippedText).c_str(), width, height, alignment, fontSize, weight, moduleFont);

	// Apply alignment adjustment to starting X
	float startX = x;
	switch (alignment) {
	case DWRITE_TEXT_ALIGNMENT_CENTER:
		startX = x + (width / 2) - (totalSize.x / 2);
		break;
	case DWRITE_TEXT_ALIGNMENT_TRAILING:
		startX = x + width - totalSize.x;
		break;
	case DWRITE_TEXT_ALIGNMENT_LEADING:
	default:
		break;
	}

	// Render each segment at sequential positions (always left-aligned relative to each other)
	float currentX = startX;
	for (const auto& segment : segments) {
		if (segment.text.empty()) continue;

		// Determine the color for this segment
		D2D1_COLOR_F segmentColor = defaultColor;
		if (segment.color.has_value()) {
			segmentColor = segment.color.value();
			// Preserve alpha from default color if segment color doesn't override it
			// Actually, let's use the segment's alpha since it comes from settings
		} else if (!segment.useReset) {
			// This shouldn't happen, but handle gracefully
			segmentColor = defaultColor;
		}

		// Render this segment (always left-aligned since we're positioning manually)
		FlarialTextWithFont(currentX, y, to_wide(segment.text).c_str(), 1000000.f, height,
			DWRITE_TEXT_ALIGNMENT_LEADING, fontSize, weight, segmentColor, moduleFont);

		// Move X position for next segment
		ImVec2 segSize = getFlarialTextSize(to_wide(segment.text).c_str(), 1000000.f, height,
			DWRITE_TEXT_ALIGNMENT_LEADING, fontSize, weight, moduleFont);
		currentX += segSize.x;
	}
}

