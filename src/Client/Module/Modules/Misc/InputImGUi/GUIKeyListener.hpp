#pragma once

#include <windows.h>

#include <imgui/imgui.h>

#include <Client/Client.hpp>
#include <Events/Input/KeyEvent.hpp>
#include <Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>

#include "../Input/GUIKeyListener.hpp"

// In imgui_impl_win32.cpp, which leaves the declaration to those who need it.
ImGuiKey ImGui_ImplWin32_KeyEventToImGuiKey(WPARAM wParam, LPARAM lParam);

/// Gives the keyboard to ImGui, for the scripts that open windows of their own.
class ImGUIKeyListener : public Listener {
public:
    ImGUIKeyListener() { Listen(this, KeyEvent, &ImGUIKeyListener::onKey) }
    ~ImGUIKeyListener() { Deafen(this, KeyEvent, &ImGUIKeyListener::onKey) }

    void onKey(KeyEvent& event) {
        if (Client::disable) return;

        const bool pressed = event.getAction() == ActionType::Pressed;
        const ImGuiKey key = ImGui_ImplWin32_KeyEventToImGuiKey(event.getKey(), 0);
        const std::string text = pressed ? GUIKeyListener::getTypedText(event) : "";

        SwapchainHook::feedImGui([&](ImGuiIO& io) {
            io.AddKeyEvent(ImGuiMod_Ctrl, event.keys[VK_CONTROL]);
            io.AddKeyEvent(ImGuiMod_Shift, event.keys[VK_SHIFT]);
            io.AddKeyEvent(ImGuiMod_Alt, event.keys[VK_MENU]);
            if (key != ImGuiKey_None) io.AddKeyEvent(key, pressed);
            if (!text.empty()) io.AddInputCharactersUTF8(text.c_str());
        });
    }
};
