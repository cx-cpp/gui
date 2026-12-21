#include "cx/gui/font.h"

#include <cstdio>
#include <unordered_map>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

namespace cx::gui {

uint32_t utf8Decode(std::string_view s, size_t& i) {
    auto c = (unsigned char)s[i];
    auto cont = [&](size_t k) -> int { return (i + k < s.size() && ((unsigned char)s[i + k] & 0xC0) == 0x80) ? (unsigned char)s[i + k] & 0x3F : -1; };
    if (c < 0x80) { i += 1; return c; }
    if ((c & 0xE0) == 0xC0) {
        int a = cont(1);
        if (a >= 0) { i += 2; return ((c & 0x1F) << 6) | a; }
    } else if ((c & 0xF0) == 0xE0) {
        int a = cont(1), b = cont(2);
        if (a >= 0 && b >= 0) { i += 3; return ((c & 0x0F) << 12) | (a << 6) | b; }
    } else if ((c & 0xF8) == 0xF0) {
        int a = cont(1), b = cont(2), d = cont(3);
        if (a >= 0 && b >= 0 && d >= 0) { i += 4; return ((c & 0x07) << 18) | (a << 12) | (b << 6) | d; }
    }
    i += 1;
    return 0xFFFD;
}

void utf8Append(std::string& out, uint32_t cp) {
    if (cp < 0x80) out += (char)cp;
    else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
    else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
}

struct FontAtlas::Impl {
    struct Face {
        std::vector<uint8_t> data;
        stbtt_fontinfo info;
    };
    std::vector<std::unique_ptr<Face>> faces;
    std::vector<uint8_t> pixels;
    int w, h;
    uint32_t version = 1;
    // shelf packer
    int cx = 4, cy = 0, rowH = 0;
    std::unordered_map<uint64_t, Glyph> glyphs;

    static uint64_t key(uint32_t cp, float size) { return ((uint64_t)(uint32_t)std::lround(size * 4.f) << 32) | cp; }

    Face* faceFor(uint32_t cp, int& glyphIndex) {
        for (auto& f : faces) {
            int g = stbtt_FindGlyphIndex(&f->info, (int)cp);
            if (g != 0) { glyphIndex = g; return f.get(); }
        }
        glyphIndex = 0;
        return faces.empty() ? nullptr : faces[0].get();
    }

    bool pack(int gw, int gh, int& ox, int& oy) {
        const int pad = 1;
        if (cx + gw + pad > w) { cx = 0; cy += rowH + pad; rowH = 0; }
        if (cy + gh + pad > h) return false;
        ox = cx; oy = cy;
        cx += gw + pad;
        rowH = std::max(rowH, gh);
        return true;
    }
};

FontAtlas::FontAtlas(int width, int height) : impl_(new Impl) {
    impl_->w = width;
    impl_->h = height;
    impl_->pixels.assign((size_t)width * height, 0);
    // 2x2 solid white block at the origin for untextured primitives
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x) impl_->pixels[(size_t)y * width + x] = 255;
}
FontAtlas::~FontAtlas() = default;

bool FontAtlas::addFontFromMemory(const uint8_t* data, size_t size) {
    auto f = std::make_unique<Impl::Face>();
    f->data.assign(data, data + size);
    int off = stbtt_GetFontOffsetForIndex(f->data.data(), 0);
    if (off < 0 || !stbtt_InitFont(&f->info, f->data.data(), off)) return false;
    impl_->faces.push_back(std::move(f));
    return true;
}

bool FontAtlas::addFontFromFile(const char* path) {
    FILE* fp = std::fopen(path, "rb");
    if (!fp) return false;
    std::fseek(fp, 0, SEEK_END);
    long n = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);
    std::vector<uint8_t> buf((size_t)std::max(n, 0L));
    size_t got = n > 0 ? std::fread(buf.data(), 1, buf.size(), fp) : 0;
    std::fclose(fp);
    if (got != buf.size() || buf.empty()) return false;
    return addFontFromMemory(buf.data(), buf.size());
}

