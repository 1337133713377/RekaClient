#include "GamePlugins.hpp"

#include <algorithm>
#include <cmath>
#include <format>

#include "Client.hpp"
#include "Client/Language/Language.hpp"

using namespace std::chrono_literals;

// ---- Counter

void Counter::customConfig() {
    setDef("text", std::string("Wins: {value}"));
    setDef("keybind-1", std::string("PG UP"));
    setDef("keybind-2", std::string("PG DOWN"));
    setDef("count", 0.f);
}

void Counter::customSettings() {
    addHeader("Counter");
    addKeybind("One More", "", "keybind-1", true);
    addKeybind("One Less", "", "keybind-2", true);
    addButton("Start Again", "Back to 0.", "reset", [this] { getOps<float>("count") = 0; });
    extraPadding();
    addHeader("Main");
}

void Counter::customInit() { Listen(this, KeyEvent, &Counter::onKey) }

void Counter::customCleanup() {
    Deafen(this, KeyEvent, &Counter::onKey)
    asked = 0;
}

void Counter::onKey(KeyEvent& event) {
    if (!isEnabled() || event.getAction() != ActionType::Pressed || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) ++asked;
    else if (isKeybind(event.keys, 2) && isKeyPartOfKeybind(event.key, 2)) --asked;
}

std::string Counter::getDisplayValue() {
    float& count = getOps<float>("count");
    if (const int change = asked.exchange(0); change != 0) {
        count += static_cast<float>(change);
        Client::SaveSettings();
    }
    return std::to_string(static_cast<int>(std::lround(count)));
}

// ---- Click Test

void ClickTest::customConfig() {
    setDef("keybind-1", std::string("V"));
    if (std::string& key = getOps<std::string>("keybind-1"); key == "K") key = "V"; // It was the key of the menu
    setDef("duration", 10.f);
    setDef("best", 0.f);
}

void ClickTest::customSettings() {
    addHeader("Test");
    addKeybind("Start the Test", "", "keybind-1", true);
    addSlider("Duration", "In seconds. The best speed is for all the durations.", "duration", 60.f, 1.f);
    addButton("Forget the Best", "", "reset", [this] { getOps<float>("best") = 0; });
    extraPadding();
    addHeader("Main");
}

void ClickTest::customInit() {
    Listen(this, KeyEvent, &ClickTest::onKey)
    Listen(this, MouseEvent, &ClickTest::onMouse)
}

void ClickTest::customCleanup() {
    Deafen(this, KeyEvent, &ClickTest::onKey)
    Deafen(this, MouseEvent, &ClickTest::onMouse)
    isAsked = isReady = false;
    start.reset();
}

void ClickTest::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) isAsked = true;
}

void ClickTest::onMouse(MouseEvent& event) {
    if (event.getAction() == MouseAction::Press && event.getButton() == MouseButton::Left && SDK::getCurrentScreen() == "hud_screen") ++clicks;
}

std::string ClickTest::getDisplayValue() {
    const auto now = Clock::now();
    if (isAsked.exchange(false)) {
        isReady = true;
        start.reset();
        clicksBefore = clicks;
    }
    if (!isReady) return result.empty() ? Language::pick("Click Test: press ", "Test de clics : appuie sur ") + getOps<std::string>("keybind-1") : result;

    const int count = clicks - clicksBefore;
    if (!start) {
        if (count == 0) return Language::pick("{green}Click as fast as you can!", "{green}Clique le plus vite possible !");
        start = now;
    }
    const float duration = std::max(1.f, std::round(getOps<float>("duration"))), passed = std::chrono::duration<float>(now - *start).count();
    if (passed < duration) return std::format("{} {}, {} s", count, Language::pick("clicks", "clics"), static_cast<int>(std::ceil(duration - passed)));

    isReady = false;
    const float speed = static_cast<float>(count) / duration;
    float& best = getOps<float>("best");
    const bool isBest = speed > best;
    result = std::format("{:.1f} {}", speed, Language::pick("clicks per second", "clics par seconde")) + (isBest ? Language::pick("\n{yellow}New best!", "\n{yellow}Nouveau record !") : std::format("\n{}{:.1f}", Language::pick("Your best: ", "Ton record : "), best));
    if (isBest) {
        best = speed;
        Client::SaveSettings();
    }
    return result;
}

// ---- Reaction Test

void ReactionTest::customConfig() {
    setDef("keybind-1", std::string("O"));
    setDef("best", 0.f);
}

void ReactionTest::customSettings() {
    addHeader("Test");
    addKeybind("Start the Test", "", "keybind-1", true);
    addButton("Forget the Best", "", "reset", [this] { getOps<float>("best") = 0; });
    extraPadding();
    addHeader("Main");
}

void ReactionTest::customInit() {
    Listen(this, KeyEvent, &ReactionTest::onKey)
    Listen(this, MouseEvent, &ReactionTest::onMouse)
}

