// Winner CLIENT modules panel. Part of a GPL-3.0 derivative of Latite Client.
#include "pch.h"
#include "ClickGUI.h"
#include "client/Latite.h"
#include "client/feature/module/Module.h"
#include "client/feature/module/ModuleManager.h"
#include "client/render/Renderer.h"
#include "client/render/WinnerTheme.h"
#include "util/DrawContext.h"
#include "../ScreenManager.h"
#include <cwctype>
#include <cmath>
#include <algorithm>

#ifdef min
#undef min
#undef max
#endif

namespace {
    using winner::hex;
    std::wstring lower(std::wstring s) {
        for (auto& c : s) c = static_cast<wchar_t>(std::towlower(c));
        return s;
    }
    // 0 = HUD, 1 = Visual, 2 = Utility
    int groupOf(Module& m) {
        static const std::vector<std::string> visual = {
            "MotionBlur", "BlockOutline", "ChunkBorders", "HurtColor", "Fullbright", "Hitboxes", "DynamicLight",
            "CinematicCamera", "EnvironmentChanger", "ThirdPersonNametag", "ItemTweaks" };
        if (m.isHud()) return 0;
        return std::ranges::find(visual, m.name()) != visual.end() ? 1 : 2;
    }
}

void ClickGUI::renderWinnerMenu(D2DUtil& dc) {
    using Font = Renderer::FontSelection;
    auto ss = Latite::getRenderer().getScreenSize();
    Vec2 cur = SDK::ClientInstance::get()->cursorPos;
    float s = std::min(ss.height / 1227.f, ss.width / 778.f);
    // Centered container, like the showcase screens (design units).
    float ox = (ss.width / s - 757.f) / 2.f;
    float oy = (ss.height / s - 1204.f) / 2.f;
    d2d::Color accent = d2d::Color(Latite::get().getAccentColor().getMainColor());

    auto box = [&](float x, float y, float w, float h) {
        return d2d::Rect { (x + ox) * s, (y + oy) * s, (x + w + ox) * s, (y + h + oy) * s };
    };
    auto fill = [&](d2d::Rect r, d2d::Color c, float rad) { dc.fillRoundedRectangle(r, c, rad * s); };
    auto stroke = [&](d2d::Rect r, d2d::Color c, float rad) {
        dc.drawRoundedRectangle(r, c, rad * s, std::max(1.f, s), DrawUtil::OutlinePosition::Inside);
    };
    auto text = [&](d2d::Rect r, std::wstring const& t, d2d::Color c, float size, bool center = true) {
        dc.drawSingleLineFitted(r, t, c, Font::PrimaryRegular, size * s,
                                center ? DWRITE_TEXT_ALIGNMENT_CENTER : DWRITE_TEXT_ALIGNMENT_LEADING,
                                DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    };
    auto clicked = [&](d2d::Rect r) {
        bool hit = justClicked[0] && shouldSelect(r, cur);
        if (hit) playClickSound();
        return hit;
    };
    auto line = [&](float x1, float y1, float x2, float y2, d2d::Color c) {
        dc.brush->SetColor(c.get());
        dc.ctx->DrawLine({ (x1 + ox) * s, (y1 + oy) * s }, { (x2 + ox) * s, (y2 + oy) * s }, dc.brush, 2.5f * s);
    };
    auto ring = [&](float x, float y, float r, d2d::Color c) {
        dc.brush->SetColor(c.get());
        dc.ctx->DrawEllipse(D2D1::Ellipse({ (x + ox) * s, (y + oy) * s }, r * s, r * s), dc.brush, 2.5f * s);
    };
    auto gear = [&](float x, float y, d2d::Color c) {
        ring(x, y, 5.f, c);
        for (int i = 0; i < 8; i++) {
            float a = i * 0.785398f;
            line(x + std::cos(a) * 6.f, y + std::sin(a) * 6.f, x + std::cos(a) * 9.f, y + std::sin(a) * 9.f, c);
        }
    };
    auto icon = [&](std::string const& n, float x, float y) {
        auto c = hex(0x10151B);
        if (n == "FPS" || n == "FrameTimeDisplay" || n == "PingDisplay") {
            line(x - 8, y + 9, x - 8, y, c); line(x, y + 9, x, y - 9, c); line(x + 8, y + 9, x + 8, y - 4, c);
        } else if (n == "Keystrokes" || n == "CPS" || n == "TextHotkey") {
            stroke(box(x - 12, y - 8, 24, 16), c, 3);
            line(x - 7, y - 2, x + 7, y - 2, c); line(x - 5, y + 3, x + 5, y + 3, c);
        } else if (n == "Clock") {
            ring(x, y, 10, c); line(x, y, x, y - 6, c); line(x, y, x + 5, y + 2, c);
        } else if (n == "Zoom") {
            ring(x - 2, y - 2, 8, c); line(x + 4, y + 4, x + 10, y + 10, c);
        } else {
            ring(x, y, 9, c); line(x - 13, y, x - 5, y, c); line(x + 5, y, x + 13, y, c);
            line(x, y - 13, x, y - 5, c); line(x, y + 5, x, y + 13, c);
        }
    };

    std::vector<std::shared_ptr<Module>> all, shown;
    int counts[3] = {}, on = 0;
    std::wstring query = lower(searchTextBox.getText());
    Latite::getModuleManager().forEach([&](std::shared_ptr<Module> m) {
        if (!m->isVisible()) return false;
        all.push_back(m);
        counts[groupOf(*m)]++;
        if (m->isEnabled()) on++;
        return false;
    });
    if (jumpModule) winnerSelected = *jumpModule;
    for (auto& m : all) {
        bool match = query.empty() ? (winnerFilter == 0 || groupOf(*m) == winnerFilter - 1)
                                   : lower(m->getDisplayName()).find(query) != std::wstring::npos;
        if (match) shown.push_back(m);
    }

    // Dim the game behind the container; menu blur is applied by ClickGUI.
    dc.fillRectangle(d2d::Rect { 0.f, 0.f, ss.width, ss.height }, winner::bg(0.45f));
    d2d::Rect panel = box(0, 0, 757, 1204);
    winner::surface(dc, panel, winner::bg(0.97f), winner::radiusPanel * s);

    // Top bar
    fill(box(19, 7, 48, 48), hex(0x12324A), 9);
    line(33, 20, 41, 42, hex(0xFFFFFF)); line(46, 18, 54, 40, accent);
    text(box(75, 5, 128, 54), L"Winner CLIENT", winner::text(), 16, false);
    fill(box(208, 5, 148, 54), winner::panel(), 27);
    if (tab == MODULES) fill(box(213, 9, 96, 45), winner::activePill(), 22);
    text(box(213, 9, 96, 45), L"Modules", tab == MODULES ? hex(0x10151B) : winner::muted(), 16);
    gear(333, 31, tab == SETTINGS ? accent : hex(0xD5DDE5));
    if (clicked(box(313, 9, 40, 45))) { tab = SETTINGS; winnerSelected.clear(); scroll = lerpScroll = 0.f; }
    if (clicked(box(213, 9, 96, 45))) { tab = MODULES; winnerSelected.clear(); scroll = lerpScroll = 0.f; }

    auto search = box(366, 5, 309, 53);
    fill(search, winner::control(), 27);
    stroke(search, hex(0xFFFFFF, searchTextBox.isSelected() ? 0.35f : 0.08f), 27);
    ring(392, 30, 6, winner::muted()); line(396, 35, 401, 40, winner::muted());
    if (justClicked[0]) searchTextBox.setSelected(shouldSelect(search, cur));
    std::wstring typed = searchTextBox.getText();
    text(box(414, 5, 252, 53), typed.empty() && !searchTextBox.isSelected() ? L"Search modules" : typed,
         hex(typed.empty() ? 0x8793A0 : 0xFFFFFF), 17, false);

    fill(box(686, 6, 50, 50), hex(0x1A212A), 25);
    line(704, 24, 718, 38, hex(0xFFFFFF)); line(718, 24, 704, 38, hex(0xFFFFFF));
    if (clicked(box(686, 6, 50, 50))) close();

    // Filters
    if (tab == MODULES) {
    fill(box(19, 72, 380, 48), hex(0x161C24), 24);
    const wchar_t* names[4] = { L"All ", L"HUD ", L"Visual ", L"Utility " };
    const float cx[4] = { 24, 119, 206, 303 }, cw[4] = { 92, 84, 94, 92 };
    for (int i = 0; i < 4; i++) {
        auto r = box(cx[i], 76, cw[i], 40);
        bool active = winnerFilter == i;
        if (active) fill(r, accent, 20);
        int n = i == 0 ? static_cast<int>(all.size()) : counts[i - 1];
        text(r, names[i] + std::to_wstring(n), hex(active ? 0x0B1620 : 0xD5DDE5), 16);
        if (clicked(r)) { winnerFilter = i; winnerSelected.clear(); scroll = lerpScroll = 0.f; }
    }
    fill(box(412, 92, 9, 9), accent, 5);
    text(box(428, 72, 150, 48), std::to_wstring(on) + L" of " + std::to_wstring(all.size()) + L" on",
         hex(0x9AA6B2), 16, false);
    auto edit = box(628, 73, 109, 46);
    fill(edit, hex(shouldSelect(edit, cur) ? 0x29323E : 0x1A212A), 23);
    text(edit, L"Edit HUD", hex(0xFFFFFF), 16);
    if (clicked(edit)) {
        close();
        Latite::getScreenManager().showScreen<HUDEditor>(true);
    }

    }

    // Body
    d2d::Rect view = box(0, 136, 757, 1056);
    modClip = view;
    dc.ctx->PushAxisAlignedClip(view.get(), D2D1_ANTIALIAS_MODE_ALIASED);
    lerpScroll = std::lerp(lerpScroll, scroll, std::min(1.f, Latite::getRenderer().getDeltaTime() / 5.f));
    float off = lerpScroll / s; // design units
    float contentBottom = 138.f;

    std::shared_ptr<Module> selected;
    for (auto& m : all)
        if (m->name() == winnerSelected) selected = m;

    if (tab == SETTINGS) {
        text(box(30, 78, 600, 40), L"Client settings", hex(0xFFFFFF), 22, false);
        auto& settings = Latite::getSettings();
        float y = (142 - off + oy) * s;
        settings.forEach([&](std::shared_ptr<Setting> set) {
            if (!set->visible || !set->shouldRender(settings)) return;
            if (!query.empty() && lower(set->getDisplayName()).find(query) == std::wstring::npos) return;
            if (y < view.bottom) {
                float end = drawSetting(set.get(), &settings, { (30.f + ox) * s, y }, dc, 690.f * s, 0.25f);
                if (end - y > 2.f) y = end + 22.f * s;
            } else {
                y += 50.f * s;
            }
        });
        contentBottom = y / s + off - oy;
    } else if (selected) {
        auto back = box(19, 142 - off, 90, 40);
        fill(back, hex(0x1A212A), 20);
        text(back, L"Back", hex(0xFFFFFF), 16);
        text(box(126, 142 - off, 600, 40), selected->getDisplayName(), hex(0xFFFFFF), 22, false);
        if (clicked(back)) { winnerSelected.clear(); scroll = lerpScroll = 0.f; }
        float y = (202 - off + oy) * s;
        selected->settings->forEach([&](std::shared_ptr<Setting> set) {
            if (!set->visible || !set->shouldRender(*selected->settings)) return;
            if (y < view.bottom) {
                float end = drawSetting(set.get(), selected->settings.get(), { (30.f + ox) * s, y }, dc, 690.f * s, 0.25f);
                if (end - y > 2.f) y = end + 22.f * s;
            } else {
                y += 50.f * s;
            }
        });
        contentBottom = y / s + off - oy;
    } else {
        for (size_t i = 0; i < shown.size(); i++) {
            auto& m = shown[i];
            float x = 19.f + (i % 4) * 180.f;
            float y = 138.f + (i / 4) * 184.f - off;
            contentBottom = y + off + 171.f;
            if (y > 1192.f || y + 171.f < 136.f) continue;
            bool enabled = m->isEnabled();
            auto card = box(x, y, 168, 171);
            fill(card, hex(shouldSelect(card, cur) ? 0x232C37 : 0x1B222B), 24);
            stroke(card, enabled ? accent.asAlpha(0.7f) : hex(0xFFFFFF, 0.09f), 24);

            auto cog = box(x + 123, y + 10, 34, 34);
            fill(cog, hex(shouldSelect(cog, cur) ? 0x3A4552 : 0x252E39), 17);
            gear(x + 140, y + 27, hex(0xD5DDE5));

            fill(box(x + 61, y + 27, 46, 46), enabled ? accent : hex(0xA3AEB8), 23);
            icon(m->name(), x + 84, y + 50);
            text(box(x + 6, y + 80, 156, 24), m->getDisplayName(), hex(0xFFFFFF), 16);

            auto toggle = box(x + 41, y + 110, 86, 33);
            fill(toggle, enabled ? accent : hex(0x2C343E), 17);
            if (m->shouldHoldToToggle()) {
                text(toggle, L"Hold key", hex(0xC5CED8), 13);
            } else if (!m->isToggleable()) {
                text(toggle, L"Open", hex(0xFFFFFF), 13);
                if (clicked(toggle)) m->setEnabled(true);
            } else {
                fill(box(x + (enabled ? 98 : 45), y + 114, 25, 25), hex(enabled ? 0xFFFFFF : 0xE3E9EF), 13);
                text(box(x + (enabled ? 47 : 78), y + 110, 42, 33), enabled ? L"On" : L"Off",
                     hex(enabled ? 0x0B1620 : 0xC5CED8), 13);
                if (clicked(toggle)) m->setEnabled(!enabled);
            }
            if (clicked(cog)) { winnerSelected = m->name(); scroll = lerpScroll = 0.f; }
        }
    }
    dc.ctx->PopAxisAlignedClip();

    scrollMax = std::max(0.f, (contentBottom + 14.f - 1192.f) * s);
    scroll = std::clamp(scroll, 0.f, scrollMax);
    if (scrollMax > 0.f) {
        float viewH = 1056.f, total = viewH + scrollMax / s;
        float thumb = viewH * viewH / total;
        fill(box(748, 140 + (viewH - 8 - thumb) * (scroll / scrollMax), 5, thumb), hex(0x8793A0, 0.6f), 3);
    }
    modClip = std::nullopt;
}
