#include "Manager.hpp"

#include <Utils/GameSupport.hpp>

#include "Hooks/Input/KeyHook.hpp"
#include "Hooks/Input/MouseHook.hpp"
#include "Hooks/Render/DirectX/DXGI/SwapchainHook.hpp"

#include "Hooks/Render/DirectX/DXGI/ResizeHook.hpp"
#include "Hooks/Render/DirectX/DXGI/CommandListHook.hpp"
#include "Hooks/Render/SetupAndRenderHook.hpp"
#include "Hooks/Render/SetupCameraHook.hpp"
#include "Hooks/Game/ActorBaseTick.hpp"
#include "Hooks/Visual/getGammaHook.hpp"
#include "Hooks/Game/GameModeAttack.hpp"
#include "Hooks/Game/RaknetTick.hpp"
#include "Hooks/Game/PacketHooks.hpp"
#include "Hooks/Game/getViewPerspective.hpp"
#include "Hooks/Visual/FontDrawTransformedHook.hpp"
#include "Hooks/Visual/HurtColorHook.hpp"
#include "Hooks/Visual/ColorFormatHook.hpp"
#include "Hooks/Visual/DimensionFogColorHook.hpp"
#include "Hooks/Visual/OverworldFogColorHook.hpp"
#include "Hooks/Visual/TimeChangerHook.hpp"
#include "Hooks/Render/ItemRendererRenderGroupHook.hpp"
#include "Hooks/Game/getSensHook.hpp"
#include "Hooks/Game/ContainerScreenControllerHook.hpp"
#include "Hooks/Render/TextureGroup_getTextureHook.hpp"
#include "Hooks/Render/HudMobEffectsRenderer.hpp"
#include "Hooks/Visual/BaseActorRendererRenderTextHook.hpp"
#include "Hooks/Game/UpdatePlayerHook.hpp"
#include "Hooks/Game/isPreGame.hpp"
#include "Hooks/Game/composeFullStack.hpp"
#include "Hooks/Render/RenderOrderExecuteHook.hpp"
#include "Hooks/Render/RenderChunkCoordinatorHandleVisibilityUpdatesHook.hpp"
#include "Hooks/Game/SettingsScreenOnExitHook.hpp"
#include "Hooks/Render/UIControl_updateCachedPositionHook.hpp"
#include "Hooks/Render/HudCursorRenderer.hpp"
#include "Hooks/Render/GeneralSettingsScreenControllerCtorHook.hpp"
#include "Hooks/Render/TickingTextureStageRenderHook.hpp"
#include "Hooks/Game/ItemInHandRendererRenderItem.hpp"
#include "Hooks/Visual/RenderOutlineSelectionHook.hpp"
#include "Hooks/Game/displayClientMessage.hpp"
#include "Hooks/Game/ReadFileHook.hpp"
#include "Hooks/Game/ApplyTurnDeltaHook.hpp"
#include "Hooks/Game/ChatScreenControllerHook.hpp"
#include "Hooks/Game/HudScreenControllerHook.hpp"
#include "Hooks/Game/SoundEnginePlayHook.hpp"
#include "Hooks/Game/BedrockLogHook.hpp"
#include "Hooks/Game/getCurrentSwingDurationHook.hpp"

#include "Hooks/Render/BobHurt.hpp"
#include "Hooks/Render/RenderLevelHook.hpp"
#include "Hooks/Visual/ActorShaderParams.hpp"
#include "Hooks/Visual/TintColorHook.hpp"
#include "Hooks/Game/ActorDropItem.hpp"
#include "Hooks/Game/InventoryAddItem.hpp"
#include "Hooks/Game/UnicodeWndProcHack.hpp"
#include "Hooks/Input/TabOutFix.hpp"
#include "Hooks/Render/UpdateCameraHook.hpp"
#include "Hooks/Render/BgfxFrameExtractorInsertHook.hpp"
#include "Hooks/Game/ClientInstanceUpdate.hpp"
#include "Hooks/Render/BoneTransformHook.hpp"

std::vector<std::shared_ptr<Hook>> HookManager::hooks;

namespace {
    /// Finds the functions of the graphics driver, for the most recent DirectX version available.
    void findGraphicsFunctions() {
        for (const auto renderType : {kiero::RenderType::D3D12, kiero::RenderType::D3D11, kiero::RenderType::D3D10}) {
            kiero::init(renderType);
            if (kiero::getRenderType() != kiero::RenderType::None) return;
        }
        Logger::error("No supported DirectX version was found: nothing can be drawn over the game");
    }
}

