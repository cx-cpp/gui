#pragma once
// Private definitions shared by the Context implementation files.
#include "cx/gui/context.h"

namespace cx::gui {

inline ID hashStr(std::string_view s, ID seed) {
    uint32_t h = seed ? seed : 2166136261u;
    for (unsigned char c : s) {
        h ^= c;
        h *= 16777619u;
    }
    return h ? h : 1u;
}

inline std::string_view visibleLabel(std::string_view s) {
    auto p = s.find("##");
    return p == std::string_view::npos ? s : s.substr(0, p);
}

inline const char* cstr(const char* s) { return s ? s : ""; }

constexpr float kWheelStep = 48.f;  // pixels per wheel notch

// Wheel input -> desired scroll offset change (in notches) for a region with the given limits.
// Shift+wheel scrolls sideways, and so does the plain wheel over a region that only scrolls sideways.
inline void wheelDelta(const IO& io, float wx, float wy, float max_x, float max_y, float& dx, float& dy) {
    dx = wx;
    dy = -wy;
    if (wx == 0.f && (io.shift || (max_y <= 0 && max_x > 0))) {
        dx = -wy;
        dy = 0.f;
    }
}

// Where the next widget goes. Child regions save and restore this.
struct Layout {
    Vec2 content_min{0, 0};  // top-left of the content, already shifted by the scroll offset
    float content_right = 0;
    float cursor_y = 0;
    float line_top = 0, line_h = 0, prev_right = 0, same_spacing = 0;
    float content_bottom = 0;
    float max_right = 0;  // furthest right edge of any item: the horizontal scroll extent
    float spacing = 6;
    bool same_line = false;
    bool has_item = false;
};

struct ScrollState {
    float x = 0, y = 0;    // current offset
    float tx = 0, ty = 0;  // target offset (scrolling is animated)
    float max_x = 0, max_y = 0;
    // Scrollbar geometry from the previous frame, used for this frame's interaction.
    Rect hit_v, hit_h;
    float v_start = 0, v_track = 0, v_thumb = 0;
    float h_start = 0, h_track = 0, h_thumb = 0;
    float drag_off = 0;
    bool hover_v = false, held_v = false, hover_h = false, held_h = false;
};

struct Context::WheelRegion {
    ID id, window;
    Rect rect;
    float tx, ty, max_x, max_y;
};

struct Context::Window {
    ID id = 0;
    std::string title;
    Vec2 pos{0, 0};
    Vec2 size{0, 0};
    float width = 0;
    int z = 0;
    uint64_t last_frame = 0;
    DrawList bg, fg;
    BoxStyle wstyle, tstyle;
    float title_h = 0;
    // resize
    float user_w = 0, user_h = 0;  // set once the user resized; 0 = automatic
    float max_h = 0, min_w = 160;
    bool resizable = true;
    Vec2 rs_mouse{0, 0}, rs_size{0, 0};
    bool grip_hot = false;
    // title bar
    bool has_title = true, closable = false, collapsible = false, collapsed = false;
    bool close_hot = false, arrow_hot = false;
    Rect close_r, arrow_r;
    // popups
    bool popup = false;
    float auto_w = 0;  // the width the content needed last frame
    // scroll
    ScrollState sc;
    Rect content_clip;
    Layout lay;
};

// One undoable text edit: `removed` was replaced by `inserted` at byte `pos`.
struct EditRec {
    size_t pos = 0;
    std::string removed, inserted;
    size_t caret_before = 0, anchor_before = 0, caret_after = 0, anchor_after = 0;
    int kind = 0;  // 0 other (never merged), 1 typing, 2 backspace, 3 delete: runs of the same kind merge into one step
    double time = 0;
};

struct Context::WidgetState {
    BoxStyle cur;
    bool init = false;
    uint64_t last_frame = 0;
    // text editing
    size_t caret = 0, anchor = 0;  // byte offsets; selection is [min, max)
    float pref_x = -1;             // remembered column for Up/Down
    bool selecting = false;
    double last_click_time = -10;
    Vec2 last_click_pos{0, 0};
    int click_count = 0;
    float blink = 0;
    // The caret sits at the end of a wrapped line (not at the start of the next one) while caret == eol_pos.
    size_t eol_pos = (size_t)-1;
    std::vector<EditRec> undo, redo;
    bool merge_ok = false;  // the next edit may extend the last undo step
    ScrollState sc;  // multi-line fields scroll like child regions; single-line only uses sc.x
    float hue = 0;   // colour picker: kept while the saturation or the value is 0
};

struct Context::ChildState {
    ScrollState sc;
    uint64_t last_frame = 0;
};

struct Context::ChildFrame {
    ID id = 0;
    ChildState* cs = nullptr;
    Layout saved_lay;
    Rect saved_clip;
    Rect rect, view;
    BoxStyle style, sbs;
    bool focusable = false;
};

}  // namespace cx::gui
