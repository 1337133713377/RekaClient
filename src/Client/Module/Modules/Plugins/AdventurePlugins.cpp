#include "AdventurePlugins.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <sstream>
#include <string_view>

#include "Client.hpp"
#include "Client/Language/Language.hpp"

namespace {
    struct Phrase {
        const char *english, *french;
    };

    struct Ore {
        Phrase name;
        const char* height;
        const char* color; ///< A tag of the texts of the HUD
    };
    // Where each ore is the most common, since the version 1.18 of the game
    constexpr std::array ores{
        Ore{{"Diamond", "Diamant"}, "-59", "{cyan}"}, Ore{{"Redstone", "Redstone"}, "-59", "{red}"},   Ore{{"Lapis", "Lapis"}, "0", "{blue}"},
        Ore{{"Gold", "Or"}, "-16", "{yellow}"},       Ore{{"Iron", "Fer"}, "16", "{white}"},           Ore{{"Copper", "Cuivre"}, "48", "{orange}"},
        Ore{{"Coal", "Charbon"}, "96", "{gray}"},     Ore{{"Emerald", "Émeraude"}, "232", "{green}"}, Ore{{"Ancient Debris", "Débris antiques"}, "15", "{purple}"},
    };

    constexpr std::array challenges{
        Phrase{"Build a house without wood", "Construis une maison sans bois"},
        Phrase{"Find three different villages", "Trouve trois villages différents"},
        Phrase{"Go to the Nether with only a shield", "Va dans le Nether avec juste un bouclier"},
        Phrase{"Tame a cat, a dog and a parrot", "Apprivoise un chat, un chien et un perroquet"},
        Phrase{"Dig down to the bedrock and come back alive", "Creuse jusqu'à la bedrock et reviens vivant"},
        Phrase{"Eat ten different foods", "Mange dix aliments différents"},
        Phrase{"Build a bridge over a river", "Construis un pont sur une rivière"},
        Phrase{"Sleep in five different places", "Dors dans cinq endroits différents"},
        Phrase{"Make a garden with every flower you find", "Fais un jardin avec toutes les fleurs trouvées"},
        Phrase{"Survive a night outside, without a bed", "Survis à une nuit dehors, sans lit"},
        Phrase{"Build a statue of your skin", "Construis une statue de ton skin"},
        Phrase{"Trade with five villagers", "Commerce avec cinq villageois"},
        Phrase{"Explore a cave without torches", "Explore une grotte sans torches"},
        Phrase{"Catch a treasure by fishing", "Pêche un trésor"},
        Phrase{"Build a lighthouse by the sea", "Construis un phare au bord de la mer"},
        Phrase{"Cross an ocean by boat", "Traverse un océan en bateau"},
        Phrase{"Make a full set of iron armor", "Fabrique une armure complète en fer"},
        Phrase{"Dye a sheep in four colors", "Teins des moutons en quatre couleurs"},
        Phrase{"Build a secret room", "Construis une pièce secrète"},
        Phrase{"Climb the highest mountain you can see", "Grimpe la plus haute montagne que tu vois"},
        Phrase{"Make a rail line of 50 blocks", "Fais une ligne de rails de 50 blocs"},
        Phrase{"Beat a raid in a village", "Repousse un raid dans un village"},
        Phrase{"Build with only three kinds of blocks", "Construis avec seulement trois sortes de blocs"},
        Phrase{"Find a shipwreck and its chest", "Trouve une épave et son coffre"},
        Phrase{"Light up a whole cave", "Éclaire une grotte entière"},
        Phrase{"Make a farm that works on its own", "Fais une ferme qui marche toute seule"},
        Phrase{"Hold a snowball fight", "Fais une bataille de boules de neige"},
        Phrase{"Build a tree house", "Construis une cabane dans un arbre"},
        Phrase{"Play one hour without jumping", "Joue une heure sans sauter"},
        Phrase{"Give a present to another player", "Offre un cadeau à un autre joueur"},
    };

