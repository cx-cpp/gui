#include "cx/gui/backend/software.h"

#include <cmath>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace cx::gui::software {

namespace {

struct V {
    float x, y, u, v, r, g, b, a;
};

float edge(float ax, float ay, float bx, float by, float px, float py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

// Top-left fill rule so shared edges of translucent triangles are never blended twice.
bool topLeft(float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    return dy < 0 || (dy == 0 && dx > 0);
}

V load(const DrawVert& v) {
    float k = 1.f / 255.f;
    return {v.pos.x, v.pos.y, v.uv.x, v.uv.y, (v.col & 255) * k, ((v.col >> 8) & 255) * k, ((v.col >> 16) & 255) * k, ((v.col >> 24) & 255) * k};
}

}  // namespace

void render(const DrawData& data, const FontAtlas& atlas, Image& out, Color clear) {
    out.w = (int)std::lround(data.display_size.x);
    out.h = (int)std::lround(data.display_size.y);
    out.rgba.assign((size_t)out.w * out.h * 4, 255);
    for (size_t i = 0; i < (size_t)out.w * out.h; ++i) {
        out.rgba[i * 4 + 0] = (uint8_t)std::lround(clear.r * 255.f);
        out.rgba[i * 4 + 1] = (uint8_t)std::lround(clear.g * 255.f);
        out.rgba[i * 4 + 2] = (uint8_t)std::lround(clear.b * 255.f);
    }
    const uint8_t* tex = atlas.pixels();
    int tw = atlas.width(), th = atlas.height();

    for (const DrawCmd& cmd : data.cmds) {
        int cx0 = std::max(0, (int)std::lround(cmd.clip.min.x));
        int cy0 = std::max(0, (int)std::lround(cmd.clip.min.y));
        int cx1 = std::min(out.w, (int)std::lround(cmd.clip.max.x));
        int cy1 = std::min(out.h, (int)std::lround(cmd.clip.max.y));
        for (uint32_t i = 0; i + 2 < cmd.idx_count; i += 3) {
            V a = load(data.vtx[data.idx[cmd.idx_offset + i]]);
            V b = load(data.vtx[data.idx[cmd.idx_offset + i + 1]]);
            V c = load(data.vtx[data.idx[cmd.idx_offset + i + 2]]);
            float area = edge(a.x, a.y, b.x, b.y, c.x, c.y);
            if (std::fabs(area) < 1e-9f) continue;
            if (area < 0) { std::swap(b, c); area = -area; }

            int x0 = std::max(cx0, (int)std::floor(std::min({a.x, b.x, c.x})));
            int x1 = std::min(cx1 - 1, (int)std::ceil(std::max({a.x, b.x, c.x})));
            int y0 = std::max(cy0, (int)std::floor(std::min({a.y, b.y, c.y})));
            int y1 = std::min(cy1 - 1, (int)std::ceil(std::max({a.y, b.y, c.y})));
            bool tl0 = topLeft(b.x, b.y, c.x, c.y), tl1 = topLeft(c.x, c.y, a.x, a.y), tl2 = topLeft(a.x, a.y, b.x, b.y);
            float inv = 1.f / area;
            for (int y = y0; y <= y1; ++y) {
                float py = y + 0.5f;
                for (int x = x0; x <= x1; ++x) {
                    float px = x + 0.5f;
                    float w0 = edge(b.x, b.y, c.x, c.y, px, py);
                    float w1 = edge(c.x, c.y, a.x, a.y, px, py);
                    float w2 = edge(a.x, a.y, b.x, b.y, px, py);
                    if (!(w0 > 0 || (w0 == 0 && tl0)) || !(w1 > 0 || (w1 == 0 && tl1)) || !(w2 > 0 || (w2 == 0 && tl2))) continue;
                    w0 *= inv; w1 *= inv; w2 *= inv;
                    float u = w0 * a.u + w1 * b.u + w2 * c.u;
                    float v = w0 * a.v + w1 * b.v + w2 * c.v;
                    int tx = std::clamp((int)std::floor(u * tw), 0, tw - 1);
                    int ty = std::clamp((int)std::floor(v * th), 0, th - 1);
                    float alpha = (w0 * a.a + w1 * b.a + w2 * c.a) * (tex[(size_t)ty * tw + tx] * (1.f / 255.f));
                    if (alpha <= 0.f) continue;
                    float sr = w0 * a.r + w1 * b.r + w2 * c.r;
                    float sg = w0 * a.g + w1 * b.g + w2 * c.g;
                    float sb = w0 * a.b + w1 * b.b + w2 * c.b;
                    uint8_t* d = &out.rgba[((size_t)y * out.w + x) * 4];
                    d[0] = (uint8_t)std::lround(d[0] + (sr * 255.f - d[0]) * alpha);
                    d[1] = (uint8_t)std::lround(d[1] + (sg * 255.f - d[1]) * alpha);
                    d[2] = (uint8_t)std::lround(d[2] + (sb * 255.f - d[2]) * alpha);
                }
            }
        }
    }
}

bool savePng(const Image& img, const char* path) {
    return stbi_write_png(path, img.w, img.h, 4, img.rgba.data(), img.w * 4) != 0;
}

}  // namespace cx::gui::software
