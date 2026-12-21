// Radio buttons, combo boxes, tabs, trees, colour picker, tooltips, popups, menus and columns.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "internal.h"

namespace cx::gui {

namespace {

constexpr float kTooltipDelay = 0.5f;  // seconds the mouse must rest on a widget

void rgbToHsv(Color c, float& h, float& s, float& v) {
    float mx = std::max({c.r, c.g, c.b}), mn = std::min({c.r, c.g, c.b}), d = mx - mn;
    v = mx;
    s = mx > 0 ? d / mx : 0;
    if (d <= 0) {
        h = 0;
        return;
    }
    if (mx == c.r) h = std::fmod((c.g - c.b) / d, 6.f);
    else if (mx == c.g) h = (c.b - c.r) / d + 2.f;
    else h = (c.r - c.g) / d + 4.f;
    h /= 6.f;
    if (h < 0) h += 1.f;
}

Color hsvToRgb(float h, float s, float v, float a) {
    h = (h - std::floor(h)) * 6.f;
    float f = h - std::floor(h);
    float p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    switch ((int)h) {
        case 0: return {v, t, p, a};
        case 1: return {q, v, p, a};
        case 2: return {p, v, t, a};
        case 3: return {p, q, v, a};
        case 4: return {t, p, v, a};
        default: return {v, p, q, a};
    }
}

}  // namespace

bool Context::itemHovered() const {
    return cur_ && hovered_window_ == cur_->id && last_rect_.contains(io.mouse_pos) &&
           cur_->content_clip.contains(io.mouse_pos) && active_id_ == 0;
}

// ---------------------------------------------------------------- radio button

bool Context::radioButton(const char* label, int& value, int mine, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("radio", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float box = base.size, gap = base.padding.x;
    float h = o.height > 0 ? o.height : std::max(box, ts.y);
    Rect r = allocate({resolveWidth(o.width, box + (vis.empty() ? 0.f : gap + ts.x)), h});
    Interact in = behavior(id, r, o.disabled);
    bool changed = false;
    if (in.clicked && value != mine) {
        value = mine;
        changed = true;
    }
    bool on = value == mine;
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) |
                  (o.disabled ? (uint32_t)StateDisabled : 0u) | (on ? (uint32_t)StateChecked : 0u);
    BoxStyle s = animStyle(id, "radio", o.cls, st);
    Rect bx{r.min.x, r.min.y + (r.height() - box) * 0.5f, r.min.x + box, r.min.y + (r.height() - box) * 0.5f + box};
    s.radius = box * 0.5f;
    drawBox(w.fg, bx, s);
    if (on) {
        Rect dot = bx.shrink(box * 0.3f);
        w.fg.addRect(dot, s.mark, dot.width() * 0.5f);
    }
    if (!vis.empty())
        w.fg.addText(fonts, s.font_size, {bx.max.x + gap, r.min.y + (r.height() - ts.y) * 0.5f}, s.color, vis);
    return changed;
}

// ---------------------------------------------------------------- tabs

bool Context::tabBar(const char* id, int& current, const std::vector<std::string>& labels, const Opts& o) {
    Window& w = win();
    ID bid = makeId(id);
    BoxStyle base = baseStyle("tab", o.cls, o.disabled);
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : fonts.lineHeight(base.font_size) + 2 * base.padding.y);
    Rect bar = allocate({availableWidth(), h});
    BoxStyle sep = baseStyle("separator", nullptr, false);
    w.fg.addRect({bar.min.x, bar.max.y - 1, bar.max.x, bar.max.y}, sep.background, 0);
    bool changed = false;
    float x = bar.min.x;
    for (int i = 0; i < (int)labels.size(); ++i) {
        Vec2 ts = fonts.measure(labels[i], base.font_size);
        Rect tr{{x, bar.min.y}, {x + ts.x + 2 * base.padding.x, bar.max.y - 1}};
        ID tid = hashStr(labels[i], bid);
        tid = hashStr(std::to_string(i), tid);
        Interact in = behavior(tid, tr, o.disabled);
        if (in.clicked && current != i) {
            current = i;
            changed = true;
        }
        uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) |
                      (o.disabled ? (uint32_t)StateDisabled : 0u) | (current == i ? (uint32_t)StateChecked : 0u);
        BoxStyle s = animStyle(tid, "tab", o.cls, st);
        drawBox(w.fg, tr, s, false);
        drawTextCentered(w.fg, tr, s, labels[i]);
        if (current == i) w.fg.addRect({tr.min.x, bar.max.y - 2, tr.max.x, bar.max.y}, s.accent, 0);
        x = tr.max.x + 2.f;
    }
    last_rect_ = bar;
    return changed;
}