    constexpr std::array runSteps{
        Phrase{"Nether", "Nether"}, Phrase{"Fortress", "Forteresse"}, Phrase{"Stronghold", "Bastion de l'End"}, Phrase{"End", "End"}, Phrase{"Dragon", "Dragon"},
    };

    std::string runTime(const float seconds) {
        const int whole = static_cast<int>(seconds);
        return whole >= 3600 ? std::format("{}:{:02}:{:02}", whole / 3600, whole / 60 % 60, whole % 60) : std::format("{}:{:02}.{}", whole / 60, whole % 60, static_cast<int>((seconds - static_cast<float>(whole)) * 10));
    }

    std::vector<std::string> linesOf(const std::string& text) {
        std::vector<std::string> lines;
        std::istringstream stream(text);
        for (std::string line; std::getline(stream, line, '|');) if (!line.empty()) lines.push_back(line);
        return lines;
    }

    const char* pick(const Phrase& phrase) { return Language::pick(phrase.english, phrase.french); }
}

// ---- Ore Guide

void OreGuide::customConfig() { setDef("ore", std::string("All")); }

void OreGuide::customSettings() {
    addHeader("Main");
    std::vector<std::string> names{"All"};
    for (const Ore& ore : ores) names.emplace_back(ore.name.english);
    addDropdown("Ore", "", names, "ore", true);
}

std::string OreGuide::getDisplayValue() {
    const std::string& wanted = getOps<std::string>("ore");
    std::string text;
    for (const Ore& ore : ores)
        if (wanted == "All" || wanted == ore.name.english) text += (text.empty() ? "" : "\n") + std::format("{}{}: Y {}", ore.color, pick(ore.name), ore.height);
    return text;
}

// ---- Portal Calculator

void PortalCalculator::customConfig() {
    setDef("from", std::string("Overworld"));
    setDef("x", std::string("800"));
    setDef("z", std::string("-400"));
}

void PortalCalculator::customSettings() {
    addHeader("Portal");
    addDropdown("Where It Is", "", {"Overworld", "Nether"}, "from", true);
    addTextBox("X", "", 9, "x");
    addTextBox("Z", "", 9, "z");
    extraPadding();
    addHeader("Main");
}

std::string PortalCalculator::getDisplayValue() {
    const auto number = [&](const char* setting) { return std::strtof(getOps<std::string>(setting).c_str(), nullptr); };
    const bool isInNether = getOps<std::string>("from") == "Nether";
    const auto there = [&](const float value) { return static_cast<int>(std::floor(isInNether ? value * 8 : value / 8)); }; // One block there is worth eight here
    return std::format("{}: X {}, Z {}", isInNether ? Language::pick("Build it in the Overworld", "Construis-le dans l'Overworld") : Language::pick("Build it in the Nether", "Construis-le dans le Nether"), there(number("x")), there(number("z")));
}

// ---- Challenges

void Challenges::customConfig() {
    setDef("keybind-1", std::string("N"));
    setDef("done", 0.f);
}

void Challenges::customSettings() {
    addHeader("Challenge");
    addKeybind("Another One", "", "keybind-1", true);
    extraPadding();
    addHeader("Main");
}

void Challenges::customInit() { Listen(this, KeyEvent, &Challenges::onKey) }

void Challenges::customCleanup() {
    Deafen(this, KeyEvent, &Challenges::onKey)
    isAsked = false;
}

void Challenges::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) isAsked = true;
}

std::string Challenges::getDisplayValue() {
    if (isAsked.exchange(false)) { // Never the same one twice in a row
        const int next = std::uniform_int_distribution(0, static_cast<int>(challenges.size()) - (current < 0 ? 1 : 2))(random);
        current = current >= 0 && next >= current ? next + 1 : next;
    }
    if (current < 0) return Language::pick("Challenge: press ", "Défi : appuie sur ") + getOps<std::string>("keybind-1");
    return std::string("{yellow}") + pick(challenges[static_cast<size_t>(current)]);
}

// ---- Speedrun Timer

