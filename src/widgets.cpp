#include <algorithm>
#include <cmath>
#include <cstdio>

#include "internal.h"

namespace cx::gui {

void Context::label(std::string_view text, const Opts& o) {
    Window& w = win();
    BoxStyle s = baseStyle("label", o.cls, o.disabled);
    Vec2 ts = fonts.measure(text, s.font_size);
    const Layout& L = w.lay;
    float h = o.height > 0 ? o.height : ((L.same_line && L.has_item && L.line_h > ts.y) ? L.line_h : ts.y);
    Rect r = allocate({resolveWidth(o.width, ts.x), h});
    w.fg.addText(fonts, s.font_size, {r.min.x, r.min.y + (h - ts.y) * 0.5f}, o.disabled ? s.color.scaledAlpha(0.5f) : s.color, text);
}

bool Context::button(const char* label, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("button", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 2 * base.padding.y);
    Rect r = allocate({resolveWidth(o.width, ts.x + 2 * base.padding.x), h});
    Interact in = behavior(id, r, o.disabled);
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    BoxStyle s = animStyle(id, "button", o.cls, st);
    drawBox(w.fg, r, s);
    drawTextCentered(w.fg, r, s, vis);
    return in.clicked;
}

bool Context::checkbox(const char* label, bool& value, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("checkbox", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float box = base.size, gap = base.padding.x;
    float h = o.height > 0 ? o.height : std::max(box, ts.y);
    Rect r = allocate({resolveWidth(o.width, box + (vis.empty() ? 0.f : gap + ts.x)), h});
    Interact in = behavior(id, r, o.disabled);
    if (in.clicked) value = !value;
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) |
                  (o.disabled ? (uint32_t)StateDisabled : 0u) | (value ? (uint32_t)StateChecked : 0u);
    BoxStyle s = animStyle(id, "checkbox", o.cls, st);
    Rect bx{r.min.x, r.min.y + (r.height() - box) * 0.5f, r.min.x + box, r.min.y + (r.height() - box) * 0.5f + box};
    drawBox(w.fg, bx, s);
    if (value) {
        Vec2 pts[3] = {{bx.min.x + box * 0.27f, bx.min.y + box * 0.53f},
                       {bx.min.x + box * 0.44f, bx.min.y + box * 0.69f},
                       {bx.min.x + box * 0.74f, bx.min.y + box * 0.33f}};
        w.fg.addPolyline(pts, 3, std::max(1.6f, box * 0.12f), s.mark);
    }
    if (!vis.empty())
        w.fg.addText(fonts, s.font_size, {bx.max.x + gap, r.min.y + (r.height() - ts.y) * 0.5f}, s.color, vis);
    return in.clicked;
}

bool Context::slider(const char* label, float& v, float mn, float mx, const char* fmt, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("slider", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float gap = base.padding.x;
    float labelW = vis.empty() ? 0.f : gap + ts.x;
    float avail = availableWidth();
    float trackW = o.width > 0 ? o.width : (o.width < 0 ? avail - labelW : (vis.empty() ? avail : std::floor(avail * 0.62f)));
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 2 * base.padding.y);
    Rect full = allocate({trackW + labelW, h});
    Rect r{full.min, {full.min.x + trackW, full.max.y}};

    Interact in = behavior(id, r, o.disabled);
    bool changed = false;
    if (in.held && mx > mn) {
        float t = std::clamp((io.mouse_pos.x - r.min.x) / std::max(r.width(), 1.f), 0.f, 1.f);
        float nv = mn + t * (mx - mn);
        if (nv != v) { v = nv; changed = true; }
    }
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    BoxStyle s = animStyle(id, "slider", o.cls, st);
    drawBox(w.fg, r, s);
    float t = mx > mn ? std::clamp((v - mn) / (mx - mn), 0.f, 1.f) : 0.f;
    if (t > 0) {
        Rect f = r.shrink(s.border_width);
        f.max.x = f.min.x + f.width() * t;
        w.fg.addRect(f, s.accent, std::max(s.radius - s.border_width, 0.f));
    }
    char buf[64];
    std::snprintf(buf, sizeof buf, fmt, v);
    drawTextCentered(w.fg, r, s, buf);
    if (!vis.empty())
        w.fg.addText(fonts, s.font_size, {r.max.x + gap, r.min.y + (r.height() - ts.y) * 0.5f}, s.color, vis);
    return changed;
}

bool Context::header(const char* label, bool& open, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("header", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 2 * base.padding.y);
    Rect r = allocate({o.width == 0 ? availableWidth() : resolveWidth(o.width, 0), h});
    Interact in = behavior(id, r, o.disabled);
    if (in.clicked) open = !open;
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    BoxStyle s = animStyle(id, "header", o.cls, st);
    drawBox(w.fg, r, s);
    Vec2 c{r.min.x + base.padding.x + 4, r.center().y};
    if (open) {
        Vec2 p[3] = {{c.x - 4.5f, c.y - 2.5f}, {c.x + 4.5f, c.y - 2.5f}, {c.x, c.y + 3.f}};
        w.fg.addConvexPoly(p, 3, s.mark);
    } else {
        Vec2 p[3] = {{c.x - 2.5f, c.y - 4.5f}, {c.x + 3.f, c.y}, {c.x - 2.5f, c.y + 4.5f}};
        w.fg.addConvexPoly(p, 3, s.mark);
    }
    w.fg.addText(fonts, s.font_size, {r.min.x + base.padding.x + 18, r.min.y + (h - ts.y) * 0.5f}, s.color, vis);
    return open;
}

void Context::progress(float fraction, const Opts& o) {
    Window& w = win();
    BoxStyle s = baseStyle("progress", o.cls, o.disabled);
    float h = o.height > 0 ? o.height : (s.height > 0 ? s.height : 8.f);
    Rect r = allocate({o.width == 0 ? availableWidth() : resolveWidth(o.width, 0), h});
    drawBox(w.fg, r, s);
    float t = std::clamp(fraction, 0.f, 1.f);
    if (t > 0) {
        Rect f = r.shrink(s.border_width);
        f.max.x = f.min.x + f.width() * t;
        w.fg.addRect(f, s.accent, std::max(s.radius - s.border_width, 0.f));
    }
}

void Context::separator() {
    Window& w = win();
    w.lay.same_line = false;
    BoxStyle s = baseStyle("separator", nullptr, false);
    float th = s.height > 0 ? s.height : 1.f;
    Rect r = allocate({availableWidth(), th});
    w.fg.addRect(r, s.background, s.background2, 0);
}

}  // namespace cx::gui