// ---------------------------------------------------------------- tree

Scope Context::treeNode(const char* label, bool& open, const Opts& o) { return scoped(treeRow(label, open, o), &Context::treePop); }

bool Context::treeRow(const char* label, bool& open, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("tree", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 2 * base.padding.y);
    Rect r = allocate({o.width == 0 ? availableWidth() : resolveWidth(o.width, 0), h});
    Interact in = behavior(id, r, o.disabled);
    if (in.clicked) open = !open;
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    BoxStyle s = animStyle(id, "tree", o.cls, st);
    drawBox(w.fg, r, s, false);
    Vec2 c{r.min.x + base.padding.x * 0.5f + 5.f, r.center().y};
    if (open) {
        Vec2 p[3] = {{c.x - 4.5f, c.y - 2.5f}, {c.x + 4.5f, c.y - 2.5f}, {c.x, c.y + 3.f}};
        w.fg.addConvexPoly(p, 3, s.mark);
    } else {
        Vec2 p[3] = {{c.x - 2.5f, c.y - 4.5f}, {c.x + 3.f, c.y}, {c.x - 2.5f, c.y + 4.5f}};
        w.fg.addConvexPoly(p, 3, s.mark);
    }
    w.fg.addText(fonts, s.font_size, {r.min.x + base.padding.x + 12.f, r.min.y + (h - ts.y) * 0.5f}, s.color, vis);
    if (open) {
        const float indent = base.size;
        w.lay.content_min.x += indent;
        indent_stack_.push_back(indent);
    }
    last_rect_ = r;
    return open;
}

void Context::treePop() {
    if (indent_stack_.empty() || !cur_) return;
    cur_->lay.content_min.x -= indent_stack_.back();
    indent_stack_.pop_back();
}

// ---------------------------------------------------------------- tooltip

void Context::tooltip(std::string_view text) {
    if (!cur_) return;
    ID key = hashStr(std::string_view((const char*)&last_rect_, sizeof last_rect_), cur_->id);
    if (!itemHovered()) {
        if (tip_key_ == key) tip_key_ = 0;
        return;
    }
    if (tip_key_ != key) {
        tip_key_ = key;
        tip_time_ = 0;
    } else {
        tip_time_ += io.dt;
    }
    if (tip_time_ < kTooltipDelay) return;
    BoxStyle s = baseStyle("tooltip", nullptr, false);
    Vec2 ts = fonts.measure(text, s.font_size);
    Vec2 size{ts.x + 2 * s.padding.x, ts.y + 2 * s.padding.y};
    Vec2 pos{io.mouse_pos.x + 14.f, io.mouse_pos.y + 18.f};
    pos.x = std::clamp(pos.x, 0.f, std::max(0.f, io.display_size.x - size.x));
    pos.y = std::clamp(pos.y, 0.f, std::max(0.f, io.display_size.y - size.y));
    Rect r{pos, pos + size};
    drawBox(overlay_, r, s);
    overlay_.addText(fonts, s.font_size, {r.min.x + s.padding.x, r.min.y + s.padding.y}, s.color, text);
}

// ---------------------------------------------------------------- popups