void SpeedrunTimer::customConfig() {
    setDef("keybind-1", std::string("NUM 1"));
    setDef("keybind-2", std::string("NUM 2"));
    setDef("best", 0.f);
}

void SpeedrunTimer::customSettings() {
    addHeader("Speedrun");
    addKeybind("Start, then Next Step", "", "keybind-1", true);
    addKeybind("Start Again", "", "keybind-2", true);
    addButton("Forget the Best", "", "reset", [this] { getOps<float>("best") = 0; });
    extraPadding();
    addHeader("Main");
}

void SpeedrunTimer::customInit() { Listen(this, KeyEvent, &SpeedrunTimer::onKey) }

void SpeedrunTimer::customCleanup() {
    Deafen(this, KeyEvent, &SpeedrunTimer::onKey)
    nextAsked = 0;
    resetAsked = false;
}

void SpeedrunTimer::onKey(KeyEvent& event) { // On every screen: the run goes on in the menus
    if (!isEnabled()) return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) ++nextAsked;
    else if (isKeybind(event.keys, 2) && isKeyPartOfKeybind(event.key, 2)) resetAsked = true;
}

std::string SpeedrunTimer::getDisplayValue() {
    const auto now = Clock::now();
    if (resetAsked.exchange(false)) start.reset(), steps.clear();
    float& best = getOps<float>("best");
    for (int i = nextAsked.exchange(0); i > 0; i--) {
        if (!start) start = now;
        else if (steps.size() < runSteps.size()) {
            steps.push_back(std::chrono::duration<float>(now - *start).count());
            if (steps.size() == runSteps.size() && (best <= 0 || steps.back() < best)) {
                best = steps.back();
                Client::SaveSettings();
            }
        }
    }

    const bool isOver = steps.size() == runSteps.size();
    std::string text = (isOver ? "{green}" : "") + runTime(!start ? 0 : isOver ? steps.back() : std::chrono::duration<float>(now - *start).count());
    for (size_t i = 0; i < runSteps.size(); i++)
        text += std::format("\n{}{}{}", i < steps.size() ? "{yellow}" : "{gray}", pick(runSteps[i]), i < steps.size() ? ": " + runTime(steps[i]) : "");
    if (best > 0) text += std::format("\n{{reset}}{}{}", Language::pick("Best: ", "Record : "), runTime(best));
    return text;
}

// ---- Checklist

void Checklist::customConfig() {
    setDef("list", std::string("Wood|Stone|Iron|Diamond"));
    setDef("done", 0.f);
    setDef("keybind-1", std::string("INS"));
}

void Checklist::customSettings() {
    addHeader("List");
    addTextBox("Things to Do", "Write | between them.", 0, "list");
    addKeybind("Cross Out the Next One", "", "keybind-1", true);
    addButton("Start Again", "", "reset", [this] { resetAsked = true; });
    extraPadding();
    addHeader("Main");
}

void Checklist::customInit() { Listen(this, KeyEvent, &Checklist::onKey) }

void Checklist::customCleanup() {
    Deafen(this, KeyEvent, &Checklist::onKey)
    asked = 0;
}

void Checklist::onKey(KeyEvent& event) {
    if (!isEnabled() || SDK::getCurrentScreen() != "hud_screen") return;
    if (isKeybind(event.keys, 1) && isKeyPartOfKeybind(event.key, 1)) ++asked;
}

std::string Checklist::getDisplayValue() {
    const std::vector<std::string> lines = linesOf(getOps<std::string>("list"));
    float& done = getOps<float>("done");
    const int more = asked.exchange(0);
    const bool isReset = resetAsked.exchange(false);
    if (more > 0 || isReset) {
        done = isReset ? 0 : std::min(static_cast<float>(lines.size()), done + static_cast<float>(more));
        Client::SaveSettings();
    }
    std::string text;
    for (size_t i = 0; i < lines.size(); i++) text += std::format("{}{}{}", i ? "\n" : "", static_cast<float>(i) < done ? "{green}[x] " : "{reset}[  ] ", lines[i]);
    return text;
}
