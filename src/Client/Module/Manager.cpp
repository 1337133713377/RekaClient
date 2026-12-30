#include "Manager.hpp"

#include <algorithm>
#include <ranges>
#include <string_view>
#include <tuple>

#include <Utils/SehGuard.hpp>

#include "Modules/Misc/Input/GUIKeyListener.hpp"
#include "Modules/Misc/SaveConfig/SaveConfigListener.hpp"
#include "Modules/Misc/RGB/rgbListener.hpp"
#include "Modules/ClickGUI/ClickGUI.hpp"
#include "Modules/Module.hpp"
#include "Modules/FPS/FPS.hpp"
#include "Modules/Waila/Waila.hpp"
#include "Modules/CPS/CPSCounter.hpp"
#include "Modules/Zoom/Zoom.hpp"
#include "Modules/Time/Time.hpp"
#include "Modules/Memory/Memory.hpp"
#include "Modules/Sprint/Sprint.hpp"
#include "Modules/Fullbright/Fullbright.hpp"
#include "Modules/Deepfry/Deepfry.hpp"
#include "Modules/ForceCoords/ForceCoords.hpp"
#include "Modules/Keystrokes/Keystrokes.hpp"
#include "Modules/ReachCounter/ReachCounter.hpp"
#include "Modules/ComboCounter/ComboCounter.hpp"
#include "Modules/IPDisplay/IPDisplay.hpp"
#include "Modules/PingCounter/PingCounter.hpp"
#include "Modules/PotCounter/PotCounter.hpp"
#include "Modules/ArrowCounter/ArrowCounter.hpp"
#include "Modules/EntityCounter/EntityCounter.hpp"
#include "Modules/SnapLook/SnapLook.hpp"
#include "Modules/Freelook/Freelook.hpp"
#include "Modules/NametagModifier/NametagModifier.hpp"
#include "Modules/MotionBlur/MotionBlur.hpp"
#include "Modules/PaperDoll/PaperDoll.hpp"
#include "Modules/FogColor/FogColor.hpp"
#include "Modules/TimeChanger/TimeChanger.hpp"
#include "Modules/RenderOptions/RenderOptions.hpp"
#include "Modules/HueChanger/HueChanger.hpp"
#include "Modules/Sneak/Sneak.hpp"
#include "Modules/GuiScale/GuiScale.hpp"
#include "Modules/WeatherChanger/WeatherChanger.hpp"
#include "Modules/TabList/TabList.hpp"
#include "Modules/AutoGG/AutoGG.hpp"
#include "Modules/TextHotkey/TextHotkey.hpp"
#include "Modules/Nick/NickModule.hpp"
#include "Modules/SpeedDisplay/SpeedDisplay.hpp"
#include "Modules/Misc/CentreCursor/CentreCursorListener.hpp"
#include "Modules/Misc/KnifeInspection/KnifeInspectionListener.hpp"
#include "Modules/Misc/Uninject/UninjectListener.hpp"
#include "Modules/CPSLimiter/CPSLimiter.hpp"
#include "Modules/BlockBreakIndicator/BlockBreakIndicator.hpp"
#include "Modules/FOVChanger/FOVChanger.hpp"
#include "Modules/UpsideDown/UpsideDown.hpp"
#include "Modules/Animations/Animations.hpp"
#include "Modules/DVD Screen/dvd.hpp"
#include "Modules/BlockOutline/BlockOutline.hpp"
#include "Modules/Hitbox/Hitbox.hpp"
#include "Modules/NoHurtCam/NoHurtCam.hpp"
#include "Modules/CommandHotkey/CommandHotkey.hpp"
#include "Modules/Misc/WindowTitle/WindowTitleListener.hpp"
#include "Modules/HiveUtils/HiveUtils.hpp"
#include "Modules/Misc/HiveModeCatcher/HiveModeCatcherListener.hpp"
#include "Modules/HitPing/HitPing.hpp"
#include "Modules/InstantHurtAnimation/InstantHurtAnimation.hpp"
#include <Modules/Misc/InputImGUi/GUIMouseListener.hpp>
#include <Modules/Misc/InputImGUi/GUIKeyListener.hpp>
#include <Modules/Misc/PackChanger/PackChanger.hpp>

