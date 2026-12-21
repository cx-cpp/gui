#include "cx/gui/style.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace cx::gui {

// ---------------------------------------------------------------- interpolation / apply

static Color lerpColor(Color a, Color b, float t) {
    // Fading from/to a fully transparent colour keeps the other colour's hue.
    if (a.a <= 0.f) a = b.withAlpha(0.f);
    if (b.a <= 0.f) b = a.withAlpha(0.f);
    return lerp(a, b, t);
}

BoxStyle lerp(const BoxStyle& a, const BoxStyle& b, float t) {
    BoxStyle r = b;  // layout values (size, padding, font_size, ...) are not animated
    r.background = lerpColor(a.background, b.background, t);
    r.background2 = lerpColor(a.background2, b.background2, t);
    r.border = lerpColor(a.border, b.border, t);
    r.color = lerpColor(a.color, b.color, t);
    r.accent = lerpColor(a.accent, b.accent, t);
    r.mark = lerpColor(a.mark, b.mark, t);
    r.selection = lerpColor(a.selection, b.selection, t);
    r.border_width = lerp(a.border_width, b.border_width, t);
    r.radius = lerp(a.radius, b.radius, t);
    r.shadow.offset = lerp(a.shadow.offset, b.shadow.offset, t);
    r.shadow.blur = lerp(a.shadow.blur, b.shadow.blur, t);
    r.shadow.spread = lerp(a.shadow.spread, b.shadow.spread, t);
    r.shadow.color = lerpColor(a.shadow.color, b.shadow.color, t);
    return r;
}

void StyleOverride::apply(BoxStyle& s) const {
#define X(n) if (n.set) s.n = n.value;
    CX_GUI_COLOR_PROPS(X)
    CX_GUI_FLOAT_PROPS(X)
#undef X
    if (padding.set) s.padding = padding.value;
    if (shadow.set) s.shadow = shadow.value;
}

// ---------------------------------------------------------------- CSS parsing helpers

