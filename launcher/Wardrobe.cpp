#include "Wardrobe.hpp"

#include <sstream>
#include <stdexcept>
#include <vector>

#include <cosmetics/Pack.hpp>

#include "Files.hpp"
#include "GameSettings.hpp"

namespace {
    std::filesystem::path savedChoice() { return Files::dataFolder() / L"cosmetics.txt"; }

    /// The list of the active packs. Another program, or a later version of the game, may have put something else there.
    void activate(const std::filesystem::path& file, const Cosmetics::Selection& selection) {
        const bool exists = std::filesystem::exists(file);
        const std::string before = exists ? Files::read(file) : "";
        const std::string after = Cosmetics::Pack::activate(before, selection);
        if (after.empty()) throw std::runtime_error("Not a list of packs: " + file.string());
        if (after == before || (!exists && selection.isEmpty() && !selection.titleScreen && !selection.fewerParticles)) return;
        Files::write(file, after);
    }
}

Cosmetics::Selection Wardrobe::load() {
    std::error_code error;
    if (!std::filesystem::exists(savedChoice(), error)) return {};
    try {
        return Cosmetics::Selection::parse(Files::read(savedChoice()));
    } catch (const std::exception&) {
        return {};
    }
}

void Wardrobe::save(const Cosmetics::Selection& selection) { Files::write(savedChoice(), selection.toText()); }

Wardrobe::Outfits Wardrobe::loadOutfits() {
    Outfits outfits;
    std::error_code error;
    const std::filesystem::path file = Files::dataFolder() / L"outfits.txt";
    if (!std::filesystem::exists(file, error)) return outfits;
    try {
        std::istringstream lines(Files::read(file)); // One line for each place, empty or not
        std::string line;
        for (size_t i = 0; i < outfits.size() && std::getline(lines, line); i++) {
            Cosmetics::Selection outfit;
            if (outfit.wear(line)) outfits[i] = outfit;
        }
    } catch (const std::exception&) {
        // Like a player who has not kept any
    }
    return outfits;
}

void Wardrobe::saveOutfits(const Outfits& outfits) {
    std::string text;
    for (const auto& outfit : outfits) text += (outfit ? outfit->toCode() : "") + "\n";
    Files::write(Files::dataFolder() / L"outfits.txt", text);
}

bool Wardrobe::giveToGame(const Cosmetics::Selection& selection) {
    const std::filesystem::path options = GameSettings::findOptions();
    if (options.empty()) return false;

    // …/games/com.mojang/minecraftpe/options.txt. The Windows version keeps the packs of all the accounts together, next to them.
    const std::filesystem::path account = options.parent_path().parent_path();
    const std::filesystem::path shared = Files::roamingAppData() / L"Minecraft Bedrock/Users/Shared/games/com.mojang";
    const bool isStoreVersion = account.wstring().starts_with(Files::localAppData().wstring());
    const std::filesystem::path folder = isStoreVersion ? account : shared;

    Cosmetics::Pack::install(folder / L"resource_packs", selection);
    activate(account / L"minecraftpe/global_resource_packs.json", selection);

    const std::filesystem::path sharedList = shared / L"minecraftpe/global_resource_packs.json";
    if (!isStoreVersion && std::filesystem::exists(sharedList)) activate(sharedList, selection);
    return true;
}
