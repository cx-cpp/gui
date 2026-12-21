#include "cx/gui/context.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "internal.h"

namespace cx::gui {

// ---------------------------------------------------------------- helpers

void IO::addUtf8(std::string_view s) {
    for (size_t i = 0; i < s.size();) chars_.push_back(utf8Decode(s, i));
}

Context::Context() = default;
Context::~Context() = default;

Context::WidgetState& Context::stateOf(ID id) {
    auto& p = states_[id];
    if (!p) p = std::make_unique<WidgetState>();
    p->last_frame = frame_;
    return *p;
}

ID Context::makeId(std::string_view s) const { return hashStr(s, id_stack_.empty() ? 0 : id_stack_.back()); }
void Context::pushId(const char* s) { id_stack_.push_back(makeId(s)); }
void Context::pushId(int i) { id_stack_.push_back(makeId(std::to_string(i))); }
void Context::popId() {
    if (!id_stack_.empty()) id_stack_.pop_back();
}

std::string Context::clipboardGet() { return io.clipboard_get ? io.clipboard_get() : clipboard_; }
void Context::clipboardSet(const std::string& s) {
    if (io.clipboard_set) io.clipboard_set(s);
    else clipboard_ = s;
}

// ---------------------------------------------------------------- frame

void Context::newFrame() {
    ++frame_;
    time_ += io.dt;
    mouse_pressed_ = io.mouse_down[0] && !prev_mouse_down_;
    prev_mouse_down_ = io.mouse_down[0];
    mouse_delta_ = io.mouse_pos - prev_mouse_;
    prev_mouse_ = io.mouse_pos;
    frame_wheel_ = io.mouse_wheel;
    frame_wheel_x_ = io.mouse_wheel_x;
    io.mouse_wheel = 0;
    io.mouse_wheel_x = 0;
    cursor_ = Cursor::Arrow;
    ime_active_ = false;

    frame_chars_ = std::move(io.chars_);
    io.chars_.clear();
    for (int i = 0; i < (int)Key::Count; ++i) {
        frame_keys_[i] = io.keys_[i];
        io.keys_[i] = 0;
    }

    // topmost window under the mouse, using last frame's rectangles
    Window* best = nullptr;
    for (auto& [id, w] : windows_) {
        if (w->last_frame + 1 != frame_) continue;
        if (!Rect(w->pos, w->pos + w->size).contains(io.mouse_pos)) continue;
        if (!best || w->z > best->z) best = w.get();
    }
    if (mouse_pressed_) {
        focus_id_ = 0;
        if (best && !best->popup) best->z = ++z_counter_;
    }
    hovered_window_ = best ? best->id : 0;

    // a popup closes on Escape and on a press outside of it (the widget that opened it counts as inside)
    if (popup_id_) {
        if (frame_keys_[(int)Key::Escape]) popup_id_ = 0;
        else if (mouse_pressed_ && !(best && best->popup) && !popup_anchor_.contains(io.mouse_pos)) popup_id_ = 0;
    }
    overlay_.reset({{0, 0}, io.display_size}, fonts.whiteUV());

    // Who gets the wheel: the innermost scrollable region under the mouse that can still move in
    // that direction (regions are registered inner-first, so this chains to the parent at the end).
    wheel_target_ = 0;
    wheel_prev_ = std::move(wheel_cur_);
    wheel_cur_.clear();
    if (hovered_window_ && (frame_wheel_ != 0.f || frame_wheel_x_ != 0.f))
        for (const WheelRegion& r : wheel_prev_) {
            if (r.window != hovered_window_ || !r.rect.contains(io.mouse_pos)) continue;
            float dx, dy;
            wheelDelta(io, frame_wheel_x_, frame_wheel_, r.max_x, r.max_y, dx, dy);
            bool can = (dy > 0 && r.ty < r.max_y - 0.5f) || (dy < 0 && r.ty > 0.5f) ||
                       (dx > 0 && r.tx < r.max_x - 0.5f) || (dx < 0 && r.tx > 0.5f);
            if (can) { wheel_target_ = r.id; break; }
        }

    window_stack_.clear();
    child_stack_.clear();
    columns_stack_.clear();
    indent_stack_.clear();
    id_stack_.clear();
    cur_ = nullptr;

    if (frame_ % 300 == 0) {
        for (auto it = states_.begin(); it != states_.end();)
            it = (it->second->last_frame + 300 < frame_ && it->first != focus_id_) ? states_.erase(it) : std::next(it);
        for (auto it = children_.begin(); it != children_.end();)
            it = (it->second->last_frame + 300 < frame_) ? children_.erase(it) : std::next(it);
    }
}

bool Context::windowInfo(const char* title, WindowInfo& out) const {
    auto it = windows_.find(hashStr(title, 0));
    if (it == windows_.end()) return false;
    const Window& w = *it->second;
    out = {w.pos, w.size, w.sc.y, w.sc.max_y, w.sc.x, w.sc.max_x};
    return true;
}

bool Context::wantCaptureMouse() const { return hovered_window_ != 0 || active_id_ != 0; }
bool Context::wantCaptureKeyboard() const { return focus_id_ != 0; }

const DrawData& Context::render() {
    if (!io.mouse_down[0]) active_id_ = 0;
    draw_data_.clear();
    draw_data_.display_size = io.display_size;

    std::vector<Window*> order;
    for (auto& [id, w] : windows_)
        if (w->last_frame == frame_) order.push_back(w.get());
    std::sort(order.begin(), order.end(), [](Window* a, Window* b) { return a->z < b->z; });

    auto append = [&](const DrawList& dl) {
        uint32_t vbase = (uint32_t)draw_data_.vtx.size();
        uint32_t ibase = (uint32_t)draw_data_.idx.size();
        draw_data_.vtx.insert(draw_data_.vtx.end(), dl.vtx.begin(), dl.vtx.end());
        for (uint32_t i : dl.idx) draw_data_.idx.push_back(i + vbase);
        for (const DrawCmd& c : dl.cmds) {
            if (c.idx_count == 0) continue;
            DrawCmd n = c;
            n.idx_offset += ibase;
            auto& cmds = draw_data_.cmds;
            if (!cmds.empty() && cmds.back().clip == n.clip && cmds.back().idx_offset + cmds.back().idx_count == n.idx_offset)
                cmds.back().idx_count += n.idx_count;
            else
                cmds.push_back(n);
        }
    };
    for (Window* w : order) {
        append(w->bg);
        append(w->fg);
    }
    append(overlay_);
    return draw_data_;
}

// ---------------------------------------------------------------- windows

bool Context::begin(const char* title, const WindowOpts& o) {
    if (o.open && !*o.open) return false;
    ID id = hashStr(title, 0);
    auto& up = windows_[id];
    if (!up) {
        up = std::make_unique<Window>();
        up->id = id;
        up->title = std::string(visibleLabel(title));
        up->pos = o.pos;
        up->size = {o.width, 120};
        up->z = ++z_counter_;
    }
    Window& w = *up;
    if (popup_begin_) {
        popup_begin_ = false;
        w.popup = true;
        w.z = 1 << 28;  // always above the other windows
        if (popup_fresh_) {
            popup_fresh_ = false;
            w.pos = popup_pos_;
            w.user_w = w.user_h = 0;
            w.sc = {};
            w.size = {o.width, 120};
        }
        w.pos.x = std::clamp(w.pos.x, 0.f, std::max(0.f, io.display_size.x - w.size.x));
        w.pos.y = std::clamp(w.pos.y, 0.f, std::max(0.f, io.display_size.y - w.size.y));
    }
    w.last_frame = frame_;
    w.resizable = o.resizable;
    w.max_h = o.max_height;
    w.min_w = o.min_width;
    w.wstyle = style.resolve("window", cstr(o.cls), 0);
    w.tstyle = style.resolve("title", cstr(o.cls), 0);
    float lh = fonts.lineHeight(w.tstyle.font_size);
    w.title_h = w.tstyle.height > 0 ? w.tstyle.height : lh + 2 * w.tstyle.padding.y;
    w.has_title = o.title_bar;
    w.closable = o.title_bar && o.open != nullptr;
    w.collapsible = o.title_bar && o.collapsible;
    if (!w.has_title) w.title_h = 0;
    if (!w.collapsible) w.collapsed = false;
    const BoxStyle gs = style.resolve("grip", cstr(o.cls), 0);
    const BoxStyle sbs = style.resolve("scrollbar", cstr(o.cls), 0);
    const float min_h = w.title_h + 40.f;

    cur_ = &w;
    window_stack_.push_back(&w);
    id_stack_.push_back(id);

    // ---- interactions that use last frame's geometry (so their effect is visible this frame)
    // 0) title bar buttons: close (right) and collapse arrow (left)
    w.close_hot = w.arrow_hot = false;
    w.close_r = w.arrow_r = {};
    if (w.closable || w.collapsible) {
        const float cw = w.user_w > 0 ? w.user_w : o.width;
        const float btn = std::max(12.f, std::min(w.title_h * 0.5f, 22.f));
        const float mg = (w.title_h - btn) * 0.5f;
        if (w.closable) {
            w.close_r = {{w.pos.x + cw - mg - btn, w.pos.y + mg}, {w.pos.x + cw - mg, w.pos.y + mg + btn}};
            Interact in = behavior(hashStr("##close", id), w.close_r, false, false);
            w.close_hot = in.hovered || in.held;
            if (in.clicked) *o.open = false;
        }
        if (w.collapsible) {
            w.arrow_r = {{w.pos.x + mg, w.pos.y + mg}, {w.pos.x + mg + btn, w.pos.y + mg + btn}};
            Interact in = behavior(hashStr("##arrow", id), w.arrow_r, false, false);
            w.arrow_hot = in.hovered || in.held;
            if (in.clicked) w.collapsed = !w.collapsed;
        }
    }
    // 1) resize: bottom-right corner, right edge, bottom edge
    w.grip_hot = false;
    if (w.resizable && !w.collapsed) {
        Rect wr{w.pos, w.pos + w.size};
        const float g = gs.size;
        struct Zone { const char* tag; Rect r; bool sx, sy; Cursor c; } zones[3] = {
            {"##rc", {{wr.max.x - g, wr.max.y - g}, wr.max}, true, true, Cursor::ResizeNWSE},
            {"##re", {{wr.max.x - 4, wr.min.y + w.title_h}, {wr.max.x, wr.max.y - g}}, true, false, Cursor::ResizeEW},
            {"##rb", {{wr.min.x, wr.max.y - 4}, {wr.max.x - g, wr.max.y}}, false, true, Cursor::ResizeNS},
        };
        for (auto& z : zones) {
            Interact in = behavior(hashStr(z.tag, id), z.r, false, false);
            if (in.pressed) { w.rs_mouse = io.mouse_pos; w.rs_size = w.size; }
            if (in.hovered || in.held) { cursor_ = z.c; w.grip_hot = true; }
            if (in.held) {
                Vec2 d = io.mouse_pos - w.rs_mouse;
                if (z.sx) w.user_w = std::clamp(w.rs_size.x + d.x, w.min_w, std::max(w.min_w, io.display_size.x));
                if (z.sy) w.user_h = std::max(w.rs_size.y + d.y, min_h);
            }
        }
    }
    w.width = w.user_w > 0 ? w.user_w : o.width;
    w.size.x = w.width;

    // 2) scrollbars and wheel
    scrollBegin(w.sc, id, false);

    // 3) title bar drag
    if (o.movable && w.has_title) {
        Rect tr{{w.collapsible ? w.arrow_r.max.x : w.pos.x, w.pos.y},
                {w.closable ? w.close_r.min.x : w.pos.x + w.width, w.pos.y + w.title_h}};
        Interact in = behavior(hashStr("##title", id), tr, false, false);
        if (in.held) w.pos += mouse_delta_;
    }

    Rect all{{0, 0}, io.display_size};
    w.bg.reset(all, fonts.whiteUV());
    w.fg.reset(all, fonts.whiteUV());

    // Content is clipped to the window body. The bottom bound is the user's height or max_height;
    // an auto-sized window has no bound, so growing content never flickers for a frame.
    const float bar = sbs.size + sbs.padding.x + 4.f;
    float bw = w.wstyle.border_width;
    float bound = w.user_h > 0 ? w.user_h : (w.max_h > 0 ? w.max_h : 1e6f);
    float clipBottom = w.pos.y + bound - std::max(bw, std::min(w.wstyle.radius * 0.4f, 5.f)) - (w.sc.max_x > 0 ? bar : 0.f);
    w.content_clip = {{w.pos.x + bw, w.pos.y + w.title_h}, {w.pos.x + w.width - bw - (w.sc.max_y > 0 ? bar : 0.f), clipBottom}};
    w.fg.pushClip(w.content_clip);

    Layout& L = w.lay;
    L = Layout{};
    L.spacing = w.wstyle.spacing;
    L.content_min = {w.pos.x + w.wstyle.padding.x - w.sc.x, w.pos.y + w.title_h + w.wstyle.padding.y - w.sc.y};
    L.content_right = w.pos.x + w.width - w.wstyle.padding.x - (w.sc.max_y > 0 ? bar : 0.f);  // keep widgets off the scrollbar
    L.cursor_y = L.content_min.y;
    L.content_bottom = L.content_min.y;
    L.line_top = L.cursor_y;
    L.max_right = L.content_min.x;
    if (w.collapsed) {
        end();
        return false;
    }
    return true;
}

Scope Context::window(const char* title, const WindowOpts& o) { return scoped(begin(title, o), &Context::end); }

Scope::~Scope() {
    if (ctx_) (ctx_->*end_)();
}

void Context::end() {
    if (window_stack_.empty()) return;
    Window& w = *window_stack_.back();
    const BoxStyle gs = style.resolve("grip", "", 0);
    const BoxStyle sbs = style.resolve("scrollbar", "", 0);
    const float bar = sbs.size + sbs.padding.x + 4.f;
    const Layout& L = w.lay;

    // Extents of everything that was laid out, in unscrolled units.
    float content_h = (L.content_bottom - (w.pos.y + w.title_h - w.sc.y)) + w.wstyle.padding.y;
    float content_w = (L.max_right - (w.pos.x - w.sc.x)) + w.wstyle.padding.x;
    if (w.popup) w.auto_w = content_w;
    float h = w.title_h + content_h + (content_w > w.width + 0.5f ? bar : 0.f);
    if (w.max_h > 0) h = std::min(h, w.max_h);
    if (w.user_h > 0) h = w.user_h;
    h = std::max(h, w.title_h + w.wstyle.padding.y * 2);
    if (w.collapsed) h = w.title_h;
    w.size = {w.width, h};
    w.fg.popClip();

    Rect r{w.pos, w.pos + w.size};
    const BoxStyle& ws = w.wstyle;
    const BoxStyle& ts = w.tstyle;
    w.bg.addShadow(r, ws.radius, ws.shadow);
    w.bg.addRect(r, ws.background, ws.background2, ws.radius);

    Rect tr{w.pos, {w.pos.x + w.width, w.pos.y + w.title_h}};
    if (w.has_title) {
        if (ts.background.a > 0 || ts.background2.a > 0) {
            w.bg.pushClip(tr);
            w.bg.addRect({tr.min, {tr.max.x, tr.max.y + ws.radius + 2}}, ts.background, ts.background2, ws.radius);
            w.bg.popClip();
        }
        if (ts.border_width > 0 && !w.collapsed) {
            float bw = ws.border_width;
            w.bg.addRect({tr.min.x + bw, tr.max.y - ts.border_width, tr.max.x - bw, tr.max.y}, ts.border, 0);
        }
        float lh = fonts.lineHeight(ts.font_size);
        float tx = w.pos.x + (w.collapsible ? w.arrow_r.max.x - w.pos.x + 6.f : ts.padding.x);
        w.bg.addText(fonts, ts.font_size, {tx, w.pos.y + (w.title_h - lh) * 0.5f}, ts.color, w.title);
    }
    w.bg.addBorder(r, ws.radius, ws.border_width, ws.border);

    // title bar buttons use the colors of the `grip` rule
    if (w.collapsible) {
        BoxStyle g = animStyle(hashStr("##arrow", w.id), "grip", "", w.arrow_hot ? (uint32_t)StateHover : 0u);
        Vec2 c = w.arrow_r.center();
        if (w.collapsed) {
            Vec2 p[3] = {{c.x - 2.5f, c.y - 4.5f}, {c.x + 3.f, c.y}, {c.x - 2.5f, c.y + 4.5f}};
            w.fg.addConvexPoly(p, 3, g.mark);
        } else {
            Vec2 p[3] = {{c.x - 4.5f, c.y - 2.5f}, {c.x + 4.5f, c.y - 2.5f}, {c.x, c.y + 3.f}};
            w.fg.addConvexPoly(p, 3, g.mark);
        }
    }
    if (w.closable) {
        BoxStyle g = animStyle(hashStr("##close", w.id), "grip", "", w.close_hot ? (uint32_t)StateHover : 0u);
        Vec2 c = w.close_r.center();
        const float d = w.close_r.width() * 0.25f;
        w.fg.addLine({c.x - d, c.y - d}, {c.x + d, c.y + d}, 1.6f, g.mark);
        w.fg.addLine({c.x - d, c.y + d}, {c.x + d, c.y - d}, 1.6f, g.mark);
    }

    // scrollbars, drawn above the content
    Rect body{{w.pos.x, w.pos.y + w.title_h}, {w.pos.x + w.width, w.pos.y + h}};
    float inset = w.resizable && !w.collapsed ? gs.size - 2.f : 0.f;  // leave the corner to the resize grip
    if (w.collapsed) {
        w.sc.max_x = w.sc.max_y = 0;
        w.sc.hit_v = w.sc.hit_h = {};
    } else {
        scrollEnd(w.sc, w.id, w.fg, body, {content_w, content_h}, sbs, inset, inset);
        registerWheelRegion(w.id, body, w.sc);
    }

    // resize grip: six dots in the bottom-right corner
    if (w.resizable && !w.collapsed) {
        ID gid = hashStr("##rc", w.id);
        BoxStyle g = animStyle(gid, "grip", "", w.grip_hot ? (uint32_t)StateHover : 0u);
        const float cx = r.max.x - 5.f, cy = r.max.y - 5.f;
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col <= row; ++col) {
                float x = cx - col * 4.f, y = cy - (row - col) * 4.f;
                w.fg.addRect({x - 0.9f, y - 0.9f, x + 0.9f, y + 0.9f}, g.mark, 0.9f);
            }
    }

