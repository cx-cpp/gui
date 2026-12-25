#include "color.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace cx::gui {

using namespace detail;

namespace {

const struct {
    const char* name;
    unsigned value;
} kNames[] = {
    {"aliceblue", 0xf0f8ff},
    {"antiquewhite", 0xfaebd7},
    {"aqua", 0x00ffff},
    {"aquamarine", 0x7fffd4},
    {"azure", 0xf0ffff},
    {"beige", 0xf5f5dc},
    {"bisque", 0xffe4c4},
    {"black", 0x000000},
    {"blanchedalmond", 0xffebcd},
    {"blue", 0x0000ff},
    {"blueviolet", 0x8a2be2},
    {"brown", 0xa52a2a},
    {"burlywood", 0xdeb887},
    {"cadetblue", 0x5f9ea0},
    {"chartreuse", 0x7fff00},
    {"chocolate", 0xd2691e},
    {"coral", 0xff7f50},
    {"cornflowerblue", 0x6495ed},
    {"cornsilk", 0xfff8dc},
    {"crimson", 0xdc143c},
    {"cyan", 0x00ffff},
    {"darkblue", 0x00008b},
    {"darkcyan", 0x008b8b},
    {"darkgoldenrod", 0xb8860b},
    {"darkgray", 0xa9a9a9},
    {"darkgreen", 0x006400},
    {"darkgrey", 0xa9a9a9},
    {"darkkhaki", 0xbdb76b},
    {"darkmagenta", 0x8b008b},
    {"darkolivegreen", 0x556b2f},
    {"darkorange", 0xff8c00},
    {"darkorchid", 0x9932cc},
    {"darkred", 0x8b0000},
    {"darksalmon", 0xe9967a},
    {"darkseagreen", 0x8fbc8f},
    {"darkslateblue", 0x483d8b},
    {"darkslategray", 0x2f4f4f},
    {"darkslategrey", 0x2f4f4f},
    {"darkturquoise", 0x00ced1},
    {"darkviolet", 0x9400d3},
    {"deeppink", 0xff1493},
    {"deepskyblue", 0x00bfff},
    {"dimgray", 0x696969},
    {"dimgrey", 0x696969},
    {"dodgerblue", 0x1e90ff},
    {"firebrick", 0xb22222},
    {"floralwhite", 0xfffaf0},
    {"forestgreen", 0x228b22},
    {"fuchsia", 0xff00ff},
    {"gainsboro", 0xdcdcdc},
    {"ghostwhite", 0xf8f8ff},
    {"gold", 0xffd700},
    {"goldenrod", 0xdaa520},
    {"gray", 0x808080},
    {"green", 0x008000},
    {"greenyellow", 0xadff2f},
    {"grey", 0x808080},
    {"honeydew", 0xf0fff0},
    {"hotpink", 0xff69b4},
    {"indianred", 0xcd5c5c},
    {"indigo", 0x4b0082},
    {"ivory", 0xfffff0},
    {"khaki", 0xf0e68c},
    {"lavender", 0xe6e6fa},
    {"lavenderblush", 0xfff0f5},
    {"lawngreen", 0x7cfc00},
    {"lemonchiffon", 0xfffacd},
    {"lightblue", 0xadd8e6},
    {"lightcoral", 0xf08080},
    {"lightcyan", 0xe0ffff},
    {"lightgoldenrodyellow", 0xfafad2},
    {"lightgray", 0xd3d3d3},
    {"lightgreen", 0x90ee90},
    {"lightgrey", 0xd3d3d3},
    {"lightpink", 0xffb6c1},
    {"lightsalmon", 0xffa07a},
    {"lightseagreen", 0x20b2aa},
    {"lightskyblue", 0x87cefa},
    {"lightslategray", 0x778899},
    {"lightslategrey", 0x778899},
    {"lightsteelblue", 0xb0c4de},
    {"lightyellow", 0xffffe0},
    {"lime", 0x00ff00},
    {"limegreen", 0x32cd32},
    {"linen", 0xfaf0e6},
    {"magenta", 0xff00ff},
    {"maroon", 0x800000},
    {"mediumaquamarine", 0x66cdaa},
    {"mediumblue", 0x0000cd},
    {"mediumorchid", 0xba55d3},
    {"mediumpurple", 0x9370db},
    {"mediumseagreen", 0x3cb371},
    {"mediumslateblue", 0x7b68ee},
    {"mediumspringgreen", 0x00fa9a},
    {"mediumturquoise", 0x48d1cc},
    {"mediumvioletred", 0xc71585},
    {"midnightblue", 0x191970},
    {"mintcream", 0xf5fffa},
    {"mistyrose", 0xffe4e1},
    {"moccasin", 0xffe4b5},
    {"navajowhite", 0xffdead},
    {"navy", 0x000080},
    {"oldlace", 0xfdf5e6},
    {"olive", 0x808000},
    {"olivedrab", 0x6b8e23},
    {"orange", 0xffa500},
    {"orangered", 0xff4500},
    {"orchid", 0xda70d6},
    {"palegoldenrod", 0xeee8aa},
    {"palegreen", 0x98fb98},
    {"paleturquoise", 0xafeeee},
    {"palevioletred", 0xdb7093},
    {"papayawhip", 0xffefd5},
    {"peachpuff", 0xffdab9},
    {"peru", 0xcd853f},
    {"pink", 0xffc0cb},
    {"plum", 0xdda0dd},
    {"powderblue", 0xb0e0e6},
    {"purple", 0x800080},
    {"rebeccapurple", 0x663399},
    {"red", 0xff0000},
    {"rosybrown", 0xbc8f8f},
    {"royalblue", 0x4169e1},
    {"saddlebrown", 0x8b4513},
    {"salmon", 0xfa8072},
    {"sandybrown", 0xf4a460},
    {"seagreen", 0x2e8b57},
    {"seashell", 0xfff5ee},
    {"sienna", 0xa0522d},
    {"silver", 0xc0c0c0},
    {"skyblue", 0x87ceeb},
    {"slateblue", 0x6a5acd},
    {"slategray", 0x708090},
    {"slategrey", 0x708090},
    {"snow", 0xfffafa},
    {"springgreen", 0x00ff7f},
    {"steelblue", 0x4682b4},
    {"tan", 0xd2b48c},
    {"teal", 0x008080},
    {"thistle", 0xd8bfd8},
    {"tomato", 0xff6347},
    {"turquoise", 0x40e0d0},
    {"violet", 0xee82ee},
    {"wheat", 0xf5deb3},
    {"white", 0xffffff},
    {"whitesmoke", 0xf5f5f5},
    {"yellow", 0xffff00},
    {"yellowgreen", 0x9acd32},
};

std::uint8_t byte(float v) { return static_cast<std::uint8_t>(std::lround(std::clamp(v, 0.f, 255.f))); }

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

bool parseHex(const std::string& s, Color& out) {
    std::size_t n = s.size() - 1;
    if (n != 3 && n != 4 && n != 6 && n != 8) return false;
    int v[4] = {0, 0, 0, 255};
    std::size_t step = n <= 4 ? 1 : 2;
    for (std::size_t i = 0; i < n / step; ++i) {
        int high = hexDigit(s[1 + i * step]);
        int low = hexDigit(s[i * step + step]);
        if (high < 0 || low < 0) return false;
        v[i] = high * 16 + low;
    }
    out = Color{static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3])};
    return true;
}