#include "Modules/202020/202020.hpp"
#include "Modules/ItemPhysics/ItemPhysics.hpp"
#include "Modules/CustomCrosshair/CustomCrosshair.hpp"
#include "Modules/HiveStat/HiveStat.hpp"
#include "Modules/OpponentReach/OpponentReach.hpp"
#include "Modules/ViewModel/ViewModel.hpp"
#include "Modules/PotionHUD/PotionHUD.hpp"
#include "Modules/FasterInventory/FasterInventory.hpp"
#include "Modules/Waypoints/Waypoints.hpp"
#include "Modules/JavaInventoryHotkeys/JavaInventoryHotkeys.hpp"
#include "Modules/MovableScoreboard/MovableScoreboard.hpp"
#include "Modules/MovableTitle/MovableTitle.hpp"
#include "Modules/MovableBossbar/MovableBossbar.hpp"
#include "Modules/MovableChat/MovableChat.hpp"
#include "Modules/ClearScoreboard/ClearScoreboard.hpp"
#include "Modules/ClearChat/ClearChat.hpp"
#include "Modules/MovableCoordinates/MovableCoordinates.hpp"
#include "Modules/MovableHotbar/MovableHotbar.hpp"
#include "Modules/NullMovement/NullMovement.hpp"
#include "Modules/ModernKeybindHandling/ModernKeybindHandling.hpp"


#include "Modules/JavaDynamicFOV/JavaDynamicFOV.hpp"
#include "Modules/ItemUseDelayFix/ItemUseDelayFix.hpp"

#include "Modules/Mousestrokes/Mousestrokes.hpp"
#include "Scripting/ScriptManager.hpp"
#include "Modules/AutoPerspective/AutoPerspective.hpp"
#include "Modules/BlockHit/BlockHit.hpp"
#include "Modules/SwingAnimations/SwingAnimations.hpp"
#include "Modules/CinematicCamera/CinematicCamera.hpp"
#include "Modules/LowHealthIndicator/LowHealthIndicator.hpp"
#include "Modules/PlayerNotifier/PlayerNotifier.hpp"
#include "Modules/ZeqaUtils/ZeqaUtils.hpp"
#include "Modules/MumbleLink/MumbleLink.hpp"
#include "Modules/MaterialBinLoader/MaterialBinLoader.hpp"

#include "Modules/MinimalViewBobbing/MinimalViewBobbing.hpp"
#include "Modules/Lewis/Lewis.hpp"
#include "Modules/Coordinates/Coordinates.hpp"
#include "Modules/DisableMouseWheel/DisableMouseWheel.hpp"
#include "Modules/DebugMenu/DebugMenu.hpp"
#include "Modules/DirectionHUD/DirectionHUD.hpp"
#include "Modules/JavaViewBobbing/JavaViewBobbing.hpp"
#include "Modules/DeathLogger/DeathLogger.hpp"
#include "Modules/HurtColor/HurtColor.hpp"
#include "Modules/Twerk/Twerk.hpp"
#include "Modules/MovableDayCounter/MovableDayCounter.hpp"
#include "Modules/SkinStealer/SkinStealer.hpp"
#include "Modules/GlintColor/GlintColor.hpp"
#include "Modules/ChunkBorder/ChunkBorder.hpp"
#include "Modules/CompactChat/CompactChat.hpp"
#include "Modules/MessageLogger/MessageLogger.hpp"
#include "Modules/TotemCounter/TotemCounter.hpp"
#include "Modules/BetterHungerBar/BetterHungerBar.hpp"
#include "Modules/ParticleMultiplier/ParticleMultiplier.hpp"
#include "Modules/BowSensitivity/BowSensitivity.hpp"
#include "Modules/DepthOfField/DepthOfField.hpp"
#include "Modules/InventoryLock/InventoryLock.hpp"
#include "Modules/SwingAnimations/SwingAnimations.hpp"
#include "Modules/Subtitles/Subtitles.hpp"
#include "Modules/SensMultiplier/SensMultiplier.hpp"
#include "Modules/Stopwatch/Stopwatch.hpp"
#include "Modules/Misc/F1Listener/F1Listener.hpp"
#include "Modules/TNTTimer/TNTTimer.hpp"
#include "Modules/ItemCounter/ItemCounter.hpp"
#include "Modules/PitchDisplay/PitchDisplay.hpp"
#include "Modules/ExperienceInfo/ExperienceInfo.hpp"
#include "Modules/DurabilityWarning/DurabilityWarning.hpp"
#include "Modules/Plugins/AdventurePlugins.hpp"
#include "Modules/Plugins/BackgroundSaver.hpp"
#include "Modules/Plugins/BreakReminder.hpp"
#include "Modules/Plugins/ClickEffects.hpp"
#include "Modules/Plugins/Countdown.hpp"
#include "Modules/Plugins/CrosshairOverlay.hpp"
#include "Modules/Plugins/FallingParticles.hpp"
#include "Modules/Plugins/FpsGraph.hpp"
#include "Modules/Plugins/FpsTest.hpp"
#include "Modules/Plugins/GamePlugins.hpp"
#include "Modules/Plugins/MusicKeys.hpp"
#include "Modules/Plugins/MusicVisualizer.hpp"
#include "Modules/Plugins/NowPlaying.hpp"
#include "Modules/Plugins/PartyPlugins.hpp"
#include "Modules/Plugins/PcPlugins.hpp"
#include "Modules/Plugins/PhotoPlugins.hpp"
#include "Modules/Plugins/RgbBorder.hpp"
#include "Modules/Plugins/ScreenFilter.hpp"
#include "Modules/Plugins/ScreenPet.hpp"
#include "Modules/Plugins/SessionPlugins.hpp"
#include "Modules/Plugins/StreamPlugins.hpp"
#include "Modules/Plugins/StutterCounter.hpp"
#include "Modules/Plugins/SystemPlugins.hpp"
// #include "Modules/PanoramaShader/PanoramaShader.hpp"  // Uses CubemapBackgroundScreenRenderHook (render thread safe)

