#pragma once

#include <imgui/imgui.h>

#include <Client/Client.hpp>
#include <Events/Input/MouseEvent.hpp>
#include <Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>

/// Gives the buttons of the mouse to ImGui, for the scripts that open windows of their own.
class ImGUIMouseListener : public Listener {
public:
    ImGUIMouseListener() { Listen(this, MouseEvent, &ImGUIMouseListener::onMouse) }
    ~ImGUIMouseListener() { Deafen(this, MouseEvent, &ImGUIMouseListener::onMouse) }

    void onMouse(MouseEvent& event) {
        // The game counts left, right and middle from 1, ImGui from 0
        const int button = static_cast<int>(event.getButton()) - 1;
        if (Client::disable || button < 0 || button > 2) return;

        const bool pressed = event.getAction() == MouseAction::Press;
        SwapchainHook::feedImGui([&](ImGuiIO& io) { io.AddMouseButtonEvent(button, pressed); });
    }
};
