#include "QuietParticles.hpp"

namespace Cosmetics {
    namespace {
        /// How the game makes them come out. The replacements keep the same way.
        enum class Kind {
            Manual,  ///< One by one, when the game asks for it
            Burst,   ///< All at once
            Flow,    ///< During some time
            Endless
        };
        struct Particle {
            const char* name;
            Kind kind;
        };

        using enum Kind;
        constexpr Particle particles[]{
            // Up to 2000 at the same time for each kind of tree
            {"biome_tinted_leaves_particle", Manual}, {"cherry_leaves_particle", Manual}, {"pale_oak_leaves_particle", Manual},
            {"orange_poplar_leaves_particle", Manual}, {"red_poplar_leaves_particle", Manual}, {"yellow_poplar_leaves_particle", Manual},
            {"spore_blossom_ambient_particle", Manual}, {"spore_blossom_shower_particle", Manual}, {"mycelium_dust_particle", Manual}, {"firefly_particle", Burst},
            // Smoke
            {"basic_smoke_particle", Manual}, {"white_smoke_particle", Manual}, {"campfire_smoke_particle", Manual}, {"campfire_tall_smoke_particle", Manual},
            {"misc_fire_vapor_particle", Burst}, {"lava_particle", Burst},
            // Explosions
            {"huge_explosion_emitter", Endless}, {"huge_explosion_lab_misc_emitter", Endless}, {"large_explosion", Burst}, {"explosion_particle", Burst}, {"explosion_manual", Manual},
            {"death_explosion_emitter", Burst}, {"dragon_death_explosion_emitter", Flow}, {"dragon_dying_explosion", Burst}, {"wind_explosion_emitter", Flow},
            {"breeze_wind_explosion_emitter", Flow}, {"smash_ground_particle", Burst}, {"smash_ground_particle_center", Burst}, {"warden_dig", Flow},
            // Water, and what falls from the ceilings
            {"rain_splash_particle", Manual}, {"water_splash_particle", Burst}, {"water_splash_particle_manual", Manual}, {"water_wake_particle", Burst},
            {"basic_bubble_particle", Burst}, {"basic_bubble_particle_manual", Manual}, {"bubble_column_down_particle", Manual}, {"bubble_column_up_particle", Manual},
            {"water_drip_particle", Manual}, {"lava_drip_particle", Manual}, {"honey_drip_particle", Manual}, {"nectar_drip_particle", Flow}, {"obsidian_tear_particle", Manual},
            {"stalactite_water_drip_particle", Manual}, {"stalactite_lava_drip_particle", Manual},
            // Portals and enchanting tables
            {"basic_portal_particle", Burst}, {"portal_directional", Burst}, {"mob_portal", Manual}, {"enchanting_table_particle", Burst},
        };

        std::string emitter(const Kind kind) {
            switch (kind) {
                case Manual: return R"("minecraft:emitter_rate_manual": {"max_particles": 0}, "minecraft:emitter_lifetime_expression": {"activation_expression": 1})";
                case Burst: return R"("minecraft:emitter_rate_instant": {"num_particles": 0}, "minecraft:emitter_lifetime_once": {"active_time": 0.05})";
                case Flow: return R"("minecraft:emitter_rate_steady": {"spawn_rate": 0, "max_particles": 0}, "minecraft:emitter_lifetime_once": {"active_time": 0.05})";
                case Endless: break;
            }
            return R"("minecraft:emitter_rate_steady": {"spawn_rate": 0, "max_particles": 0}, "minecraft:emitter_lifetime_looping": {"active_time": 1})";
        }
    }

    std::vector<std::pair<std::string, std::string>> quietParticles() {
        std::vector<std::pair<std::string, std::string>> files;
        for (const auto& [name, kind] : particles) {
            files.emplace_back("particles/rekaclient/" + std::string(name) + ".json", R"({"format_version": "1.10.0", "particle_effect": {
"description": {"identifier": "minecraft:)" + std::string(name) + R"(", "basic_render_parameters": {"material": "particles_alpha", "texture": "textures/particle/particles"}},
"components": {)" + emitter(kind) + R"(, "minecraft:emitter_shape_point": {},
"minecraft:particle_lifetime_expression": {"max_lifetime": 0.05},
"minecraft:particle_appearance_billboard": {"size": [0, 0], "facing_camera_mode": "rotate_xyz", "uv": {"texture_width": 128, "texture_height": 128, "uv": [0, 0], "uv_size": [8, 8]}}}}}
)");
        }
        return files;
    }
}