namespace {

std::string trim(std::string_view s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return std::string(s.substr(a, b - a));
}

std::string lower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// Splits on whitespace, but not inside parentheses.
std::vector<std::string> tokens(std::string_view s) {
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    for (char c : s) {
        if (c == '(') ++depth;
        if (c == ')') --depth;
        if (std::isspace((unsigned char)c) && depth <= 0) {
            if (!cur.empty()) out.push_back(std::move(cur)), cur.clear();
        } else cur += c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::vector<std::string> splitTop(std::string_view s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    for (char c : s) {
        if (c == '(') ++depth;
        if (c == ')') --depth;
        if (c == sep && depth == 0) out.push_back(trim(cur)), cur.clear();
        else cur += c;
    }
    out.push_back(trim(cur));
    return out;
}

bool parseFloat(const std::string& tok, float& out, bool allowTimeUnits = false) {
    if (tok.empty()) return false;
    char* end = nullptr;
    double v = std::strtod(tok.c_str(), &end);
    if (end == tok.c_str()) return false;
    std::string unit = lower(end);
    if (unit.empty() || unit == "px") { out = (float)v; return true; }
    if (allowTimeUnits && unit == "s") { out = (float)v; return true; }
    if (allowTimeUnits && unit == "ms") { out = (float)v / 1000.f; return true; }
    return false;
}

int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool parseColor(const std::string& tok, Color& out) {
    std::string t = lower(tok);
    if (t == "transparent") { out = {0, 0, 0, 0}; return true; }
    if (!t.empty() && t[0] == '#') {
        std::string h = t.substr(1);
        for (char c : h) if (hexVal(c) < 0) return false;
        auto byte = [&](size_t i) { return (hexVal(h[i]) * 16 + hexVal(h[i + 1])) / 255.f; };
        auto nib = [&](size_t i) { return hexVal(h[i]) * 17 / 255.f; };
        if (h.size() == 6) { out = {byte(0), byte(2), byte(4), 1}; return true; }
        if (h.size() == 8) { out = {byte(0), byte(2), byte(4), byte(6)}; return true; }
        if (h.size() == 3) { out = {nib(0), nib(1), nib(2), 1}; return true; }
        if (h.size() == 4) { out = {nib(0), nib(1), nib(2), nib(3)}; return true; }
        return false;
    }
    auto open = t.find('(');
    if (open == std::string::npos || t.back() != ')') return false;
    std::string fn = trim(t.substr(0, open));
    auto args = splitTop(t.substr(open + 1, t.size() - open - 2), ',');
    if (fn == "rgb" || fn == "rgba") {
        if (args.size() < 3) return false;
        float v[4] = {0, 0, 0, 1};
        for (size_t i = 0; i < args.size() && i < 4; ++i)
            if (!parseFloat(args[i], v[i])) return false;
        out = {v[0] / 255.f, v[1] / 255.f, v[2] / 255.f, v[3]};
        return true;
    }
    if (fn == "alpha") {  // alpha(<color>, <0..1>)
        float a;
        Color c;
        if (args.size() != 2 || !parseColor(args[0], c) || !parseFloat(args[1], a)) return false;
        out = c.withAlpha(a);
        return true;
    }
    return false;
}

std::string normName(std::string n) {
    n = lower(trim(n));
    std::replace(n.begin(), n.end(), '-', '_');
    return n;
}

struct Block {
    std::string selector, body;
    int line;
};

// Blanks out /* comments */ but keeps newlines so line numbers stay right.
std::string stripComments(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i + 1 < out.size(); ++i)
        if (out[i] == '/' && out[i + 1] == '*') {
            size_t j = out.find("*/", i + 2);
            size_t end = j == std::string::npos ? out.size() : j + 2;
            for (size_t k = i; k < end; ++k) if (out[k] != '\n') out[k] = ' ';
            i = end - 1;
        }
    return out;
}

void splitBlocks(const std::string& text, std::vector<Block>& out, std::vector<std::string>& errors) {
    int line = 1;
    size_t i = 0;
    while (i < text.size()) {
        size_t open = text.find('{', i);
        if (open == std::string::npos) {
            if (!trim(text.substr(i)).empty()) errors.push_back("line " + std::to_string(line) + ": expected '{' after selector");
            return;
        }
        size_t close = text.find('}', open);
        if (close == std::string::npos) {
            errors.push_back("line " + std::to_string(line) + ": missing '}'");
            return;
        }
        std::string selRaw = text.substr(i, open - i);
        int selLine = line;
        for (char c : selRaw) { if (c == '\n') ++line; }
        size_t lead = selRaw.find_first_not_of(" \t\r\n");
        if (lead != std::string::npos) selLine += (int)std::count(selRaw.begin(), selRaw.begin() + lead, '\n');
        std::string body = text.substr(open + 1, close - open - 1);
        out.push_back({trim(selRaw), body, selLine});
        line += (int)std::count(body.begin(), body.end(), '\n');
        i = close + 1;
    }
}

std::string substituteVars(std::string v, const std::map<std::string, std::string>& vars, std::string& err) {
    for (int guard = 0; guard < 16; ++guard) {
        size_t p = v.find("var(");
        if (p == std::string::npos) return v;
        size_t q = v.find(')', p);
        if (q == std::string::npos) { err = "unterminated var("; return v; }
        std::string name = trim(v.substr(p + 4, q - p - 4));
        auto it = vars.find(name);
        if (it == vars.end()) { err = "unknown variable " + name; return v.substr(0, p) + "0" + v.substr(q + 1); }
        v = v.substr(0, p) + it->second + v.substr(q + 1);
    }
    err = "variable recursion too deep";
    return v;
}

#define X(n) {#n, &StyleOverride::n},
struct ColorProp { const char* name; Opt<Color> StyleOverride::* m; };
struct FloatProp { const char* name; Opt<float> StyleOverride::* m; };
const ColorProp kColorProps[] = {CX_GUI_COLOR_PROPS(X)};
const FloatProp kFloatProps[] = {CX_GUI_FLOAT_PROPS(X)};
#undef X

// Applies `name: value` to `o`. On failure the error holds a message for the user.
std::expected<void, std::string> applyDecl(StyleOverride& o, const std::string& rawName, const std::string& value) {
    std::string name = normName(rawName);
    auto toks = tokens(value);
    if (toks.empty()) return std::unexpected("empty value for '" + rawName + "'");

    if (name == "background" || name == "background_color") {
        Color a, b;
        if (toks.size() > 2 || !parseColor(toks[0], a)) return std::unexpected("bad color '" + value + "'");
        b = a;
        if (toks.size() == 2 && !parseColor(toks[1], b)) return std::unexpected("bad color '" + toks[1] + "'");
        o.background = a;
        o.background2 = b;
        return {};
    }
    if (name == "border") {  // any order: width and/or color; "none" disables
        if (toks.size() == 1 && lower(toks[0]) == "none") { o.border_width = 0.f; return {}; }
        for (auto& t : toks) {
            float f; Color c;
            if (parseFloat(t, f)) o.border_width = f;
            else if (parseColor(t, c)) o.border = c;
            else return std::unexpected("bad border value '" + t + "'");
        }
        return {};
    }
    if (name == "border_color") {
        Color c;
        if (!parseColor(toks[0], c)) return std::unexpected("bad color '" + toks[0] + "'");
        o.border = c;
        return {};
    }
    if (name == "border_radius") name = "radius";
    if (name == "shadow" || name == "box_shadow") {
        Shadow s;
        if (lower(toks[0]) == "none") { o.shadow = s; return {}; }
        float nums[4] = {0, 0, 0, 0};
        size_t n = 0;
        s.color = {0, 0, 0, 0.5f};
        for (auto& t : toks) {
            float f; Color c;
            if (n < 4 && parseFloat(t, f)) nums[n++] = f;
            else if (parseColor(t, c)) s.color = c;
            else return std::unexpected("bad shadow value '" + t + "'");
        }
        if (n < 2) return std::unexpected("shadow needs at least x and y offsets");
        s.offset = {nums[0], nums[1]};
        s.blur = nums[2];
        s.spread = nums[3];
        o.shadow = s;
        return {};
    }
    if (name == "padding") {
        float a, b;
        if (!parseFloat(toks[0], a)) return std::unexpected("bad padding '" + toks[0] + "'");
        b = a;
        if (toks.size() > 1 && !parseFloat(toks[1], b)) return std::unexpected("bad padding '" + toks[1] + "'");
        o.padding = Vec2(a, b);
        return {};
    }
    for (auto& p : kColorProps)
        if (name == p.name) {
            Color c;
            if (!parseColor(toks[0], c)) return std::unexpected("bad color '" + value + "'");
            (o.*p.m) = c;
            return {};
        }
    for (auto& p : kFloatProps)
        if (name == p.name) {
            float f;
            if (!parseFloat(toks[0], f, name == "transition")) return std::unexpected("bad number '" + value + "'");
            (o.*p.m) = f;
            return {};
        }
    return std::unexpected("unknown property '" + rawName + "'");
}

}  // namespace

// ---------------------------------------------------------------- StyleSheet

int StyleSheet::Rule::specificity() const {
    return (widget != "*" ? 1 : 0) + (cls.empty() ? 0 : 1) + std::popcount(states);
}

std::expected<StyleSheet::Rule, std::string> StyleSheet::parseSelector(std::string_view sel) {
    std::string s = trim(sel);
    if (s.empty()) return std::unexpected("empty selector");
    Rule out;
    size_t i = 0;
    auto readIdent = [&]() {
        size_t a = i;
        while (i < s.size() && s[i] != '.' && s[i] != ':') ++i;
        return s.substr(a, i - a);
    };
    std::string w = readIdent();
    out.widget = w.empty() ? "*" : w;
    if (i < s.size() && s[i] == '.') {
        ++i;
        out.cls = readIdent();
        if (out.cls.empty()) return std::unexpected("empty class in '" + s + "'");
    }
    while (i < s.size() && s[i] == ':') {
        ++i;
        std::string st = lower(readIdent());
        if (st == "hover") out.states |= StateHover;
        else if (st == "active") out.states |= StateActive;
        else if (st == "focus") out.states |= StateFocus;
        else if (st == "disabled") out.states |= StateDisabled;
        else if (st == "checked") out.states |= StateChecked;
        else return std::unexpected("unknown state ':" + st + "'");
    }
    if (i != s.size()) return std::unexpected("cannot parse selector '" + s + "'");
    return out;
}

void StyleSheet::clear() {
    sources_.clear();
    var_overrides_.clear();
    parsed_.clear();
    code_.clear();
    errors_.clear();
}

bool StyleSheet::addCss(std::string css) {
    sources_.push_back({std::move(css), "", {}});
    rebuild();
    return errors_.empty();
}

bool StyleSheet::addFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        errors_.push_back("cannot open " + path);
        return false;
    }
    std::stringstream ss;
    ss << f.rdbuf();
    std::error_code ec;
    sources_.push_back({ss.str(), path, std::filesystem::last_write_time(path, ec)});
    rebuild();
    return errors_.empty();
}