void Context::openPopupId(ID pid, Vec2 pos, Rect anchor, bool menu) {
    popup_id_ = pid;
    popup_pos_ = pos;
    popup_anchor_ = anchor;
    popup_fresh_ = true;
    popup_menu_ = menu;
}

void Context::openPopup(const char* id) {
    openPopupId(hashStr(id, 0), {last_rect_.min.x, last_rect_.max.y + 2.f}, last_rect_, false);
}

void Context::openPopupAt(const char* id, Vec2 pos) { openPopupId(hashStr(id, 0), pos, Rect{}, false); }

void Context::closePopup() { popup_id_ = 0; }

bool Context::popupOpen(const char* id) const { return popup_id_ != 0 && popup_id_ == hashStr(id, 0); }

bool Context::beginPopupId(ID pid, const PopupOpts& o) {
    if (popup_id_ != pid) return false;
    char title[32];
    std::snprintf(title, sizeof title, "##popup%08x", (unsigned)pid);
    float width = o.width;
    if (width <= 0) {
        auto it = windows_.find(hashStr(title, 0));
        width = std::max(o.min_width, it != windows_.end() ? it->second->auto_w : 0.f);
    }
    WindowOpts wo;
    wo.width = width;
    wo.cls = o.cls ? o.cls : "popup";
    wo.movable = false;
    wo.resizable = false;
    wo.max_height = o.max_height;
    wo.title_bar = false;
    popup_begin_ = true;
    return begin(title, wo);
}

bool Context::beginPopup(const char* id, const PopupOpts& o) { return beginPopupId(hashStr(id, 0), o); }

Scope Context::popup(const char* id, const PopupOpts& o) { return scoped(beginPopup(id, o), &Context::endPopup); }

void Context::endPopup() { end(); }

// ---------------------------------------------------------------- combo box

bool Context::combo(const char* label, int& selected, const std::vector<std::string>& items, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("combo", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float gap = 8.f;
    float labelW = vis.empty() ? 0.f : gap + ts.x;
    float avail = availableWidth();
    float fieldW = o.width > 0 ? o.width : (o.width < 0 ? avail - labelW : (vis.empty() ? avail : std::floor(avail * 0.62f)));
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 2 * base.padding.y);
    Rect full = allocate({fieldW + labelW, h});
    Rect r{full.min, {full.min.x + fieldW, full.max.y}};

    ID pid = hashStr("##combo", id);
    Interact in = behavior(id, r, o.disabled);
    bool open = popup_id_ == pid;
    if (in.clicked) {
        if (open) closePopup();
        else openPopupId(pid, {r.min.x, r.max.y + 2.f}, r, false);
        open = popup_id_ == pid;
    }
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u) | (open ? (uint32_t)StateChecked : 0u);
    BoxStyle s = animStyle(id, "combo", o.cls, st);
    drawBox(w.fg, r, s);
    std::string_view cur = selected >= 0 && selected < (int)items.size() ? std::string_view(items[selected]) : std::string_view();
    Vec2 cs = fonts.measure(cur, s.font_size);
    w.fg.pushClip(r.shrink(2.f));
    w.fg.addText(fonts, s.font_size, {r.min.x + s.padding.x, r.min.y + (h - cs.y) * 0.5f}, s.color, cur);
    w.fg.popClip();
    Vec2 c{r.max.x - 14.f, r.center().y};
    Vec2 tri[3] = {{c.x - 4.5f, c.y - 2.5f}, {c.x + 4.5f, c.y - 2.5f}, {c.x, c.y + 3.f}};
    w.fg.addConvexPoly(tri, 3, s.mark);
    if (!vis.empty())
        w.fg.addText(fonts, s.font_size, {r.max.x + gap, r.min.y + (h - ts.y) * 0.5f}, s.color, vis);

    bool changed = false;
    if (open) {
        PopupOpts po;
        po.width = r.width();
        po.max_height = 220.f;
        if (beginPopupId(pid, po)) {
            for (int i = 0; i < (int)items.size(); ++i) {
                pushId(i);
                if (selectable(items[i].c_str(), i == selected)) {
                    if (selected != i) changed = true;
                    selected = i;
                    closePopup();
                }
                popId();
            }
            endPopup();
        }
    }
    last_rect_ = full;
    return changed;
}

