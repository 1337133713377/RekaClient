#include "Drawing.hpp"

#include <algorithm>
#include <array>
#include <iterator>

#include <objidl.h> // gdiplus.h needs it
#include <gdiplus.h>

namespace {
    using Gdiplus::Color;
    using Gdiplus::PointF;
    using Gdiplus::RectF;

    const Color light(168, 116, 255);
    const Color accent(124, 77, 255);
    const Color dark(104, 58, 214);
    const Color card(28, 26, 32);
    const Color cardHovered(37, 32, 47);
    const Color off(74, 68, 88);

    void prepare(Gdiplus::Graphics& graphics) {
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    }

    RectF toRect(const RECT& area) {
        return {static_cast<float>(area.left), static_cast<float>(area.top), static_cast<float>(area.right - area.left),
                static_cast<float>(area.bottom - area.top)};
    }

    void roundedRectangle(Gdiplus::GraphicsPath& path, const RectF& area, const float radius) {
        const float size = std::min({2 * radius, area.Width, area.Height});
        path.AddArc(area.X, area.Y, size, size, 180, 90);
        path.AddArc(area.GetRight() - size, area.Y, size, size, 270, 90);
        path.AddArc(area.GetRight() - size, area.GetBottom() - size, size, size, 0, 90);
        path.AddArc(area.X, area.GetBottom() - size, size, size, 90, 90);
        path.CloseFigure();
    }

    void focusRing(Gdiplus::Graphics& graphics, RectF area, const float radius) {
        area.Inflate(-2, -2);
        Gdiplus::GraphicsPath path;
        roundedRectangle(path, area, radius);
        const Gdiplus::Pen pen(Color(255, 255, 255), 2);
        graphics.DrawPath(&pen, &path);
    }

    void write(const HDC dc, const wchar_t* text, RECT area, const HFONT font, const COLORREF color, const UINT format) {
        const HGDIOBJ previous = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        DrawTextW(dc, text, -1, &area, format | DT_NOPREFIX);
        SelectObject(dc, previous);
    }

    /// The "R", drawn on a grid of 100 by 100.
    template <size_t count>
    void logoPart(Gdiplus::Graphics& graphics, const std::array<PointF, count>& points, const Color& color, const PointF& position,
                  const float scale) {
        std::array<PointF, count> placed = points;
        for (PointF& point : placed) point = {position.X + point.X * scale, position.Y + point.Y * scale};
        const Gdiplus::SolidBrush brush(color);
        graphics.FillPolygon(&brush, placed.data(), static_cast<INT>(count));
    }

    void logo(Gdiplus::Graphics& graphics, const PointF& position, const float size) {
        const float scale = size / 100;
        static const std::array stem{PointF(18, 10), PointF(36, 10), PointF(36, 90), PointF(18, 90)};
        static const std::array bowl{PointF(42, 10), PointF(66, 10), PointF(82, 26), PointF(82, 42), PointF(66, 58), PointF(42, 58),
                                     PointF(42, 42), PointF(59, 42), PointF(65, 36), PointF(65, 32), PointF(59, 26), PointF(42, 26)};
        static const std::array leg{PointF(45, 63), PointF(64, 63), PointF(84, 90), PointF(63, 90)};
        logoPart(graphics, stem, accent, position, scale);
        logoPart(graphics, bowl, light, position, scale);
        logoPart(graphics, leg, accent, position, scale);
    }
}

HBRUSH Drawing::backgroundBrush() {
    static const HBRUSH brush = CreateSolidBrush(background);
    return brush;
}

Drawing::Library::Library() {
    const Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&token, &input, nullptr);
}

Drawing::Library::~Library() { Gdiplus::GdiplusShutdown(token); }

Drawing::Buffer::Buffer(const HDC target, const HWND window) : dc(CreateCompatibleDC(target)), target(target) {
    GetClientRect(window, &area);
    picture = CreateCompatibleBitmap(target, area.right, area.bottom);
    previous = SelectObject(dc, picture);
    FillRect(dc, &area, backgroundBrush());
}

Drawing::Buffer::~Buffer() {
    BitBlt(target, 0, 0, area.right, area.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, previous);
    DeleteObject(picture);
    DeleteDC(dc);
}

