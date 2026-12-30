#include "Pack.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "ArmMoves.hpp"
#include "Knives.hpp"
#include "Preview.hpp"
#include "QuietParticles.hpp"
#include "Scenery.hpp"
#include "VanillaPlayer.hpp"
#include "Worn.hpp"

namespace Cosmetics {
    namespace {
        using Files = std::map<std::string, std::string>;

        void replace(std::string& text, const std::string& name, const std::string& value) {
            if (const size_t place = text.find(name); place != std::string::npos) text.replace(place, name.size(), value);
        }

        std::string manifest(const Pack::Identity& pack, const char* description) {
            std::string module = pack.id; // Any other number, as long as it never changes
            module.back() = module.back() == '0' ? '1' : '0';
            const auto [major, minor, patch] = pack.gameVersion;
            return R"({"format_version": 2, "header": {"name": ")" + std::string(pack.name) + R"(", "description": ")" + description + R"(", "uuid": ")" + pack.id
                   + R"(", "version": [1, 0, 0], "min_engine_version": [)" + std::to_string(major) + ", " + std::to_string(minor) + ", " + std::to_string(patch)
                   + R"(]}, "modules": [{"type": "resources", "uuid": ")" + module + R"(", "version": [1, 0, 0]}]})" + "\n";
        }

