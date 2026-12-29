#include "ActorBaseTick.hpp"

#include "../../../Client.hpp"
#include "../../../../Utils/GameSupport.hpp"
#include "Events/Game/TickEvent.hpp"

ActorBaseTick::ActorBaseTick()
    : Hook("ActorBaseTick", GameSupport::isVerifiedBuild() ? GET_SIG_ADDRESS("Actor::baseTick")
                                                           : GET_SIG_ADDRESS("Actor::vtable")) {}

void ActorBaseTick::enableHook() {
    if (GameSupport::isVerifiedBuild()) {
        this->autoHook((void *) callback, (void **) &funcOriginal);
        return;
    }

    // The signature points to the instruction that loads the vtable of the player.
    const auto vtable = reinterpret_cast<void **>(Memory::offsetFromSig(address, 3));
    const int index = GET_OFFSET("Actor::baseTickVft");
    if (vtable == nullptr || index == 0) return;

    this->manualHook(vtable[index], (void *) callback, (void **) &funcOriginal);
}

__int64 ActorBaseTick::callback(Actor *actor) {
    const auto result = funcOriginal(actor);
    if (Client::disable || actor == nullptr) return result;

    // Every player around goes through here, and in a local world those of the built-in server too, on its own thread.
    // Comparing with the player seen during the last frame is safe everywhere, asking the game for it is not.
    if (actor != SDK::localPlayer.load() || !eventMgr.hasListeners<TickEvent>()) return result;
    if (SDK::clientInstance == nullptr || actor != SDK::clientInstance->getLocalPlayer()) return result;

    auto event = makeEvent<TickEvent>(actor);
    eventMgr.trigger(event);
    return result;
}
