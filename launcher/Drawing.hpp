#pragma once

#include <windows.h>

/// The look of the launcher.
namespace Drawing {
    constexpr COLORREF background = RGB(15, 14, 18);
    constexpr COLORREF text = RGB(255, 255, 255);
    constexpr COLORREF faintText = RGB(150, 142, 166);

    HBRUSH backgroundBrush();

    /// Must exist for as long as something is drawn.
    class Library {
    public:
        Library();
        ~Library();
        Library(const Library&) = delete;
        Library& operator=(const Library&) = delete;

    private:
        ULONG_PTR token = 0;
    };

    /// A picture of the whole window, shown in one go when it is destroyed: this way nothing blinks.
    class Buffer {
    public:
        Buffer(HDC target, HWND window);
        ~Buffer();
        Buffer(const Buffer&) = delete;
        Buffer& operator=(const Buffer&) = delete;

        HDC dc = nullptr;
        RECT area{};

    private:
        HDC target;
        HBITMAP picture = nullptr;
        HGDIOBJ previous = nullptr;
    };

    struct ButtonState {
        bool hovered;
        bool pressed;
        bool disabled;
        bool focused; ///< And the player uses the keyboard
    };

    void header(const Buffer& buffer, int dpi);
    void button(const Buffer& buffer, const wchar_t* label, HFONT font, const ButtonState& state, int radius);
    void link(const Buffer& buffer, const wchar_t* label, HFONT font, const ButtonState& state);
    void option(const Buffer& buffer, const wchar_t* title, const wchar_t* details, HFONT titleFont, HFONT detailsFont,
                bool checked, const ButtonState& state, int dpi);
}
