#pragma once
// Finds system fonts for the examples/tests. The library itself ships no font: pass your
// own file to FontAtlas::addFontFromFile().
#include <cstdlib>
#include <filesystem>

#include "cx/gui/font.h"

inline bool exists(const char* p) { return std::filesystem::exists(p); }

// Latin font first, then Korean fallback. Returns true if at least one font was loaded.
inline bool loadExampleFonts(cx::gui::FontAtlas& f) {
    if (const char* env = std::getenv("CX_GUI_FONT"); env && f.addFontFromFile(env)) return true;
    const char* latin[] = {
        "/usr/share/fonts/opentype/inter/Inter-Regular.otf",
        "/usr/share/fonts/truetype/inter/Inter-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
    };
    const char* korean[] = {
        "/usr/share/fonts/truetype/nanum/NanumGothic.ttf",
        "C:/Windows/Fonts/malgun.ttf",
        "/System/Library/Fonts/AppleSDGothicNeo.ttc",
    };
    bool any = false;
    for (auto p : latin)
        if (exists(p) && f.addFontFromFile(p)) { any = true; break; }
    for (auto p : korean)
        if (exists(p) && f.addFontFromFile(p)) { any = true; break; }
    return any;
}
