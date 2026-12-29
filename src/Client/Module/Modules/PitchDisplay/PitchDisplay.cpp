#include "PitchDisplay.hpp"

void PitchDisplay::customConfig()
{
	setDef("onlyRenderWhenElytraEquipped", false);
}

void PitchDisplay::customSettings()
{
	addToggle("Only render when elytra is equipped", "", "onlyRenderWhenElytraEquipped");
}

std::string PitchDisplay::getDisplayValue()
{
	LocalPlayer *player = SDK::localPlayer.load();
	if (!player) return "";

	if (getOps<bool>("onlyRenderWhenElytraEquipped")) {
		const ItemStack *chestArmor = player->getArmor(1);
		const Item *item = chestArmor ? chestArmor->getItem() : nullptr;
		if (!item || item->name != "elytra") return "";
	}

	ActorRotationComponent *rotComponent = player->getActorRotationComponent();
	if (!rotComponent) return "";

	if (rotComponent->rot.x != 0) pitch = rotComponent->rot.x;

	return std::format("{:.1f}", pitch);
}
