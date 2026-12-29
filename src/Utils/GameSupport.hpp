#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

class ScreenView;
class MinecraftUIRenderContext;

/// How well the running game build is known. Hooks and modules state the lowest level they work with.
enum class SupportLevel : int {
    /// Unknown build: nothing inside the game is read or hooked. Only its window and its swapchain are used.
    Basic = 0,
    /// Build covered by a short table in which every entry was checked against the game binary.
    Verified = 1,
    /// Older build covered by the complete signature and offset tables.
    Full = 2
};

namespace GameSupport {
    /// Picks the level from the game version. Call once, after VersionUtils::initialize().
    void detect(const std::string& rawVersion);

    [[nodiscard]] SupportLevel level() noexcept;
    [[nodiscard]] const char* levelName() noexcept;

    [[nodiscard]] inline bool has(SupportLevel needed) noexcept { return level() >= needed; }

    /// True on Clang-compiled builds (1.26.7x), whose function bodies and component names differ from the older ones.
    [[nodiscard]] inline bool isVerifiedBuild() noexcept { return level() == SupportLevel::Verified; }

    /// Drops to Basic for the rest of the session. Game pointers must not be used afterwards.
    void dropToBasic(const std::string& reason);

    /// Drops to Basic when the function that gives access to everything else in the game was not found.
    /// Call once, when the signatures are known.
    void checkSignatures();

    /// Call for every picture drawn: drops to Basic when the interface of the game never shows up.
    void checkInterface();

    /// Checks on the first frame that the objects the table describes really look like what we expect.
    /// Returns true when they do, or when the level does not need the check.
    bool verifyLayouts(ScreenView* screenView, MinecraftUIRenderContext* renderContext);

    /// Copies memory without crashing when the address is not readable.
    bool safeRead(const void* source, void* destination, std::size_t size) noexcept;

    template <typename T>
    bool safeRead(uintptr_t address, T& out) noexcept {
        return safeRead(reinterpret_cast<const void*>(address), &out, sizeof(T));
    }

    /// True when the address belongs to the given section of the game executable.
    [[nodiscard]] bool isInGameSection(uintptr_t address, const char* sectionName) noexcept;
}
