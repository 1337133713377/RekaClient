#pragma once

#include <cstdint>

#include "../Hook.hpp"

/// Fires FOVEvent for the versions of the game (1.26.7x) that keep the field of view in the camera of the world,
/// instead of computing it with LevelRendererPlayer::getFov.
class SetupCameraHook : public Hook {
public:
    SetupCameraHook();

    void enableHook() override;

private:
    using SetupCamera = void(__fastcall *)(void *levelRendererPlayer, void *camera, float alpha);
    static inline SetupCamera setupCameraOriginal = nullptr;
    static void setupCameraCallback(void *levelRendererPlayer, void *camera, float alpha);

    struct FovRequest;
    static void findFov(void *request);

    struct ActiveCamera;
    using GetActiveCamera = void *(__fastcall *)(ActiveCamera *result, void *clientInstance);
    static inline GetActiveCamera getActiveCamera = nullptr;

    /// Where a LevelRendererPlayer keeps its client instance.
    static inline int32_t clientOffset = 0;
};
