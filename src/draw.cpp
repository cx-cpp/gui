#include "cx/gui/draw.h"

#include <cmath>

namespace cx::gui {

namespace {

constexpr float kHalfPi = 1.57079632679f;

struct PathPt {
    Vec2 p, n;  // position and outward normal
};

// Quarter-circle segment count for a corner of radius r (0.15px tolerance).
int segmentsFor(float r) {
    if (r <= 0.75f) return 1;
    float a = std::acos(std::max(1.f - 0.15f / r, -1.f));
    return std::clamp((int)std::ceil(kHalfPi / std::max(2.f * a, 1e-3f)), 2, 16);
}

// Closed clockwise (on screen) outline of a rounded rect with analytic outward normals.
// Always emits 4*(n+1) points so rings with different radii line up index by index.
void makePath(std::vector<PathPt>& out, Rect r, float radius, int n) {
    out.clear();
    float w = std::max(r.width(), 0.f), h = std::max(r.height(), 0.f);
    radius = std::clamp(radius, 0.f, 0.5f * std::min(w, h));
    struct Corner { Vec2 c; float a0; } corners[4] = {
        {{r.min.x + radius, r.min.y + radius}, 2 * kHalfPi},
        {{r.max.x - radius, r.min.y + radius}, 3 * kHalfPi},
        {{r.max.x - radius, r.max.y - radius}, 0.f},
        {{r.min.x + radius, r.max.y - radius}, kHalfPi},
    };
    for (auto& c : corners)
        for (int i = 0; i <= n; ++i) {
            float a = c.a0 + kHalfPi * (float)i / (float)n;
            Vec2 nrm{std::cos(a), std::sin(a)};
            out.push_back({c.c + nrm * radius, nrm});
        }
}

Rect safeRect(Rect r) {
    if (r.max.x < r.min.x) r.min.x = r.max.x = (r.min.x + r.max.x) * 0.5f;
    if (r.max.y < r.min.y) r.min.y = r.max.y = (r.min.y + r.max.y) * 0.5f;
    return r;
}

float smoothstep(float a, float b, float x) {
    float t = std::clamp((x - a) / (b - a), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

}  // namespace

struct DrawList::Ring {
    Rect rect;
    float radius;
    float alpha;  // multiplies the colour's alpha
};

void DrawList::reset(Rect clip, Vec2 whiteUV) {
    vtx.clear();
    idx.clear();
    cmds.clear();
    clip_stack_.assign(1, clip);
    cmds.push_back({clip, 0, 0});
    white_uv_ = whiteUV;
}

void DrawList::pushClip(Rect r) { clip_stack_.push_back(clip_stack_.back().intersect(r)); }
void DrawList::popClip() {
    if (clip_stack_.size() > 1) clip_stack_.pop_back();
}

void DrawList::ensureCmd() {
    const Rect& c = clip_stack_.back();
    DrawCmd& last = cmds.back();
    if (last.clip == c) return;
    if (last.idx_count == 0) {
        last.clip = c;
        last.idx_offset = (uint32_t)idx.size();
        return;
    }
    cmds.push_back({c, (uint32_t)idx.size(), 0});
}

void DrawList::tri(uint32_t a, uint32_t b, uint32_t c) {
    idx.push_back(a);
    idx.push_back(b);
    idx.push_back(c);
    cmds.back().idx_count += 3;
}

uint32_t DrawList::vert(Vec2 p, Color c) {
    vtx.push_back({p, white_uv_, c.pack()});
    return (uint32_t)vtx.size() - 1;
}

// Fan-fills rings[0] and connects consecutive rings with quad strips.
void DrawList::emitRings(const std::vector<Ring>& rings, int segs, Rect gradRect, Color top, Color bottom) {
    ensureCmd();
    std::vector<PathPt> path;
    float gh = std::max(gradRect.height(), 1e-3f);
    auto colorAt = [&](float y, float alpha) {
        float t = std::clamp((y - gradRect.min.y) / gh, 0.f, 1.f);
        Color c = lerp(top, bottom, t);
        c.a *= alpha;
        return c;
    };
    uint32_t centerIdx = (uint32_t)vtx.size();
    Vec2 ctr = rings[0].rect.center();
    vert(ctr, colorAt(ctr.y, rings[0].alpha));
    uint32_t prevBase = 0;
    int P = 0;
    for (size_t k = 0; k < rings.size(); ++k) {
        makePath(path, rings[k].rect, rings[k].radius, segs);
        P = (int)path.size();
        uint32_t base = (uint32_t)vtx.size();
        for (auto& pt : path) vert(pt.p, colorAt(pt.p.y, rings[k].alpha));
        if (k == 0) {
            for (int i = 0; i < P; ++i) tri(centerIdx, base + i, base + (i + 1) % P);
        } else {
            for (int i = 0; i < P; ++i) {
                int j = (i + 1) % P;
                tri(prevBase + i, prevBase + j, base + j);
                tri(prevBase + i, base + j, base + i);
            }
        }
        prevBase = base;
    }
}

void DrawList::addRect(Rect r, Color top, Color bottom, float radius) {
    if (r.width() <= 0 || r.height() <= 0 || (top.a <= 0 && bottom.a <= 0)) return;
    radius = std::clamp(radius, 0.f, 0.5f * std::min(r.width(), r.height()));
    float f = std::min(0.5f, 0.5f * std::min(r.width(), r.height()));
    std::vector<Ring> rings = {
        {r.shrink(f), std::max(radius - f, 0.f), 1.f},
        {r.expand(f), radius + f, 0.f},
    };
    emitRings(rings, segmentsFor(radius + f), r, top, bottom);
}

void DrawList::addColorQuad(Rect r, Color tl, Color tr, Color br, Color bl) {
    if (r.width() <= 0 || r.height() <= 0) return;
    ensureCmd();
    uint32_t a = vert(r.min, tl), b = vert({r.max.x, r.min.y}, tr), c = vert(r.max, br), d = vert({r.min.x, r.max.y}, bl);
    tri(a, b, c);
    tri(a, c, d);
}

void DrawList::addBorder(Rect r, float radius, float width, Color c) {
    if (width <= 0 || c.a <= 0 || r.width() <= 0 || r.height() <= 0) return;
    if (width < 1.f) { c.a *= width; width = 1.f; }
    width = std::min(width, 0.5f * std::min(r.width(), r.height()));
    radius = std::clamp(radius, 0.f, 0.5f * std::min(r.width(), r.height()));
    const float f = 0.5f;
    auto R = [&](float inset, float alpha) {
        return Ring{safeRect(r.shrink(inset)), std::max(radius - inset, 0.f), alpha};
    };
    // outer fringe, outer edge, inner edge, inner fringe
    std::vector<Ring> rings = {R(-f, 0.f), R(f, 1.f), R(std::max(width - f, f), 1.f), R(width + f, 0.f)};
    // emitRings fan-fills ring 0; for a border we only want the strips, so build manually.
    ensureCmd();
    std::vector<PathPt> path;
    int segs = segmentsFor(radius + f);
    uint32_t prevBase = 0;
    for (size_t k = 0; k < rings.size(); ++k) {
        makePath(path, rings[k].rect, rings[k].radius, segs);
        int P = (int)path.size();
        uint32_t base = (uint32_t)vtx.size();
        Color col = c;
        col.a *= rings[k].alpha;
        for (auto& pt : path) vert(pt.p, col);
        if (k > 0)
            for (int i = 0; i < P; ++i) {
                int j = (i + 1) % P;
                tri(prevBase + i, prevBase + j, base + j);
                tri(prevBase + i, base + j, base + i);
            }
        prevBase = base;
    }
}

void DrawList::addShadow(Rect r, float radius, const Shadow& s) {
    if (s.color.a <= 0) return;
    Rect box = r.translated(s.offset).expand(s.spread);
    float rad = std::max(radius + s.spread, 0.f);
    if (s.blur <= 0.01f) {
        addRect(box, s.color, rad);
        return;
    }
    const int K = 10;
    float B = s.blur;
    std::vector<Ring> rings;
    for (int k = 0; k <= K; ++k) {
        float d = -B + 2.f * B * (float)k / (float)K;
        float a = 1.f - smoothstep(-B, B, d);
        rings.push_back({safeRect(box.expand(d)), std::max(rad + d, 0.f), a});
    }
    emitRings(rings, segmentsFor(rad + B), box, s.color, s.color);
}

void DrawList::addConvexPoly(const Vec2* pts, int n, Color c) {
    if (n < 3 || c.a <= 0) return;
    ensureCmd();
    float area = 0;
    for (int i = 0; i < n; ++i) {
        Vec2 a = pts[i], b = pts[(i + 1) % n];
        area += a.x * b.y - b.x * a.y;
    }
    float sgn = area >= 0 ? 1.f : -1.f;  // positive area == clockwise on screen (y down)
    std::vector<Vec2> nrm(n);
    for (int i = 0; i < n; ++i) {
        Vec2 d = normalize(pts[(i + 1) % n] - pts[i]);
        nrm[i] = Vec2(d.y, -d.x) * sgn;
    }
    uint32_t base = (uint32_t)vtx.size();
    Color clear = c.withAlpha(0);
    for (int i = 0; i < n; ++i) {
        Vec2 m = nrm[(i + n - 1) % n] + nrm[i];
        float l2 = dot(m, m);
        Vec2 off = l2 > 1e-6f ? m * (1.f / l2) : Vec2(0, 0);
        if (length(off) > 1.f) off = normalize(off);
        vert(pts[i] - off, c);
        vert(pts[i] + off, clear);
    }
    for (int i = 2; i < n; ++i) tri(base, base + 2 * (i - 1), base + 2 * i);
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        tri(base + 2 * i, base + 2 * j, base + 2 * j + 1);
        tri(base + 2 * i, base + 2 * j + 1, base + 2 * i + 1);
    }
}

void DrawList::addLine(Vec2 a, Vec2 b, float thickness, Color c) {
    Vec2 d = normalize(b - a);
    Vec2 n = Vec2(-d.y, d.x) * (thickness * 0.5f);
    Vec2 q[4] = {a + n, b + n, b - n, a - n};
    addConvexPoly(q, 4, c);
}

void DrawList::addPolyline(const Vec2* pts, int n, float thickness, Color c) {
    for (int i = 0; i + 1 < n; ++i) addLine(pts[i], pts[i + 1], thickness, c);
    // round joints and caps
    float r = thickness * 0.5f;
    for (int i = 0; i < n; ++i) addRect(Rect(pts[i].x - r, pts[i].y - r, pts[i].x + r, pts[i].y + r), c, r);
}

void DrawList::addText(FontAtlas& font, float size, Vec2 pos, Color c, std::string_view text) {
    if (c.a <= 0 || text.empty()) return;
    ensureCmd();
    float lh = font.lineHeight(size);
    float x0 = std::floor(pos.x + 0.5f);
    float y = std::floor(pos.y + 0.5f);
    float x = x0;
    float baseline = y + font.ascent(size);
    uint32_t col = c.pack();
    uint32_t prev = 0;
    for (size_t i = 0; i < text.size();) {
        uint32_t cp = utf8Decode(text, i);
        if (cp == '\n') { x = x0; y += lh; baseline += lh; prev = 0; continue; }
        if (prev) x += font.kerning(prev, cp, size);
        const FontAtlas::Glyph& g = font.glyph(cp, size);
        if (g.x1 > g.x0) {
            float gx = std::floor(x + 0.5f);
            uint32_t b = (uint32_t)vtx.size();
            vtx.push_back({{gx + g.x0, baseline + g.y0}, {g.u0, g.v0}, col});
            vtx.push_back({{gx + g.x1, baseline + g.y0}, {g.u1, g.v0}, col});
            vtx.push_back({{gx + g.x1, baseline + g.y1}, {g.u1, g.v1}, col});
            vtx.push_back({{gx + g.x0, baseline + g.y1}, {g.u0, g.v1}, col});
            tri(b, b + 1, b + 2);
            tri(b, b + 2, b + 3);
        }
        x += g.advance;
        prev = cp;
    }
}

}  // namespace cx::gui
