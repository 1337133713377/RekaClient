#pragma once

#include <optional>

#include "../Module.hpp"

#include "../../../../Assets/Assets.hpp"


class Coordinates : public Module {

public:

	Coordinates() : Module("Coordinates", "Shows your XYZ position in game.",
		IDR_COORDINATES_PNG, "", false, {"position"}) {
		
	};

	void onEnable() override;

	void onDisable() override;

	void defaultConfig() override;

	void settingsRender(float settingsOffset) override;

	void onRender(RenderEvent& event);

	void onKey(KeyEvent& event);

private:
	/// Where the feet of the player are. Empty outside of a world.
	static std::optional<Vec3<float>> getFeet();

	/// "Overworld", "Nether", "TheEnd", the name of a custom dimension, or nothing when it is unknown.
	static std::string getDimensionName();

	std::string formatNumber(float value);
	std::string formatDimension(const std::string& dimension);

	/// Fills in the text chosen by the player.
	std::string formatLine(const Vec3<float>& position, const std::string& dimension);

	/// One coordinate per line, with the direction the player moves in when "Show Velocity" is on.
	std::string formatColumn(const Vec3<float>& position);
};