bool FontAtlas::hasFonts() const { return !impl_->faces.empty(); }

const FontAtlas::Glyph& FontAtlas::glyph(uint32_t cp, float size) {
    auto k = Impl::key(cp, size);
    auto it = impl_->glyphs.find(k);
    if (it != impl_->glyphs.end()) return it->second;

    Glyph g;
    int gi = 0;
    Impl::Face* face = impl_->faceFor(cp, gi);
    if (face) {
        float scale = stbtt_ScaleForPixelHeight(&face->info, size);
        int adv = 0, lsb = 0;
        stbtt_GetGlyphHMetrics(&face->info, gi, &adv, &lsb);
        g.advance = adv * scale;
        int x0, y0, x1, y1;
        stbtt_GetGlyphBitmapBox(&face->info, gi, scale, scale, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        int px, py;
        if (gw > 0 && gh > 0 && impl_->pack(gw, gh, px, py)) {
            stbtt_MakeGlyphBitmap(&face->info, impl_->pixels.data() + (size_t)py * impl_->w + px, gw, gh, impl_->w, scale, scale, gi);
            impl_->version++;
            g.x0 = (float)x0; g.y0 = (float)y0; g.x1 = (float)x1; g.y1 = (float)y1;
            g.u0 = (float)px / impl_->w; g.v0 = (float)py / impl_->h;
            g.u1 = (float)(px + gw) / impl_->w; g.v1 = (float)(py + gh) / impl_->h;
        } else if (gw > 0 && gh > 0) {
            std::fprintf(stderr, "cx::gui: font atlas full, glyph U+%04X dropped\n", cp);
        }
    }
    return impl_->glyphs.emplace(k, g).first->second;
}

float FontAtlas::kerning(uint32_t a, uint32_t b, float size) {
    int ga = 0, gb = 0;
    Impl::Face* fa = impl_->faceFor(a, ga);
    Impl::Face* fb = impl_->faceFor(b, gb);
    if (!fa || fa != fb) return 0;
    return stbtt_GetGlyphKernAdvance(&fa->info, ga, gb) * stbtt_ScaleForPixelHeight(&fa->info, size);
}

float FontAtlas::ascent(float size) {
    if (impl_->faces.empty()) return size * 0.8f;
    auto& info = impl_->faces[0]->info;
    int a, d, l;
    stbtt_GetFontVMetrics(&info, &a, &d, &l);
    return std::round(a * stbtt_ScaleForPixelHeight(&info, size));
}

float FontAtlas::lineHeight(float size) {
    if (impl_->faces.empty()) return size;
    auto& info = impl_->faces[0]->info;
    int a, d, l;
    stbtt_GetFontVMetrics(&info, &a, &d, &l);
    float s = stbtt_ScaleForPixelHeight(&info, size);
    return std::round(a * s) - std::round(d * s) + std::round(l * s);
}

Vec2 FontAtlas::measure(std::string_view text, float size) {
    float lh = lineHeight(size);
    float maxW = 0, x = 0;
    int lines = 1;
    uint32_t prev = 0;
    for (size_t i = 0; i < text.size();) {
        uint32_t cp = utf8Decode(text, i);
        if (cp == '\n') { maxW = std::max(maxW, x); x = 0; ++lines; prev = 0; continue; }
        if (prev) x += kerning(prev, cp, size);
        x += glyph(cp, size).advance;
        prev = cp;
    }
    maxW = std::max(maxW, x);
    return {maxW, lh * lines};
}

const uint8_t* FontAtlas::pixels() const { return impl_->pixels.data(); }
int FontAtlas::width() const { return impl_->w; }
int FontAtlas::height() const { return impl_->h; }
uint32_t FontAtlas::version() const { return impl_->version; }
Vec2 FontAtlas::whiteUV() const { return {1.0f / impl_->w, 1.0f / impl_->h}; }

}  // namespace cx::gui