struct Number {
    float value = 0;
    bool percent = false;
};

bool parseNumbers(const std::string& s, std::vector<Number>& out) {
    std::string part;
    int commas = 0;
    int slashes = 0;
    bool wants_value = true;
    auto finish = [&] {
        if (part.empty()) return true;
        Number n;
        std::string body = part;
        if (body.back() == '%') {
            n.percent = true;
            body.pop_back();
        } else if (out.empty() && body.size() > 3 && body.compare(body.size() - 3, 3, "deg") == 0) {
            body.erase(body.size() - 3);
        }
        std::size_t i = !body.empty() && (body[0] == '-' || body[0] == '+') ? 1 : 0;
        double value = 0;
        double place = 1;
        bool digits = false;
        bool fraction = false;
        for (; i < body.size(); ++i) {
            if (body[i] == '.' && !fraction) {
                fraction = true;
                continue;
            }
            if (body[i] < '0' || body[i] > '9') return false;
            digits = true;
            if (fraction)
                value += (body[i] - '0') * (place /= 10);
            else
                value = std::min(value * 10 + (body[i] - '0'), 1e6);
        }
        if (!digits) return false;
        n.value = static_cast<float>(body[0] == '-' ? -value : value);
        out.push_back(n);
        part.clear();
        wants_value = false;
        return true;
    };
    for (char c : s) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == ',' || c == '/') {
            if (!finish()) return false;
            if (c == ',' || c == '/') {
                if (wants_value) return false;
                wants_value = true;
                ++(c == ',' ? commas : slashes);
                if (c == '/' && out.size() != 3) return false;
            }
        } else {
            part += c;
        }
    }
    if (!finish() || wants_value) return false;
    if (out.size() != 3 && out.size() != 4) return false;
    int gaps = static_cast<int>(out.size()) - 1;
    return commas > 0 ? commas == gaps && slashes == 0 : slashes == gaps - 2;
}