// ---------------------------------------------------------------- colour picker

bool Context::colorEdit(const char* label, Color& c, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("colorbox", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float gap = 8.f;
    float sw = o.width > 0 ? o.width : base.size;
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 8.f);
    Rect full = allocate({sw + (vis.empty() ? 0.f : gap + ts.x), h});
    Rect r{full.min, {full.min.x + sw, full.max.y}};
    ID pid = hashStr("##color", id);
    Interact in = behavior(id, r, o.disabled);
    if (in.clicked) {
        if (popup_id_ == pid) closePopup();
        else openPopupId(pid, {r.min.x, r.max.y + 2.f}, r, false);
    }
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    BoxStyle s = animStyle(id, "colorbox", o.cls, st);
    BoxStyle bgs = baseStyle("input", nullptr, false);
    w.fg.addRect(r, bgs.background, s.radius);
    w.fg.addRect(r.shrink(s.border_width), c, std::max(s.radius - s.border_width, 0.f));
    if (s.border_width > 0) w.fg.addBorder(r, s.radius, s.border_width, s.border);
    if (!vis.empty())
        w.fg.addText(fonts, s.font_size, {r.max.x + gap, r.min.y + (h - ts.y) * 0.5f}, s.color, vis);

    bool changed = false;
    if (popup_id_ == pid) {
        PopupOpts po;
        po.width = 220.f;
        po.max_height = 600.f;
        if (beginPopupId(pid, po)) {
            WidgetState& ws = stateOf(pid);
            float hue, sat, val;
            rgbToHsv(c, hue, sat, val);
            if (sat > 0 && val > 0) ws.hue = hue;
            else hue = ws.hue;

            Rect sv = allocate({availableWidth(), 140.f});
            Interact isv = behavior(hashStr("##sv", pid), sv, false);
            if (isv.held) {
                sat = std::clamp((io.mouse_pos.x - sv.min.x) / std::max(sv.width(), 1.f), 0.f, 1.f);
                val = 1.f - std::clamp((io.mouse_pos.y - sv.min.y) / std::max(sv.height(), 1.f), 0.f, 1.f);
                c = hsvToRgb(hue, sat, val, c.a);
                changed = true;
            }
            Color hc = hsvToRgb(hue, 1, 1, 1);
            w.fg.addColorQuad(sv, Color{1, 1, 1, 1}, hc, Color{0, 0, 0, 1}, Color{0, 0, 0, 1});
            Vec2 mp{sv.min.x + sat * sv.width(), sv.min.y + (1.f - val) * sv.height()};
            Rect mk{{mp.x - 5, mp.y - 5}, {mp.x + 5, mp.y + 5}};
            w.fg.addBorder(mk.expand(1.f), 6.f, 1.f, Color{0, 0, 0, 0.6f});
            w.fg.addBorder(mk, 5.f, 2.f, Color{1, 1, 1, 1});

            Rect hb = allocate({availableWidth(), 16.f});
            Interact ihb = behavior(hashStr("##hue", pid), hb, false);
            if (ihb.held) {
                hue = std::clamp((io.mouse_pos.x - hb.min.x) / std::max(hb.width(), 1.f), 0.f, 0.9999f);
                ws.hue = hue;
                c = hsvToRgb(hue, sat, val, c.a);
                changed = true;
            }
            for (int k = 0; k < 6; ++k) {
                float x0 = hb.min.x + hb.width() * k / 6.f, x1 = hb.min.x + hb.width() * (k + 1) / 6.f;
                Color a = hsvToRgb(k / 6.f, 1, 1, 1), b = hsvToRgb((k + 1) / 6.f, 1, 1, 1);
                w.fg.addColorQuad({{x0, hb.min.y}, {x1, hb.max.y}}, a, b, b, a);
            }
            float hx = hb.min.x + hue * hb.width();
            w.fg.addRect({hx - 2.f, hb.min.y - 2.f, hx + 2.f, hb.max.y + 2.f}, Color{1, 1, 1, 1}, 2.f);
            w.fg.addBorder({{hx - 3.f, hb.min.y - 3.f}, {hx + 3.f, hb.max.y + 3.f}}, 3.f, 1.f, Color{0, 0, 0, 0.6f});

            if (slider("Alpha##alpha", c.a, 0.f, 1.f, "%.2f", {.width = -1})) changed = true;

            char hex[16];
            auto q = [](float v) { return (unsigned)(std::clamp(v, 0.f, 1.f) * 255.f + 0.5f); };
            std::snprintf(hex, sizeof hex, "#%02X%02X%02X", q(c.r), q(c.g), q(c.b));
            this->label(hex, {.cls = "muted"});
            endPopup();
        }
    }
    last_rect_ = full;
    return changed;
}