bool StyleSheet::reloadIfChanged() {
    double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (now - last_check_ < 0.25) return false;
    last_check_ = now;
    bool changed = false;
    for (auto& s : sources_) {
        if (s.path.empty()) continue;
        std::error_code ec;
        auto t = std::filesystem::last_write_time(s.path, ec);
        if (ec || t == s.mtime) continue;
        std::ifstream f(s.path, std::ios::binary);
        if (!f) continue;
        std::stringstream ss;
        ss << f.rdbuf();
        s.text = ss.str();
        s.mtime = t;
        changed = true;
    }
    if (changed) rebuild();
    return changed;
}

void StyleSheet::setVariable(const std::string& name, const std::string& value) {
    var_overrides_[name] = value;
    rebuild();
}

void StyleSheet::setAccent(Color c) {
    auto mix = [](Color a, Color b, float t) { return lerp(a, b, t); };
    auto hex = [](Color c) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "#%02x%02x%02x", (int)(std::clamp(c.r, 0.f, 1.f) * 255 + 0.5f),
                      (int)(std::clamp(c.g, 0.f, 1.f) * 255 + 0.5f), (int)(std::clamp(c.b, 0.f, 1.f) * 255 + 0.5f));
        return std::string(buf);
    };
    var_overrides_["--accent"] = hex(c);
    var_overrides_["--accent-hi"] = hex(mix(c, {1, 1, 1, 1}, 0.16f));
    var_overrides_["--accent-hi2"] = hex(mix(c, {1, 1, 1, 1}, 0.30f));
    var_overrides_["--accent-lo"] = hex(mix(c, {0, 0, 0, 1}, 0.18f));
    rebuild();
}

