#pragma once
// Winner CLIENT design language, adapted from the HUD redesign showcase:
// near-black navy surfaces, rounded dark panels/cards, hairline borders,
// white text, muted gray secondary text, icy sky-blue primary accent.
// Every Winner surface (menu, settings, HUD modules, editor) draws from
// these tokens so the whole client reads as one design. Features and
// module behaviour are unchanged Latite; this is styling only.
#include "util/DrawContext.h"

namespace winner {

    inline d2d::Color hex(int v, float a = 1.f) {
        return d2d::Color::RGB((v >> 16) & 255, (v >> 8) & 255, v & 255).asAlpha(a);
    }

    // Surfaces
    inline d2d::Color bg(float a = 0.96f) { return hex(0x0B0F14, a); }        // app backdrop
    inline d2d::Color panel(float a = 1.f) { return hex(0x161C24, a); }       // containers / rails
    inline d2d::Color card(float a = 1.f) { return hex(0x1B222B, a); }        // cards / rows
    inline d2d::Color cardHover(float a = 1.f) { return hex(0x232C37, a); }   // hovered card
    inline d2d::Color control(float a = 1.f) { return hex(0x1A212A, a); }     // inputs / pills
    inline d2d::Color controlHover(float a = 1.f) { return hex(0x29323E, a); }
    inline d2d::Color track(float a = 1.f) { return hex(0x2C343E, a); }       // toggle/slider track

    // Lines and text
    inline d2d::Color border(float a = 0.10f) { return hex(0xFFFFFF, a); }
    inline d2d::Color text(float a = 1.f) { return hex(0xFFFFFF, a); }
    inline d2d::Color muted(float a = 1.f) { return hex(0x9AA6B2, a); }
    inline d2d::Color faint(float a = 1.f) { return hex(0x8793A0, a); }

    // Primary action: icy sky blue, dark label on top (Play / Join server)
    inline d2d::Color accentDefault(float a = 1.f) { return hex(0x8ED8F8, a); }
    inline d2d::Color onAccent(float a = 1.f) { return hex(0x0B1620, a); }
    inline d2d::Color activePill(float a = 1.f) { return hex(0xF5F8FA, a); } // selected tab pill

    // Corner radii (design units at menu scale; HUD uses fractions)
    inline constexpr float radiusPanel = 30.f;
    inline constexpr float radiusCard = 24.f;
    inline constexpr float radiusControl = 12.f;

    // One rounded surface with the signature hairline border.
    inline void surface(DrawUtil& dc, d2d::Rect const& r, d2d::Color fill, float radius,
                        float borderAlpha = 0.10f) {
        dc.fillRoundedRectangle(r, fill, radius);
        dc.drawRoundedRectangle(r, border(borderAlpha), radius, 1.f, DrawUtil::OutlinePosition::Inside);
    }

} // namespace winner