// ---------------------------------------------------------------- menus

Scope Context::menuBar() { return scoped(beginMenuBar(), &Context::endMenuBar); }

Scope Context::menu(const char* label) { return scoped(beginMenu(label), &Context::endMenu); }

bool Context::beginMenuBar() {
    Window& w = win();
    Layout& L = w.lay;
    BoxStyle s = baseStyle("menubar", nullptr, false);
    float h = s.height > 0 ? s.height : fonts.lineHeight(s.font_size) + 2 * s.padding.y + 2 * s.border_width;
    Rect r = allocate({availableWidth(), h});
    drawBox(w.fg, r, s, false);
    menubar_rect_ = r;
    L.cursor_y = r.min.y;
    L.same_line = false;
    L.has_item = false;
    return true;
}

void Context::endMenuBar() {
    Layout& L = win().lay;
    L.cursor_y = menubar_rect_.max.y + L.spacing;
    L.same_line = false;
    L.has_item = false;
}

bool Context::beginMenu(const char* label) {
    Window& w = win();
    Layout& L = w.lay;
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("menu", nullptr, false);
    Vec2 ts = fonts.measure(vis, base.font_size);
    if (L.has_item) sameLine(2.f);
    float h = menubar_rect_.height() > 0 ? menubar_rect_.height() : ts.y + 2 * base.padding.y;
    Rect r = allocate({ts.x + 2 * base.padding.x, h});
    ID pid = hashStr("##menu", id);
    Interact in = behavior(id, r, false);
    bool open = popup_id_ == pid;
    Vec2 below{r.min.x, r.max.y + 2.f};
    if (in.clicked) {
        if (open) closePopup();
        else openPopupId(pid, below, r, true);
    } else if (in.hovered && popup_id_ != 0 && popup_menu_ && !open) {
        openPopupId(pid, below, r, true);  // moving along the bar switches menus
    }
    open = popup_id_ == pid;
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (open ? (uint32_t)StateChecked : 0u);
    BoxStyle s = animStyle(id, "menu", nullptr, st);
    Rect rr = r.shrink(2.f);
    drawBox(w.fg, rr, s, false);
    drawTextCentered(w.fg, rr, s, vis);
    if (!open) return false;
    PopupOpts po;
    po.min_width = 170.f;
    return beginPopupId(pid, po);
}

void Context::endMenu() { endPopup(); }

