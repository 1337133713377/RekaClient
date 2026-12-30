#pragma once

#include <atomic>

#include "../../../../Client.hpp"
#include "../../../../Events/Listener.hpp"
#include "../../ClickGUI/Elements/CosmeticsPage.hpp"

/// Tells our resource packs that the player pressed the key that shows the knife: see Cosmetics::Selection::inspection().
class KnifeInspectionListener : public Listener {
    std::atomic<int> ticksLeft = 0; ///< The key comes from the window, and the mark is written with the player
    bool isMarked = false;

    void onKey(KeyEvent& event) {
        if (event.getAction() == ActionType::Pressed && event.key == CosmeticsPage::inspectKey() && SDK::getCurrentScreen() == "hud_screen") ticksLeft = 4;
    }

    void onTick(TickEvent&) {
        if (ticksLeft <= 0 && !isMarked) return;
        LocalPlayer* player = SDK::localPlayer.load();
        auto* component = player ? player->getActorDataFlagComponent() : nullptr;
        if (!component) return;
        // A player is never sheared: only our packs look at it
        isMarked = ticksLeft > 0;
        component->flags.set(FLAG_SHEARED, isMarked);
        if (isMarked) --ticksLeft;
    }

public:
    KnifeInspectionListener() {
        if (CosmeticsPage::inspectKey() == 0) return;
        Listen(this, KeyEvent, &KnifeInspectionListener::onKey)
        Listen(this, TickEvent, &KnifeInspectionListener::onTick)
    }
    ~KnifeInspectionListener() {
        Deafen(this, KeyEvent, &KnifeInspectionListener::onKey)
        Deafen(this, TickEvent, &KnifeInspectionListener::onTick)
    }
};
