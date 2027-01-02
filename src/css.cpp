#include "css.hpp"
#include "icon.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "color.hpp"
#include "cx/gui/ui.hpp"
#include "file.hpp"
#include "image.hpp"
#include "motion.hpp"
#include "style.hpp"

namespace cx::gui {

using namespace detail;

namespace {

using Unit = Length::Unit;

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f'; }

bool isName(char c) {
    unsigned char u = static_cast<unsigned char>(c);
    return u >= 0x80 || std::isalnum(u) || c == '-' || c == '_';
}

std::string trim(const std::string& s) {
    std::size_t a = 0;
    std::size_t b = s.size();
    while (a < b && isSpace(s[a])) ++a;
    while (b > a && isSpace(s[b - 1])) --b;
    return s.substr(a, b - a);
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::vector<std::string> split(const std::string& s, char separator) {
    std::vector<std::string> out(1);
    for (char c : s) {
        if (c == separator)
            out.emplace_back();
        else
            out.back() += c;
    }
    return out;
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> out;
    std::string word;
    int depth = 0;
    for (char c : s + " ") {
        if (c == '(') ++depth;
        if (c == ')') --depth;
        if (!isSpace(c) || depth > 0) {
            word += c;
        } else if (!word.empty()) {
            out.push_back(word);
            word.clear();
        }
    }
    if (!word.empty()) out.push_back(word);
    return out;
}

std::vector<std::string> splitTop(const std::string& s) {
    std::vector<std::string> out(1);
    int depth = 0;
    for (char c : s) {
        if (c == '(') ++depth;
        if (c == ')') --depth;
        if (c == ',' && depth == 0)
            out.emplace_back();
        else
            out.back() += c;
    }
    for (std::string& part : out) part = trim(part);
    return out;
}

constexpr std::size_t kMaxValue = 4096;

bool usesVariable(const std::string& s) { return s.find("var(") != std::string::npos; }

bool substitute(const std::string& s, const std::map<std::string, std::string>& variables, std::string& out, std::string& missing, int depth = 0) {
    if (depth > 16) return false;
    for (std::size_t i = 0; i < s.size();) {
        if (s.compare(i, 4, "var(") != 0 || (i > 0 && isName(s[i - 1]))) {
            out += s[i++];
            if (out.size() > kMaxValue) return false;
            continue;
        }
        std::size_t end = i + 4;
        for (int open = 1; end < s.size(); ++end) {
            if (s[end] == '(') ++open;
            if (s[end] == ')' && --open == 0) break;
        }
        if (end >= s.size()) return false;
        std::string inside = s.substr(i + 4, end - i - 4);
        std::size_t comma = inside.find(',');
        std::string name = trim(inside.substr(0, comma));
        auto found = variables.find(name);
        if (found != variables.end()) {
            if (!substitute(found->second, variables, out, missing, depth + 1)) return false;
        } else if (comma != std::string::npos) {
            if (!substitute(trim(inside.substr(comma + 1)), variables, out, missing, depth + 1)) return false;
        } else {
            missing = name;
            return false;
        }
        i = end + 1;
    }
    return out.size() <= kMaxValue;
}

bool parseNumber(const std::string& s, float& value, std::string& rest) {
    std::size_t i = 0;
    bool negative = false;
    if (i < s.size() && (s[i] == '-' || s[i] == '+')) negative = s[i++] == '-';
    double number = 0;
    double place = 1;
    bool digits = false;
    bool fraction = false;
    for (; i < s.size(); ++i) {
        if (s[i] >= '0' && s[i] <= '9') {
            digits = true;
            if (fraction)
                number += (s[i] - '0') * (place /= 10);
            else
                number = number * 10 + (s[i] - '0');
        } else if (s[i] == '.' && !fraction) {
            fraction = true;
        } else {
            break;
        }
    }
    if (!digits || number > 1e6) return false;
    value = static_cast<float>(negative ? -number : number);
    rest = s.substr(i);
    return true;
}

bool parsePlain(const std::string& s, float& value) {
    std::string rest;
    return parseNumber(s, value, rest) && rest.empty();
}

enum Allow { kAuto = 1, kPercent = 2, kNegative = 4 };

bool parseLength(const std::string& s, Length& out, int allow) {
    if (s == "auto") {
        out = Length{};
        return (allow & kAuto) != 0;
    }
    std::string unit;
    float value = 0;
    if (!parseNumber(s, value, unit)) return false;
    if (value < 0 && !(allow & kNegative)) return false;
    if (unit == "px" || (unit.empty() && value == 0))
        out = Length{value, Unit::Px};
    else if (unit == "em")
        out = Length{value, Unit::Em};
    else if (unit == "%" && (allow & kPercent))
        out = Length{value, Unit::Percent};
    else
        return false;
    return true;
}

template <class T>
bool pick(const std::string& s, std::initializer_list<std::pair<const char*, T>> names, T& out) {
    for (const auto& [name, value] : names)
        if (s == name) {
            out = value;
            return true;
        }
    return false;
}

const std::initializer_list<std::pair<const char*, Align>> kItems = {
    {"start", Align::Start}, {"flex-start", Align::Start}, {"center", Align::Center}, {"end", Align::End}, {"flex-end", Align::End}, {"stretch", Align::Stretch}};

const char* const kTypes[] = {"window", "column", "row", "button", "checkbox", "label", "input", "scroll", "menubar", "menu", "item", "image", "titlebar", "titlebutton", "slider", "progress", "dropdown", "option", "textarea", "editor", "radio", "radioitem", "scrollbar", "separator", "tabs", "tabbar", "tabbutton", "tabpage", "pages", "list", "listitem", "dialog", "floating", "tooltip", "contextmenu", "spin", "toggle", "collapse", "splitter", "hsplit", "vsplit", "statusbar", "toasts", "toast", "table", "tablehead", "tablecolumn", "tablerow", "tree", "treeitem", "icon", "spacer", "grid", "sidebar", "radiogroup"};
const char* const kStates[] = {"hover", "active", "focus", "disabled", "checked", "first-child", "last-child", "root", "placeholder", "expanded", "collapsed"};
const char* const kSides[] = {"top", "right", "bottom", "left"};
const char* const kParts[] = {"box", "dot", "mark", "label", "track", "fill", "thumb", "arrow", "caret", "selection", "shortcut", "popup", "minimize", "maximize", "close", "backdrop", "title", "body", "up", "down", "header", "handle", "indent", "dirty", "line-number", "current-line", "bracket", "token"};
const char* const kPartStates[] = {"hover", "active", "focus", "disabled", "checked"};

bool hasPart(const std::string& type, const std::string& part) {
    static const std::pair<const char*, const char*> owners[] = {
        {"radio", " box dot label "},     {"checkbox", " box mark label "}, {"toggle", " track thumb label "}, {"collapse", " header arrow body "}, {"splitter", " handle "}, {"tablecolumn", " arrow handle "}, {"treeitem", " indent arrow "}, {"hsplit", " handle "}, {"vsplit", " handle "},   {"slider", " track fill thumb "},       {"progress", " track fill "},
        {"dropdown", " arrow popup "},       {"scrollbar", " thumb "},           {"input", " caret selection "}, {"spin", " caret selection up down "},         {"textarea", " caret selection "}, {"editor", " caret selection line-number current-line bracket token "},
        {"item", " shortcut arrow mark "}, {"menu", " popup arrow shortcut "}, {"titlebar", " minimize maximize close "}, {"option", " mark "}, {"dialog", " backdrop title close body "}, {"floating", " backdrop body "}, {"tabbutton", " close dirty "}};
    for (const auto& [owner, list] : owners)
        if (type == owner) return std::string(list).find(" " + part + " ") != std::string::npos;
    return type.empty();
}

const char* const kBaseSheet =
    "window { background: #ffffff; color: #1f2328; accent-color: #3b6cf6; }"
    "*:disabled { color: #b6bbc4; }"
    "titlebar { background: #f3f4f6; border-bottom: 1px solid #e3e6eb; }"
    "titlebutton { width: 40px; font-size: 10px; }"
    "titlebar::minimize:hover, titlebar::maximize:hover { background: #e5e7eb; }"
    "titlebar::minimize:active, titlebar::maximize:active { background: #d8dce3; }"
    "titlebar::close:hover { background: #c42b1c; color: #ffffff; }"
    "titlebar::close:active { background: #a52619; color: #ffffff; }"
    "menubar { background: #f3f4f6; border-bottom: 1px solid #e3e6eb; }"
    "menubar > menu { padding: 6px 10px; border-radius: 4px; }"
    "menubar > menu:hover { background: #e8ebf0; }"
    "menu::popup, dropdown::popup { background: #ffffff; border: 1px solid #d8dce3; border-radius: 8px; padding: 4px; box-shadow: 0 4px 12px rgba(0, 0, 0, 0.08); }"
    "menu::popup { margin-top: 2px; }"
    "menu menu::popup { margin: 0 2px; }"
    "dropdown::popup { margin-top: 4px; margin-bottom: 4px; }"
    "item, option { padding: 6px 10px; border-radius: 4px; }"
    "option:checked { background: #eef2fe; }"
    "item:hover, option:hover { background: accentcolor; color: #ffffff; }"
    "item:disabled { color: #a3a9b3; }"
    "item::shortcut { color: #6b7280; }"
    "item:hover::shortcut { color: #ffffff; }"
    "item:disabled::shortcut { color: #a3a9b3; }"
    "item::arrow { width: 6px; height: 10px; stroke-width: 1.5px; mark-shape: chevron-right; color: #6b7280; }"
    "item:hover::arrow { color: #ffffff; }"
    "item::mark, option::mark { width: 10px; height: 8px; stroke-width: 2px; mark-shape: check; color: transparent; }"
    "item:checked::mark { color: currentcolor; }"
    "option:checked::mark { color: accentcolor; }"
    "option:checked:hover::mark { color: #ffffff; }"
    "separator { color: #e3e6eb; }"
    "tabbar { gap: 0; border-bottom: 1px solid #e3e6eb; }"
    "tabbutton { padding: 7px 14px; color: #6b7280; border-bottom: 2px solid transparent; }"
    "tabbutton:hover { color: #1f2328; }"
    "tabbutton:checked { color: #1f2328; border-bottom-color: accentcolor; }"
    "tabbutton:focus { outline: 2px solid accentcolor; outline-offset: -2px; }"
    "tabbutton:disabled { color: #b6bbc4; }"
    "tabbutton::close { width: 16px; height: 16px; padding: 4px; margin-left: 6px; margin-right: -6px; mark-shape: cross; stroke-width: 1.5px; color: #6b7280; border-radius: 4px; }"
    "tabbutton::close:hover { background: #e3e6eb; color: #1f2328; }"
    "tabbutton::close:active { background: #d8dce3; }"
    "tabbutton::dirty { width: 8px; height: 8px; margin-left: 6px; margin-right: -6px; border-radius: 4px; background: currentcolor; }"
    "tabpage { padding-top: 12px; }"
    "spacer { flex: 1; }"
    "list { background: #ffffff; border: 1px solid #c9ced6; border-radius: 6px; padding: 4px; }"
    "list:focus { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "list:disabled { background: #f3f4f6; border-color: #e3e6eb; }"
    "list > scrollbar { margin-left: 4px; }"
    "listitem { padding: 6px 10px; border-radius: 4px; }"
    "listitem:hover { background: #f1f3f5; }"
    "listitem:checked { background: accentcolor; color: #ffffff; }"
    "listitem:disabled:checked { background: #d8dce3; color: #ffffff; }"
    "table { background: #ffffff; border: 1px solid #c9ced6; border-radius: 6px; padding: 1px; }"
    "table:focus { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "table:disabled { background: #f3f4f6; border-color: #e3e6eb; }"
    "tablehead { background: #f6f7f9; border-bottom: 1px solid #e3e6eb; border-top-left-radius: 5px; border-top-right-radius: 5px; }"
    "tablecolumn { padding: 7px 10px; gap: 6px; color: #6b7280; font-weight: bold; }"
    "tablecolumn:hover { background: #eceef2; }"
    "tablecolumn:active { background: #e1e4e9; }"
    "tablecolumn:checked { color: #1f2328; }"
    "tablecolumn::arrow { width: 8px; height: 5px; stroke-width: 1.5px; color: accentcolor; }"
    "tablecolumn::handle { width: 1px; margin: 6px 0; background: #e3e6eb; }"
    "tablecolumn::handle:hover, tablecolumn::handle:active { background: accentcolor; }"
    "tablerow { padding: 6px 0; }"
    "tablerow:hover { background: #f1f3f5; }"
    "tablerow:checked { background: #eef2fe; }"
    "table:focus tablerow:checked { background: accentcolor; color: #ffffff; }"
    "tablerow:disabled:checked { background: #e6e8ec; color: #9aa1ac; }"
    "table > scrollbar { margin: 2px; }"
    "tree { background: #ffffff; border: 1px solid #c9ced6; border-radius: 6px; padding: 4px; }"
    "tree:focus { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "tree:disabled { background: #f3f4f6; border-color: #e3e6eb; }"
    "tree > scrollbar { margin-left: 4px; }"
    "treeitem { padding: 5px 8px; gap: 6px; border-radius: 4px; }"
    "treeitem:hover { background: #f1f3f5; }"
    "treeitem:checked { background: accentcolor; color: #ffffff; }"
    "treeitem:disabled:checked { background: #d8dce3; color: #ffffff; }"
    "treeitem::indent { width: 16px; }"
    "treeitem::arrow { width: 10px; height: 10px; padding: 1px 3px; stroke-width: 1.5px; color: #6b7280; }"
    "treeitem:expanded::arrow { padding: 3px 1px; }"
    "treeitem:checked::arrow { color: #ffffff; }"
    "dialog { background: #ffffff; border-radius: 8px; padding: 20px; box-shadow: 0 8px 24px rgba(0, 0, 0, 0.18); }"
    "dialog::backdrop { background: rgba(0, 0, 0, 0.35); }"
    "dialog::title { font-weight: bold; font-size: 17px; margin-bottom: 12px; }"
    "dialog::close { width: 24px; height: 24px; padding: 6px; margin-left: 12px; margin-bottom: 12px; mark-shape: cross; stroke-width: 1.5px; color: #6b7280; border-radius: 4px; }"
    "dialog::close:hover { background: #f1f3f5; color: #1f2328; }"
    "dialog::close:active { background: #e3e6eb; }"
    "dialog::close:focus { outline: 2px solid accentcolor; outline-offset: 1px; }"
    "dialog.ask { min-width: 320px; max-width: 520px; }"
    "floating { background: #ffffff; border: 1px solid #d8dce3; border-radius: 8px; padding: 6px; margin: 8px; box-shadow: 0 4px 12px rgba(0, 0, 0, 0.08); }"
    "dialog.ask .message { margin-bottom: 20px; }"
    "dialog.ask .buttons { justify-content: end; gap: 8px; }"
    "dialog.ask button.default { background: accentcolor; border-color: accentcolor; color: #ffffff; }"
    "dialog.ask button.default:hover { background: #2f5fe0; border-color: #2f5fe0; }"
    "dialog.ask button.default:active { background: #2752c8; border-color: #2752c8; }"
    "tooltip { background: #1f2937; color: #ffffff; font-size: 13px; font-weight: normal; padding: 6px 8px; border-radius: 6px; box-shadow: 0 4px 12px rgba(0, 0, 0, 0.18); max-width: 280px; show-delay: 500ms; }"
    "button { background: #f6f7f9; border: 1px solid #d0d4db; border-radius: 6px; padding: 5px 11px; }"
    "button:hover { background: #eceef2; }"
    "button:active { background: #e1e4e9; }"
    "button:focus { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "sidebar { background: #f6f7f9; padding: 6px; gap: 2px; }"
    "sidebar > button { background: transparent; border-width: 0; text-align: left; }"
    "sidebar > button:hover { background: #eceef2; }"
    "sidebar > button:checked { background: #e3e9fd; color: accentcolor; }"
    "input, textarea, editor, spin { background: #ffffff; border: 1px solid #c9ced6; border-radius: 6px; }"
    "input:hover, textarea:hover, editor:hover, spin:hover { border-color: #9aa1ac; }"
    "input:focus, textarea:focus, editor:focus, spin:focus { border-color: accentcolor; }"
    "input:disabled, textarea:disabled, editor:disabled, spin:disabled { background: #f3f4f6; border-color: #e3e6eb; }"
    "input:placeholder, textarea:placeholder { color: #9ca3af; }"
    "input::caret, textarea::caret, editor::caret, spin::caret { width: 1.5px; }"
    "input::selection, textarea::selection, editor::selection, spin::selection { background: #e5e7eb; }"
    "input:focus::selection, textarea:focus::selection, editor:focus::selection, spin:focus::selection { background: #cfdcfd; }"
    "editor::line-number { color: #9ca3af; padding: 0 12px 0 4px; }"
    "editor::current-line { background: #f3f4f6; }"
    "editor::bracket { background: #dbe3f5; border-radius: 2px; }"
    "spin::up, spin::down { width: 22px; border-left: 1px solid #e3e6eb; color: #6b7280; stroke-width: 1.5px; }"
    "spin::up { padding: 5px 7px 2px 7px; mark-shape: chevron-up; border-top-right-radius: 5px; }"
    "spin::down { padding: 2px 7px 5px 7px; mark-shape: chevron-down; border-bottom-right-radius: 5px; }"
    "spin::up:hover, spin::down:hover { background: #f1f3f5; color: #1f2328; }"
    "spin::up:active, spin::down:active { background: #e6e8ec; }"
    "spin::up:disabled, spin::down:disabled { color: #c4c9d1; background: transparent; }"
    "checkbox::box { width: 16px; height: 16px; border: 1.5px solid #9aa1ac; border-radius: 4px; background: #ffffff; }"
    "checkbox:hover::box { border-color: #6b7280; }"
    "checkbox:checked::box { background: accentcolor; border-color: accentcolor; }"
    "checkbox:focus::box { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "checkbox:disabled::box { background: #e6e8ec; border-color: #d8dce3; }"
    "checkbox::mark { width: 10px; height: 8px; stroke-width: 2px; mark-shape: check; color: transparent; }"
    "checkbox:checked::mark { color: #ffffff; }"
    "checkbox:disabled:checked::mark { color: #b6bbc4; }"
    "toggle::track { width: 34px; height: 20px; padding: 2px; border-radius: 10px; background: #d0d4db; }"
    "toggle:hover::track { background: #b6bbc4; }"
    "toggle:checked::track { background: accentcolor; }"
    "toggle:focus::track { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "toggle:disabled::track { background: #e6e8ec; }"
    "toggle:disabled:checked::track { background: #b9cdfb; }"
    "toggle::thumb { width: 16px; height: 16px; border-radius: 8px; background: #ffffff; box-shadow: 0 1px 2px rgba(0, 0, 0, 0.2); }"
    "toggle:disabled::thumb { background: #f6f7f9; box-shadow: none; }"
    "collapse::header { padding: 8px 10px; gap: 8px; border-radius: 6px; font-weight: bold; }"
    "collapse:hover::header { background: #f1f3f5; }"
    "collapse:active::header { background: #e6e8ec; }"
    "collapse:focus::header { outline: 2px solid accentcolor; }"
    "collapse::arrow { width: 10px; height: 10px; padding: 0 2px; stroke-width: 1.5px; mark-shape: chevron-right; color: #6b7280; }"
    "collapse:checked::arrow { padding: 2px 0; mark-shape: chevron-down; }"
    "collapse:disabled::arrow { color: #b6bbc4; }"
    "collapse::body { padding: 4px 10px 8px 28px; }"
    "splitter::handle { width: 1px; height: 1px; background: #e3e6eb; }"
    "splitter::handle:hover, splitter::handle:active { background: accentcolor; }"
    "splitter:focus::handle { background: accentcolor; }"
    "splitter:disabled::handle { background: #eef0f3; }"
    "toasts { padding: 16px; gap: 8px; }"
    "toast { background: #1f2328; color: #ffffff; font-size: 14px; font-weight: normal; padding: 10px 14px; border-radius: 8px; box-shadow: 0 4px 16px rgba(0, 0, 0, 0.16); max-width: 320px; }"
    "toast:hover { background: #2d333b; }"
    "statusbar { padding: 4px 12px; gap: 16px; align-items: center; background: #f3f4f6; border-top: 1px solid #e3e6eb; color: #6b7280; font-size: 13px; }"
    "radio::box { width: 16px; height: 16px; border: 1.5px solid #9aa1ac; border-radius: 50%; background: #ffffff; }"
    "radio:hover::box { border-color: #6b7280; }"
    "radio:checked::box { background: accentcolor; border-color: accentcolor; }"
    "radio:focus::box { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "radio:disabled::box { background: #f3f4f6; border-color: #d8dce3; }"
    "radio:disabled:checked::box { background: #d8dce3; }"
    "radio::dot { width: 6px; height: 6px; border-radius: 50%; }"
    "radio:checked::dot { background: #ffffff; }"
    "radioitem { padding: 6px 8px; border-radius: 6px; }"
    "radioitem:hover { background: #f1f3f5; }"
    "radioitem:checked { background: #e8efff; }"
    "radioitem:focus { outline: 2px solid accentcolor; outline-offset: 2px; }"
    "slider { height: 16px; }"
    "slider::track { height: 4px; background: #e3e6eb; border-radius: 2px; }"
    "progress::track { background: #e3e6eb; border-radius: 3px; }"
    "slider::fill, progress::fill { background: accentcolor; border-radius: 999px; }"
    "slider::thumb { width: 16px; height: 16px; border-radius: 50%; background: #ffffff; border: 2px solid accentcolor; }"
    "slider:hover::thumb { background: #f3f6ff; }"
    "slider:active::thumb { background: #e8efff; }"
    "slider:focus::thumb { box-shadow: 0 0 0 3px rgba(59, 108, 246, 0.25); }"
    "dropdown { background: #ffffff; border: 1px solid #c9ced6; border-radius: 6px; padding: 5px 11px; }"
    "dropdown:hover { background: #ffffff; border-color: #9aa1ac; }"
    "dropdown:focus { border-color: accentcolor; }"
    "dropdown:disabled { background: #f3f4f6; border-color: #e3e6eb; }"
    "dropdown::arrow { width: 10px; height: 6px; stroke-width: 1.5px; mark-shape: chevron-down; color: #6b7280; }"
    "scrollbar { width: 5px; margin-left: 8px; background: transparent; }"
    "scrollbar::thumb { min-height: 20px; background: #c4c9d1; border-radius: 3px; }"
    "scrollbar:hover::thumb { background: #9aa1ac; }"
    "scrollbar:active::thumb { background: #6b7280; }"
    "window > scrollbar { margin-left: 0; margin-right: 2px; }"
    "dropdown > scrollbar, textarea > scrollbar, editor > scrollbar { margin-left: 0; }"
    "icon.info { color: #3b6cf6; }"
    "icon.warning { color: #d97706; }"
    "icon.error { color: #e5484d; }"
    "icon.success { color: #16a34a; }"
    "icon.help { color: #6b7280; }"
    "icon:disabled { color: #b6bbc4; }";

char colorRef(const std::string& s) { return s == "currentcolor" ? 'c' : s == "accentcolor" ? 'a' : 0; }

bool parseColorOrRef(const std::string& s, Color& out, char& ref) {
    ref = colorRef(s);
    if (!ref) return parseColor(s, out);
    out = Color{0, 0, 0, 0};
    return true;
}

template <std::size_t N>
bool oneOf(const std::string& s, const char* const (&list)[N]) {
    return std::any_of(std::begin(list), std::end(list), [&](const char* item) { return s == item; });
}

std::function<void(Layout&)> parseProperty(const std::string& name, const std::string& value, bool& known) {
    known = true;
    const struct {
        const char* name;
        Length Layout::*field;
        int allow;
    } lengths[] = {
        {"width", &Layout::width, kAuto | kPercent},         {"height", &Layout::height, kAuto | kPercent},
        {"min-width", &Layout::min_width, kAuto | kPercent}, {"min-height", &Layout::min_height, kAuto | kPercent},
        {"max-width", &Layout::max_width, kPercent},         {"max-height", &Layout::max_height, kPercent},
        {"row-gap", &Layout::row_gap, 0},                    {"column-gap", &Layout::column_gap, 0},
        {"flex-basis", &Layout::basis, kAuto | kPercent},
    };
    for (const auto& l : lengths) {
        if (name != l.name) continue;
        Length parsed;
        if (std::string(l.name).compare(0, 4, "max-") == 0 && value == "none") return [field = l.field](Layout& s) { s.*field = Length{}; };
        if (!parseLength(value, parsed, l.allow)) return nullptr;
        return [field = l.field, parsed](Layout& s) { s.*field = parsed; };
    }

    for (int i = 0; i < 4; ++i) {
        std::string side = kSides[i];
        Length parsed;
        if (name == side) {
            if (!parseLength(value, parsed, kAuto | kPercent | kNegative)) return nullptr;
            return [i, parsed](Layout& s) { s.inset[i] = parsed; };
        }
        if (name == "margin-" + side) {
            if (!parseLength(value, parsed, kAuto | kNegative)) return nullptr;
            return [i, parsed](Layout& s) { s.margin[i] = parsed; };
        }
        if (name == "padding-" + side) {
            if (!parseLength(value, parsed, 0)) return nullptr;
            return [i, parsed](Layout& s) { s.padding[i] = parsed; };
        }
    }

    std::vector<std::string> parts = words(value);
    if (name == "margin" || name == "padding" || name == "inset") {
        int allow = name == "margin" ? kAuto | kNegative : name == "inset" ? kAuto | kPercent | kNegative : 0;
        std::vector<Length> v(parts.size());
        if (parts.empty() || parts.size() > 4) return nullptr;
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (!parseLength(parts[i], v[i], allow)) return nullptr;
        if (v.size() == 1) v.push_back(v[0]);
        if (v.size() == 2) v.push_back(v[0]);
        if (v.size() == 3) v.push_back(v[1]);
        return [name, v](Layout& s) {
            Length* target = name == "margin" ? s.margin : name == "inset" ? s.inset : s.padding;
            for (std::size_t i = 0; i < 4; ++i) target[i] = v[i];
        };
    }
    if (name == "gap") {
        Length row;
        if (parts.empty() || parts.size() > 2 || !parseLength(parts[0], row, 0)) return nullptr;
        Length column = row;
        if (parts.size() == 2 && !parseLength(parts[1], column, 0)) return nullptr;
        return [row, column](Layout& s) {
            s.row_gap = row;
            s.column_gap = column;
        };
    }
    if (name == "flex-grow" || name == "flex-shrink") {
        float v = 0;
        if (!parsePlain(value, v) || v < 0) return nullptr;
        if (name == "flex-grow") return [v](Layout& s) { s.grow = v; };
        return [v](Layout& s) { s.shrink = v; };
    }
    if (name == "flex") {
        float grow = 1;
        float shrink = 1;
        Length basis{0, Unit::Percent};
        if (value == "none") {
            grow = shrink = 0;
            basis = Length{};
        } else if (value == "auto") {
            basis = Length{};
        } else {
            if (parts.empty() || parts.size() > 3 || !parsePlain(parts[0], grow) || grow < 0) return nullptr;
            bool has_shrink = parts.size() > 1 && parsePlain(parts[1], shrink);
            if (has_shrink && shrink < 0) return nullptr;
            if (!has_shrink) shrink = 1;
            std::size_t next = has_shrink ? 2 : 1;
            if (next < parts.size() && !parseLength(parts[next++], basis, kAuto | kPercent)) return nullptr;
            if (next < parts.size()) return nullptr;
        }
        return [grow, shrink, basis](Layout& s) {
            s.grow = grow;
            s.shrink = shrink;
            s.basis = basis;
        };
    }
    if (name == "align-items" || name == "align-self") {
        Align align = Align::Auto;
        if (!(name == "align-self" && value == "auto") && !pick(value, kItems, align)) return nullptr;
        if (name == "align-items") return [align](Layout& s) { s.align_items = align; };
        return [align](Layout& s) { s.align_self = align; };
    }
    if (name == "justify-content") {
        Justify v{};
        if (!pick<Justify>(value,
                           {{"start", Justify::Start}, {"flex-start", Justify::Start}, {"center", Justify::Center}, {"end", Justify::End}, {"flex-end", Justify::End},
                            {"space-between", Justify::Between}, {"space-around", Justify::Around}, {"space-evenly", Justify::Evenly}},
                           v))
            return nullptr;
        return [v](Layout& s) { s.justify = v; };
    }
    if (name == "flex-direction") {
        Flow v{};
        if (!pick<Flow>(value, {{"row", Flow::Row}, {"column", Flow::Column}, {"row-reverse", Flow::RowReverse}, {"column-reverse", Flow::ColumnReverse}}, v)) return nullptr;
        return [v](Layout& s) { s.flow = v; };
    }
    if (name == "flex-wrap") {
        bool v = false;
        if (!pick<bool>(value, {{"nowrap", false}, {"wrap", true}}, v)) return nullptr;
        return [v](Layout& s) { s.wrap = v; };
    }
    if (name == "overflow" || name == "overflow-x" || name == "overflow-y") {
        std::vector<std::string> parts = words(value);
        if (parts.empty() || parts.size() > (name == "overflow" ? 2u : 1u)) return nullptr;
        Overflow v[2]{};
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (!pick<Overflow>(parts[i], {{"visible", Overflow::Visible}, {"hidden", Overflow::Hidden}, {"clip", Overflow::Hidden}, {"auto", Overflow::Auto}, {"scroll", Overflow::Scroll}}, v[i])) return nullptr;
        if (parts.size() == 1) v[1] = v[0];
        if (name == "overflow-x") return [x = v[0]](Layout& s) { s.overflow_x = x; };
        if (name == "overflow-y") return [y = v[0]](Layout& s) { s.overflow_y = y; };
        return [x = v[0], y = v[1]](Layout& s) {
            s.overflow_x = x;
            s.overflow_y = y;
        };
    }
    if (name == "grid-template-columns") {
        std::vector<Track> tracks;
        auto track = [](const std::string& word, Track& out) {
            if (word == "auto") {
                out = Track{};
                return true;
            }
            float v = 0;
            std::string unit;
            std::size_t end = 0;
            while (end < word.size() && (std::isdigit(static_cast<unsigned char>(word[end])) || word[end] == '.')) ++end;
            if (end == 0) return false;
            auto [ptr, error] = std::from_chars(word.data(), word.data() + end, v);
            if (error != std::errc() || ptr != word.data() + end || v < 0) return false;
            unit = word.substr(end);
            if (unit == "fr") out = Track{v, Track::Unit::Fr};
            else if (unit == "px" || (unit.empty() && v == 0)) out = Track{v, Track::Unit::Px};
            else if (unit == "%") out = Track{v, Track::Unit::Percent};
            else return false;
            return true;
        };
        std::string text = value;
        while (true) {
            std::size_t at = text.find("repeat(");
            if (at == std::string::npos) break;
            std::size_t close = text.find(')', at);
            if (close == std::string::npos) return nullptr;
            std::string inside = text.substr(at + 7, close - at - 7);
            std::size_t comma = inside.find(',');
            if (comma == std::string::npos) return nullptr;
            int count = 0;
            std::string number = inside.substr(0, comma);
            number.erase(std::remove(number.begin(), number.end(), ' '), number.end());
            auto [ptr, error] = std::from_chars(number.data(), number.data() + number.size(), count);
            if (error != std::errc() || ptr != number.data() + number.size() || count < 1 || count > 1000) return nullptr;
            std::string each = inside.substr(comma + 1);
            std::string expanded;
            for (int i = 0; i < count; ++i) expanded += " " + each + " ";
            text = text.substr(0, at) + expanded + text.substr(close + 1);
        }
        for (const std::string& word : words(text)) {
            Track t;
            if (!track(word, t)) return nullptr;
            tracks.push_back(t);
        }
        if (tracks.empty()) return nullptr;
        return [tracks](Layout& s) { s.columns = tracks; };
    }
    if (name == "position") {
        bool v = false;
        if (!pick<bool>(value, {{"static", false}, {"absolute", true}}, v)) return nullptr;
        return [v](Layout& s) { s.absolute = v; };
    }
    if (name == "display") {
        bool v = false;
        if (!pick<bool>(value, {{"flex", false}, {"none", true}}, v)) return nullptr;
        return [v](Layout& s) { s.hidden = v; };
    }
    known = false;
    return nullptr;
}

using LookSetter = std::function<void(Look&, bool)>;

template <class T>
bool fourValues(std::vector<T>& v) {
    if (v.empty() || v.size() > 4) return false;
    if (v.size() == 1) v.push_back(v[0]);
    if (v.size() == 2) v.push_back(v[0]);
    if (v.size() == 3) v.push_back(v[1]);
    return true;
}

bool parseBorder(const std::vector<std::string>& parts, std::optional<Length>& width, std::optional<Color>& color, char& ref) {
    if (parts.empty() || parts.size() > 3) return false;
    bool style = false;
    for (const std::string& part : parts) {
        Length length;
        Color c;
        if (!style && (part == "solid" || part == "none")) {
            style = true;
            if (part == "none") {
                if (parts.size() > 1) return false;
                width = Length{0, Unit::Px};
            }
        } else if (!width && parseLength(part, length, 0)) {
            width = length;
        } else if (!color && parseColorOrRef(part, c, ref)) {
            color = c;
        } else {
            return false;
        }
    }
    if (!width) width = Length{1, Unit::Px};
    return true;
}

bool parsePixels(const std::string& s, float& out, bool negative) {
    Length l;
    if (!parseLength(s, l, negative ? kNegative : 0) || l.unit != Unit::Px) return false;
    out = l.value;
    return true;
}

bool parseUrl(const std::string& word, std::string& path) {
    if (word.compare(0, 4, "url(") != 0 || word.back() != ')') return false;
    path = trim(word.substr(4, word.size() - 5));
    if (path.size() >= 2 && (path[0] == '"' || path[0] == '\'') && path.back() == path[0]) path = path.substr(1, path.size() - 2);
    return !path.empty();
}

bool parsePosition(const std::vector<std::string>& parts, ImageFit& fit) {
    if (parts.empty() || parts.size() > 2) return false;
    auto percent = [](float v) { return Length{v, Unit::Percent}; };
    std::optional<Length> x;
    std::optional<Length> y;
    bool center = false;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const std::string& p = parts[i];
        Length at;
        if (p == "center") {
            center = true;
        } else if ((p == "left" || p == "right") && !x) {
            x = percent(p == "left" ? 0.f : 100.f);
        } else if ((p == "top" || p == "bottom") && !y) {
            y = percent(p == "top" ? 0.f : 100.f);
        } else if (parseLength(p, at, kPercent | kNegative) && at.unit != Unit::Em) {
            if (i == 0 && !x) x = at;
            else if (i == 1 && !y) y = at;
            else return false;
        } else {
            return false;
        }
    }
    if (parts.size() == 2 && !center && (!x || !y)) return false;
    fit.x = x.value_or(percent(50));
    fit.y = y.value_or(percent(50));
    return true;
}

bool parseImageSize(const std::vector<std::string>& parts, ImageFit& fit) {
    if (parts.empty() || parts.size() > 2) return false;
    fit.width = fit.height = Length{};
    fit.size = ImageSize::Exact;
    if (parts.size() == 1 && (parts[0] == "cover" || parts[0] == "contain")) {
        fit.size = parts[0] == "cover" ? ImageSize::Cover : ImageSize::Contain;
        return true;
    }
    for (std::size_t i = 0; i < parts.size(); ++i) {
        Length& side = i == 0 ? fit.width : fit.height;
        if (parts[i] != "auto" && (!parseLength(parts[i], side, kPercent) || side.unit == Unit::Em)) return false;
    }
    return true;
}

bool parseRepeat(const std::string& s, ImageFit& fit) {
    if (s != "repeat" && s != "no-repeat" && s != "repeat-x" && s != "repeat-y") return false;
    fit.repeat_x = s == "repeat" || s == "repeat-x";
    fit.repeat_y = s == "repeat" || s == "repeat-y";
    return true;
}

struct ImageBackground {
    ImagePtr image;
    ImageFit fit;
    Color color{0, 0, 0, 0};
};

bool parseImageBackground(const std::string& value, ImageBackground& out) {
    std::string spaced;
    int depth = 0;
    for (char c : value) {
        if (c == '(') ++depth;
        if (c == ')') --depth;
        if (c == '/' && depth == 0)
            spaced += " / ";
        else
            spaced += c;
    }
    std::vector<std::string> parts = words(spaced);
    std::vector<std::string> position;
    bool has_url = false;
    bool has_color = false;
    bool has_repeat = false;
    bool has_size = false;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        std::string path;
        std::string ignored;
        if (!has_url && parseUrl(parts[i], path)) {
            out.image = loadImage(path, ignored);
            has_url = true;
        } else if (!has_repeat && parseRepeat(parts[i], out.fit)) {
            has_repeat = true;
        } else if (!has_color && parseColor(parts[i], out.color)) {
            has_color = true;
        } else if (parts[i] == "/" && !position.empty() && !has_size) {
            std::vector<std::string> size;
            for (ImageFit trial; i + 1 < parts.size() && size.size() < 2; ++i) {
                size.push_back(parts[i + 1]);
                if (!parseImageSize(size, trial)) {
                    size.pop_back();
                    break;
                }
            }
            if (!parseImageSize(size, out.fit)) return false;
            has_size = true;
        } else if (!has_size && (position.empty() || (i > 0 && parts[i - 1] == position.back()))) {
            position.push_back(parts[i]);
        } else {
            return false;
        }
    }
    return has_url && (position.empty() || parsePosition(position, out.fit));
}

GradientPtr parseGradient(const std::string& value) {
    const std::string head = "linear-gradient(";
    if (value.compare(0, head.size(), head) != 0 || value.back() != ')') return nullptr;
    std::vector<std::string> parts = splitTop(value.substr(head.size(), value.size() - head.size() - 1));
    Gradient g;
    std::size_t first = 0;
    std::vector<std::string> way = words(parts[0]);
    std::string unit;
    float number = 0;
    if (way.size() >= 2 && way[0] == "to") {
        g.x = g.y = 0;
        for (std::size_t i = 1; i < way.size(); ++i) {
            if (way[i] == "left" && g.x == 0) g.x = -1;
            else if (way[i] == "right" && g.x == 0) g.x = 1;
            else if (way[i] == "top" && g.y == 0) g.y = -1;
            else if (way[i] == "bottom" && g.y == 0) g.y = 1;
            else return nullptr;
        }
        g.corner = g.x != 0 && g.y != 0;
        first = 1;
    } else if (way.size() == 1 && parseNumber(way[0], number, unit)) {
        float radians = 0;
        if (unit == "deg" || (unit.empty() && number == 0)) radians = number * 3.14159265f / 180;
        else if (unit == "turn") radians = number * 2 * 3.14159265f;
        else if (unit == "rad") radians = number;
        else return nullptr;
        g.x = std::sin(radians);
        g.y = -std::cos(radians);
        first = 1;
    }
    for (std::size_t i = first; i < parts.size(); ++i) {
        std::vector<std::string> stop = words(parts[i]);
        GradientStop s;
        if (stop.empty() || stop.size() > 3 || !parseColor(stop[0], s.color)) return nullptr;
        if (stop.size() == 1) g.stops.push_back(s);
        for (std::size_t k = 1; k < stop.size(); ++k) {
            Length at;
            if (!parseLength(stop[k], at, kPercent | kNegative) || at.unit == Unit::Em) return nullptr;
            s.placed = true;
            s.pixels = at.unit == Unit::Px;
            s.at = s.pixels ? at.value : at.value / 100;
            g.stops.push_back(s);
        }
    }
    if (parts.size() - first < 2) return nullptr;
    return std::make_shared<const Gradient>(std::move(g));
}

bool parseShadows(const std::string& value, std::vector<Shadow>& out) {
    if (value == "none") return true;
    for (const std::string& part : splitTop(value)) {
        Shadow s;
        bool has_color = false;
        std::vector<float> numbers;
        bool closed = false;
        for (const std::string& word : words(part)) {
            float v = 0;
            if (!closed && numbers.size() < 4 && parsePixels(word, v, numbers.size() != 2)) {
                numbers.push_back(v);
            } else if (!has_color && parseColor(word, s.color)) {
                has_color = true;
                closed = !numbers.empty();
            } else {
                return false;
            }
        }
        if (!has_color || numbers.size() < 2) return false;
        numbers.resize(4);
        s.x = numbers[0];
        s.y = numbers[1];
        s.blur = numbers[2];
        s.spread = numbers[3];
        out.push_back(s);
    }
    return out.size() <= 4;
}

bool parseTime(const std::string& s, float& out) {
    std::string unit;
    if (!parseNumber(s, out, unit) || (unit != "s" && unit != "ms")) return false;
    if (unit == "s") out *= 1000;
    return true;
}

bool parseCurve(const std::string& s, float (&out)[4]) {
    const struct {
        const char* name;
        float curve[4];
    } known[] = {{"ease", {0.25f, 0.1f, 0.25f, 1}}, {"linear", {0, 0, 1, 1}}, {"ease-in", {0.42f, 0, 1, 1}}, {"ease-out", {0, 0, 0.58f, 1}}, {"ease-in-out", {0.42f, 0, 0.58f, 1}}};
    for (const auto& k : known)
        if (s == k.name) {
            std::copy(k.curve, k.curve + 4, out);
            return true;
        }
    const std::string head = "cubic-bezier(";
    if (s.compare(0, head.size(), head) != 0 || s.back() != ')') return false;
    std::vector<std::string> parts = splitTop(s.substr(head.size(), s.size() - head.size() - 1));
    if (parts.size() != 4) return false;
    for (std::size_t i = 0; i < 4; ++i)
        if (!parsePlain(parts[i], out[i]) || (i % 2 == 0 && (out[i] < 0 || out[i] > 1))) return false;
    return true;
}

bool parseTransitions(const std::string& value, std::vector<Transition>& out) {
    if (value == "none") return true;
    for (const std::string& part : splitTop(value)) {
        Transition t;
        int times = 0;
        bool curve = false;
        for (const std::string& word : words(part)) {
            float ms = 0;
            if (times < 2 && parseTime(word, ms)) {
                if (times == 0 && ms < 0) return false;
                (times++ == 0 ? t.duration : t.delay) = ms;
            } else if (!curve && parseCurve(word, t.curve)) {
                curve = true;
            } else if (t.property.empty() && (word == "all" || animatable(word))) {
                t.property = word;
            } else {
                return false;
            }
        }
        if (times == 0) return false;
        if (t.property.empty()) t.property = "all";
        out.push_back(t);
    }
    return true;
}

LookSetter parseLook(const std::string& name, const std::string& value, bool& known) {
    known = true;
    std::vector<std::string> parts = words(value);
    Color color;
    if (name == "background" || name == "background-color") {
        if (name == "background" && value.find("url(") != std::string::npos) {
            ImageBackground b;
            if (!parseImageBackground(value, b)) return nullptr;
            return [b](Look& l, bool state) {
                l.background = b.color;
                l.background_ref = 0;
                l.gradient = nullptr;
                l.image = b.image;
                l.image_fit = b.fit;
                l.background_state = state;
                if (!state) {
                    l.base_background = b.color;
                    l.base_background_ref = 0;
                    l.base_gradient = nullptr;
                }
            };
        }
        if (GradientPtr gradient = name == "background" ? parseGradient(value) : nullptr)
            return [gradient](Look& l, bool state) {
                l.image = nullptr;
                l.image_fit = ImageFit{};
                Color clear{0, 0, 0, 0};
                l.background = clear;
                l.background_ref = 0;
                l.gradient = gradient;
                l.background_state = state;
                if (!state) {
                    l.base_background = clear;
                    l.base_background_ref = 0;
                    l.base_gradient = gradient;
                }
            };
        char ref = 0;
        if (name == "background" && value == "none")
            color = Color{0, 0, 0, 0};
        else if (!parseColorOrRef(value, color, ref))
            return nullptr;
        bool only_color = name == "background-color";
        return [color, only_color, ref](Look& l, bool state) {
            l.background = color;
            l.background_ref = ref;
            l.background_state = state;
            if (!state) {
                l.base_background = color;
                l.base_background_ref = ref;
            }
            if (only_color) return;
            l.gradient = nullptr;
            l.image = nullptr;
            l.image_fit = ImageFit{};
            if (!state) l.base_gradient = nullptr;
        };
    }
    if (name == "background-image") {
        std::string path;
        ImagePtr picture;
        GradientPtr gradient = parseGradient(value);
        if (parseUrl(value, path)) {
            std::string ignored;
            picture = loadImage(path, ignored);
        } else if (!gradient && value != "none") {
            return nullptr;
        }
        return [picture, gradient](Look& l, bool state) {
            l.image = picture;
            l.gradient = gradient;
            if (!state) l.base_gradient = gradient;
        };
    }
    if (name == "background-size" || name == "background-position" || name == "background-repeat") {
        ImageFit fit;
        if (name == "background-size") {
            if (!parseImageSize(parts, fit)) return nullptr;
            return [fit](Look& l, bool) {
                l.image_fit.size = fit.size;
                l.image_fit.width = fit.width;
                l.image_fit.height = fit.height;
            };
        }
        if (name == "background-repeat") {
            if (!parseRepeat(value, fit)) return nullptr;
            return [fit](Look& l, bool) {
                l.image_fit.repeat_x = fit.repeat_x;
                l.image_fit.repeat_y = fit.repeat_y;
            };
        }
        if (!parsePosition(parts, fit)) return nullptr;
        return [fit](Look& l, bool) {
            l.image_fit.x = fit.x;
            l.image_fit.y = fit.y;
        };
    }
    if (name == "object-position") {
        ImageFit fit;
        if (!parsePosition(parts, fit)) return nullptr;
        return [fit](Look& l, bool) {
            l.object_fit.x = fit.x;
            l.object_fit.y = fit.y;
        };
    }
    if (name == "object-fit") {
        ImageSize size{};
        if (!pick<ImageSize>(value, {{"fill", ImageSize::Fill}, {"cover", ImageSize::Cover}, {"contain", ImageSize::Contain}, {"none", ImageSize::Exact}, {"scale-down", ImageSize::ScaleDown}}, size)) return nullptr;
        return [size](Look& l, bool) { l.object_fit.size = size; };
    }
    if (name == "box-shadow") {
        std::vector<Shadow> shadows;
        if (!parseShadows(value, shadows)) return nullptr;
        return [shadows](Look& l, bool) {
            l.shadows = shadows;
            l.no_shadow = shadows.empty();
        };
    }
    if (name == "transition") {
        std::vector<Transition> transitions;
        if (!parseTransitions(value, transitions)) return nullptr;
        return [transitions](Look& l, bool) { l.transitions = transitions; };
    }
    if (name == "accent-color") {
        if (value == "auto") return [](Look& l, bool) { l.accent.reset(); };
        if (!parseColor(value, color)) return nullptr;
        return [color](Look& l, bool) { l.accent = color; };
    }
    if (name == "scrollbar-color") {
        if (value == "auto") return [](Look& l, bool) { l.scrollbar.reset(); };
        ScrollColors c;
        if (parts.size() != 2 || !parseColor(parts[0], c.thumb) || !parseColor(parts[1], c.track)) return nullptr;
        return [c](Look& l, bool) { l.scrollbar = c; };
    }
    if (name == "cursor") {
        if (value == "auto") return [](Look& l, bool) { l.cursor.reset(); };
        Cursor c{};
        if (!pick<Cursor>(value,
                          {{"default", Cursor::Default}, {"none", Cursor::None}, {"pointer", Cursor::Pointer}, {"text", Cursor::Text}, {"move", Cursor::Move}, {"crosshair", Cursor::Crosshair},
                           {"wait", Cursor::Wait}, {"progress", Cursor::Progress}, {"not-allowed", Cursor::NotAllowed}, {"ew-resize", Cursor::ResizeX}, {"ns-resize", Cursor::ResizeY},
                           {"nwse-resize", Cursor::ResizeNwse}, {"nesw-resize", Cursor::ResizeNesw}},
                          c))
            return nullptr;
        return [c](Look& l, bool) { l.cursor = c; };
    }
    if (name == "color") {
        char ref = 0;
        if (!parseColorOrRef(value, color, ref)) return nullptr;
        if (ref == 'c')
            return [](Look& l, bool) {
                l.color.reset();
                l.color_ref = 0;
            };
        return [color, ref](Look& l, bool state) {
            l.color = color;
            l.color_ref = ref;
            l.color_state = state;
        };
    }
    if (name == "opacity") {
        std::string unit;
        float v = 0;
        if (!parseNumber(value, v, unit) || (!unit.empty() && unit != "%")) return nullptr;
        if (unit == "%") v /= 100;
        return [v = std::clamp(v, 0.f, 1.f)](Look& l, bool) { l.opacity = v; };
    }
    if (name == "font-size") {
        Length size;
        if (!parseLength(value, size, kPercent) || size.value <= 0) return nullptr;
        return [size](Look& l, bool) { l.font_size = size; };
    }
    if (name == "stroke-width") {
        Length width;
        if (!parseLength(value, width, 0)) return nullptr;
        return [width](Look& l, bool) { l.stroke_width = width; };
    }
    if (name == "icon-size") {
        Length size;
        if (!parseLength(value, size, 0) || size.value < 0) return nullptr;
        return [size](Look& l, bool) { l.icon_size = size; };
    }
    if (name == "show-delay") {
        float ms = 0;
        if (!parseTime(value, ms) || ms < 0) return nullptr;
        return [ms](Look& l, bool) { l.show_delay = ms; };
    }
    if (name == "mark-shape") {
        MarkShape shape{};
        if (!pick<MarkShape>(value,
                             {{"none", MarkShape::None}, {"check", MarkShape::Check}, {"dash", MarkShape::Dash}, {"dot", MarkShape::Dot}, {"chevron-down", MarkShape::ChevronDown},
                              {"chevron-right", MarkShape::ChevronRight}, {"triangle", MarkShape::Triangle}, {"cross", MarkShape::Cross}, {"chevron-up", MarkShape::ChevronUp}, {"chevron-left", MarkShape::ChevronLeft}},
                             shape))
            return nullptr;
        return [shape](Look& l, bool) { l.mark_shape = shape; };
    }
    if (name == "font-weight") {
        std::string unit;
        float weight = 0;
        if (value == "normal" || value == "bold")
            weight = value == "bold" ? 700.f : 400.f;
        else if (!parseNumber(value, weight, unit) || !unit.empty() || weight < 1 || weight > 1000)
            return nullptr;
        return [bold = weight >= 600](Look& l, bool) { l.bold = bold; };
    }
    if (name == "line-height") {
        std::string unit;
        Length height{1, Unit::Em};
        bool multiple = value == "normal" || (parseNumber(value, height.value, unit) && unit.empty());
        if (!multiple && !parseLength(value, height, kPercent)) return nullptr;
        if (height.unit == Unit::Auto || height.value <= 0) return nullptr;
        return [height, multiple](Look& l, bool) {
            l.line_height = height;
            l.line_multiple = multiple;
        };
    }
    if (name == "white-space") {
        if (value != "normal" && value != "nowrap") return nullptr;
        return [wrap = value == "normal"](Look& l, bool) { l.wrap = wrap; };
    }
    if (name == "tab-size") {
        std::string unit;
        float v = 0;
        if (!parseNumber(value, v, unit) || !unit.empty() || v < 1 || v > 16 || v != std::floor(v)) return nullptr;
        return [n = static_cast<int>(v)](Look& l, bool) { l.tab_size = n; };
    }
    if (name == "text-overflow") {
        if (value != "clip" && value != "ellipsis") return nullptr;
        return [ellipsis = value == "ellipsis"](Look& l, bool) { l.ellipsis = ellipsis; };
    }
    if (name == "text-align") {
        TextAlign align{};
        if (!pick<TextAlign>(value, {{"left", TextAlign::Left}, {"start", TextAlign::Left}, {"center", TextAlign::Center}, {"right", TextAlign::Right}, {"end", TextAlign::Right}}, align))
            return nullptr;
        return [align](Look& l, bool) { l.align = align; };
    }
    if (name == "border-radius") {
        std::vector<Length> v(parts.size());
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (!parseLength(parts[i], v[i], kPercent)) return nullptr;
        if (!fourValues(v)) return nullptr;
        return [v](Look& l, bool) { std::copy(v.begin(), v.end(), l.radius); };
    }
    const char* const corners[] = {"border-top-left-radius", "border-top-right-radius", "border-bottom-right-radius", "border-bottom-left-radius"};
    for (int i = 0; i < 4; ++i) {
        Length v;
        if (name != corners[i]) continue;
        if (!parseLength(value, v, kPercent)) return nullptr;
        return [i, v](Look& l, bool) { l.radius[i] = v; };
    }
    if (name == "border-width") {
        std::vector<Length> v(parts.size());
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (!parseLength(parts[i], v[i], 0)) return nullptr;
        if (!fourValues(v)) return nullptr;
        return [v](Look& l, bool) { std::copy(v.begin(), v.end(), l.border_width); };
    }
    if (name == "border-color") {
        std::vector<Color> v(parts.size());
        std::vector<char> refs(parts.size());
        for (std::size_t i = 0; i < parts.size(); ++i)
            if (!parseColorOrRef(parts[i], v[i], refs[i])) return nullptr;
        if (!fourValues(v) || !fourValues(refs)) return nullptr;
        return [v, refs](Look& l, bool) {
            std::copy(v.begin(), v.end(), l.border_color);
            std::copy(refs.begin(), refs.end(), l.border_ref);
        };
    }
    if (name == "border-style") {
        if (value == "solid") return [](Look&, bool) {};
        if (value != "none") return nullptr;
        return [](Look& l, bool) { std::fill(l.border_width, l.border_width + 4, Length{0, Unit::Px}); };
    }
    if (name == "outline") {
        std::optional<Length> width;
        std::optional<Color> c;
        char ref = 0;
        if (!parseBorder(parts, width, c, ref)) return nullptr;
        return [=](Look& l, bool) {
            l.outline_width = *width;
            l.outline_color = c;
            l.outline_ref = ref;
        };
    }
    if (name == "outline-width") {
        Length v;
        if (!parseLength(value, v, 0)) return nullptr;
        return [v](Look& l, bool) { l.outline_width = v; };
    }
    if (name == "outline-color") {
        char ref = 0;
        if (!parseColorOrRef(value, color, ref)) return nullptr;
        return [color, ref](Look& l, bool) {
            l.outline_color = color;
            l.outline_ref = ref;
        };
    }
    if (name == "outline-style") {
        if (value != "solid" && value != "none") return nullptr;
        return [none = value == "none"](Look& l, bool) {
            if (none)
                l.outline_width = Length{0, Unit::Px};
            else if (l.outline_width.unit == Unit::Auto)
                l.outline_width = Length{1, Unit::Px};
        };
    }
    if (name == "outline-offset") {
        Length v;
        if (!parseLength(value, v, kNegative)) return nullptr;
        return [v](Look& l, bool) { l.outline_offset = v; };
    }
    for (int i = -1; i < 4; ++i) {
        std::string side = i < 0 ? "border" : std::string("border-") + kSides[i];
        int first = std::max(i, 0);
        int last = i < 0 ? 3 : i;
        if (name == side) {
            std::optional<Length> width;
            std::optional<Color> c;
            char ref = 0;
            if (!parseBorder(parts, width, c, ref)) return nullptr;
            return [=](Look& l, bool) {
                for (int k = first; k <= last; ++k) {
                    l.border_width[k] = *width;
                    l.border_color[k] = c;
                    l.border_ref[k] = ref;
                }
            };
        }
        if (i >= 0 && name == side + "-width") {
            Length v;
            if (!parseLength(value, v, 0)) return nullptr;
            return [i, v](Look& l, bool) { l.border_width[i] = v; };
        }
        if (i >= 0 && name == side + "-color") {
            char ref = 0;
            if (!parseColorOrRef(value, color, ref)) return nullptr;
            return [i, color, ref](Look& l, bool) {
                l.border_color[i] = color;
                l.border_ref[i] = ref;
            };
        }
    }
    known = false;
    return nullptr;
}

std::function<void(Layout&, Look&, bool)> makeSetter(const std::string& name, const std::string& value, bool& known) {
    if (name == "all") {
        known = true;
        if (value != "unset" && value != "initial" && value != "revert") return nullptr;
        return [](Layout& s, Look& l, bool) {
            s = Layout{};
            l = Look{};
        };
    }
    if (auto look = parseLook(name, value, known)) return [look](Layout&, Look& l, bool state) { look(l, state); };
    if (known) return nullptr;
    if (auto layout = parseProperty(name, value, known)) return [layout](Layout& l, Look&, bool) { layout(l); };
    return nullptr;
}

}  // namespace

StyleSheet::Setter StyleSheet::setterFor(const Declaration& d, const Variables& variables) {
    std::string value;
    std::string missing;
    if (!substitute(d.value, variables, value, missing)) return nullptr;
    value = trim(value);
    auto [found, added] = resolved_.try_emplace(d.name + ":" + value);
    bool known = false;
    if (added) found->second = makeSetter(d.name, value, known);
    return found->second;
}

std::string StyleSheet::prepareValue(const std::string& text, int line) {
    std::string low = lower(text);
    std::string out;
    for (std::size_t i = 0; i < text.size();) {
        std::size_t end = low.compare(i, 4, "url(") == 0 && (i == 0 || !isName(low[i - 1])) ? text.find(')', i) : std::string::npos;
        if (end != std::string::npos && i + 4 < text.size() && (text[i + 4] == '"' || text[i + 4] == '\'')) {
            std::size_t quote = text.find(text[i + 4], i + 5);
            end = quote == std::string::npos ? quote : text.find(')', quote);
        }
        if (end == std::string::npos) {
            out += low[i++];
            continue;
        }
        std::string path;
        if (parseUrl("url(" + text.substr(i + 4, end - i - 3), path)) {
            path = findFile(folder_, path);
            std::string why;
            if (!loadImage(path, why)) error(line, why);
            out += "url(\"" + path + "\")";
        } else {
            out += "url()";
        }
        i = end + 1;
    }
    return out;
}

void StyleSheet::error(int line, const std::string& message) {
    if (!errors_.empty()) errors_ += '\n';
    errors_ += (file_.empty() ? "" : file_ + " ") + "line " + std::to_string(line) + ": " + message;
}

void StyleSheet::setOrigin(const std::string& file, const std::string& name) {
    std::size_t slash = file.find_last_of("/\\");
    folder_ = slash == std::string::npos ? "" : file.substr(0, slash + 1);
    origin_ = file.empty() ? "" : fullPath(file);
    origin_name_ = name;
}

void StyleSheet::parseImport(const std::string& text, int line) {
    std::string arg = trim(text);
    std::string path;
    std::string rest;
    if (arg.compare(0, 4, "url(") == 0 || arg.compare(0, 4, "URL(") == 0) {
        std::size_t close = arg.find(')');
        if (close == std::string::npos || !parseUrl("url(" + arg.substr(4, close - 3), path)) {
            error(line, "bad @import '" + arg + "'");
            return;
        }
        rest = trim(arg.substr(close + 1));
    } else if (!arg.empty() && (arg[0] == '"' || arg[0] == '\'')) {
        std::size_t close = arg.find(arg[0], 1);
        if (close == std::string::npos || close == 1) {
            error(line, "bad @import '" + arg + "'");
            return;
        }
        path = arg.substr(1, close - 1);
        rest = trim(arg.substr(close + 1));
    } else {
        error(line, "bad @import '" + arg + "'");
        return;
    }
    if (!rest.empty()) {
        error(line, "@import conditions are not supported: '" + rest + "'");
        return;
    }
    importFile(path, line);
}

void StyleSheet::importFile(const std::string& written, int line) {
    std::string found = findFile(folder_, written);
    std::ifstream file = openFile(found);
    std::string watched = file || folder_.empty() || written.find(':') != std::string::npos || written[0] == '/' ? found : folder_ + written;
    if (std::find(imports_.begin(), imports_.end(), watched) == imports_.end()) imports_.push_back(watched);
    if (!file) {
        error(line, "cannot open the imported file: " + written);
        return;
    }
    std::string key = fullPath(found);
    std::string shown = written;
    auto seen = std::find(chain_.begin(), chain_.end(), key);
    if (seen != chain_.end()) {
        std::string loop;
        for (auto it = chain_names_.begin() + (seen - chain_.begin()); it != chain_names_.end(); ++it) loop += *it + " -> ";
        error(line, "import cycle: " + loop + shown);
        return;
    }
    std::string css((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (css.find("ransition") != std::string::npos || css.find("RANSITION") != std::string::npos) animates_ = true;
    std::string old_folder = folder_;
    std::string old_file = file_;
    std::size_t slash = found.find_last_of("/\\");
    folder_ = slash == std::string::npos ? "" : found.substr(0, slash + 1);
    file_ = shown;
    chain_.push_back(key);
    chain_names_.push_back(shown);
    parseText(css);
    chain_.pop_back();
    chain_names_.pop_back();
    folder_ = old_folder;
    file_ = old_file;
}

StyleSheet::StyleSheet() {
    parsing_base_ = true;
    parseText(kBaseSheet);
    parsing_base_ = false;
    errors_.clear();
}

void StyleSheet::parse(const std::string& css) {
    rules_.erase(std::remove_if(rules_.begin(), rules_.end(), [](const Rule& rule) { return !rule.base; }), rules_.end());
    errors_.clear();
    resolved_.clear();
    delayed_.clear();
    bold_ = false;
    animates_ = css.find("ransition") != std::string::npos || css.find("RANSITION") != std::string::npos;
    imports_.clear();
    uses_scheme_ = false;
    chain_.clear();
    chain_names_.clear();
    if (!origin_.empty()) {
        chain_.push_back(origin_);
        chain_names_.push_back(origin_name_);
    }
    parseText(css);
}

void StyleSheet::parseText(const std::string& css) {
    std::string text = css.compare(0, 3, "\xEF\xBB\xBF") == 0 ? css.substr(3) : css;
    int line = 1;
    for (std::size_t i = 0; i < text.size();) {
        if (text.compare(i, 2, "/*") != 0) {
            if (text[i] == '\n') ++line;
            ++i;
            continue;
        }
        std::size_t end = text.find("*/", i + 2);
        if (end == std::string::npos) error(line, "comment is not closed");
        std::size_t stop = end == std::string::npos ? text.size() : end + 2;
        for (; i < stop; ++i) {
            if (text[i] == '\n')
                ++line;
            else
                text[i] = ' ';
        }
    }

    line = 1;
    std::size_t i = 0;
    while (true) {
        while (i < text.size() && isSpace(text[i])) line += text[i++] == '\n';
        if (i >= text.size()) break;
        int start_line = line;
        if (text.size() - i >= 7 && lower(text.substr(i, 7)) == "@import" && (i + 7 == text.size() || !isName(text[i + 7]))) {
            std::size_t brace = text.find_first_of("{}", i);
            std::size_t end = text.find(';', i);
            if (end == std::string::npos || (brace != std::string::npos && brace < end)) {
                error(start_line, "missing ';' after @import");
                end = text.find('\n', i);
                if (end == std::string::npos) end = text.size();
                parseImport(text.substr(i + 7, end - i - 7), start_line);
                i = end;
                continue;
            }
            parseImport(text.substr(i + 7, end - i - 7), start_line);
            line += static_cast<int>(std::count(text.begin() + static_cast<std::ptrdiff_t>(i), text.begin() + static_cast<std::ptrdiff_t>(end), '\n'));
            i = end + 1;
            continue;
        }
        std::size_t open = text.find_first_of("{}", i);
        if (open == std::string::npos) {
            error(start_line, "expected '{' after '" + trim(text.substr(i)) + "'");
            break;
        }
        if (text[open] == '}') {
            error(start_line, "unexpected '}'");
            line += static_cast<int>(std::count(text.begin() + static_cast<std::ptrdiff_t>(i), text.begin() + static_cast<std::ptrdiff_t>(open), '\n'));
            i = open + 1;
            continue;
        }
        std::string selectors = text.substr(i, open - i);
        int body_line = line + static_cast<int>(std::count(selectors.begin(), selectors.end(), '\n'));
        std::size_t close = open + 1;
        int depth = 1;
        for (; close < text.size(); ++close) {
            if (text[close] == '{') ++depth;
            if (text[close] == '}' && --depth == 0) break;
        }
        std::string body = text.substr(open + 1, close - open - 1);
        if (close >= text.size()) error(body_line, "missing '}'");
        if (lower(trim(selectors)).compare(0, 6, "@media") == 0 && (trim(selectors).size() == 6 || !isName(trim(selectors)[6])))
            parseMedia(trim(selectors).substr(6), body, start_line, body_line);
        else if (trim(selectors).compare(0, 1, "@") == 0)
            error(start_line, trim(selectors) + " is not supported");
        else if (body.find('{') != std::string::npos)
            error(start_line, "missing '}' or nested rule");
        else
            parseRule(selectors, body, start_line, body_line);
        line = body_line + static_cast<int>(std::count(body.begin(), body.end(), '\n'));
        i = close + 1;
    }
    if (!scheme_ && chain_.size() <= (origin_.empty() ? 0u : 1u)) checkVariables();
}

void StyleSheet::parseMedia(const std::string& condition, const std::string& body, int line, int body_line) {
    std::string text;
    for (char c : lower(condition))
        if (!isSpace(c)) text += c;
    int scheme = text == "(prefers-color-scheme:dark)" ? 2 : text == "(prefers-color-scheme:light)" ? 1 : 0;
    if (!scheme) {
        error(line, "@media supports only (prefers-color-scheme: dark) and (prefers-color-scheme: light)");
        return;
    }
    if (scheme_) {
        error(line, "@media cannot be nested");
        return;
    }
    uses_scheme_ = true;
    scheme_ = scheme;
    parseText(std::string(static_cast<std::size_t>(std::max(0, body_line - 1)), '\n') + body);
    scheme_ = 0;
}

void StyleSheet::checkVariables() {
    Variables all;
    for (const Rule& rule : rules_)
        for (const Declaration& d : rule.declarations)
            if (!d.set && d.name.compare(0, 2, "--") == 0) all[d.name] = d.value;
    for (const Declaration& d : delayed_) {
        std::string value;
        std::string missing;
        if (!substitute(d.value, all, value, missing))
            error(d.line, missing.empty() ? "bad value '" + d.value + "' for " + d.name : "unknown variable '" + missing + "'");
        else if (!setterFor(d, all))
            error(d.line, "bad value '" + value + "' for " + d.name);
    }
    delayed_.clear();
}

void StyleSheet::parseRule(const std::string& selectors, const std::string& body, int selector_line, int body_line) {
    std::vector<Declaration> declarations;
    int line = body_line;
    for (const std::string& part : split(body, ';')) {
        std::size_t lead = 0;
        while (lead < part.size() && isSpace(part[lead])) ++lead;
        int at = line + static_cast<int>(std::count(part.begin(), part.begin() + static_cast<std::ptrdiff_t>(lead), '\n'));
        if (lead < part.size()) parseDeclaration(trim(part), at, declarations);
        line += static_cast<int>(std::count(part.begin(), part.end(), '\n'));
    }
    std::vector<Rule> parsed;
    for (const std::string& part : split(selectors, ',')) {
        Rule rule;
        std::string why;
        if (!parseSelector(part, rule, why)) {
            error(selector_line, why);
            return;
        }
        rule.declarations = declarations;
        rule.base = parsing_base_;
        rule.text = trim(part);
        rule.file = file_.empty() ? origin_name_ : file_;
        rule.line = selector_line;
        rule.scheme = scheme_;
        parsed.push_back(std::move(rule));
    }
    rules_.insert(rules_.end(), std::make_move_iterator(parsed.begin()), std::make_move_iterator(parsed.end()));
}

bool StyleSheet::parseSelector(const std::string& text, Rule& rule, std::string& why) const {
    std::string s = trim(text);
    why = "bad selector '" + s + "'";
    if (s.empty()) return false;
    std::size_t i = 0;
    char combinator = 0;
    auto name = [&] {
        std::size_t start = i;
        while (i < s.size() && isName(s[i])) ++i;
        return s.substr(start, i - start);
    };
    while (i < s.size()) {
        Compound c;
        c.combinator = combinator;
        std::size_t start = i;
        if (s[i] == '*') {
            ++i;
        } else if (isName(s[i])) {
            c.type = lower(name());
            if (!oneOf(c.type, kTypes)) {
                why = "unknown widget '" + c.type + "'";
                return false;
            }
            rule.weight += 1;
        }
        while (i < s.size() && (s[i] == '.' || s[i] == '#' || s[i] == ':')) {
            if (s.compare(i, 2, "::") == 0) {
                i += 2;
                std::string part = lower(name());
                if (!oneOf(part, kParts)) {
                    why = "unknown part '::" + part + "'";
                    return false;
                }
                if (!hasPart(c.type, part)) {
                    why = "'" + c.type + "' has no part '::" + part + "'";
                    return false;
                }
                std::size_t rest = i;
                while (rest < s.size() && s[rest] == '.') {
                    i = rest + 1;
                    std::string n = name();
                    if (n.empty()) return false;
                    rule.part_names.push_back(n);
                    rule.weight += 100;
                    rest = i;
                }
                while (rest < s.size() && s[rest] == ':') {
                    i = rest + 1;
                    std::string state = lower(name());
                    if (!oneOf(state, kPartStates)) {
                        why = "unknown state ':" + state + "' after '::" + part + "'";
                        return false;
                    }
                    rule.part_states.push_back(state);
                    rule.weight += 100;
                    rest = i;
                }
                while (rest < s.size() && isSpace(s[rest])) ++rest;
                if (rest < s.size()) {
                    why = "'::" + part + "' must come last in '" + s + "'";
                    return false;
                }
                i = rest;
                rule.part = part;
                rule.weight += 1;
                break;
            }
            char kind = s[i++];
            std::string n = name();
            if (n.empty()) return false;
            if (kind == ':') {
                n = lower(n);
                if (!oneOf(n, kStates)) {
                    why = "unknown state ':" + n + "'";
                    return false;
                }
                c.states.push_back(n);
            } else {
                c.names.push_back(kind == '#' ? "#" + n : n);
            }
            rule.weight += kind == '#' ? 10000 : 100;
        }
        if (i == start) return false;
        auto lively = [](const std::string& state) { return state == "hover" || state == "active" || state == "disabled"; };
        rule.state = std::any_of(c.states.begin(), c.states.end(), lively) || std::any_of(rule.part_states.begin(), rule.part_states.end(), lively);
        rule.hint = std::find(c.states.begin(), c.states.end(), "placeholder") != c.states.end();
        rule.selector.push_back(std::move(c));
        bool space = false;
        while (i < s.size() && isSpace(s[i])) {
            space = true;
            ++i;
        }
        if (i >= s.size()) break;
        combinator = ' ';
        if (s[i] == '>') {
            combinator = '>';
            ++i;
            while (i < s.size() && isSpace(s[i])) ++i;
            if (i >= s.size()) return false;
        } else if (!space) {
            return false;
        }
    }
    return true;
}

void StyleSheet::parseDeclaration(const std::string& text, int line, std::vector<Declaration>& out) {
    std::size_t colon = text.find(':');
    if (colon == std::string::npos) {
        error(line, "expected ':' in '" + text + "'");
        return;
    }
    std::string name = lower(trim(text.substr(0, colon)));
    std::string value = prepareValue(trim(text.substr(colon + 1)), line);
    Declaration d;
    std::size_t bang = value.rfind('!');
    if (bang != std::string::npos && trim(value.substr(bang + 1)) == "important") {
        d.important = true;
        value = trim(value.substr(0, bang));
    }
    d.name = name;
    d.value = value;
    d.line = line;
    if (name == "font-weight" && value != "normal") bold_ = true;
    if (name.compare(0, 2, "--") == 0) {
        if (value.empty() || name.size() < 3)
            error(line, "bad variable '" + name + "'");
        else
            out.push_back(std::move(d));
        return;
    }
    bool known = false;
    if (usesVariable(value)) {
        makeSetter(name, "", known);
        if (known) {
            delayed_.push_back(d);
            out.push_back(std::move(d));
        } else {
            error(line, "unknown property '" + name + "'");
        }
        return;
    }
    d.set = makeSetter(name, value, known);
    if (d.set)
        out.push_back(std::move(d));
    else if (known)
        error(line, "bad value '" + value + "' for " + name);
    else
        error(line, "unknown property '" + name + "'");
}

bool StyleSheet::matches(const Compound& c, const std::vector<const Node*>& path, std::size_t at, bool hint) {
    const Node& node = *path[at];
    if (!c.type.empty() && c.type != node.type() && c.type != node.alias()) return false;
    for (const std::string& name : c.names)
        if (std::find(node.names.begin(), node.names.end(), name) == node.names.end()) return false;
    for (const std::string& state : c.states) {
        bool on = false;
        if (state == "hover") on = (node.hovered || node.open) && !node.disabled;
        if (state == "active") on = node.pressed && !node.disabled;
        if (state == "focus") on = node.focused;
        if (state == "disabled") on = node.disabled && std::string_view(node.type()) != "tooltip";
        if (state == "checked") on = node.checked();
        if (state == "root") on = at == 0;
        if (state == "placeholder") on = hint && at + 1 == path.size();
        if (state == "expanded") on = node.expanded();
        if (state == "collapsed") on = node.collapsed();
        auto is = [&](const NodePtr& child) {
            std::string_view kind = child->type();
            return child.get() == &node || ((kind == "tooltip" || kind == "contextmenu") && !child->children.empty() && child->children.front().get() == &node);
        };
        if (at > 0 && state == "first-child") on = !path[at - 1]->children.empty() && is(path[at - 1]->children.front());
        if (at > 0 && state == "last-child") on = !path[at - 1]->children.empty() && is(path[at - 1]->children.back());
        if (!on) return false;
    }
    return true;
}

namespace {

template <class Found>
bool setsColor(const Found& found) {
    for (const auto* rule : found)
        if (!rule->base)
            for (const auto& d : rule->declarations)
                if (d.name == "color") return true;
    return false;
}

void followOwner(Node& icon, bool own, const Node* owner) {
    if (own || !owner || !owner->own_color || !isIcon(icon)) return;
    icon.look.color.reset();
    icon.look.color_ref = 0;
    icon.look.color_state = false;
}

}  // namespace

bool StyleSheet::matches(const Rule& rule, const std::vector<const Node*>& path, bool hint) {
    std::function<bool(std::size_t, std::size_t)> from = [&](std::size_t part, std::size_t at) {
        if (!matches(rule.selector[part], path, at, hint)) return false;
        if (part == 0) return true;
        if (rule.selector[part].combinator == '>') return at > 0 && from(part - 1, at - 1);
        for (std::size_t up = at; up-- > 0;)
            if (from(part - 1, up)) return true;
        return false;
    };
    return from(rule.selector.size() - 1, path.size() - 1);
}

void StyleSheet::apply(Node& root, const std::vector<Node*>& bars, Animation& clock, Node* page) {
    std::vector<const Node*> path;
    Variables none;
    applyTo(root, path, none, clock);
    if (bars.empty() && !page) return;
    path.push_back(&root);
    Variables shared;
    for (const Rule* rule : matching(path))
        for (const Declaration& d : rule->declarations)
            if (!d.set && d.name.compare(0, 2, "--") == 0) shared[d.name] = d.value;
    for (Node* bar : bars) applyTo(*bar, path, shared, clock);
    if (page) applyParts(*page, path, shared, clock);
}

std::vector<const StyleSheet::Rule*> StyleSheet::matching(const std::vector<const Node*>& path, bool hint, const std::string& part, const Node* part_node) const {
    auto states = [&](const Rule& rule) {
        for (const std::string& name : rule.part_names)
            if (!part_node || std::find(part_node->names.begin(), part_node->names.end(), name) == part_node->names.end()) return false;
        for (const std::string& state : rule.part_states) {
            if (!part_node) return false;
            bool on = false;
            if (state == "hover") on = (part_node->hovered || part_node->open) && !part_node->disabled;
            if (state == "active") on = part_node->pressed && !part_node->disabled;
            if (state == "focus") on = part_node->focused;
            if (state == "disabled") on = part_node->disabled;
            if (state == "checked") on = part_node->checked() || (part_node->part_name && !path.empty() && path.back()->checked());
            if (!on) return false;
        }
        return true;
    };
    std::vector<const Rule*> found;
    for (const Rule& rule : rules_)
        if (rule.hint == hint && rule.part == part && (!rule.scheme || rule.scheme == (dark_ ? 2 : 1)) && states(rule) && matches(rule, path, hint)) found.push_back(&rule);
    std::stable_sort(found.begin(), found.end(), [](const Rule* a, const Rule* b) { return a->base != b->base ? a->base : a->weight < b->weight; });
    return found;
}

std::vector<ExplainedRule> StyleSheet::explain(const std::vector<const Node*>& path, const Node& target) const {
    std::vector<const Rule*> found;
    if (target.part_name && !path.empty()) found = matching(path, false, target.part_name, &target);
    std::vector<const Node*> full = path;
    full.push_back(&target);
    std::vector<const Rule*> own = matching(full);
    found.insert(found.end(), own.begin(), own.end());
    std::stable_sort(found.begin(), found.end(), [](const Rule* a, const Rule* b) { return a->base != b->base ? a->base : a->weight < b->weight; });
    std::vector<ExplainedRule> out;
    for (auto it = found.rbegin(); it != found.rend(); ++it) {
        ExplainedRule rule{(*it)->text, (*it)->file, (*it)->line, (*it)->base, {}};
        for (const Declaration& d : (*it)->declarations) rule.values.emplace_back(d.name, d.value + (d.important ? " !important" : ""));
        out.push_back(std::move(rule));
    }
    return out;
}

void StyleSheet::cascade(const std::vector<const Rule*>& found, Layout& layout, Look& look, const Variables& variables) {
    for (bool important : {false, true})
        for (const Rule* rule : found)
            for (const Declaration& d : rule->declarations) {
                if (d.important != important) continue;
                if (d.set)
                    d.set(layout, look, rule->state);
                else if (d.name.compare(0, 2, "--") != 0)
                    if (Setter set = setterFor(d, variables)) set(layout, look, rule->state);
            }
}

void StyleSheet::applyParts(Node& node, std::vector<const Node*>& path, const Variables& variables, Animation& clock) {
    for (Node* part : node.parts) {
        part->disabled = node.disabled;
        if (part->clickable()) continue;
        part->hovered = node.hovered;
        part->pressed = node.pressed;
        part->focused = node.focused;
        part->open = node.open;
    }
    node.syncParts();
    for (Node* part : node.parts) {
        part->layout = Layout{};
        part->look = Look{};
        bool named = part->part_name != nullptr;
        if (!named) path.push_back(part);
        std::vector<const Rule*> found = matching(path, false, named ? part->part_name : "", part);
        part->authored = std::any_of(found.begin(), found.end(), [](const Rule* rule) { return !rule->base; });
        part->own_color = setsColor(found);
        cascade(found, part->layout, part->look, variables);
        if (!named) followOwner(*part, part->own_color, &node);
        glideLayout(*part, clock);
        if (named) continue;
        applyParts(*part, path, variables, clock);
        path.pop_back();
    }
}

void StyleSheet::applyTo(Node& node, std::vector<const Node*>& path, const Variables& inherited, Animation& clock) {
    node.layout = Layout{};
    node.look = Look{};
    if (!*node.type()) {
        for (const NodePtr& child : node.children) applyTo(*child, path, inherited, clock);
        return;
    }
    std::vector<const Rule*> found;
    if (node.part_name && !path.empty()) {
        found = matching(path, false, node.part_name, &node);
        path.push_back(&node);
        std::vector<const Rule*> own = matching(path);
        found.insert(found.end(), own.begin(), own.end());
        std::stable_sort(found.begin(), found.end(), [](const Rule* a, const Rule* b) { return a->base != b->base ? a->base : a->weight < b->weight; });
    } else {
        path.push_back(&node);
        found = matching(path);
    }
    auto each = [&](auto&& use) {
        for (bool important : {false, true})
            for (const Rule* rule : found)
                for (const Declaration& d : rule->declarations)
                    if (d.important == important) use(*rule, d);
    };

    Variables own;
    const Variables* variables = &inherited;
    each([&](const Rule&, const Declaration& d) {
        if (d.set || d.name.compare(0, 2, "--") != 0) return;
        if (variables == &inherited) {
            own = inherited;
            variables = &own;
        }
        own[d.name] = d.value;
    });
    cascade(found, node.layout, node.look, *variables);
    node.own_color = setsColor(found);
    followOwner(node, node.own_color, path.size() >= 2 ? path[path.size() - 2] : nullptr);
    glideLayout(node, clock);
    if (node.hasHint()) {
        Layout layout;
        Look look;
        cascade(matching(path, true), layout, look, *variables);
        node.look.hint = look.color;
    }
    applyParts(node, path, *variables, clock);
    std::string_view kind = node.type();
    if (kind == "contextmenu" && !node.children.empty()) {
        path.pop_back();
        applyTo(*node.children.front(), path, *variables, clock);
        path.push_back(&node);
        for (std::size_t i = 1; i < node.children.size(); ++i) applyTo(*node.children[i], path, *variables, clock);
        path.pop_back();
        return;
    }
    bool see_through = kind == "tooltip";
    if (see_through) path.pop_back();
    for (const NodePtr& child : node.children) applyTo(*child, path, *variables, clock);
    if (!see_through) path.pop_back();
}

}  // namespace cx::gui
