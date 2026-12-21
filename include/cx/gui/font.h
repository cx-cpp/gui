#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "types.h"

namespace cx::gui {

// UTF-8 helpers
// Decodes one codepoint at s[i], advances i. Invalid bytes yield U+FFFD.
uint32_t utf8Decode(std::string_view s, size_t& i);
void utf8Append(std::string& out, uint32_t cp);

// Dynamic glyph atlas (single A8 texture). Glyphs are rasterised on demand, so any
// size and any codepoint the loaded fonts contain can be used at runtime.
// Multiple fonts form a fallback chain: the first font containing a glyph wins.
class FontAtlas {
public:
    struct Glyph {
        float u0 = 0, v0 = 0, u1 = 0, v1 = 0;  // atlas UVs
        float x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // quad offsets from (pen x, baseline y)
        float advance = 0;
    };

    explicit FontAtlas(int width = 1024, int height = 1024);
    ~FontAtlas();
    FontAtlas(const FontAtlas&) = delete;
    FontAtlas& operator=(const FontAtlas&) = delete;

    bool addFontFromFile(const char* path);
    bool addFontFromMemory(const uint8_t* data, size_t size);
    bool hasFonts() const;

    const Glyph& glyph(uint32_t codepoint, float size);
    float kerning(uint32_t a, uint32_t b, float size);

    float ascent(float size);
    float lineHeight(float size);
    // Size of the text block (widest line, lines * lineHeight). '\n' starts a new line.
    Vec2 measure(std::string_view text, float size);

    const uint8_t* pixels() const;  // A8, width()*height()
    int width() const;
    int height() const;
    uint32_t version() const;  // increments whenever pixels change (re-upload texture)
    Vec2 whiteUV() const;       // UV of a solid white texel, used for untextured geometry

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui
