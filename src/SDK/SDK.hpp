#pragma once

#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include <Windows.h>

#include "Client/Core/ClientInstance.hpp"
#include "Client/GUI/RectangleArea.hpp"
#include "Client/Render/ScreenView/ScreenView.hpp"
#include "Client/Network/Packet/Packet.hpp"
#include "Client/Render/ScreenContext.hpp"
#include "Client/Render/bgfx/Context.hpp"


namespace ui {
    enum class TextAlignment {
        LEFT,
        RIGHT,
        CENTER
    };
}

struct TextMeasureData {
    float textSize = 10.f;
    float linePadding = 0.f;
    bool displayShadow = false;
    bool showColorSymbols = false;
    bool hideHyphen = false;

    constexpr TextMeasureData(float textSize, bool displayShadow, bool showColorSymbols)
        : textSize(textSize), displayShadow(displayShadow), showColorSymbols(showColorSymbols) {
    }
};

struct DrawTextQueueEntry {
    std::string text;
    RectangleArea rect;
    MCCColor color;
    ui::TextAlignment alignment;
    TextMeasureData textMeasureData;
    CaretMeasureData caretMeasureData;

    DrawTextQueueEntry(std::string text, RectangleArea rect, MCCColor color, ui::TextAlignment alignment, TextMeasureData textMeasureData, CaretMeasureData caretMeasureData)
        : text(text), rect(rect), color(color), alignment(alignment), textMeasureData(textMeasureData), caretMeasureData(caretMeasureData) {
    }

    friend bool operator==(const DrawTextQueueEntry &lhs, const DrawTextQueueEntry &rhs) {
        return /*lhs.id == rhs.id && */
                lhs.text == rhs.text &&
                lhs.rect.top == rhs.rect.top &&
                lhs.rect.bottom == rhs.rect.bottom &&
                lhs.rect.left == rhs.rect.left &&
                lhs.rect.right == rhs.rect.right &&
                lhs.textMeasureData.textSize == rhs.textMeasureData.textSize &&
                lhs.textMeasureData.linePadding == rhs.textMeasureData.linePadding &&
                lhs.textMeasureData.displayShadow == rhs.textMeasureData.displayShadow &&
                lhs.textMeasureData.showColorSymbols == rhs.textMeasureData.showColorSymbols &&
                lhs.textMeasureData.hideHyphen == rhs.textMeasureData.hideHyphen &&
                lhs.alignment == rhs.alignment &&
                lhs.color == rhs.color &&
                lhs.caretMeasureData.Position == rhs.caretMeasureData.Position &&
                lhs.caretMeasureData.isSingleline == rhs.caretMeasureData.isSingleline;
    }
};

/// Entry points into the running game. The pointers are nullptr until the first frame has been drawn, and stay so on
/// the versions of the game that only have basic support.
namespace SDK {
    // Draw text queues
    extern std::vector<DrawTextQueueEntry> drawTextQueue;
    extern std::vector<DrawTextQueueEntry> drawTextQueue2;
    extern void pushDrawTextQueueEntry(DrawTextQueueEntry entry);

    // Game state
    extern ClientInstance *clientInstance;
    extern ScreenView *screenView;
    extern ScreenContext* scn;
    extern bool hasInstanced;
    extern uint64_t serverPing;
    extern uint64_t lastPing;

    /// Thread that runs the game loop, and the player it saw during the last frame.
    extern std::atomic<DWORD> gameThreadId;
    extern std::atomic<LocalPlayer*> localPlayer;

    /// Forgets every game object, for when they turn out not to be what we expect.
    void resetGamePointers();

    // Utility functions
    bool containsIgnoreCase(const std::string &mainString, const std::string &searchString);

    extern bgfx::Context* getBgfxContext();
    extern int getServerPing();
    extern int getLastPing();
    extern void setCurrentScreen(const std::string &layer);
    /// Name of the screen on top. The reference stays valid forever, on every thread.
    extern const std::string& getCurrentScreen();
    /// "none" outside a world, "world" in a local one, "realm" on a Realm or LAN game, else the address of the server.
    /// "unknown" in a world when this game version does not let us tell which kind it is.
    extern std::string getServerIP();
    extern std::string getServerPort();
    /// Returns an empty pointer when packets are not available for this game version.
    extern std::shared_ptr<Packet> createPacket(int id);
    extern bool isHovered(Vec4<float> box, Vec2<float> mouse);
}