    window_stack_.pop_back();
    cur_ = window_stack_.empty() ? nullptr : window_stack_.back();
    if (!id_stack_.empty()) id_stack_.pop_back();
}

// ---------------------------------------------------------------- layout

Rect Context::allocate(Vec2 size) {
    Window& w = win();
    Layout& L = w.lay;
    Vec2 pos;
    if (L.same_line && L.has_item) {
        pos = {L.prev_right + L.same_spacing, L.line_top};
        L.line_h = std::max(L.line_h, size.y);
    } else {
        pos = {L.content_min.x, L.cursor_y};
        L.line_top = pos.y;
        L.line_h = size.y;
    }
    L.same_line = false;
    L.has_item = true;
    Rect r{pos, pos + size};
    L.prev_right = r.max.x;
    L.max_right = std::max(L.max_right, r.max.x);
    L.cursor_y = L.line_top + L.line_h + L.spacing;
    L.content_bottom = std::max(L.content_bottom, L.line_top + L.line_h);
    last_rect_ = r;
    return r;
}

float Context::availableWidth() const {
    const Layout& L = cur_->lay;
    float left = (L.same_line && L.has_item) ? L.prev_right + L.same_spacing : L.content_min.x;
    return std::max(L.content_right - left, 0.f);
}

float Context::resolveWidth(float requested, float automatic) const {
    if (requested > 0) return requested;
    if (requested < 0) return availableWidth();
    return automatic;
}

void Context::sameLine(float spacing) {
    Layout& L = win().lay;
    if (!L.has_item) return;
    L.same_line = true;
    L.same_spacing = spacing < 0 ? L.spacing : spacing;
}

void Context::space(float px) { win().lay.cursor_y += px; }

// ---------------------------------------------------------------- interaction & style

Context::Interact Context::behavior(ID id, const Rect& r, bool disabled, bool clip) {
    Window& w = win();
    Interact o;
    if (disabled) {
        if (active_id_ == id) active_id_ = 0;
        return o;
    }
    bool hov = hovered_window_ == w.id && r.contains(io.mouse_pos) && (active_id_ == 0 || active_id_ == id);
    if (clip && !w.content_clip.contains(io.mouse_pos)) hov = false;  // scrolled out of view
    o.hovered = hov;
    if (hov && mouse_pressed_ && active_id_ == 0) {
        active_id_ = id;
        o.pressed = true;
    }
    if (active_id_ == id) {
        o.held = true;
        if (!io.mouse_down[0]) {
            if (hov) o.clicked = true;
            active_id_ = 0;
            o.held = false;
        }
    }
    return o;
}

BoxStyle Context::baseStyle(const char* widget, const char* cls, bool disabled) const {
    return style.resolve(widget, cstr(cls), disabled ? (uint32_t)StateDisabled : 0u);
}

BoxStyle Context::animStyle(ID id, const char* widget, const char* cls, uint32_t states) {
    BoxStyle target = style.resolve(widget, cstr(cls), states);
    WidgetState& st = stateOf(id);
    if (!st.init) {
        st.cur = target;
        st.init = true;
    } else {
        float t = target.transition <= 1e-4f ? 1.f : 1.f - std::exp(-io.dt * 3.f / target.transition);
        st.cur = lerp(st.cur, target, t);
    }
    return st.cur;
}

void Context::drawBox(DrawList& dl, Rect r, const BoxStyle& s, bool shadow) {
    if (shadow) dl.addShadow(r, s.radius, s.shadow);
    dl.addRect(r, s.background, s.background2, s.radius);
    if (s.border_width > 0) dl.addBorder(r, s.radius, s.border_width, s.border);
}

void Context::drawTextCentered(DrawList& dl, Rect r, const BoxStyle& s, std::string_view text) {
    Vec2 ts = fonts.measure(text, s.font_size);
    dl.addText(fonts, s.font_size, {r.center().x - ts.x * 0.5f, r.center().y - ts.y * 0.5f}, s.color, text);
}

}  // namespace cx::gui
