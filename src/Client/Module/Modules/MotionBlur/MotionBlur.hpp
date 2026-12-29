#pragma once

#include <deque>
#include <mutex>

#include <Client/Events/Render/RenderEvent.hpp>
#include <Client/Events/Render/RenderUnderUIEvent.hpp>
#include <Client/GUI/Engine/Effects/ScreenShader.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>

#include "../Module.hpp"

class MotionBlur : public Module {
public:
	/// The type of blur that needs the depth buffer and the camera of the game.
	static constexpr auto realBlur = "Real Motion Blur";

	MotionBlur() : Module("Motion Blur",
		"Make fast movements appear smoother and more realistic by\nblurring the image slightly in the direction of motion.",
		IDR_BLUR_PNG, "") {}

	void onEnable() override;

	void onDisable() override;

	void defaultConfig() override;

	void settingsRender(float settingsOffset) override;

	void onRender(RenderEvent& event);

	void onRenderUnderUI(RenderUnderUIEvent& event);

	/// Lets go of the stored pictures. They are as large as the screen.
	static void releaseResources();

private:
	struct StoredPicture {
		ScreenCopy copy;
		double time = 0; ///< In seconds
	};

	void render(bool underUI);

	[[nodiscard]] std::string blurType();

	/// How many pictures this type of blur mixes.
	[[nodiscard]] size_t pictureCount(const std::string& type);

	/// How visible each stored picture is, from the oldest to the newest.
	[[nodiscard]] std::vector<float> opacities(const std::string& type, double now);

	/// Draws the stored pictures over the screen, from the oldest to the newest.
	static void drawHistory(const std::vector<float>& opacities);

	static ScreenShader mixer;
	static inline std::deque<StoredPicture> history;
	static inline std::mutex historyMutex; ///< The module is not always disabled by the thread that draws
};
