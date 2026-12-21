// Text editing: one engine for single-line and multi-line fields.
// Selection (mouse drag, double/triple click, Shift+movement), clipboard, word-wise movement and
// deletion, vertical movement with a remembered column, word wrap, undo/redo, scrolling in both
// directions and the IME composition (preedit) drawn inline at the caret.
#include <algorithm>
#include <cmath>

#include "internal.h"

namespace cx::gui {

namespace {

using std::string;
using std::string_view;

size_t prevPos(const string& t, size_t p) {
    if (p == 0) return 0;
    --p;
    while (p > 0 && (t[p] & 0xC0) == 0x80) --p;
    return p;
}

size_t nextPos(const string& t, size_t p) {
    if (p >= t.size()) return t.size();
    ++p;
    while (p < t.size() && (t[p] & 0xC0) == 0x80) ++p;
    return p;
}

size_t snap(const string& t, size_t p) {  // clamp and move to a character boundary
    p = std::min(p, t.size());
    while (p > 0 && p < t.size() && (t[p] & 0xC0) == 0x80) --p;
    return p;
}

enum class CC { Space, Word, Punct };

CC classify(uint32_t cp) {
    if (cp == ' ' || cp == '\t' || cp == '\n' || cp == '\r') return CC::Space;
    if (cp >= 0x80 || (cp < 0x80 && (std::isalnum((int)cp) || cp == '_'))) return CC::Word;  // Hangul etc. count as letters
    return CC::Punct;
}

uint32_t cpAt(const string& t, size_t p) {
    size_t i = p;
    return utf8Decode(t, i);
}

size_t wordLeft(const string& t, size_t p) {
    while (p > 0 && classify(cpAt(t, prevPos(t, p))) == CC::Space) p = prevPos(t, p);
    if (p == 0) return 0;
    CC c = classify(cpAt(t, prevPos(t, p)));
    while (p > 0 && classify(cpAt(t, prevPos(t, p))) == c) p = prevPos(t, p);
    return p;
}

size_t wordRight(const string& t, size_t p) {  // to the start of the next word
    if (p >= t.size()) return t.size();
    CC c = classify(cpAt(t, p));
    while (p < t.size() && classify(cpAt(t, p)) == c) p = nextPos(t, p);
    while (p < t.size() && classify(cpAt(t, p)) == CC::Space) p = nextPos(t, p);
    return p;
}

void wordRange(const string& t, size_t pos, size_t& lo, size_t& hi) {  // the word (or space/punct run) at pos
    if (t.empty()) { lo = hi = 0; return; }
    size_t p = pos >= t.size() ? prevPos(t, t.size()) : pos;
    CC c = classify(cpAt(t, p));
    lo = p;
    while (lo > 0 && classify(cpAt(t, prevPos(t, lo))) == c) lo = prevPos(t, lo);
    hi = nextPos(t, p);
    while (hi < t.size() && classify(cpAt(t, hi)) == c) hi = nextPos(t, hi);
}

// A visual line: bytes [b, e) of the text, without the '\n'. `soft` = the line ends because it was wrapped
// (the next line starts at e); otherwise it ends at a '\n' (the next line starts at e + 1) or at the end of the text.
struct VLine {
    size_t b, e;
    bool soft;
};

constexpr size_t kNone = (size_t)-1;

// Splits one logical line [lb, le) into visual lines no wider than `width` pixels. Breaks after spaces; a word
// wider than the field is broken between characters. Spaces may hang past the edge. Always makes progress.
void wrapLogical(FontAtlas& f, const string& t, size_t lb, size_t le, float width, float size, std::vector<VLine>& out) {
    if (width <= 0.f || le <= lb) {
        out.push_back({lb, le, false});
        return;
    }
    const string_view sv = string_view(t).substr(0, le);
    size_t pos = lb;
    for (;;) {
        float cur = 0.f;
        uint32_t prev = 0;
        size_t last_break = kNone, cut = kNone;
        for (size_t i = pos; i < le;) {
            size_t ci = i;
            uint32_t cp = utf8Decode(sv, i);
            float adv = (prev ? f.kerning(prev, cp, size) : 0.f) + f.glyph(cp, size).advance;
            prev = cp;
            if (cp == ' ' || cp == '\t') {
                cur += adv;
                last_break = i;
                continue;
            }
            if (cur + adv > width && ci > pos) {
                cut = (last_break != kNone && last_break > pos) ? last_break : ci;
                break;
            }
            cur += adv;
        }
        if (cut == kNone) {
            out.push_back({pos, le, false});
            return;
        }
        out.push_back({pos, cut, true});
        pos = cut;
    }
}

struct Lines {
    std::vector<VLine> v;
    // wrapW <= 0: no wrapping (one visual line per '\n'-separated line).
    void build(FontAtlas& f, const string& t, bool multiline, float wrapW, float size) {
        v.clear();
        size_t lb = 0;
        for (;;) {
            size_t le = multiline ? t.find('\n', lb) : string::npos;
            bool last = le == string::npos;
            if (last) le = t.size();
            wrapLogical(f, t, lb, le, wrapW, size, v);
            if (last) break;
            lb = le + 1;
        }
    }
    size_t count() const { return v.size(); }
    // Line that contains `byte`. A wrap point belongs to the line that starts there (see WidgetState::eol_pos).
    size_t lineOf(size_t byte) const {
        size_t k = (size_t)(std::upper_bound(v.begin(), v.end(), byte, [](size_t x, const VLine& l) { return x < l.b; }) - v.begin());
        return k == 0 ? 0 : k - 1;
    }
    // The whole paragraph (all wrapped pieces of one '\n'-separated line) that line k belongs to.
    void paragraph(size_t k, size_t& lo, size_t& hi) const {
        size_t a = k, z = k;
        while (a > 0 && v[a - 1].soft) --a;
        while (z + 1 < v.size() && v[z].soft) ++z;
        lo = v[a].b;
        hi = v[z].e;
    }
};

float xAt(FontAtlas& f, const string& t, size_t lineBegin, size_t byte, float size) {
    return f.measure(string_view(t).substr(lineBegin, byte - lineBegin), size).x;
}

// Byte offset in [b, e] whose x position is closest to x (measured from the line start).
size_t byteAtX(FontAtlas& f, const string& t, size_t b, size_t e, float x, float size) {
    string_view sv = string_view(t).substr(0, e);
    size_t best = b;
    float bestD = std::fabs(x), cur = 0;
    uint32_t prev = 0;
    for (size_t i = b; i < e;) {
        uint32_t cp = utf8Decode(sv, i);
        if (prev) cur += f.kerning(prev, cp, size);
        cur += f.glyph(cp, size).advance;
        prev = cp;
        float d = std::fabs(x - cur);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

size_t compositionBytes(const string& comp, int chars) {
    size_t i = 0;
    for (int c = 0; c < chars && i < comp.size(); ++c) utf8Decode(comp, i);
    return i;
}

}  // namespace

bool Context::inputText(const char* label, std::string& value, const Opts& o) { return textEdit(label, value, o, false); }
bool Context::inputMultiline(const char* label, std::string& value, const Opts& o) { return textEdit(label, value, o, true); }

bool Context::textEdit(const char* label, std::string& text, const Opts& o, bool multiline) {
    Window& w = win();
    ID id = makeId(label);
    string_view vis = visibleLabel(label);
    BoxStyle base = baseStyle("input", o.cls, o.disabled);
    const float size = base.font_size;
    const float lh = fonts.lineHeight(size);
    Vec2 ts = fonts.measure(vis, size);
    const float gap = 10.f;
    float labelW = vis.empty() ? 0.f : gap + ts.x;
    float avail = availableWidth();
    float fieldW = o.width > 0 ? o.width : (o.width < 0 ? avail - labelW : (vis.empty() ? avail : std::floor(avail * 0.62f)));
    float h = o.height > 0 ? o.height
                           : (multiline ? 5 * lh + 2 * base.padding.y + 2 * base.border_width
                                        : (base.height > 0 ? base.height : lh + 2 * base.padding.y));
    Rect full = allocate({fieldW + labelW, h});
    Rect r{full.min, {full.min.x + fieldW, full.max.y}};

    WidgetState& ws = stateOf(id);
    ScrollState& sc = ws.sc;
    const BoxStyle sbs = style.resolve("scrollbar", cstr(o.cls), 0);
    const float bar = sbs.size + sbs.padding.x + 4.f;
    if (multiline) scrollBegin(sc, id, true);  // scrollbars and wheel first, so they win over text clicks

    Interact in = behavior(id, r, o.disabled);
    if ((in.hovered || in.held) && !sc.hit_v.contains(io.mouse_pos) && !sc.hit_h.contains(io.mouse_pos)) cursor_ = Cursor::IBeam;

    Rect inner = r.shrink(base.border_width);
    const bool wrapping = multiline && o.wrap;
    const float barV = multiline && sc.max_y > 0 ? bar : 0.f, barH = multiline && sc.max_x > 0 ? bar : 0.f;
    Rect area = multiline ? Rect{{inner.min.x + base.padding.x, inner.min.y + base.padding.y},
                                 {inner.max.x - base.padding.x - barV, inner.max.y - base.padding.y - barH}}
                          : Rect{{r.min.x + base.padding.x, r.min.y}, {r.max.x - base.padding.x, r.max.y}};
    auto originX = [&] { return area.min.x - sc.x; };
    auto originY = [&] { return multiline ? area.min.y - sc.y : r.min.y + (r.height() - lh) * 0.5f; };
    const float wrapW = wrapping ? std::max(area.width() - 2.f, 8.f) : 0.f;
    if (wrapping) sc.x = sc.tx = 0.f;  // wrapped text never scrolls sideways

    Lines lines;
    lines.build(fonts, text, multiline, wrapW, size);
    ws.caret = snap(text, ws.caret);
    ws.anchor = snap(text, ws.anchor);
    bool changed = false, moved = false;
    bool focused = focus_id_ == id && !o.disabled;
    if (!focused) ws.merge_ok = false;

    auto caretLineOf = [&](size_t caret) {  // visual line the caret is drawn on
        size_t k = lines.lineOf(caret);
        if (ws.eol_pos == caret && k > 0 && lines.v[k].b == caret && lines.v[k - 1].soft) --k;
        return k;
    };
    auto caretFromMouse = [&](Vec2 m, bool& eol) -> size_t {
        size_t k = 0;
        if (multiline) k = (size_t)std::clamp((int)std::floor((m.y - originY()) / lh), 0, (int)lines.count() - 1);
        size_t pos = byteAtX(fonts, text, lines.v[k].b, lines.v[k].e, m.x - originX(), size);
        eol = lines.v[k].soft && pos == lines.v[k].e;  // clicked past the end of a wrapped line: stay on it
        return pos;
    };

    // ---- mouse: place caret, drag to select, double click = word, triple click = line (paragraph)
    if (in.pressed) {
        focus_id_ = id;
        focused = true;
        ws.blink = 0;
        ws.selecting = true;
        bool eol = false;
        size_t pos = caretFromMouse(io.mouse_pos, eol);
        bool near = std::fabs(io.mouse_pos.x - ws.last_click_pos.x) < 5 && std::fabs(io.mouse_pos.y - ws.last_click_pos.y) < 5;
        ws.click_count = (time_ - ws.last_click_time < 0.4 && near) ? ws.click_count % 3 + 1 : 1;
        ws.last_click_time = time_;
        ws.last_click_pos = io.mouse_pos;
        if (ws.click_count == 2) {
            size_t lo, hi;
            wordRange(text, pos, lo, hi);
            ws.anchor = lo;
            ws.caret = hi;
            eol = false;
        } else if (ws.click_count == 3) {
            if (multiline) {
                size_t lo, hi;
                lines.paragraph(lines.lineOf(pos), lo, hi);
                ws.anchor = lo;
                ws.caret = hi;
            } else {
                ws.anchor = 0;
                ws.caret = text.size();
            }
            eol = false;
        } else if (io.shift) {
            ws.caret = pos;  // extend the existing selection
        } else {
            ws.caret = ws.anchor = pos;
        }
        ws.eol_pos = eol ? ws.caret : kNone;
        ws.pref_x = -1;
        moved = true;
    } else if (in.held && ws.selecting && ws.click_count == 1) {  // drag-select (double/triple click keep their word/line)
        bool eol = false;
        size_t pos = caretFromMouse(io.mouse_pos, eol);
        if (pos != ws.caret) { ws.caret = pos; ws.pref_x = -1; }
        ws.eol_pos = eol ? ws.caret : kNone;
        moved = true;
    }
    if (!in.held) ws.selecting = false;

    // ---- keyboard
    const bool composing = focused && !io.composition.empty();
    bool activity = false;
    if (focused) {
        auto lo = [&] { return std::min(ws.caret, ws.anchor); };
        auto hi = [&] { return std::max(ws.caret, ws.anchor); };
        auto hasSel = [&] { return ws.caret != ws.anchor; };
        auto key = [&](Key k) { return frame_keys_[std::to_underlying(k)]; };

        // Every edit goes through here: replaces [a, b) with `ins`, records it for undo and puts the caret after it.
        enum { kOther = 0, kTyping = 1, kBackspace = 2, kDelete = 3 };
        auto apply = [&](size_t a, size_t b, const string& ins, int kind) {
            EditRec rec;
            rec.pos = a;
            rec.removed = text.substr(a, b - a);
            rec.inserted = ins;
            rec.caret_before = ws.caret;
            rec.anchor_before = ws.anchor;
            rec.kind = kind;
            text.replace(a, b - a, ins);
            ws.caret = ws.anchor = a + ins.size();
            rec.caret_after = rec.anchor_after = ws.caret;
            rec.time = time_;
            ws.eol_pos = kNone;
            bool merged = false;
            if (ws.merge_ok && kind != kOther && !ws.undo.empty() && time_ - ws.undo.back().time < 1.5) {
                EditRec& p = ws.undo.back();
                if (p.kind == kind) {
                    if (kind == kTyping && p.removed.empty() && a == p.pos + p.inserted.size()) {
                        p.inserted += ins;
                        merged = true;
                    } else if (kind == kBackspace && p.inserted.empty() && a + rec.removed.size() == p.pos) {
                        p.pos = a;
                        p.removed = rec.removed + p.removed;
                        merged = true;
                    } else if (kind == kDelete && p.inserted.empty() && a == p.pos) {
                        p.removed += rec.removed;
                        merged = true;
                    }
                    if (merged) {
                        p.caret_after = p.anchor_after = ws.caret;
                        p.time = time_;
                    }
                }
            }
            if (!merged) {
                ws.undo.push_back(std::move(rec));
                if (ws.undo.size() > 200) ws.undo.erase(ws.undo.begin());
            }
            ws.redo.clear();
            ws.merge_ok = true;
            changed = true;
        };
        auto eraseSel = [&]() -> bool {
            if (!hasSel()) return false;
            apply(lo(), hi(), "", kOther);
            return true;
        };
        auto insert = [&](const string& s, int kind) { apply(lo(), hi(), s, hasSel() ? (int)kOther : kind); };
        auto undoOnce = [&] {
            if (ws.undo.empty()) return;
            EditRec rec = ws.undo.back();
            ws.undo.pop_back();
            if (rec.pos + rec.inserted.size() > text.size() || text.compare(rec.pos, rec.inserted.size(), rec.inserted) != 0) {
                ws.undo.clear();  // the application changed the text behind our back: the history no longer fits
                ws.redo.clear();
                return;
            }
            text.replace(rec.pos, rec.inserted.size(), rec.removed);
            ws.caret = rec.caret_before;
            ws.anchor = rec.anchor_before;
            ws.eol_pos = kNone;
            ws.redo.push_back(std::move(rec));
            ws.merge_ok = false;
            changed = moved = true;
        };
        auto redoOnce = [&] {
            if (ws.redo.empty()) return;
            EditRec rec = ws.redo.back();
            ws.redo.pop_back();
            if (rec.pos + rec.removed.size() > text.size() || text.compare(rec.pos, rec.removed.size(), rec.removed) != 0) {
                ws.undo.clear();
                ws.redo.clear();
                return;
            }
            text.replace(rec.pos, rec.removed.size(), rec.inserted);
            ws.caret = rec.caret_after;
            ws.anchor = rec.anchor_after;
            ws.eol_pos = kNone;
            ws.undo.push_back(std::move(rec));
            ws.merge_ok = false;
            changed = moved = true;
        };

        for (uint32_t cp : frame_chars_) {  // typed or IME-committed text
            if ((cp < 32 && !(cp == '\n' && multiline)) || cp == 127) continue;
            string enc;
            utf8Append(enc, cp);
            insert(enc, kTyping);
            ws.pref_x = -1;
            activity = true;
        }

        if (!composing) {  // while composing, the IME owns the editing keys
            const bool ctrl = io.ctrl, shift = io.shift;
            if (ctrl && key(Key::A)) { ws.anchor = 0; ws.caret = text.size(); ws.eol_pos = kNone; moved = true; }
            if (ctrl && (key(Key::C) || key(Key::X)) && hasSel()) {
                clipboardSet(text.substr(lo(), hi() - lo()));
                if (key(Key::X)) eraseSel();
            }
            if (ctrl && key(Key::V)) {
                string clip = clipboardGet(), clean;
                for (char c : clip) {
                    if (c == '\r') continue;
                    if (c == '\n') clean += multiline ? '\n' : ' ';
                    else if (c == '\t') clean += ' ';
                    else if ((unsigned char)c >= 32 && c != 127) clean += c;
                }
                if (!clean.empty()) { apply(lo(), hi(), clean, kOther); ws.pref_x = -1; }
            }
            if (ctrl) {
                if (!shift) for (int n = key(Key::Z); n > 0; --n) undoOnce();
                else for (int n = key(Key::Z); n > 0; --n) redoOnce();
                for (int n = key(Key::Y); n > 0; --n) redoOnce();
            }
            for (int n = key(Key::Enter); n > 0; --n) {
                if (multiline) insert("\n", kOther);
                else { focus_id_ = 0; break; }
            }
            for (int n = key(Key::Backspace); n > 0; --n) {
                if (eraseSel()) continue;
                if (ws.caret == 0) break;
                if (ctrl) apply(wordLeft(text, ws.caret), ws.caret, "", kOther);
                else apply(prevPos(text, ws.caret), ws.caret, "", kBackspace);
            }
            for (int n = key(Key::Delete); n > 0; --n) {
                if (eraseSel()) continue;
                if (ws.caret >= text.size()) break;
                if (ctrl) apply(ws.caret, wordRight(text, ws.caret), "", kOther);
                else apply(ws.caret, nextPos(text, ws.caret), "", kDelete);
            }

            lines.build(fonts, text, multiline, wrapW, size);  // the text may have changed
            auto moveTo = [&](size_t p) {
                ws.eol_pos = kNone;  // callers that land at the end of a wrapped line set it again
                ws.caret = p;
                if (!shift) ws.anchor = p;
                moved = true;
            };
            for (int n = key(Key::Left); n > 0; --n) {
                if (hasSel() && !shift) moveTo(lo());
                else moveTo(ctrl ? wordLeft(text, ws.caret) : prevPos(text, ws.caret));
                ws.pref_x = -1;
            }
            for (int n = key(Key::Right); n > 0; --n) {
                if (hasSel() && !shift) moveTo(hi());
                else moveTo(ctrl ? wordRight(text, ws.caret) : nextPos(text, ws.caret));
                ws.pref_x = -1;
            }
            if (multiline) {
                auto vertical = [&](int dir) {
                    size_t k = caretLineOf(ws.caret);
                    if (ws.pref_x < 0) ws.pref_x = xAt(fonts, text, lines.v[k].b, ws.caret, size);
                    if (dir < 0 && k == 0) moveTo(0);
                    else if (dir > 0 && k + 1 >= lines.count()) moveTo(text.size());
                    else {
                        size_t nk = dir < 0 ? k - 1 : k + 1;
                        size_t p = byteAtX(fonts, text, lines.v[nk].b, lines.v[nk].e, ws.pref_x, size);
                        moveTo(p);
                        if (lines.v[nk].soft && p == lines.v[nk].e) ws.eol_pos = p;  // stay on that wrapped line
                    }
                };
                for (int n = key(Key::Up); n > 0; --n) vertical(-1);
                for (int n = key(Key::Down); n > 0; --n) vertical(+1);
            }
            if (key(Key::Home)) { moveTo(ctrl ? 0 : lines.v[caretLineOf(ws.caret)].b); ws.pref_x = -1; }
            if (key(Key::End)) {
                if (ctrl) moveTo(text.size());
                else {
                    size_t k = caretLineOf(ws.caret);
                    moveTo(lines.v[k].e);
                    if (lines.v[k].soft) ws.eol_pos = ws.caret;  // End on a wrapped line stays at the end of that line
                }
                ws.pref_x = -1;
            }
            if (key(Key::Escape)) focus_id_ = 0;
            for (int k = 0; k < std::to_underlying(Key::Count); ++k) activity |= frame_keys_[k] > 0;
        }
        activity |= changed || moved;
        ws.blink = activity ? 0.f : ws.blink + io.dt;
        if (moved && !changed) ws.merge_ok = false;  // moving the caret ends a typing run
    }
    lines.build(fonts, text, multiline, wrapW, size);
    ws.caret = snap(text, ws.caret);
    ws.anchor = snap(text, ws.anchor);

    // ---- keep the caret visible
    const string& comp = io.composition;
    float comp_w = composing ? fonts.measure(comp, size).x : 0.f;
    size_t caretLine = caretLineOf(ws.caret);
    float caretX = xAt(fonts, text, lines.v[caretLine].b, ws.caret, size) +
                   (composing ? fonts.measure(string_view(comp).substr(0, compositionBytes(comp, io.composition_cursor)), size).x : 0.f);
    if (focused && (moved || changed || ws.selecting || composing)) {
        if (!wrapping) {
            float aw = area.width();
            if (caretX - sc.x > aw - 2) sc.x = sc.tx = caretX - aw + 2;
            if (caretX - sc.x < 0) sc.x = sc.tx = caretX;
        }
        if (multiline) {
            float ly = (float)caretLine * lh;
            if (ly < sc.y) sc.y = sc.ty = ly;
            if (ly + lh > sc.y + area.height()) sc.y = sc.ty = ly + lh - area.height();
        }
    }
    if (!multiline) {
        float textW = fonts.measure(text, size).x + comp_w;
        sc.x = std::clamp(sc.x, 0.f, std::max(0.f, textW - area.width() + 2));
        sc.tx = sc.x;
    }
    sc.x = std::max(sc.x, 0.f);
    sc.y = std::max(sc.y, 0.f);

    // ---- draw
    uint32_t st = (in.hovered ? (uint32_t)StateHover : 0u) | (focused ? (uint32_t)StateFocus : 0u) | (o.disabled ? (uint32_t)StateDisabled : 0u);
    BoxStyle s = animStyle(id, "input", o.cls, st);
    drawBox(w.fg, r, s);
    DrawList& dl = w.fg;
    const float ox = originX(), oy = originY();
    dl.pushClip({area.min.x, inner.min.y, area.max.x, inner.max.y - barH});

    int first = 0, last = (int)lines.count() - 1;
    if (multiline) {
        first = std::max(0, (int)std::floor((inner.min.y - oy) / lh));
        last = std::min(last, (int)std::floor((inner.max.y - oy) / lh));
    }
    const size_t sel_lo = std::min(ws.caret, ws.anchor), sel_hi = std::max(ws.caret, ws.anchor);
    for (int k = first; k <= last; ++k) {
        float y = multiline ? oy + (float)k * lh : oy;
        const VLine& vl = lines.v[(size_t)k];
        size_t b = vl.b, e = vl.e;
        string_view line = string_view(text).substr(b, e - b);
        if (focused && !composing && sel_hi > sel_lo && sel_lo <= e && sel_hi >= b) {
            size_t a = std::max(sel_lo, b), z = std::min(sel_hi, e);
            bool through_newline = !vl.soft && sel_hi > e && (size_t)k + 1 < lines.count();
            float x0 = ox + xAt(fonts, text, b, a, size);
            float x1 = ox + xAt(fonts, text, b, z, size) + (through_newline ? 6.f : 0.f);
            if (x1 > x0) dl.addRect({x0, y, x1, y + lh}, s.selection, 0.f);
        }
        if (composing && (size_t)k == caretLine) {
            size_t col = ws.caret - b;
            string_view pre = line.substr(0, col), post = line.substr(col);
            float xp = ox + fonts.measure(pre, size).x;
            dl.addText(fonts, size, {ox, y}, s.color, pre);
            dl.addText(fonts, size, {xp, y}, s.color, comp);
            dl.addRect({xp, y + lh - 2.f, xp + comp_w, y + lh - 1.f}, s.color, 0.f);  // preedit underline
            dl.addText(fonts, size, {xp + comp_w, y}, s.color, post);
        } else {
            dl.addText(fonts, size, {ox, y}, s.color, line);
        }
    }
    if (focused) {
        float cx = ox + caretX;
        float cy = multiline ? oy + (float)caretLine * lh : oy;
        ime_active_ = true;
        ime_rect_ = {cx, cy, cx + 1.f, cy + lh};
        if (std::fmod(ws.blink, 1.06f) < 0.53f) dl.addRect({cx, cy + 1.f, cx + 1.5f, cy + lh - 1.f}, s.accent, 0.5f);
    }
    dl.popClip();

    if (multiline) {  // scrollbars and the extents they need
        float maxW = 0;
        if (!wrapping) {
            for (size_t k = 0; k < lines.count(); ++k) {
                float lw = xAt(fonts, text, lines.v[k].b, lines.v[k].e, size);
                if (composing && k == caretLine) lw += comp_w;
                maxW = std::max(maxW, lw);
            }
        }
        Vec2 content{wrapping ? 0.f : maxW + 2 * base.padding.x + 4.f, (float)lines.count() * lh + 2 * base.padding.y};
        scrollEnd(sc, id, dl, inner, content, sbs, 0.f, 0.f);
        registerWheelRegion(id, inner.intersect(w.content_clip), sc);
    }

    if (!vis.empty())
        w.fg.addText(fonts, size, {r.max.x + gap, r.min.y + (multiline ? base.padding.y : (r.height() - ts.y) * 0.5f)}, base.color, vis);
    return changed;
}

}  // namespace cx::gui
