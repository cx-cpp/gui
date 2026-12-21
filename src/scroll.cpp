// Scrolling shared by windows, child regions and multi-line text fields; child regions;
// selectable rows and list boxes.
#include <algorithm>
#include <cmath>

#include "internal.h"

namespace cx::gui {

// ---------------------------------------------------------------- scroll engine

// Called at the start of a scrollable region, before its content is laid out. Uses the scrollbar
// geometry remembered from last frame so dragging takes effect in the same frame.
void Context::scrollBegin(ScrollState& s, ID id, bool clip) {
    s.hover_v = s.held_v = s.hover_h = s.held_h = false;

    if (s.max_y > 0 && s.hit_v.width() > 0) {
        Interact in = behavior(hashStr("##vsb", id), s.hit_v, false, clip);
        float range = std::max(s.v_track - s.v_thumb, 1.f);
        float thumb = s.v_start + range * (s.y / s.max_y);
        if (in.pressed) {
            bool onThumb = io.mouse_pos.y >= thumb && io.mouse_pos.y <= thumb + s.v_thumb;
            s.drag_off = onThumb ? io.mouse_pos.y - thumb : s.v_thumb * 0.5f;  // track click: centre the thumb there
        }
        if (in.held) {
            float t = std::clamp((io.mouse_pos.y - s.drag_off - s.v_start) / range, 0.f, 1.f);
            s.y = s.ty = t * s.max_y;
        }
        s.hover_v = in.hovered;
        s.held_v = in.held;
    }
    if (s.max_x > 0 && s.hit_h.height() > 0) {
        Interact in = behavior(hashStr("##hsb", id), s.hit_h, false, clip);
        float range = std::max(s.h_track - s.h_thumb, 1.f);
        float thumb = s.h_start + range * (s.x / s.max_x);
        if (in.pressed) {
            bool onThumb = io.mouse_pos.x >= thumb && io.mouse_pos.x <= thumb + s.h_thumb;
            s.drag_off = onThumb ? io.mouse_pos.x - thumb : s.h_thumb * 0.5f;
        }
        if (in.held) {
            float t = std::clamp((io.mouse_pos.x - s.drag_off - s.h_start) / range, 0.f, 1.f);
            s.x = s.tx = t * s.max_x;
        }
        s.hover_h = in.hovered;
        s.held_h = in.held;
    }

    if (wheel_target_ == id) {
        float dx, dy;
        wheelDelta(io, frame_wheel_x_, frame_wheel_, s.max_x, s.max_y, dx, dy);
        if (s.max_y > 0) s.ty += dy * kWheelStep;
        if (s.max_x > 0) s.tx += dx * kWheelStep;
    }
    s.ty = std::clamp(s.ty, 0.f, s.max_y);
    s.tx = std::clamp(s.tx, 0.f, s.max_x);
    float k = 1.f - std::exp(-io.dt * 18.f);
    if (!s.held_v) {
        s.y += (s.ty - s.y) * k;
        if (std::fabs(s.ty - s.y) < 0.4f) s.y = s.ty;
    }
    if (!s.held_h) {
        s.x += (s.tx - s.x) * k;
        if (std::fabs(s.tx - s.x) < 0.4f) s.x = s.tx;
    }
    s.y = std::clamp(s.y, 0.f, s.max_y);
    s.x = std::clamp(s.x, 0.f, s.max_x);
}

// Called after the content of a scrollable region was laid out. `view` is the region's visible
// rectangle, `content` the full size of what was laid out (unscrolled). Computes the scroll limits
// and draws the scrollbars. inset_x/inset_y keep the bars' ends clear of a corner (resize grip).
void Context::scrollEnd(ScrollState& s, ID id, DrawList& dl, const Rect& view, Vec2 content, const BoxStyle& sb,
                        float inset_x, float inset_y) {
    const float bar = sb.size + sb.padding.x + 4.f;
    float vw = view.width(), vh = view.height();
    bool need_v = content.y > vh + 0.5f, need_h = content.x > vw + 0.5f;
    if (need_h && !need_v) need_v = content.y > vh - bar + 0.5f;
    if (need_v && !need_h) need_h = content.x > vw - bar + 0.5f;
    float evw = vw - (need_v ? bar : 0.f), evh = vh - (need_h ? bar : 0.f);
    s.max_y = need_v ? std::max(0.f, content.y - evh) : 0.f;
    s.max_x = need_h ? std::max(0.f, content.x - evw) : 0.f;
    s.hit_v = s.hit_h = {};

    if (s.max_y > 0) {
        BoxStyle b = animStyle(hashStr("##vsb", id), "scrollbar", "", (s.hover_v ? (uint32_t)StateHover : 0u) | (s.held_v ? (uint32_t)StateActive : 0u));
        float x1 = view.max.x - sb.padding.x, x0 = x1 - sb.size;
        float y0 = view.min.y + sb.padding.y;
        float y1 = view.max.y - sb.padding.y - (need_h ? bar : 0.f) - inset_y;
        float track = std::max(y1 - y0, 1.f);
        float thumb = std::clamp(track * evh / content.y, std::min(28.f, track), track);
        float ty = y0 + (track - thumb) * (s.y / s.max_y);
        dl.addRect({x0, y0, x1, y1}, b.background, b.radius);
        dl.addRect({x0, ty, x1, ty + thumb}, b.accent, b.radius);
        s.hit_v = {{x0 - 6.f, y0}, {x1 + 2.f, y1}};
        s.v_start = y0;
        s.v_track = track;
        s.v_thumb = thumb;
    }
    if (s.max_x > 0) {
        BoxStyle b = animStyle(hashStr("##hsb", id), "scrollbar", "", (s.hover_h ? (uint32_t)StateHover : 0u) | (s.held_h ? (uint32_t)StateActive : 0u));
        float y1 = view.max.y - sb.padding.x, y0 = y1 - sb.size;
        float x0 = view.min.x + sb.padding.y;
        float x1 = view.max.x - sb.padding.y - (need_v ? bar : 0.f) - inset_x;
        float track = std::max(x1 - x0, 1.f);
        float thumb = std::clamp(track * evw / content.x, std::min(28.f, track), track);
        float tx = x0 + (track - thumb) * (s.x / s.max_x);
        dl.addRect({x0, y0, x1, y1}, b.background, b.radius);
        dl.addRect({tx, y0, tx + thumb, y1}, b.accent, b.radius);
        s.hit_h = {{x0, y0 - 6.f}, {x1, y1 + 2.f}};
        s.h_start = x0;
        s.h_track = track;
        s.h_thumb = thumb;
    }
}

void Context::registerWheelRegion(ID id, const Rect& visible, const ScrollState& s) {
    if (s.max_x <= 0 && s.max_y <= 0) return;
    wheel_cur_.push_back({id, cur_->id, visible, s.tx, s.ty, s.max_x, s.max_y});
}

// ---------------------------------------------------------------- child regions

bool Context::beginChild(const char* id, Vec2 size, const Opts& o) { return beginChildEx(id, size, "child", o, false); }

Scope Context::child(const char* id, Vec2 size, const Opts& o) { return scoped(beginChild(id, size, o), &Context::endChild); }

bool Context::beginChildEx(const char* label, Vec2 size, const char* widget, const Opts& o, bool focusable) {
    Window& w = win();
    ID id = makeId(label);
    float width = size.x > 0 ? size.x : availableWidth();
    float height = size.y > 0 ? size.y : 160.f;
    Rect r = allocate({width, height});

    auto& cp = children_[id];
    if (!cp) cp = std::make_unique<ChildState>();
    cp->last_frame = frame_;
    ScrollState& sc = cp->sc;

    ChildFrame f;
    f.id = id;
    f.cs = cp.get();
    f.saved_lay = w.lay;
    f.saved_clip = w.content_clip;
    f.rect = r;
    f.focusable = focusable;

    scrollBegin(sc, id, true);  // bars + wheel, hit-tested against the parent's visible area

    uint32_t st = (focusable && focus_id_ == id ? (uint32_t)StateFocus : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    f.style = animStyle(id, widget, o.cls, st);
    f.sbs = style.resolve("scrollbar", cstr(o.cls), 0);
    drawBox(w.fg, r, f.style);
    f.view = r.shrink(f.style.border_width);

    const float bar = f.sbs.size + f.sbs.padding.x + 4.f;
    Rect clipv = f.view;
    clipv.max.x -= sc.max_y > 0 ? bar : 0.f;
    clipv.max.y -= sc.max_x > 0 ? bar : 0.f;
    w.fg.pushClip(clipv);
    w.content_clip = w.content_clip.intersect(clipv);

    Layout& L = w.lay;
    L = Layout{};
    L.spacing = f.style.spacing;
    L.content_min = {f.view.min.x + f.style.padding.x - sc.x, f.view.min.y + f.style.padding.y - sc.y};
    L.content_right = f.view.max.x - f.style.padding.x - (sc.max_y > 0 ? bar : 0.f);
    L.cursor_y = L.content_min.y;
    L.content_bottom = L.content_min.y;
    L.line_top = L.cursor_y;
    L.max_right = L.content_min.x;

    child_stack_.push_back(std::move(f));
    id_stack_.push_back(id);
    return true;
}

void Context::endChild() {
    if (child_stack_.empty()) return;
    Window& w = win();
    ChildFrame f = std::move(child_stack_.back());
    child_stack_.pop_back();
    if (!id_stack_.empty()) id_stack_.pop_back();

    ScrollState& sc = f.cs->sc;
    const Layout& L = w.lay;
    float content_h = (L.content_bottom - (f.view.min.y - sc.y)) + f.style.padding.y;
    float content_w = (L.max_right - (f.view.min.x - sc.x)) + f.style.padding.x;
    w.fg.popClip();
    scrollEnd(sc, f.id, w.fg, f.view, {content_w, content_h}, f.sbs, 0.f, 0.f);
    registerWheelRegion(f.id, f.view.intersect(f.saved_clip), sc);

    w.lay = f.saved_lay;
    w.content_clip = f.saved_clip;
    last_rect_ = f.rect;
}

// ---------------------------------------------------------------- selectable rows and list box

bool Context::selectable(const char* label, bool selected, const Opts& o) {
    Window& w = win();
    ID id = makeId(label);
    std::string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("item", o.cls, o.disabled);
    Vec2 ts = fonts.measure(vis, base.font_size);
    float h = o.height > 0 ? o.height : (base.height > 0 ? base.height : ts.y + 2 * base.padding.y);
    // Fills the row, but never narrower than its text, so long rows extend the scrollable width.
    float wd = o.width > 0 ? o.width : std::max(availableWidth(), ts.x + 2 * base.padding.x);
    Rect r = allocate({wd, h});
    Interact in = behavior(id, r, o.disabled);
    if (in.pressed && !child_stack_.empty() && child_stack_.back().focusable) focus_id_ = child_stack_.back().id;
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (in.held ? (uint32_t)StateActive : 0u) |
                  (o.disabled ? (uint32_t)StateDisabled : 0u) | (selected ? (uint32_t)StateChecked : 0u);
    BoxStyle s = animStyle(id, "item", o.cls, st);
    drawBox(w.fg, r, s, false);
    w.fg.addText(fonts, s.font_size, {r.min.x + base.padding.x, r.min.y + (h - ts.y) * 0.5f}, s.color, vis);
    return in.clicked;
}

bool Context::listBox(const char* id, int& selected, const std::vector<std::string>& items, const Opts& o) {
    BoxStyle list = baseStyle("list", o.cls, false);
    BoxStyle item = baseStyle("item", o.cls, false);
    float rowH = item.height > 0 ? item.height : fonts.lineHeight(item.font_size) + 2 * item.padding.y;
    float height = o.height > 0 ? o.height : 6.f * rowH + 5.f * list.spacing + 2 * list.padding.y + 2 * list.border_width;
    float width = o.width > 0 ? o.width : availableWidth();
    const int n = (int)items.size();
    bool changed = false;
    bool scroll_to = false;

    // Keyboard: only while this list has focus (a click on a row gives it focus).
    ID cid = makeId(id);
    if (focus_id_ == cid && n > 0) {
        int delta = frame_keys_[(int)Key::Down] - frame_keys_[(int)Key::Up];
        int ns = selected;
        if (delta != 0) ns = selected < 0 ? 0 : std::clamp(selected + delta, 0, n - 1);
        if (frame_keys_[(int)Key::Home]) ns = 0;
        if (frame_keys_[(int)Key::End]) ns = n - 1;
        if (ns != selected) {
            selected = ns;
            changed = scroll_to = true;
        }
    }

    beginChildEx(id, {width, height}, "list", o, true);
    float maxW = 0;
    for (auto& it : items) maxW = std::max(maxW, fonts.measure(it, item.font_size).x);
    float rowW = maxW + 2 * item.padding.x;
    for (int i = 0; i < n; ++i) {
        pushId(i);
        if (selectable(items[i].c_str(), i == selected, {.cls = o.cls, .width = std::max(rowW, availableWidth())})) {
            if (selected != i) changed = true;
            selected = i;
        }
        if (scroll_to && i == selected) {  // keep the keyboard selection visible
            ChildFrame& f = child_stack_.back();
            ScrollState& sc = f.cs->sc;
            const float bar = f.sbs.size + f.sbs.padding.x + 4.f;
            float top = f.view.min.y + f.style.padding.y;
            float bottom = f.view.max.y - f.style.padding.y - (sc.max_x > 0 ? bar : 0.f);
            if (last_rect_.min.y < top) sc.ty = sc.y + (last_rect_.min.y - top);
            else if (last_rect_.max.y > bottom) sc.ty = sc.y + (last_rect_.max.y - bottom);
        }
        popId();
    }
    endChild();
    return changed;
}

}  // namespace cx::gui
