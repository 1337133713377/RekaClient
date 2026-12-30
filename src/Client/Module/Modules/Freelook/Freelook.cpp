#include "Freelook.hpp"

#include <utility>

#include "Client/Language/Language.hpp"



void FreeLook::onSetup() {
    keybindActions.clear();

    //enable action (key press)
    keybindActions.push_back([this](std::vector<std::any> args) -> std::any {

        std::string serverIP = SDK::getServerIP();
        if ((serverIP.find("hive") != std::string::npos ||
             serverIP.find("galaxite") != std::string::npos ||
             serverIP.find("venity") != std::string::npos ||
             serverIP.find("139.99.38.170") != std::string::npos)) { // TODO: make it only show once per server switch?
            FlarialGUI::Notify("Can't use freelook on " + serverIP); // TODO: move restrictions to API
            this->restricted = true;
        }
        else {
            this->restricted = false;
        }
        if (!this->restricted) {
            if (getOps<bool>("toggle")) {
                if (!this->active) {
                    patch();
                }
                else {
                    unpatch();
                }
            }
            else {
                patch();
            }
        }
        else {
            unpatch(); // module restricted
        }
        return {};


    });


    //disable action (key release)
    keybindActions.push_back([this](std::vector<std::any> args) -> std::any {

        if (!getOps<bool>("toggle"))
            unpatch();

        return {};

    });
}

void FreeLook::onEnable() {
    ListenOrdered(this, PerspectiveEvent, &FreeLook::onGetViewPerspective, EventOrder::IMMEDIATE)
    Listen(this, UpdatePlayerEvent, &FreeLook::onUpdatePlayer)
    if (turnsCamera()) {
        Listen(this, CameraEvent, &FreeLook::onCamera)
        ListenOrdered(this, TurnDeltaEvent, &FreeLook::onTurn, EventOrder::LAST)
    }
    Listen(this, KeyEvent, &FreeLook::onKey)
    Listen(this, MouseEvent, &FreeLook::onMouse)
    Module::onEnable();

}

void FreeLook::onDisable() {
    unpatch();
    this->active = false;
    Deafen(this, PerspectiveEvent, &FreeLook::onGetViewPerspective)
    Deafen(this, UpdatePlayerEvent, &FreeLook::onUpdatePlayer)
    Deafen(this, CameraEvent, &FreeLook::onCamera)
    Deafen(this, TurnDeltaEvent, &FreeLook::onTurn)
    Deafen(this, KeyEvent, &FreeLook::onKey)
    Deafen(this, MouseEvent, &FreeLook::onMouse)
    Module::onDisable();
}

void FreeLook::patch() {
    if (this->active) return;
    if (turnsCamera()) {
        const std::lock_guard lock(cameraMutex);
        if (!convention.isKnown()) return FlarialGUI::Notify(Language::pick("Freelook: look around for a moment first, in the first person.", "Freelook : regarde d'abord un peu autour de toi, en 1ère personne."));
        isStarting = true;
        this->active = true;
        static bool isTold = false;
        if (!std::exchange(isTold, true)) FlarialGUI::Notify(Language::pick("Some servers do not allow freelook, like The Hive: check their rules.", "Certains serveurs interdisent le freelook, comme The Hive : vérifie leurs règles."));
        return;
    }
    this->active = true;
    Memory::patchBytes((void*)yaw1, nop, 4);
    Memory::patchBytes((void*)yaw2, nop, 4);
    if (!VersionUtils::checkAboveOrEqual(21, 40)) {
        Memory::patchBytes((void*)pitch, nop, 4);
        Memory::patchBytes((void*)movement, nop, 4);
    }
}

void FreeLook::unpatch() {
    if (!this->active) return;
    this->active = false;
    if (turnsCamera()) return;
    Memory::patchBytes((void*)yaw1, originalYaw1.data(), 4);
    Memory::patchBytes((void*)yaw2, originalYaw2.data(), 4);
    if (!VersionUtils::checkAboveOrEqual(21, 40)) {
        Memory::patchBytes((void*)pitch, originalPitch.data(), 4);
        Memory::patchBytes((void*)movement, originalMovement.data(), 4);
    }
}

void FreeLook::defaultConfig() {
    getKeybind();
    Module::defaultConfig("core");
    setDef("toggle", !turnsCamera());
    setDef("mode", (std::string)"3rd Person back");
    
}

