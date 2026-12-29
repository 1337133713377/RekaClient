#pragma once

#include "../Event.hpp"

/// Raised after the world and before the interface of the game. DirectX 11 only.
/// Draw with Direct3D 11 or Direct2D: ImGui is not available at this moment.
class RenderUnderUIEvent : public Event {};
