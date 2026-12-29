#pragma once

#include <cstddef>
#include <string_view>

#include <entt/entt.hpp>

#include "EntityContext.hpp"
#include "Components/AABBShapeComponent.hpp"
#include "Components/ActorDataFlagComponent.hpp"
#include "Components/ActorRotationComponent.hpp"
#include "Components/MoveInputComponent.hpp"
#include "Components/OnGroundFlagComponent.hpp"
#include "Components/RenderPositionComponent.hpp"
#include "Components/StateVectorComponent.hpp"

/// Component access for the Clang-compiled builds of the game (1.26.7x).
///
/// entt finds the storage of a component through a hash of its type name. Clang spells that name without the leading
/// "struct ", so entt compiled with MSVC asks for a storage that does not exist. Element sizes may differ from our
/// declarations as well. Only the components listed here, each checked against the game binary, can be read.
namespace VerifiedComponents {
    using Registry = entt::basic_registry<EntityId>;
    using SparseSet = entt::basic_sparse_set<EntityId>;

    struct Layout {
        entt::id_type id = 0; ///< Hash of the name the game uses. 0 when the component was not checked.
        std::size_t size = 0; ///< Distance between two elements. 0 for components that carry no data.
    };

    consteval Layout describe(std::string_view name, std::size_t size) {
        return {entt::hashed_string::value(name.data(), name.size()), size};
    }

    template <typename Component> inline constexpr Layout layout{};
    template <> inline constexpr Layout layout<StateVectorComponent> = describe("StateVectorComponent", 0x24);
    template <> inline constexpr Layout layout<AABBShapeComponent> = describe("AABBShapeComponent", 0x20);
    template <> inline constexpr Layout layout<ActorRotationComponent> = describe("ActorRotationComponent", 0x10);
    template <> inline constexpr Layout layout<RenderPositionComponent> = describe("RenderPositionComponent", 0xC);
    template <> inline constexpr Layout layout<MoveInputComponent> = describe("MoveInputComponent", 0x64);
    template <> inline constexpr Layout layout<ActorDataFlagComponent> = describe("ActorDataFlagComponent", 0x18);
    template <> inline constexpr Layout layout<OnGroundFlagComponent> = describe("OnGroundFlagComponent", 0);

    // Hashes read in the 1.26.71 executable.
    static_assert(layout<StateVectorComponent>.id == 0x1B5D5238);
    static_assert(layout<AABBShapeComponent>.id == 0xBAC1B3CF);
    static_assert(layout<ActorRotationComponent>.id == 0x75DF36B7);
    static_assert(layout<RenderPositionComponent>.id == 0xE53C7221);
    static_assert(layout<MoveInputComponent>.id == 0x018B1887);
    static_assert(layout<ActorDataFlagComponent>.id == 0xC67426F3);
    static_assert(layout<OnGroundFlagComponent>.id == 0xC29078A0);
    static_assert(sizeof(MoveInputComponent) == layout<MoveInputComponent>.size);

    // The component pages come right after the sparse set they belong to.
    inline constexpr std::size_t pagesOffset = 0x50;
    inline constexpr std::size_t elementsPerPage = 128;
    static_assert(sizeof(SparseSet) == pagesOffset);

    /// Entities that own the component, or nullptr when there is no such storage.
    [[nodiscard]] inline const SparseSet* findStorage(const Registry* registry, entt::id_type id) {
        return registry != nullptr && id != 0 ? registry->storage(id) : nullptr;
    }

    /// Address of the entity's component, or nullptr when the entity does not have it.
    [[nodiscard]] inline std::byte* find(const Registry* registry, EntityId entity, const Layout& component) {
        const SparseSet* storage = findStorage(registry, component.id);
        if (storage == nullptr || component.size == 0 || !storage->contains(entity)) return nullptr;

        const std::size_t index = storage->index(entity);
        std::byte* const* pages = hat::member_at<std::byte* const*>(storage, pagesOffset);
        if (pages == nullptr || pages[index / elementsPerPage] == nullptr) return nullptr;
        return pages[index / elementsPerPage] + (index % elementsPerPage) * component.size;
    }

    template <typename Component>
    [[nodiscard]] Component* tryGet(const V1_20_50::EntityContext& context) {
        return reinterpret_cast<Component*>(find(&context.enttRegistry, context.entity, layout<Component>));
    }

    template <typename Component>
    [[nodiscard]] bool has(const V1_20_50::EntityContext& context) {
        const SparseSet* storage = findStorage(&context.enttRegistry, layout<Component>.id);
        return storage != nullptr && storage->contains(context.entity);
    }
}