float hueChannel(float p, float q, float t) {
    t -= std::floor(t);
    if (t < 1 / 6.f) return p + (q - p) * 6 * t;
    if (t < 0.5f) return q;
    if (t < 2 / 3.f) return p + (q - p) * (2 / 3.f - t) * 6;
    return p;
}

}  // namespace

bool parseColor(const std::string& s, Color& out) {
    if (s.empty()) return false;
    if (s[0] == '#') return parseHex(s, out);
    if (s == "transparent") {
        out = Color{0, 0, 0, 0};
        return true;
    }
    std::size_t open = s.find('(');
    if (open == std::string::npos) {
        for (const auto& n : kNames)
            if (s == n.name) {
                out = Color{static_cast<std::uint8_t>(n.value >> 16), static_cast<std::uint8_t>(n.value >> 8 & 255), static_cast<std::uint8_t>(n.value & 255), 255};
                return true;
            }
        return false;
    }
    if (s.back() != ')') return false;
    std::string kind = s.substr(0, open);
    std::vector<Number> v;
    if (!parseNumbers(s.substr(open + 1, s.size() - open - 2), v)) return false;
    float alpha = v.size() == 4 ? (v[3].percent ? v[3].value / 100 : v[3].value) : 1;
    if (kind == "rgb" || kind == "rgba") {
        float c[3];
        for (std::size_t i = 0; i < 3; ++i) c[i] = v[i].percent ? v[i].value * 2.55f : v[i].value;
        out = Color{byte(c[0]), byte(c[1]), byte(c[2]), byte(alpha * 255)};
        return true;
    }
    if (kind == "hsl" || kind == "hsla") {
        if (v[0].percent || !v[1].percent || !v[2].percent) return false;
        float h = v[0].value / 360;
        float sat = std::clamp(v[1].value / 100, 0.f, 1.f);
        float l = std::clamp(v[2].value / 100, 0.f, 1.f);
        float q = l < 0.5f ? l * (1 + sat) : l + sat - l * sat;
        float p = 2 * l - q;
        out = Color{byte(255 * hueChannel(p, q, h + 1 / 3.f)), byte(255 * hueChannel(p, q, h)), byte(255 * hueChannel(p, q, h - 1 / 3.f)), byte(alpha * 255)};
        return true;
    }
    return false;
}

Color mix(Color a, Color b, float amount) {
    auto channel = [&](std::uint8_t x, std::uint8_t y) { return byte(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * amount); };
    return Color{channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), a.a};
}

Color fade(Color c, float amount) {
    c.a = byte(static_cast<float>(c.a) * amount);
    return c;
}

namespace {

bool isLight(Color c) { return 0.299f * static_cast<float>(c.r) + 0.587f * static_cast<float>(c.g) + 0.114f * static_cast<float>(c.b) > 150; }

}  // namespace

Color hoverShade(Color c) { return isLight(c) ? mix(c, Color{0, 0, 0, 255}, 0.08f) : mix(c, Color{255, 255, 255, 255}, 0.1f); }

Color pressShade(Color c) { return mix(c, Color{0, 0, 0, 255}, isLight(c) ? 0.18f : 0.3f); }

}  // namespace cx::gui