#ifdef COMPILE_DOOM
	#include "Modules/Doom/Doom.hpp"
#endif

void ModuleManager::getModules() {
	for (const auto& pair : moduleMap) {
		if (pair.second == nullptr) continue;
		modulesVector.push_back(pair.second);
	}
}

void ModuleManager::updateModulesVector() {
	if (modulesVector.empty()) getModules();

	const bool enabledOnTop = Client::settings.getSettingByName<bool>("enabledModulesOnTop")->value;

	// Favorites, then enabled modules if the player wants them on top, then by name
	const auto rank = [enabledOnTop](const std::shared_ptr<Module>& module) {
		const auto* favorite = module->settings.getSettingByName<bool>("favorite");
		const bool isFavorite = favorite != nullptr && favorite->value;
		return std::make_tuple(!isFavorite, enabledOnTop && !module->isEnabled(), std::string_view(module->name));
	};
	std::ranges::sort(modulesVector, {}, rank);
}


void ModuleManager::initialize() {
	// The level is the least that must be known of the running game version for the module to work.
	// Without one a module needs Full: only list a module lower after reading everything it takes from the game.
	using enum SupportLevel;

	addModule<MotionBlur>(Basic);

	// Screen effects
	addModule<Deepfry>(Basic);
	addModule<HueChanger>(Basic);
	addModule<DVD>(Basic);

	// FOV Changers
	addModule<FOVChanger>(Verified); //1
	addModule<Zoom>(Verified); //2
	addModule<UpsideDown>(Verified); //3

	addModule<ClickGUI>(Basic);
	addModule<Module202020>(Basic);
	addModule<FPS>(Basic);
	addModule<CPSCounter>(Basic);
	addModule<IPDisplay>();
	addModule<ReachCounter>();
	addModule<ComboCounter>();
	addModule<PingCounter>();
	addModule<PotCounter>();
	addModule<ArrowCounter>();
	addModule<EntityCounter>();
	addModule<Time>(Basic);
	addModule<MEM>(Basic);
	addModule<Fullbright>(Verified);
	addModule<Keystrokes>(Basic);
	addModule<Sneak>(Verified);
	addModule<Sprint>(Verified);
	addModule<Hitbox>();
	addModule<HurtColor>();
	addModule<BlockHit>();


	addModule<NametagModifier>();
	addModule<JavaDynamicFOV>(Verified);

	addModule<SnapLook>(Verified);
	addModule<FogColor>(Verified);
	addModule<TimeChanger>(Verified);
	addModule<PaperDoll>();
	addModule<GuiScale>();

	addModule<RenderOptions>();
	if (!VersionUtils::checkAboveOrEqual(26, 0)) {
		
		addModule<GlintColor>();

	}

	addModule<ItemPhysics>();

	addModule<TabList>();
	addModule<WeatherChanger>();
	addModule<NickModule>();

	addModule<FreeLook>(Verified);

	addModule<AutoPerspective>(Verified);

	addModule<AutoGG>();
	addModule<TextHotkey>();
	addModule<SpeedDisplay>(Verified);
	addModule<CPSLimiter>(Verified);
	addModule<BlockBreakIndicator>();
	addModule<Animations>();

	addModule<BlockOutline>();
	addModule<CommandHotkey>();

	if (VersionUtils::checkBelow(21, 130)) addModule<NoHurtCam>();

	addModule<HiveUtils>();
	addModule<HitPing>();
	addModule<InstantHurtAnimation>();
	addModule<OpponentReach>();
	addModule<ViewModel>();
	addModule<PotionHUD>();
	addModule<FasterInventory>();
	//addModule<MovableHUD>();
	addModule<MovableScoreboard>();
	addModule<MovableTitle>();
	addModule<MovableBossbar>();
	addModule<MovableChat>();
	addModule<ClearScoreboard>();
	addModule<ClearChat>();
	addModule<MovableCoordinates>();
	addModule<MovableHotbar>();
	addModule<MovableDayCounter>();
	// addModule<CompactChat>();


	addModule<Mousestrokes>(Verified);

	if (VersionUtils::checkAboveOrEqual(21, 40)) {
		addModule<SwingAnimations>();
	}

	if (VersionUtils::checkBelow(21, 120)) addModule<JavaInventoryHotkeys>();

	addModule<HiveStat>();
	addModule<Waypoints>();

	addModule<NullMovement>(Verified);
	addModule<ModernKeybindHandling>(Verified);
	addModule<CustomCrosshair>();
	addModule<Waila>();
	addModule<SkinStealer>();


	if (VersionUtils::checkAboveOrEqual(21, 00)) { // Due to entt
		addModule<LowHealthIndicator>();
	}
	addModule<PlayerNotifier>();
	//addModule<ItemUseDelayFix>();
	addModule<ZeqaUtils>();
	addModule<MumbleLink>();
	if (VersionUtils::checkBelow(21, 130)) addModule<MaterialBinLoader>();

	addModule<MinimalViewBobbing>();

	addModule<Lewis>(Basic);
	addModule<Coordinates>(Verified);
	addModule<ExperienceInfo>();
	addModule<DisableMouseWheel>(Verified);
	addModule<JavaDebugMenu>();
	addModule<DirectionHUD>(Verified);

	addModule<JavaViewBobbing>();

	if (VersionUtils::checkBelow(26, 0)) addModule<DeathLogger>();

	addModule<Twerk>();
	addModule<CinematicCamera>(Basic);
	addModule<ChunkBorder>();
	if(VersionUtils::checkAboveOrEqual(21, 70))
	{
	addModule<CompactChat>();
	addModule<MessageLogger>();
	}
	addModule<TotemCounter>();
	addModule<ItemCounter>();
	addModule<BetterHungerBar>();
	addModule<ParticleMultiplier>();
	addModule<BowSensitivity>();

	if (VersionUtils::checkBelowOrEqual(21, 90)) addModule<SwingAnimations>();

	addModule<Subtitles>();
	addModule<SensMultiplier>(Verified);
	addModule<Stopwatch>(Basic);

	addModule<DepthOfField>();

	addModule<TNTTimer>();
	addModule<InventoryLock>();


	addModule<PitchDisplay>(Verified);
	addModule<DurabilityWarning>();

	// Plugins: they take nothing from the game
	addModule<FpsTest>(Basic);
	addModule<FpsGraph>(Basic);
	addModule<BackgroundSaver>(Basic);
	addModule<NowPlaying>(Basic);
	addModule<CrosshairOverlay>(Basic);
	addModule<ScreenFilter>(Basic);
	addModule<Countdown>(Basic);
	addModule<SessionInfo>(Basic);
	addModule<ClickRecord>(Basic);
	addModule<Notes>(Basic);
	addModule<Battery>(Basic);
	addModule<CpuUsage>(Basic);
	addModule<DateDisplay>(Basic);
	addModule<MusicVisualizer>(Basic);
	addModule<MusicKeys>(Basic);
	addModule<ScreenPet>(Basic);
	addModule<FallingParticles>(Basic);
	addModule<ClickEffects>(Basic);
	addModule<RgbBorder>(Basic);
	addModule<CinemaBars>(Basic);
	addModule<ScreenGrid>(Basic);
	addModule<HideBox>(Basic);
	addModule<CustomPicture>(Basic);
	addModule<Counter>(Basic);
	addModule<ClickTest>(Basic);
	addModule<ReactionTest>(Basic);
	addModule<Dice>(Basic);
	addModule<StutterCounter>(Basic);
	addModule<NetworkSpeed>(Basic);
	addModule<VideoMemory>(Basic);
	addModule<WorldClock>(Basic);
	addModule<BreakReminder>(Basic);
	addModule<OreGuide>(Basic);
	addModule<PortalCalculator>(Basic);
	addModule<Challenges>(Basic);
	addModule<SpeedrunTimer>(Basic);
	addModule<Checklist>(Basic);
	addModule<KeyCounter>(Basic);
	addModule<InternetPing>(Basic);
	addModule<Fireworks>(Basic);
	addModule<AnalogClock>(Basic);
	addModule<DaysUntil>(Basic);

#ifdef __DEBUG__
	// addModule<FemaleGenderMod>();
#endif

#ifdef COMPILE_DOOM
	addModule<DoomModule>();
#endif

	addService<GUIKeyListener>(Basic);
	if (!VersionUtils::checkAboveOrEqual(21, 60)) {
		addService<PackChanger>();
	}
	addService<WindowTitleListener>(Basic);
	addService<UninjectListener>(Basic);
	addService<SaveConfigListener>(Basic);
	addService<CentreCursorListener>(Verified);
	addService<KnifeInspectionListener>(Verified);
	addService<rgbListener>(Basic);
	addService<HiveModeCatcherListener>();
	addService<ImGUIMouseListener>(Basic);
	addService<ImGUIKeyListener>(Basic);
	addService<F1Listener>(Verified);

	initialized = true;
}

