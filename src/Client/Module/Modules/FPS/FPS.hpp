#pragma once

#include "../HUDModule.hpp"
#include "Assets/Assets.hpp"

class FPS : public HUDModule {

public:

	FPS() : HUDModule(0, "FPS", "Shows how much Frames Per Second (FPS)\nyour device is rendering.",
		IDR_FPS_PNG, "", {"stats"}) {
	};


protected:
	std::string getDisplayValue() override;

	void customConfig() override;

	void customSettings() override;
};