void Drawing::header(const Buffer& buffer, const int dpi) {
    const auto scaled = [dpi](const int size) { return MulDiv(size, dpi, USER_DEFAULT_SCREEN_DPI); };
    const auto font = [&](const int size, const int weight) {
        return CreateFontW(-scaled(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    };
    {
        Gdiplus::Graphics graphics(buffer.dc);
        prepare(graphics);
        const auto size = static_cast<float>(scaled(84));
        logo(graphics, {(static_cast<float>(buffer.area.right) - size) / 2, static_cast<float>(scaled(20))}, size);
    }

    const HFONT title = font(28, FW_SEMIBOLD);
    const HFONT version = font(12, FW_NORMAL);
    write(buffer.dc, L"Rekaclient", {0, scaled(108), buffer.area.right, scaled(148)}, title, text, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
    write(buffer.dc, L"" CLIENT_VERSION, {0, scaled(148), buffer.area.right, scaled(168)}, version, faintText, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
    DeleteObject(title);
    DeleteObject(version);
}

void Drawing::button(const Buffer& buffer, const wchar_t* label, const HFONT font, const ButtonState& state, const int radius) {
    {
        Gdiplus::Graphics graphics(buffer.dc);
        prepare(graphics);
        const RectF area = toRect(buffer.area);
        Gdiplus::GraphicsPath path;
        roundedRectangle(path, area, static_cast<float>(radius));

        if (state.disabled) {
            const Gdiplus::SolidBrush brush(cardHovered);
            graphics.FillPath(&brush, &path);
        } else {
            const Gdiplus::LinearGradientBrush brush(PointF(0, 0), PointF(area.Width, area.Height), state.pressed ? dark : state.hovered ? light : accent, state.hovered && !state.pressed ? accent : dark);
            graphics.FillPath(&brush, &path);
        }
        if (state.focused) focusRing(graphics, area, static_cast<float>(radius));
    }
    write(buffer.dc, label, buffer.area, font, state.disabled ? faintText : text, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
}

void Drawing::link(const Buffer& buffer, const wchar_t* label, const HFONT font, const ButtonState& state) {
    if (state.focused) {
        Gdiplus::Graphics graphics(buffer.dc);
        prepare(graphics);
        focusRing(graphics, toRect(buffer.area), 6);
    }
    write(buffer.dc, label, buffer.area, font, state.hovered ? text : light.ToCOLORREF(), DT_CENTER | DT_SINGLELINE | DT_VCENTER);
}

void Drawing::option(const Buffer& buffer, const wchar_t* title, const wchar_t* details, const HFONT titleFont,
                     const HFONT detailsFont, const bool checked, const ButtonState& state, const int dpi) {
    const auto scaled = [dpi](const int size) { return MulDiv(size, dpi, USER_DEFAULT_SCREEN_DPI); };
    const int switchWidth = scaled(44);
    const int switchHeight = scaled(24);
    const int margin = scaled(16);
    {
        Gdiplus::Graphics graphics(buffer.dc);
        prepare(graphics);
        const RectF area = toRect(buffer.area);
        const auto radius = static_cast<float>(scaled(12));
        Gdiplus::GraphicsPath path;
        roundedRectangle(path, area, radius);
        const Gdiplus::SolidBrush brush(state.hovered ? cardHovered : card);
        graphics.FillPath(&brush, &path);

        const RectF track(area.Width - static_cast<float>(switchWidth + margin), (area.Height - static_cast<float>(switchHeight)) / 2,
                          static_cast<float>(switchWidth), static_cast<float>(switchHeight));
        Gdiplus::GraphicsPath trackPath;
        roundedRectangle(trackPath, track, track.Height / 2);
        const Gdiplus::SolidBrush trackBrush(checked ? accent : off);
        graphics.FillPath(&trackBrush, &trackPath);

        const float gap = track.Height / 8;
        const float knob = track.Height - 2 * gap;
        const Gdiplus::SolidBrush knobBrush(Color(255, 255, 255));
        graphics.FillEllipse(&knobBrush, checked ? track.GetRight() - gap - knob : track.X + gap, track.Y + gap, knob, knob);
        if (state.focused) focusRing(graphics, area, radius);
    }

    const int right = buffer.area.right - switchWidth - 2 * margin;
    write(buffer.dc, title, {margin, scaled(12), right, scaled(32)}, titleFont, text, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    write(buffer.dc, details, {margin, scaled(34), right, buffer.area.bottom - scaled(6)}, detailsFont, faintText, DT_WORDBREAK | DT_END_ELLIPSIS);
}
