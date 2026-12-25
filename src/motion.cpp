#include "motion.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace cx::gui {

using namespace detail;

namespace {

constexpr int kColorUnit = -2;
constexpr std::size_t kMaxShadows = 4;

const char* const kSlots[] = {
    "background-color",  "color",             "border-color-top",  "border-color-right",  "border-color-bottom", "border-color-left", "opacity",
    "flex-grow",         "box-shadow",        "box-shadow",        "box-shadow",          "box-shadow",          "box-shadow",        "box-shadow",
    "box-shadow",        "box-shadow",        "width",             "height",              "min-width",           "min-height",        "max-width",
    "max-height",        "margin-top",        "margin-right",      "margin-bottom",       "margin-left",         "padding-top",       "padding-right",
    "padding-bottom",    "padding-left",      "inset-top",         "inset-right",         "inset-bottom",        "inset-left",        "gap-row",
    "gap-column",        "flex-basis",        "font-size",         "border-width-top",    "border-width-right",  "border-width-bottom", "border-width-left",
    "border-radius-0",   "border-radius-1",   "border-radius-2",   "border-radius-3",
};

enum Slot { kBackgroundSlot = 0, kTextSlot = 1, kBorderSlot = 2, kOpacitySlot = 6, kGrowSlot = 7, kShadowSlot = 8, kLengthSlot = 16 };

bool covers(const std::string& rule, const std::string& slot) {
    if (rule == "all" || rule == slot) return true;
    if (slot.compare(0, rule.size() + 1, rule + "-") == 0) return true;
    if (rule == "row-gap") return slot == "gap-row";
    if (rule == "column-gap") return slot == "gap-column";
    return slot.compare(0, 6, "inset-") == 0 && slot.substr(6) == rule;
}

float bezier(float a, float b, float t) { return 3 * (1 - t) * (1 - t) * t * a + 3 * (1 - t) * t * t * b + t * t * t; }

float ease(const float (&c)[4], float x) {
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    if (c[0] == c[1] && c[2] == c[3]) return x;
    float low = 0;
    float high = 1;
    for (int i = 0; i < 20; ++i) {
        float t = (low + high) / 2;
        (bezier(c[0], c[2], t) < x ? low : high) = t;
    }
    return bezier(c[1], c[3], (low + high) / 2);
}

bool allZero(const MotionValue& v) { return v.v[0] == 0; }

bool compatible(const MotionValue& a, const MotionValue& b) {
    if (a.unit == b.unit) return true;
    int automatic = static_cast<int>(Length::Unit::Auto);
    return a.unit != automatic && b.unit != automatic && (allZero(a) || allZero(b));
}

MotionValue blend(const MotionValue& a, const MotionValue& b, float t) {
    MotionValue out;
    out.unit = a.unit != b.unit && allZero(b) ? a.unit : b.unit;
    for (int i = 0; i < 4; ++i) out.v[i] = a.v[i] + (b.v[i] - a.v[i]) * t;
    if (b.unit != kColorUnit) return out;
    for (int i = 0; i < 3; ++i) {
        if (a.v[3] <= 0) out.v[i] = b.v[i];
        if (b.v[3] <= 0) out.v[i] = a.v[i];
    }
    return out;
}

MotionValue fromColor(Color c) { return MotionValue{{static_cast<float>(c.r), static_cast<float>(c.g), static_cast<float>(c.b), static_cast<float>(c.a)}, kColorUnit}; }

Color toColor(const MotionValue& v) {
    auto byte = [](float f) { return static_cast<std::uint8_t>(std::lround(std::clamp(f, 0.f, 255.f))); };
    return Color{byte(v.v[0]), byte(v.v[1]), byte(v.v[2]), byte(v.v[3])};
}

MotionValue glide(const Node& node, int slot, const MotionValue& target, Animation& clock) {
    if (!node.motion) node.motion = std::make_unique<Motion>();
    return node.motion->glide(slot, target, node.look.transitions, clock);
}

}  // namespace