void HookManager::initialize() {
    const uint64_t start = Utils::getCurrentMs();
    MH_Initialize();
    findGraphicsFunctions();

    addRenderHooks();
    addInputHooks();
    if (GameSupport::level() == SupportLevel::Verified) addVerifiedHooks();
    if (GameSupport::level() == SupportLevel::Full) addFullHooks();

    for (const auto& hook : hooks) hook->enableHook();

    const float elapsed = (Utils::getCurrentMs() - start) / 1000.0f;
    Logger::custom(fg(fmt::color::deep_sky_blue), "Hook", "Initialized {} hooks in {:.2f}s", hooks.size(), elapsed);
}

void HookManager::addRenderHooks() {
    // CommandListHook captures the DX12 command queue. It is needed even when killdx is enabled, because the fallback
    // to DX11 might not work with the GDK version of the game.
    addHook<CommandListHook>();
    addHook<SwapchainHook>();
    addHook<ResizeHook>();
}

void HookManager::addInputHooks() {
    // The versions before 1.21.12x have a window without Unicode, and a function that receives each key instead.
    if (!GameSupport::has(SupportLevel::Full) || VersionUtils::checkAboveOrEqual(21, 120))
        addHook<UnicodeWndProcHack>();

    addHook<KeyHook>();
    addHook<MouseHook>();
}

void HookManager::addVerifiedHooks() {
    addHook<SetUpAndRenderHook>();
    addHook<SetupCameraHook>();
    addHook<TickingTextureStageRenderHook>();
    addHook<getViewPerspectiveHook>();
    addHook<getGammaHook>();
    addHook<DimensionFogColorHook>();
    addHook<OverworldFogColorHook>();
    addHook<TimeChangerHook>();
    addHook<ApplyTurnDeltaHook>();
    addHook<ActorBaseTick>();
}

void HookManager::addFullHooks() {
    if (VersionUtils::checkEqual(21, 121)) addHook<TabOutFixHook>();

    if (VersionUtils::checkAboveOrEqual(21, 130)) {
        addHook<UpdateCameraHook>();
        addHook<ClientInstanceUpdateHook>();
        addHook<HurtColorHook>();
        addHook<BgfxFrameExtractorInsertHook>();
        addHook<BoneTransformHook>();
#ifdef __DEBUG__
        addHook<BedrockLogHook>();
#endif
    }

    addHook<getViewPerspectiveHook>();
    addHook<RaknetTickHook>();
    addHook<SetUpAndRenderHook>();
    addHook<GameModeAttackHook>();
    addHook<getFovHook>();
    addHook<displayClientMessageHook>();
    addHook<ActorBaseTick>();
    addHook<OnSuspendHook>();
    addHook<OnDeviceLostHook>();
    addHook<getGammaHook>();
    addHook<ColorFormatHook>();
    addHook<DimensionFogColorHook>();
    addHook<OverworldFogColorHook>();
    addHook<TimeChangerHook>();
    addHook<ItemRendererRenderGroupHook>();
    addHook<SendPacketHook>();
    addHook<ApplyTurnDeltaHook>();
    addHook<HudMobEffectsRendererHook>();
    addHook<UIControl_updateCachedPositionHook>();
    addHook<_composeFullStackHook>();
    addHook<ItemInHandRendererRenderItem>();
    addHook<RenderOutlineSelectionHook>();
    addHook<BobHurtHook>();
    addHook<RenderLevelHook>();
    addHook<TintColorHook>();
    addHook<ActorShaderParamsHook>();
    addHook<ChatScreenControllerHook>();
    addHook<HudScreenControllerHook>();
    addHook<SoundEnginePlayHook>();
    addHook<getCurrentSwingDurationHook>();
    addHook<ActorDropItem>();
    addHook<InventoryAddItem>();

    if (VersionUtils::checkBelow(21, 120)) addHook<FontDrawTransformedHook>();
    if (VersionUtils::checkBelow(21, 80)) addHook<getSensHook>(); // Later versions: see ApplyTurnDeltaHook

    if (VersionUtils::checkAboveOrEqual(20, 60)) {
        addHook<HudCursorRendererHook>(); // Due to the offset of the texture group
        addHook<BaseActorRendererRenderTextHook>();
        addHook<TickingTextureStageRenderHook>();
    }

    if (VersionUtils::checkAboveOrEqual(21, 40)) {
        addHook<TextureGroup_getTextureHook>();
        addHook<ContainerScreenControllerHook>();
        addHook<UpdatePlayerHook>();
    }

    if (VersionUtils::checkAboveOrEqual(21, 50)) addHook<ReadFileHook>();

    // Hooks of the PackChanger module
    if (VersionUtils::checkBelow(21, 60)) {
        addHook<isPreGameHook>();
        addHook<RenderOrderExecuteHook>();
        addHook<RenderChunkCoordinatorHandleVisibilityUpdatesHook>();
        addHook<SettingsScreenOnExitHook>();
        addHook<GeneralSettingsScreenControllerCtorHook>();
    }
}

void HookManager::terminate() {
    hooks.clear();
}
