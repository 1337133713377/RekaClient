#pragma once

#include <mutex>
#include <vector>

#include "../Module.hpp"
#include "Events/Game/TickEvent.hpp"
#include "Events/Input/KeyEvent.hpp"

class NullMovement : public Module {
	int forwardKey = 'W';
	int backKey = 'S';
	int leftKey = 'A';
	int rightKey = 'D';

	/// Movement keys held at the moment, the last one pressed at the end. Written by the window, read by the game.
	std::vector<int> heldKeys;
	std::mutex mutex;

	bool wasMovingVertically = false;
	bool wasMovingHorizontally = false;

	/// 1 when the first of two opposite keys was pressed last, -1 when it was the second, 0 when neither is held.
	int getDirection(int firstKey, int secondKey);

public:
	NullMovement(): Module("Null Movement", "Only registers the latest movement key.",
		IDR_NULL_PNG, "") {

	}

	void onEnable() override;

	void onDisable() override;

	void defaultConfig() override;

	void settingsRender(float settingsOffset) override;

	void onTick(TickEvent& event);
	void onKey(KeyEvent& event);
};