void FreeLook::settingsRender(float settingsOffset) {

    initSettingsPage();

    addKeybind("Freelook Keybind", "", "keybind", true);
    addToggle("Toggleable Mode", "Click to toggle or Hold to keep enabled", "toggle");
    std::vector<std::string> views{"1st Person", "3rd Person back"};
    if (!turnsCamera()) views.emplace_back("3rd Person front");
    addDropdown("Freelook View Mode", "", views, "mode", true);

    FlarialGUI::UnsetScrollView();

    resetPadding();
}

void FreeLook::onKey(KeyEvent &event) {
    if (!this->isEnabled()) return;
    if (this->active && this->isKeyPartOfKeybind(event.key) && !this->isKeybind(event.keys)) keybindActions[1]({}); // Even in a menu
    else if (this->isKeyPartOfKeybind(event.key) && (SDK::getCurrentScreen() == "hud_screen" || SDK::getCurrentScreen() == "f3_screen" || SDK::getCurrentScreen() == "zoom_screen")) {
        if (this->isKeybind(event.keys)) { // key is defo pressed
            keybindActions[0]({});
        }
        else { // key released
            keybindActions[1]({});
        }
    }

}

void FreeLook::onMouse(MouseEvent &event) {
    if (!this->isEnabled()) return;
    if (Utils::getMouseAsString(event.getButton()) == getOps<std::string>("keybind") && event.getAction() == MouseAction::Press) keybindActions[0]({});
    else if (Utils::getMouseAsString(event.getButton()) == getOps<std::string>("keybind") && event.getAction() == MouseAction::Release) keybindActions[1]({});
}

void FreeLook::onUpdatePlayer(UpdatePlayerEvent& event) {
    if (this->active) {
        event.cancel();
    }
}

void FreeLook::onGetViewPerspective(PerspectiveEvent &event) {
    if (!this->isEnabled()) return;
    if (this->active) {
        std::string setting = getOps<std::string>("mode");
        // TODO: Let use F5 (perspective switch key)
        if (setting == "1st Person") {
            event.setPerspective(Perspective::FirstPerson);
        }
        if (setting == "3rd Person back") {
            event.setPerspective(Perspective::ThirdPersonBack);
        }
        if (setting == "3rd Person front") {
            event.setPerspective(Perspective::ThirdPersonFront);
        }
    }
}

void FreeLook::onTurn(TurnDeltaEvent& event) {
    if (!isEnabled()) return;
    LocalPlayer* player = SDK::localPlayer.load();
    const auto* rotation = player ? player->getActorRotationComponent() : nullptr;
    if (!rotation) return;

    const std::lock_guard lock(cameraMutex);
    if (!this->active || isStarting) return sensitivity.learn(event.delta.x, event.delta.y, {rotation->rot.x, rotation->rot.y});
    sensitivity.apply(event.delta.x, event.delta.y, look);
    event.delta = Vec2<float>(0.f, 0.f);
}

void FreeLook::onCamera(CameraEvent& event) {
    if (!isEnabled()) return;
    LocalPlayer* player = SDK::localPlayer.load();
    const auto* rotation = player ? player->getActorRotationComponent() : nullptr;
    if (!rotation) return;
    const FreeCamera::Look eyes{rotation->rot.x, rotation->rot.y};

    const std::lock_guard lock(cameraMutex);
    if (!this->active) {
        // The camera is a little late when the player turns
        if (std::abs(rotation->rotPrev.x - eyes.pitch) < 1 && std::abs(std::remainder(rotation->rotPrev.y - eyes.yaw, 360.f)) < 1) convention.learn(event.orientation, eyes);
        return;
    }
    if (std::exchange(isStarting, false)) look = eyes;
    from = eyes; // The player may still be turned by the game, on a horse for example

    const FreeCamera::Vec before = convention.forward(event.orientation);
    event.orientation = convention.turned(event.orientation, from, look);
    if (getOps<std::string>("mode") == "1st Person") return;

    // How far the head is in front of the camera. Without a good answer, it is the usual distance of the game.
    float distance = 4;
    if (const auto* place = player->getRenderPositionComponent()) {
        const FreeCamera::Vec toHead{place->renderPos.x - event.position[0], place->renderPos.y - event.position[1], place->renderPos.z - event.position[2]};
        const float along = toHead.x * before.x + toHead.y * before.y + toHead.z * before.z;
        const float aside = std::sqrt(std::max(0.f, toHead.x * toHead.x + toHead.y * toHead.y + toHead.z * toHead.z - along * along));
        if (along > 0.2f && along < 8 && aside < 2) distance = along;
    }
    const FreeCamera::Vec place = FreeCamera::around({event.position[0], event.position[1], event.position[2]}, before, convention.forward(event.orientation), distance);
    event.position = {place.x, place.y, place.z};
}
