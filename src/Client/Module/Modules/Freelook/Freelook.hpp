#pragma once

#include "../Module.hpp"
#include "Assets/Assets.hpp"
#include "Events/Game/PerspectiveEvent.hpp"
#include "Events/Game/UpdatePlayerEvent.hpp"
#include "Events/Game/CameraEvent.hpp"
#include "Events/Game/TurnDeltaEvent.hpp"
#include "FreeCamera.hpp"
#include <mutex>

class FreeLook : public Module {
private:
	static inline uintptr_t yaw1;
	static inline uintptr_t yaw2;
	static inline uintptr_t pitch;
	static inline uintptr_t movement;

	static inline uint8_t nop[4] = { 0x90, 0x90, 0x90, 0x90 };
	std::mutex cameraMutex; ///< The mouse and the picture may not be on the same thread
	FreeCamera::Convention convention;
	FreeCamera::Sensitivity sensitivity;
	FreeCamera::Look from, look; ///< Where the player looked when it started, and where the camera looks
	bool isStarting = false;

	[[nodiscard]] static bool turnsCamera() { return GameSupport::level() != SupportLevel::Full; }

	// TODO: this might cause a crash if version is updated
	static inline std::array<std::byte, 4> originalYaw1;
	static inline std::array<std::byte, 4> originalYaw2;
	static inline std::array<std::byte, 4> originalPitch;
	static inline std::array<std::byte, 4> originalMovement;
public:

	FreeLook() : Module("FreeLook",
		"Freely move your camera in 3rd person mode\nwhile keeping the player rotation the same.",
		IDR_FREELOOK_PNG, "F", false, {"360"}) {

		if (GameSupport::level() != SupportLevel::Full) return; // The other versions turn the camera instead: see onCamera()

		yaw1 = GET_SIG_ADDRESS("CameraYaw");
		yaw2 = GET_SIG_ADDRESS("CameraYaw2");

		originalYaw1 = std::bit_cast<std::array<std::byte, 4>>(*(std::byte(*)[4]) yaw1);
		originalYaw2 = std::bit_cast<std::array<std::byte, 4>>(*(std::byte(*)[4]) yaw2);

		if (!VersionUtils::checkAboveOrEqual(21, 40)) {
			pitch = GET_SIG_ADDRESS("CameraPitch");
			movement = GET_SIG_ADDRESS("CameraMovement");

			originalPitch = std::bit_cast<std::array<std::byte, 4>>(*(std::byte(*)[4]) pitch);
			originalMovement = std::bit_cast<std::array<std::byte, 4>>(*(std::byte(*)[4]) movement);
		}

		
	};

	void onSetup() override;

	/// From 1.26.70: the player stops turning, and the camera of the world turns in their place.
	void onCamera(CameraEvent& event);
	void onTurn(TurnDeltaEvent& event);

	void onEnable() override;

	void onDisable() override;

	void patch();

	void unpatch();

	void defaultConfig() override;

	void settingsRender(float settingsOffset) override;

	void onUpdatePlayer(UpdatePlayerEvent& event);

	void onGetViewPerspective(PerspectiveEvent& event);

	void onKey(KeyEvent& event);

	void onMouse(MouseEvent& event);
};
