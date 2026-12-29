#include "ModernKeybindHandling.hpp"

#include "Hook/Hooks/Input/KeyHook.hpp"
#include "Module/Manager.hpp"
#include "SDK/Client/Options/OptionsParser.hpp"

void ModernKeybindHandling::onEnable()
{
    OptionsParser options;
    options.parseOptionsFile();
    forwardKey = options.getKey("key.forward", 'W');
    backKey = options.getKey("key.back", 'S');
    leftKey = options.getKey("key.left", 'A');
    rightKey = options.getKey("key.right", 'D');
    jumpKey = options.getKey("key.jump", VK_SPACE);
    sneakKey = options.getKey("key.sneak", VK_SHIFT);
    sprintKey = options.getKey("key.sprint", VK_CONTROL);

    Listen(this, TickEvent, &ModernKeybindHandling::onTick)
    Listen(this, SetTopScreenNameEvent, &ModernKeybindHandling::onSetTopScreenName)

    Module::onEnable();
}

void ModernKeybindHandling::onDisable()
{
    Deafen(this, TickEvent, &ModernKeybindHandling::onTick)
    Deafen(this, SetTopScreenNameEvent, &ModernKeybindHandling::onSetTopScreenName)

    Module::onDisable();
}

void ModernKeybindHandling::defaultConfig()
{
    Module::defaultConfig("core");
    setDef("fixInventoryMovement", true);
    setDef("fixPauseMovement", true);
    setDef("fixChatMovement", true);
    setDef("fixAllScreens", false);
    
}

void ModernKeybindHandling::settingsRender(float settingsOffset)
{
    initSettingsPage();

    addToggle("Fix Inventory Movement", "Restore movement and sprint input after exiting inventory screens", "fixInventoryMovement");
    addToggle("Fix Pause Movement", "Restore movement and sprint input after exiting pause menu", "fixPauseMovement");
    addToggle("Fix Chat Movement", "Restore movement and sprint input after exiting chat screen", "fixChatMovement");
    addToggle("Fix All Screens", "Restore movement and sprint input after exiting any GUI screen", "fixAllScreens");

    FlarialGUI::UnsetScrollView();
    resetPadding();
}

void ModernKeybindHandling::onTick(TickEvent&)
{
    if (!this->isEnabled() || !isRestoring || SDK::getCurrentScreen() != "hud_screen") return;
    if (!applyHeldKeys()) isRestoring = false;
}

void ModernKeybindHandling::onSetTopScreenName(SetTopScreenNameEvent& event)
{
    if (!this->isEnabled()) return;

    const std::string screen = event.getLayer();
    if (screen == lastScreen) return;

    if (screen == "hud_screen" && shouldRestoreAfter(lastScreen)) isRestoring = true;
    lastScreen = screen;
}

bool ModernKeybindHandling::shouldRestoreAfter(const std::string& screen)
{
    if (getOps<bool>("fixAllScreens")) return true;

    const auto isAbout = [&](const char* name) { return screen.find(name) != std::string::npos; };

    if (getOps<bool>("fixInventoryMovement") &&
        (isAbout("inventory") || isAbout("chest") || isAbout("furnace") || isAbout("crafting"))) return true;
    if (getOps<bool>("fixPauseMovement") && isAbout("pause")) return true;
    return getOps<bool>("fixChatMovement") && isAbout("chat");
}

bool ModernKeybindHandling::applyHeldKeys()
{
    LocalPlayer* player = SDK::localPlayer.load();
    if (!player) return false;
    auto handler = player->getHandler();

    const bool isForwardHeld = KeyHook::isHeld(forwardKey);
    handler.setForward(isForwardHeld);
    handler.setRawForward(isForwardHeld);

    const bool isBackHeld = KeyHook::isHeld(backKey);
    handler.setBackward(isBackHeld);
    handler.setRawBackward(isBackHeld);

    const bool isLeftHeld = KeyHook::isHeld(leftKey);
    handler.setLeft(isLeftHeld);
    handler.setRawLeft(isLeftHeld);

    const bool isRightHeld = KeyHook::isHeld(rightKey);
    handler.setRight(isRightHeld);
    handler.setRawRight(isRightHeld);

    const bool isJumpHeld = KeyHook::isHeld(jumpKey);
    handler.setJumping(isJumpHeld);
    handler.setMJumpDown(isJumpHeld);
    handler.setRawMJumpDown(isJumpHeld);

    const bool isSneakHeld = KeyHook::isHeld(sneakKey);
    handler.setSneaking(isSneakHeld);
    handler.setMSneakDown(isSneakHeld);
    handler.setRawMSneakDown(isSneakHeld);

    const bool isSprintHeld = KeyHook::isHeld(sprintKey);
    const auto toggleSprint = ModuleManager::getModule("Toggle Sprint");
    if (!toggleSprint || !toggleSprint->isEnabled()) {
        handler.setSprinting(isSprintHeld);
        handler.setMSprintDown(isSprintHeld);
        handler.setRawMSprintDown(isSprintHeld);
    }

    return isForwardHeld || isBackHeld || isLeftHeld || isRightHeld || isJumpHeld || isSneakHeld || isSprintHeld;
}