StyleOverride& StyleSheet::rule(std::string_view selector) {
    Rule r;
    if (auto parsed = parseSelector(selector)) r = std::move(*parsed);
    else errors_.push_back("rule(): " + parsed.error());
    for (auto& c : code_)
        if (c.widget == r.widget && c.cls == r.cls && c.states == r.states) return c.o;
    code_.push_back(std::move(r));
    return code_.back().o;
}

void StyleSheet::rebuild() {
    // keep errors from addFile open failures; recompute parse errors
    std::vector<std::string> keep;
    for (auto& e : errors_) if (e.rfind("cannot open", 0) == 0) keep.push_back(e);
    errors_ = keep;
    parsed_.clear();

    std::vector<std::vector<Block>> perSource;
    std::map<std::string, std::string> vars;
    for (auto& src : sources_) {
        std::vector<Block> blocks;
        std::string text = stripComments(src.text);
        std::vector<std::string> errs;
        splitBlocks(text, blocks, errs);
        std::string where = src.path.empty() ? "" : src.path + ": ";
        for (auto& e : errs) errors_.push_back(where + e);
        // pass 1: collect variables from :root blocks (later definitions win)
        for (auto& b : blocks) {
            if (b.selector != ":root") continue;
            for (auto& decl : splitTop(b.body, ';')) {
                auto colon = decl.find(':');
                if (decl.empty() || colon == std::string::npos) continue;
                std::string n = trim(decl.substr(0, colon));
                if (n.rfind("--", 0) == 0) vars[n] = trim(decl.substr(colon + 1));
            }
        }
        perSource.push_back(std::move(blocks));
    }
    for (auto& [k, v] : var_overrides_) vars[k] = v;

    // pass 2: rules
    for (size_t si = 0; si < sources_.size(); ++si) {
        std::string where = sources_[si].path.empty() ? "" : sources_[si].path + ": ";
        for (auto& b : perSource[si]) {
            if (b.selector == ":root") continue;
            std::vector<Rule> group;
            bool ok = true;
            for (auto& selText : splitTop(b.selector, ',')) {
                auto r = parseSelector(selText);
                if (!r) {
                    errors_.push_back(where + "line " + std::to_string(b.line) + ": " + r.error());
                    ok = false;
                    continue;
                }
                group.push_back(std::move(*r));
            }
            if (!ok && group.empty()) continue;
            StyleOverride o;
            int declLine = b.line;
            for (auto& decl : splitTop(b.body, ';')) {
                auto colon = decl.find(':');
                if (decl.empty()) continue;
                if (colon == std::string::npos) {
                    errors_.push_back(where + "line " + std::to_string(declLine) + ": expected ':' in '" + decl + "'");
                    continue;
                }
                std::string name = trim(decl.substr(0, colon));
                std::string verr;
                std::string value = substituteVars(trim(decl.substr(colon + 1)), vars, verr);
                if (!verr.empty()) errors_.push_back(where + "line " + std::to_string(declLine) + ": " + verr);
                if (auto applied = applyDecl(o, name, value); !applied)
                    errors_.push_back(where + "line " + std::to_string(declLine) + ": " + applied.error());
            }
            for (auto& r : group) {
                r.o = o;
                parsed_.push_back(std::move(r));
            }
        }
    }
}

BoxStyle StyleSheet::resolve(std::string_view widget, std::string_view classes, uint32_t states) const {
    std::vector<std::string_view> cls;
    for (size_t i = 0; i < classes.size();) {
        while (i < classes.size() && classes[i] == ' ') ++i;
        size_t j = i;
        while (j < classes.size() && classes[j] != ' ') ++j;
        if (j > i) cls.push_back(classes.substr(i, j - i));
        i = j;
    }
    std::vector<const Rule*> hits;
    auto consider = [&](const Rule& r) {
        if (r.widget != "*" && r.widget != widget) return;
        if (!r.cls.empty() && std::find(cls.begin(), cls.end(), r.cls) == cls.end()) return;
        if ((r.states & ~states) != 0) return;
        hits.push_back(&r);
    };
    for (auto& r : parsed_) consider(r);
    for (auto& r : code_) consider(r);
    std::stable_sort(hits.begin(), hits.end(), [](const Rule* a, const Rule* b) { return a->specificity() < b->specificity(); });
    BoxStyle s;
    for (auto* r : hits) r->o.apply(s);
    return s;
}

}  // namespace cx::gui