bool animatable(const std::string& property) {
    return std::any_of(std::begin(kSlots), std::end(kSlots), [&](const char* slot) { return covers(property, slot); });
}

MotionValue Motion::glide(int slot, const MotionValue& target, const std::vector<Transition>& transitions, Animation& clock) {
    std::size_t at = static_cast<std::size_t>(slot);
    if (tracks_.empty()) tracks_.resize(std::size(kSlots));
    Track& t = tracks_[at];
    if (!t.known) {
        t.known = true;
        t.from = t.to = t.shown = target;
        return target;
    }
    if (!(target == t.to)) {
        t.rule = Transition{};
        for (const Transition& rule : transitions)
            if (covers(rule.property, kSlots[at])) t.rule = rule;
        if (!compatible(t.shown, target)) t.rule = Transition{};
        t.from = t.shown;
        t.to = target;
        t.start = clock.now;
    }
    if (t.shown == t.to && t.from == t.to) return t.to;
    double elapsed = clock.now - t.start - t.rule.delay;
    if (elapsed >= t.rule.duration) {
        t.from = t.shown = t.to;
        return t.to;
    }
    clock.active = true;
    t.shown = blend(t.from, t.to, elapsed <= 0 ? 0 : ease(t.rule.curve, static_cast<float>(elapsed / t.rule.duration)));
    return t.shown;
}

void glideLayout(Node& node, Animation& clock) {
    if (!clock.enabled) return;
    auto number = [&](int slot, float& value) { value = std::max(0.f, glide(node, slot, MotionValue{{value, 0, 0, 0}, 0}, clock).v[0]); };
    number(kOpacitySlot, node.look.opacity);
    number(kGrowSlot, node.layout.grow);

    std::vector<Shadow> shadows;
    for (std::size_t i = 0; i < kMaxShadows; ++i) {
        Shadow s{0, 0, 0, 0, Color{0, 0, 0, 0}};
        if (i < node.look.shadows.size()) s = node.look.shadows[i];
        int slot = kShadowSlot + static_cast<int>(i) * 2;
        MotionValue shape = glide(node, slot, MotionValue{{s.x, s.y, s.blur, s.spread}, 0}, clock);
        s = Shadow{shape.v[0], shape.v[1], std::max(0.f, shape.v[2]), shape.v[3], toColor(glide(node, slot + 1, fromColor(s.color), clock))};
        if (s.color.a > 0) shadows.push_back(s);
    }
    node.look.shadows = std::move(shadows);

    int slot = kLengthSlot;
    auto length = [&](Length& l, bool negative = false) {
        MotionValue v = glide(node, slot++, MotionValue{{l.value, 0, 0, 0}, static_cast<int>(l.unit)}, clock);
        l.value = negative ? v.v[0] : std::max(0.f, v.v[0]);
        l.unit = static_cast<Length::Unit>(v.unit);
    };
    Layout& s = node.layout;
    for (Length* l : {&s.width, &s.height, &s.min_width, &s.min_height, &s.max_width, &s.max_height}) length(*l);
    for (Length& l : s.margin) length(l, true);
    for (Length& l : s.padding) length(l);
    for (Length& l : s.inset) length(l, true);
    for (Length* l : {&s.row_gap, &s.column_gap, &s.basis, &node.look.font_size}) length(*l);
    for (Length& l : node.look.border_width) length(l);
    for (Length& l : node.look.radius) length(l);
}

std::optional<Color> glideBackground(const Node& node, std::optional<Color> color, Animation& clock) {
    Color shown = toColor(glide(node, kBackgroundSlot, fromColor(color.value_or(Color{0, 0, 0, 0})), clock));
    return shown.a > 0 ? std::optional<Color>(shown) : std::nullopt;
}

Color glideText(const Node& node, Color color, Animation& clock) { return toColor(glide(node, kTextSlot, fromColor(color), clock)); }

Color glideBorder(const Node& node, int side, Color color, Animation& clock) { return toColor(glide(node, kBorderSlot + side, fromColor(color), clock)); }

}  // namespace cx::gui