bool Context::menuItem(const char* label, const char* shortcut, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("item", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    std::string_view key = shortcut ? std::string_view(shortcut) : std::string_view();
    Vec2 ks = fonts.measure(key, base.font_size);
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 2 * base.padding.y);
    float natural = 2 * base.padding.x + ts.x + (key.empty() ? 0.f : 28.f + ks.x);
    Rect r = allocate({std::max(availableWidth(), natural), h});
    Interact in = behavior(id, r, o.disabled);
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    BoxStyle s = animStyle(id, "item", o.cls, st);
    drawBox(w.fg, r, s, false);
    w.fg.addText(fonts, s.font_size, {r.min.x + base.padding.x, r.min.y + (h - ts.y) * 0.5f}, s.color, vis);
    if (!key.empty())
        w.fg.addText(fonts, s.font_size, {r.max.x - base.padding.x - ks.x, r.min.y + (h - ks.y) * 0.5f}, s.color.scaledAlpha(0.55f), key);
    if (in.clicked) closePopup();
    return in.clicked;
}

// ---------------------------------------------------------------- columns and tables

Scope Context::columns(int count, const std::vector<float>& ratios) {
    beginColumns(count, ratios);
    return scoped(true, &Context::endColumns);
}

Scope Context::table(const std::vector<std::string>& headers, const std::vector<float>& ratios) {
    beginTable(headers, ratios);
    return scoped(true, &Context::endTable);
}

void Context::beginColumns(int count, const std::vector<float>& ratios) {
    Layout& L = win().lay;
    Columns c;
    c.count = std::max(count, 1);
    float total = std::max(L.content_right - L.content_min.x, 0.f);
    float gap = L.spacing;
    float usable = std::max(total - gap * (c.count - 1), 0.f);
    auto ratioOf = [&](int i) { return i < (int)ratios.size() && ratios[i] > 0 ? ratios[i] : 1.f; };
    float sum = 0;
    for (int i = 0; i < c.count; ++i) sum += ratioOf(i);
    float x = L.content_min.x;
    for (int i = 0; i < c.count; ++i) {
        float cw = usable * ratioOf(i) / std::max(sum, 1e-3f);
        c.x.push_back(x);
        c.w.push_back(cw);
        x += cw + gap;
    }
    c.saved_min_x = L.content_min.x;
    c.saved_right = L.content_right;
    c.row_top = c.row_bottom = L.cursor_y;
    L.content_min.x = c.x[0];
    L.content_right = c.x[0] + c.w[0];
    L.same_line = false;
    L.has_item = false;
    columns_stack_.push_back(std::move(c));
}

void Context::nextColumn() {
    if (columns_stack_.empty()) return;
    Columns& c = columns_stack_.back();
    Layout& L = win().lay;
    c.row_bottom = std::max(c.row_bottom, L.cursor_y);
    if (++c.col >= c.count) {
        c.col = 0;
        c.row_top = c.row_bottom;
    }
    L.content_min.x = c.x[c.col];
    L.content_right = c.x[c.col] + c.w[c.col];
    L.cursor_y = c.row_top;
    L.same_line = false;
    L.has_item = false;
}

void Context::endColumns() {
    if (columns_stack_.empty()) return;
    Columns c = std::move(columns_stack_.back());
    columns_stack_.pop_back();
    Layout& L = win().lay;
    L.cursor_y = std::max(c.row_bottom, L.cursor_y);
    L.content_min.x = c.saved_min_x;
    L.content_right = c.saved_right;
    L.same_line = false;
    L.has_item = false;
}

void Context::beginTable(const std::vector<std::string>& headers, const std::vector<float>& ratios) {
    beginColumns((int)headers.size(), ratios);
    for (const std::string& h : headers) {
        label(h, {.cls = "muted"});
        nextColumn();
    }
    Columns& c = columns_stack_.back();
    Window& w = win();
    BoxStyle sep = baseStyle("separator", nullptr, false);
    float y = c.row_top;
    w.fg.addRect({c.saved_min_x, y, c.saved_right, y + 1.f}, sep.background, 0);
    c.row_top = c.row_bottom = y + 1.f + w.lay.spacing;
    w.lay.cursor_y = c.row_top;
    w.lay.content_bottom = std::max(w.lay.content_bottom, y + 1.f);
}

void Context::endTable() { endColumns(); }

}  // namespace cx::gui