void ReactionTest::customCleanup() {
    Deafen(this, KeyEvent, &ReactionTest::onKey)
    Deafen(this, MouseEvent, &ReactionTest::onMouse)
    isAsked = false;
    signal.reset();
}

void ReactionTest::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) isAsked = true;
}

void ReactionTest::onMouse(MouseEvent& event) {
    if (event.getAction() == MouseAction::Press && event.getButton() == MouseButton::Left) answer = Clock::now().time_since_epoch().count();
}

std::string ReactionTest::getDisplayValue() {
    const auto now = Clock::now();
    if (isAsked.exchange(false)) {
        signal = now + std::chrono::milliseconds(std::uniform_int_distribution(1500, 5000)(random));
        isShown = false;
        answer = 0;
    }
    if (!signal) return result.empty() ? Language::pick("Reaction Test: press ", "Réflexes : appuie sur ") + getOps<std::string>("keybind-1") : result;

    if (const Clock::rep click = answer.exchange(0); click != 0) {
        const float time = std::chrono::duration<float, std::milli>(Clock::time_point(Clock::duration(click)) - *signal).count();
        const bool wasShown = isShown;
        signal.reset();
        if (!wasShown || time < 0) return result = Language::pick("{red}Too early!", "{red}Trop tôt !");
        float& best = getOps<float>("best");
        const bool isBest = best <= 0 || time < best;
        result = std::format("{:.0f} ms", time) + (isBest ? Language::pick("\n{yellow}New best!", "\n{yellow}Nouveau record !") : std::format("\n{}{:.0f} ms", Language::pick("Your best: ", "Ton record : "), best));
        if (isBest) {
            best = time;
            Client::SaveSettings();
        }
        return result;
    }
    if (now < *signal) return Language::pick("{red}Wait...", "{red}Attends...");
    if (!isShown) signal = now; // The time starts with the picture that shows it
    isShown = true;
    if (now - *signal > 5s) {
        signal.reset();
        return result = Language::pick("Too late!", "Trop tard !");
    }
    return Language::pick("{green}CLICK!", "{green}CLIQUE !");
}

// ---- Dice

void Dice::customConfig() {
    setDef("keybind-1", std::string("G"));
    setDef("kind", std::string("Dice (6)"));
}

void Dice::customSettings() {
    addHeader("Dice");
    addKeybind("Roll", "", "keybind-1", true);
    addDropdown("Kind", "", {"Dice (6)", "Two Dice", "Dice (20)", "Coin", "Yes or No", "Magic Ball", "1 to 100"}, "kind", true);
    extraPadding();
    addHeader("Main");
}

void Dice::customInit() { Listen(this, KeyEvent, &Dice::onKey) }

void Dice::customCleanup() {
    Deafen(this, KeyEvent, &Dice::onKey)
    isAsked = false;
    stop.reset();
}

void Dice::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) isAsked = true;
}

std::string Dice::roll() {
    const auto upTo = [&](const int highest) { return std::uniform_int_distribution(1, highest)(random); };
    const std::string& kind = getOps<std::string>("kind");
    if (kind == "Coin") return upTo(2) == 1 ? Language::pick("Heads", "Face") : Language::pick("Tails", "Pile");
    if (kind == "Yes or No") return upTo(2) == 1 ? Language::pick("Yes", "Oui") : Language::pick("No", "Non");
    if (kind == "Magic Ball") {
        constexpr std::array<std::pair<const char*, const char*>, 10> answers{{{"Without a doubt", "Sans aucun doute"}, {"Yes, go for it!", "Oui, fonce !"}, {"Probably", "Sans doute"}, {"I think so", "Je crois bien"},
            {"Ask again later", "Redemande plus tard"}, {"Hard to say", "Difficile à dire"}, {"I would not count on it", "N'y compte pas"}, {"No way", "Impossible"}, {"Bad idea", "Mauvaise idée"}, {"Creepers say no", "Les creepers disent non"}}};
        const auto& [english, french] = answers[static_cast<size_t>(upTo(static_cast<int>(answers.size())) - 1)];
        return Language::pick(english, french);
    }
    if (kind == "Two Dice") {
        const int first = upTo(6), second = upTo(6);
        return std::format("{} + {} = {}", first, second, first + second);
    }
    return std::to_string(upTo(kind == "Dice (20)" ? 20 : kind == "1 to 100" ? 100 : 6));
}

std::string Dice::getDisplayValue() {
    const auto now = Clock::now();
    if (isAsked.exchange(false)) {
        stop = now + 900ms;
        nextFace.reset();
    }
    if (stop) { // Another face from time to time, then the last one stays
        if (now >= *stop) {
            stop.reset();
            face = roll();
        } else if (!nextFace || now >= *nextFace) {
            nextFace = now + 70ms;
            face = roll();
        }
        return stop ? "{gray}" + face : "{yellow}" + face;
    }
    return face.empty() ? Language::pick("Dice: press ", "Dé : appuie sur ") + getOps<std::string>("keybind-1") : "{yellow}" + face;
}