void ModuleManager::terminate() {
	EventPause pause;
	pause.keep();

	for (const auto& val : moduleMap | std::views::values) if (val != nullptr) val->terminate();
	modulesVector.clear();
	moduleMap.clear();
	services.clear();
}

void ModuleManager::restart() {
	{
		const EventPause pause; // The other threads read these settings all the time
		Client::LoadSettings();
		for (const auto& mod : moduleMap | std::views::values) {
			if (mod == nullptr) continue;
			if (mod->isEnabled()) mod->onDisable();
			mod->settings.reset();
			mod->prevAlignments = std::vector<DWRITE_TEXT_ALIGNMENT>(200, DWRITE_TEXT_ALIGNMENT_JUSTIFIED);
			mod->loadSettings();
		}
	}

	ScriptManager::reloadScripts();
	Client::SaveSettings();
}


void ModuleManager::syncState() {
	if (!initialized) return;

	ScriptManager::_reloadScripts();

	if (restartModules.exchange(false)) {
		restart();
		return;
	}
	// The level can drop while playing: stop the modules that need more. Their "enabled" setting is kept.
	for (const auto& module : moduleMap | std::views::values) {
		if (!module || !module->enabledState || GameSupport::has(module->requiredLevel)) continue;

		SehGuard::run([](void* context) { static_cast<Module*>(context)->terminate(); }, module.get());
		module->enabledState = false;
	}
}

// TODO: use enums?
bool ModuleManager::doesAnyModuleHave(const std::string& settingName) {

	if (!initialized) return false;

	return std::ranges::any_of(moduleMap | std::views::values, [&settingName](const std::shared_ptr<Module>& module) {
		// The cheap checks come first: this runs every frame
		if (!module || !module->isEnabled() || (!module->active && !module->defaultKeybind.empty())) return false;

		const auto* setting = module->settings.getSettingByName<bool>(settingName);
		return setting != nullptr && setting->value;
	});
}

std::shared_ptr<Module> ModuleManager::getModule(const std::string& name) {
	const auto it = moduleMap.find(std::hash<std::string>{}(name));
	return it != moduleMap.end() ? it->second : nullptr;
}