        std::string controller(const std::string& name, const std::string& geometry, const std::string& material, const std::string& textures, const bool isWorn, const bool glows) {
            return R"({"format_version": "1.8.0", "render_controllers": {")" + name + "\": {" + (isWorn ? "\"rebuild_animation_matrices\": true, " : "")
                   + (glows ? "\"ignore_lighting\": true, " : "") + R"("geometry": ")" + geometry + R"(", "materials": [{"*": ")" + material + R"("}], "textures": [)" + textures + "]}}}\n";
        }

        void addKnives(Files& files, const std::string& folder, const Selection& selection) {
            const Item& knife = *selection.get(Slot::Knife);
            const Item* finish = selection.get(Slot::Finish);
            bool glows = false;
            for (const Tier& tier : tiers()) {
                const Model model = buildKnife(knife, finish, tier);
                const std::string name = std::string(tier.sword).substr(std::string_view(tier.sword).find(':') + 1);
                files[folder + "textures/rekaclient/knife/" + name + ".png"] = model.texture.png();
                files[folder + "textures/items/" + tier.icon + ".png"] = knifeIcon(knife, finish, tier).png();
                files[folder + "attachables/rekaclient_" + name + ".json"] = knifeAttachable(knife, tier, selection.inspection(), selection.showsArm());
                files[folder + "models/entity/rekaclient_knife.geo.json"] = model.geometry("geometry.rekaclient.knife"); // The same for all of them
                glows = model.glows;
            }
            files[folder + "animations/rekaclient_knife.animation.json"] = knifeAnimations(knife, selection.showsArm(), selection.knifeSize);
            files[folder + "render_controllers/rekaclient_knife.render_controllers.json"] =
                controller("controller.render.rekaclient.knife", "Geometry.default", "variable.is_enchanted ? Material.enchanted : Material.default", "\"Texture.default\", \"Texture.enchanted\"", false, glows);
        }

        void addTitleScreen(Files& files, const std::string& folder) {
            static const Files screen = [] { // They never change, and take a moment to draw
                Files result;
                result["textures/ui/title.png"] = title().png();
                const auto sides = panorama();
                for (size_t side = 0; side < sides.size(); side++) result["textures/ui/panorama_" + std::to_string(side) + ".png"] = sides[side].png();
                return result;
            }();
            for (const auto& [name, content] : screen) files[folder + name] = content;
        }

        /// What needs the definition of the player: the things that they wear, their arms with the knife and the field of view of the hands.
        void addPlayer(Files& files, const std::string& folder, const Selection& selection) {
            std::string materials, textures, geometry, animations, animate, controllers, script;
            const std::string who = selection.onEveryone ? "" : "query.is_local_player && ";
            for (const Slot slot : wornSlots) {
                const Item* item = selection.get(slot);
                if (item == nullptr) continue;
                Model model = cachedModel(*item);
                model.addArms();
                const std::string name = info(slot).id;
                const std::string file = "rekaclient_" + name;
                files[folder + "textures/rekaclient/" + name + ".png"] = model.texture.png();
                files[folder + "models/entity/" + file + ".geo.json"] = model.geometry("geometry.rekaclient." + name);
                files[folder + "render_controllers/" + file + ".render_controllers.json"] =
                    controller("controller.render.rekaclient." + name, "Geometry.reka_" + name, "Material.reka", "\"Texture.reka_" + name + "\"", true, model.glows);

                textures += ",\n\"reka_" + name + "\": \"textures/rekaclient/" + name + "\"";
                geometry += ",\n\"reka_" + name + "\": \"geometry.rekaclient." + name + "\"";
                if (model.isAnimated()) {
                    files[folder + "animations/" + file + ".animation.json"] = model.animation("animation.rekaclient." + name, model.liveliness > 0 ? "v.reka_time" : "q.life_time");
                    animations += ",\n\"reka_" + name + "\": \"animation.rekaclient." + name + "\"";
                    animate += ",\n{\"reka_" + name + "\": \"!variable.is_first_person || variable.is_paperdoll\"}";
                }
                // The capes of the game follow the same rules. An elytra takes the place of what is on the back.
                const char* back = slot == Slot::Wings || slot == Slot::Cape ? " && query.armor_texture_slot(1) != 5" : "";
                controllers += ",\n{\"controller.render.rekaclient." + name + "\": \"" + who
                               + "(!variable.is_first_person || variable.is_paperdoll) && !variable.map_face_icon && !query.is_spectator && !query.is_invisible" + back + "\"}";
            }
            materials = ",\n\"reka\": \"entity_alphatest\"";

            const auto play = [&](const std::string& name, const std::string& condition) {
                animations += ",\n\"reka_" + name + "\": \"animation.rekaclient." + name + "\"";
                animate += ",\n{\"reka_" + name + "\": \"" + condition + "\"}";
            };
            const bool changesFov = selection.handFov != Selection::usualHandFov;
            const char* knife = selection.showsArm() ? selection.get(Slot::Knife)->id : "";
            if (selection.showsArm()) {
                files[folder + "render_controllers/rekaclient_arm.render_controllers.json"] = armRenderController();
                script = ",\n" + armScript(knife, selection.inspection());
                const std::string isShown = playerInFirstPerson + std::string(" && v.reka_cs");
                play("arm.rest", isShown);
                play("arm.left", isShown + " && v.reka_left");
                play("arm.take_out", isShown + " && v.reka_age < " + number(armMovesOf(knife, selection.handFov).takeOut.length));
                play("arm.inspect", isShown + " && v.reka_look < " + number(armMovesOf(knife, selection.handFov).inspect.length) + " ? v.reka_calm : 0");
                play("arm.slash_1", isShown + " && v.reka_hit > 0 && v.reka_side < 0.5");
                play("arm.slash_2", isShown + " && v.reka_hit > 0 && v.reka_side >= 0.5");
            }
            if (changesFov) play("hand_fov", playerInFirstPerson);
            if (selection.showsArm() || changesFov) files[folder + "animations/rekaclient_arm.animation.json"] = armAnimations(knife, selection.handFov);

            std::string player = vanillaPlayer;
            replace(player, "$MATERIALS", materials);
            replace(player, "$TEXTURES", textures);
            replace(player, "$GEOMETRY", geometry);
            // The player can be drawn twice in a picture: the time only goes on once
            replace(player, "$PRE_ANIMATION", R"(,
"v.reka_time = (v.reka_time ?? 0.0) + math.clamp(query.life_time - (v.reka_drawn ?? query.life_time), 0.0, 1.0) * (query.is_gliding ? 2.2 : (query.is_sprinting ? 1.6 : 1.0));",
"v.reka_drawn = query.life_time;")" + script);
            replace(player, "$ANIMATE", animate);
            replace(player, "$ANIMATIONS", animations);
            replace(player, "$RENDER_CONTROLLERS", controllers);
            files[folder + "entity/player.entity.json"] = player;
        }

        std::string read(const std::filesystem::path& file) {
            std::ifstream input(file, std::ios::binary);
            return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        }

        bool isNeeded(const size_t pack, const Selection& selection) {
            return pack == 0 ? selection.get(Slot::Knife) != nullptr || selection.titleScreen || selection.fewerParticles
                             : selection.wearsSomething() || selection.showsArm() || selection.handFov != Selection::usualHandFov;
        }
    }

    const std::array<Pack::Identity, 2>& Pack::identities() {
        static constexpr std::array<Identity, 2> list{{
            {"Rekaclient", "Rekaclient", "5b0f6c52-6d0e-4b8f-9a53-0c7d2f1e8a41", {1, 20, 0}},
            {"RekaclientWorn", "Rekaclient - Cosmetics", "c3a7e9d4-1f42-4c36-8b7e-62d95a0f4e17", {vanillaPlayerVersion[0], vanillaPlayerVersion[1], vanillaPlayerVersion[2]}},
        }};
        return list;
    }

    std::map<std::string, std::string> Pack::build(const Selection& selection) {
        Files files;
        for (size_t pack = 0; pack < identities().size(); pack++) {
            if (!isNeeded(pack, selection)) continue;
            const Identity& identity = identities()[pack];
            const std::string folder = std::string(identity.folder) + "/";
            files[folder + "manifest.json"] = manifest(identity, "Made by the launcher of Rekaclient: choose what you want there.");
            files[folder + "pack_icon.png"] = Preview::player(selection, 128, 128, -28, 0.4f).png();
            if (pack == 0) {
                if (selection.get(Slot::Knife)) addKnives(files, folder, selection);
                if (selection.titleScreen) addTitleScreen(files, folder);
                if (selection.fewerParticles) for (auto& [name, content] : quietParticles()) files[folder + name] = std::move(content);
            } else {
                addPlayer(files, folder, selection);
            }
        }
        return files;
    }

    void Pack::install(const std::filesystem::path& resourcePacks, const Selection& selection) {
        const Files files = build(selection);
        for (const auto& [name, content] : files) {
            const std::filesystem::path file = resourcePacks / name;
            if (std::filesystem::exists(file) && read(file) == content) continue;
            std::filesystem::create_directories(file.parent_path());
            std::ofstream output(file, std::ios::binary | std::ios::trunc);
            output.write(content.data(), static_cast<std::streamsize>(content.size()));
            output.close();
            if (!output) throw std::runtime_error("Cannot write " + file.string());
        }

        // What the player does not want any more. Only our own folders are looked at.
        for (const Identity& identity : identities()) {
            const std::filesystem::path folder = resourcePacks / identity.folder;
            if (!std::filesystem::exists(folder)) continue;
            std::vector<std::filesystem::path> old;
            for (const auto& entry : std::filesystem::recursive_directory_iterator(folder))
                if (entry.is_regular_file() && !files.contains(entry.path().lexically_relative(resourcePacks).generic_string())) old.push_back(entry.path());
            for (const auto& file : old) std::filesystem::remove(file);
            if (!files.contains(std::string(identity.folder) + "/manifest.json")) std::filesystem::remove_all(folder);
        }
    }

    std::string Pack::activate(const std::string& activePacks, const Selection& selection) {
        // A list of { "pack_id": …, "version": … }: the objects of the other packs are copied as they are
        std::vector<std::string> others;
        const size_t start = activePacks.find_first_not_of(" \t\r\n\xEF\xBB\xBF");
        if (start != std::string::npos && activePacks.compare(start, 4, "null") != 0) {
            if (activePacks[start] != '[') return {};
            int depth = 0;
            bool isText = false, isFinished = false;
            size_t object = 0;
            for (size_t i = start + 1; i < activePacks.size() && !isFinished; i++) {
                const char c = activePacks[i];
                if (isText) {
                    if (c == '\\') i++;
                    else if (c == '"') isText = false;
                } else if (c == '"') {
                    isText = true;
                } else if (c == '{' || c == '[') {
                    if (depth++ == 0) object = i;
                } else if (c == ']' && depth == 0) {
                    isFinished = true;
                } else if (c == '}' || c == ']') {
                    if (--depth == 0) others.push_back(activePacks.substr(object, i + 1 - object));
                }
            }
            if (!isFinished) return {};
            std::erase_if(others, [](const std::string& pack) {
                return std::ranges::any_of(identities(), [&](const Identity& identity) { return pack.contains(identity.id); });
            });
        }

        std::string text;
        for (size_t pack = 0; pack < identities().size(); pack++) // The first ones win over the others
            if (isNeeded(pack, selection)) text += (text.empty() ? "" : ",\n") + std::string("   {\n      \"pack_id\" : \"") + identities()[pack].id + "\",\n      \"version\" : [ 1, 0, 0 ]\n   }";
        for (const std::string& pack : others) text += (text.empty() ? "" : ",\n") + std::string("   ") + pack;
        return text.empty() ? "[]\n" : "[\n" + text + "\n]\n";
    }
}
