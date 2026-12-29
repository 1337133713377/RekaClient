#pragma once

#include "../Event.hpp"

/// Raised once per frame, over the finished picture of the game.
/// Draw with ImGui, or with Direct3D 11 / Direct2D after SwapchainHook::useDirect3D11() / useDirect2D().
class RenderEvent : public Event {};
