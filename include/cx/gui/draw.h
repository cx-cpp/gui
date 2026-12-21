#pragma once
#include <string_view>
#include <vector>

#include "font.h"
#include "types.h"

namespace cx::gui {

// Everything the UI produces is plain triangles with per-vertex colour and one shared
// A8 atlas texture. Any renderer that can draw indexed triangles can display it.
struct DrawVert {
    Vec2 pos;
    Vec2 uv;
    uint32_t col;  // RGBA8, r in the lowest byte
};

struct DrawCmd {
    Rect clip;
    uint32_t idx_offset = 0;
    uint32_t idx_count = 0;
};

struct DrawData {
    std::vector<DrawVert> vtx;
    std::vector<uint32_t> idx;
    std::vector<DrawCmd> cmds;
    Vec2 display_size;
    void clear() { vtx.clear(); idx.clear(); cmds.clear(); }
};

class DrawList {
public:
    void reset(Rect clip, Vec2 whiteUV);

    void pushClip(Rect r);  // intersected with the current clip
    void popClip();

    // Anti-aliased rounded rectangle, vertical gradient from `top` to `bottom`.
    void addRect(Rect r, Color top, Color bottom, float radius);
    void addRect(Rect r, Color c, float radius) { addRect(r, c, c, radius); }
    // Border drawn inside `r`.
    void addBorder(Rect r, float radius, float width, Color c);
    // Soft box shadow for a box of rect `r` and corner radius `radius`.
    void addShadow(Rect r, float radius, const Shadow& s);
    // Axis-aligned rectangle with a colour at each corner (not anti-aliased).
    void addColorQuad(Rect r, Color top_left, Color top_right, Color bottom_right, Color bottom_left);
    void addLine(Vec2 a, Vec2 b, float thickness, Color c);
    void addPolyline(const Vec2* pts, int n, float thickness, Color c);
    void addConvexPoly(const Vec2* pts, int n, Color c);  // anti-aliased
    void addText(FontAtlas& font, float size, Vec2 pos, Color c, std::string_view text);

    std::vector<DrawVert> vtx;
    std::vector<uint32_t> idx;
    std::vector<DrawCmd> cmds;

private:
    struct Ring;
    void ensureCmd();
    void tri(uint32_t a, uint32_t b, uint32_t c);
    uint32_t vert(Vec2 p, Color c);
    void emitRings(const std::vector<Ring>& rings, int segs, Rect gradRect, Color top, Color bottom);

    std::vector<Rect> clip_stack_;
    Vec2 white_uv_;
};

}  // namespace cx::gui
