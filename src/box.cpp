#include "box.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "style.hpp"

namespace cx::gui {

using namespace detail;

namespace {

using Unit = Length::Unit;

constexpr float kNone = -1;
constexpr float kHuge = std::numeric_limits<float>::infinity();
constexpr float kSlack = 0.01f;

enum Side { kTop, kRight, kBottom, kLeft };

float clampSize(float v, float low, float high) { return std::max(low, std::min(v, high)); }

float limitWidth(const Node& n, float v, float parent) {
    return clampSize(v, n.resolve(n.layout.min_width, parent, 0), n.resolve(n.layout.max_width, parent, kHuge));
}

float limitHeight(const Node& n, float v, float parent) {
    return clampSize(v, n.resolve(n.layout.min_height, parent, 0), n.resolve(n.layout.max_height, parent, kHuge));
}

float margin(const Node& n, int side) { return n.resolve(n.layout.margin[side], kNone, 0); }

bool autoMargin(const Node& n, int side) { return n.layout.margin[side].unit == Unit::Auto; }

void flexLine(std::vector<float>& size, const std::vector<float>& base, const std::vector<float>& low, const std::vector<float>& high, const std::vector<float>& factor,
              float room) {
    std::size_t count = size.size();
    std::vector<bool> frozen(count);
    float used = 0;
    for (float s : size) used += s;
    bool growing = used < room;
    for (std::size_t i = 0; i < count; ++i) frozen[i] = factor[i] <= 0 || (growing ? base[i] > size[i] : base[i] < size[i]);

    auto free = [&] {
        float left = room;
        for (std::size_t i = 0; i < count; ++i) left -= frozen[i] ? size[i] : base[i];
        return left;
    };
    float initial = free();
    while (std::find(frozen.begin(), frozen.end(), false) != frozen.end()) {
        float left = free();
        float factors = 0;
        float weights = 0;
        for (std::size_t i = 0; i < count; ++i) {
            if (frozen[i]) continue;
            factors += factor[i];
            weights += growing ? factor[i] : factor[i] * base[i];
        }
        if (factors < 1 && std::abs(initial * factors) < std::abs(left)) left = initial * factors;
        std::vector<float> offs(count);
        float violation = 0;
        for (std::size_t i = 0; i < count; ++i) {
            if (frozen[i]) continue;
            float share = weights > 0 ? left * (growing ? factor[i] : factor[i] * base[i]) / weights : 0;
            float want = base[i] + share;
            size[i] = clampSize(want, low[i], high[i]);
            offs[i] = size[i] - want;
            violation += offs[i];
        }
        bool all = std::abs(violation) < kSlack;
        bool any = false;
        for (std::size_t i = 0; i < count; ++i) {
            if (frozen[i]) continue;
            if (all || (violation > 0 ? offs[i] > 0 : offs[i] < 0)) {
                frozen[i] = true;
                any = true;
            }
        }
        if (!any) break;
    }
}

}  // namespace

void Box::measure(const TextStyle& style) {
    Node::measure(style);
    Result r = flex(kNone, kNone);
    rect.width = r.width;
    rect.height = r.height;
}

float Box::heightFor(float width) { return width == natural_width ? natural_height : flex(width, kNone).height; }

float Box::widthOf(const Node& node, Fit fit) { return fit == Fit::Natural ? node.natural_width : fit == Fit::Words ? node.narrow_width : node.broken_width; }

float Box::narrowWidth(bool broken) const {
    Fit fit = broken ? Fit::Letters : Fit::Words;
    for (const NodePtr& child : children)
        if (!child->layout.hidden && !child->layout.absolute && widthOf(*child, fit) < child->natural_width) return flex(kNone, kNone, fit).width;
    return natural_width;
}

Box::Result Box::flex(float width, float height, Fit fit) const {
    Edges pad = padding();
    bool row = layout.flow == Flow::Auto ? row_ : layout.flow == Flow::Row || layout.flow == Flow::RowReverse;
    bool reverse = layout.flow == Flow::RowReverse || layout.flow == Flow::ColumnReverse;
    float inner_w = width < 0 ? kNone : std::max(0.f, width - pad.left - pad.right);
    float inner_h = height < 0 ? kNone : std::max(0.f, height - pad.top - pad.bottom);
    float room = row ? inner_w : inner_h;
    float cross_room = row ? inner_h : inner_w;
    float row_gap = resolve(layout.row_gap, kNone, kGap);
    float column_gap = resolve(layout.column_gap, kNone, kGap);
    float gap = row ? column_gap : row_gap;
    float line_gap = row ? row_gap : column_gap;
    int before = row ? kLeft : kTop;
    int after = row ? kRight : kBottom;
    int cross_before = row ? kTop : kLeft;
    int cross_after = row ? kBottom : kRight;

    auto alignOf = [&](const Node& n) {
        Align a = n.layout.align_self != Align::Auto ? n.layout.align_self : layout.align_items;
        if (a == Align::Auto) a = n.stretches() ? Align::Stretch : Align::Start;
        bool sized = (row ? n.layout.height : n.layout.width).unit != Unit::Auto;
        if (a == Align::Stretch && (sized || autoMargin(n, cross_before) || autoMargin(n, cross_after))) a = Align::Start;
        return a;
    };

    Result out;
    for (const NodePtr& child : children) {
        if (child->layout.hidden || child->layout.absolute) continue;
        Node& n = *child;
        Item item;
        item.node = &n;
        item.margin_main = margin(n, before) + margin(n, after);
        item.margin_cross = margin(n, cross_before) + margin(n, cross_after);
        float content = widthOf(n, fit);
        float natural = 0;
        if (row) {
            natural = n.fitsParent() && inner_w >= 0 ? std::min(content, std::max(0.f, inner_w - item.margin_main)) : content;
            item.base = n.resolve(n.layout.width, inner_w, natural);
        } else {
            bool stretch = alignOf(n) == Align::Stretch && inner_w >= 0 && !layout.wrap;
            float most = (n.stretches() || n.fitsParent()) && inner_w >= 0 ? std::min(content, inner_w - item.margin_cross) : content;
            float w = stretch ? inner_w - item.margin_cross : n.resolve(n.layout.width, inner_w, most);
            item.cross = limitWidth(n, std::max(0.f, w), inner_w);
            natural = n.heightFor(item.cross);
            item.base = n.resolve(n.layout.height, inner_h, natural);
        }
        float floor = n.shrinks(!row) ? 0 : std::min(row ? std::min(natural, n.narrow_width) : natural, item.base);
        float broken = row ? std::min(floor, n.broken_width) : floor;
        if (n.layout.basis.unit != Unit::Auto) item.base = n.resolve(n.layout.basis, room, item.base);
        const Length& low = row ? n.layout.min_width : n.layout.min_height;
        if (row && inner_w >= 0 && !layout.wrap && n.layout.basis.unit != Unit::Auto) floor = broken;
        item.low = low.unit == Unit::Auto ? floor : n.resolve(low, room, 0);
        item.high = n.resolve(row ? n.layout.max_width : n.layout.max_height, room, kHuge);
        item.low = low.unit == Unit::Auto ? std::min(item.low, item.high) : item.low;
        item.broken = low.unit == Unit::Auto ? std::min(item.low, broken) : item.low;
        item.main = clampSize(item.base, item.low, item.high);
        out.items.push_back(item);
    }
    if (reverse) std::reverse(out.items.begin(), out.items.end());

    float main_used = 0;
    float cross_used = 0;
    std::size_t count = out.items.size();
    for (std::size_t first = 0; first < count;) {
        std::size_t last = first;
        float total = 0;
        while (last < count) {
            float next = out.items[last].main + out.items[last].margin_main + (last > first ? gap : 0);
            if (layout.wrap && room >= 0 && last > first && total + next > room + kSlack) break;
            total += next;
            ++last;
        }
        std::size_t n = last - first;

        if (room >= 0) {
            float items_room = room - gap * static_cast<float>(n - 1);
            std::vector<float> size(n), base(n), low(n), high(n), grow(n), shrink(n);
            float used = 0;
            for (std::size_t i = 0; i < n; ++i) {
                const Item& item = out.items[first + i];
                items_room -= item.margin_main;
                size[i] = item.main;
                base[i] = item.base;
                low[i] = item.low;
                high[i] = item.high;
                grow[i] = item.node->layout.grow;
                shrink[i] = item.node->layout.shrink;
                used += item.main;
            }
            while (true) {
                flexLine(size, base, low, high, used < items_room ? grow : shrink, items_room);
                used = 0;
                for (float w : size) used += w;
                if (used <= items_room + kSlack) break;
                std::size_t widest = n;
                float most = kSlack;
                for (std::size_t i = 0; i < n; ++i) {
                    float spare = low[i] - out.items[first + i].broken;
                    if (spare <= most) continue;
                    most = spare;
                    widest = i;
                }
                if (widest == n) break;
                low[widest] = out.items[first + widest].broken;
                used = 0;
                for (std::size_t i = 0; i < n; ++i) used += size[i] = clampSize(base[i], low[i], high[i]);
            }
            total = room - items_room;
            for (std::size_t i = 0; i < n; ++i) {
                out.items[first + i].main = size[i];
                total += size[i];
            }
        }

        float line_cross = 0;
        for (std::size_t i = first; i < last; ++i) {
            Item& item = out.items[i];
            if (row) {
                float natural = item.node->heightFor(item.main);
                item.cross = limitHeight(*item.node, item.node->resolve(item.node->layout.height, inner_h, natural), inner_h);
            }
            line_cross = std::max(line_cross, item.cross + item.margin_cross);
        }
        if (!layout.wrap && cross_room >= 0) line_cross = cross_room;

        float left = room >= 0 ? room - total : 0;
        int autos = 0;
        for (std::size_t i = first; i < last; ++i) autos += autoMargin(*out.items[i].node, before) + autoMargin(*out.items[i].node, after);
        float at = 0;
        float between = gap;
        float auto_size = 0;
        Justify justify = layout.justify;
        if (reverse && justify == Justify::Start)
            justify = Justify::End;
        else if (reverse && justify == Justify::End)
            justify = Justify::Start;
        if (autos > 0) {
            auto_size = std::max(0.f, left) / static_cast<float>(autos);
        } else if (justify == Justify::Center) {
            at = left / 2;
        } else if (justify == Justify::End) {
            at = left;
        } else if (left > 0 && justify == Justify::Between && n > 1) {
            between += left / static_cast<float>(n - 1);
        } else if (left > 0 && justify == Justify::Around) {
            at = left / static_cast<float>(n) / 2;
            between += left / static_cast<float>(n);
        } else if (left > 0 && justify == Justify::Evenly) {
            at = left / static_cast<float>(n + 1);
            between += left / static_cast<float>(n + 1);
        }
        if (at < 0) at = 0;

        for (std::size_t i = first; i < last; ++i) {
            Item& item = out.items[i];
            const Node& node = *item.node;
            at += margin(node, before) + (autoMargin(node, before) ? auto_size : 0);
            item.main_pos = at;
            at += item.main + margin(node, after) + (autoMargin(node, after) ? auto_size : 0) + between;

            Align align = alignOf(node);
            if (align == Align::Stretch) {
                float full = std::max(0.f, line_cross - item.margin_cross);
                item.cross = row ? limitHeight(node, full, inner_h) : limitWidth(node, full, inner_w);
            }
            float spare = line_cross - item.cross - item.margin_cross;
            bool auto_before = autoMargin(node, cross_before);
            bool auto_after = autoMargin(node, cross_after);
            float shift = 0;
            if (auto_before || auto_after)
                shift = std::max(0.f, auto_before && auto_after ? spare / 2 : auto_before ? spare : 0);
            else if (align == Align::Center)
                shift = spare / 2;
            else if (align == Align::End)
                shift = spare;
            item.cross_pos = cross_used + margin(node, cross_before) + shift;
        }
        main_used = std::max(main_used, total);
        cross_used += line_cross;
        first = last;
        if (first < count) cross_used += line_gap;
    }

    out.width = width >= 0 ? width : (row ? main_used : cross_used) + pad.left + pad.right;
    out.height = height >= 0 ? height : (row ? cross_used : main_used) + pad.top + pad.bottom;
    for (Item& item : out.items) {
        item.main_pos += row ? pad.left : pad.top;
        item.cross_pos += row ? pad.top : pad.left;
        if (!row) {
            std::swap(item.main_pos, item.cross_pos);
            std::swap(item.main, item.cross);
        }
    }
    return out;
}

void Box::place(float x, float y) {
    rect.x = x;
    rect.y = y;
    Result r = flex(rect.width, rect.height);
    for (const Item& item : r.items) {
        item.node->rect.width = item.main;
        item.node->rect.height = item.cross;
        item.node->place(std::round(x + item.main_pos), std::round(y + item.cross_pos));
    }
    for (const NodePtr& child : children)
        if (child->layout.absolute && !child->layout.hidden) placeAbsolute(*child);
}

void Box::placeAbsolute(Node& n) const {
    const Layout& s = n.layout;
    Edges frame = border();
    Rect area{rect.x + frame.left, rect.y + frame.top, std::max(0.f, rect.width - frame.left - frame.right), std::max(0.f, rect.height - frame.top - frame.bottom)};
    auto has = [&](int side) { return s.inset[side].unit != Unit::Auto; };
    float left = n.resolve(s.inset[kLeft], area.width, 0) + margin(n, kLeft);
    float right = n.resolve(s.inset[kRight], area.width, 0) + margin(n, kRight);
    float top = n.resolve(s.inset[kTop], area.height, 0) + margin(n, kTop);
    float bottom = n.resolve(s.inset[kBottom], area.height, 0) + margin(n, kBottom);
    float w = has(kLeft) && has(kRight) ? std::max(0.f, area.width - left - right) : std::max(n.broken_width, std::min(n.natural_width, area.width - left - right));
    w = limitWidth(n, n.resolve(s.width, area.width, w), area.width);
    float h = has(kTop) && has(kBottom) ? std::max(0.f, area.height - top - bottom) : n.heightFor(w);
    h = limitHeight(n, n.resolve(s.height, area.height, h), area.height);
    n.rect.width = w;
    n.rect.height = h;
    float x = !has(kLeft) && has(kRight) ? area.width - right - w : left;
    float y = !has(kTop) && has(kBottom) ? area.height - bottom - h : top;
    n.place(std::round(area.x + x), std::round(area.y + y));
}

void Box::paint(DrawList& list, const TextStyle& style) const {
    for (bool absolute : {false, true})
        for (const NodePtr& child : children)
            if (child->layout.absolute == absolute) child->draw(list, style);
}

Node* Box::hit(float x, float y) {
    if (!isEnabled() || layout.hidden) return nullptr;
    for (bool absolute : {true, false})
        for (auto it = children.rbegin(); it != children.rend(); ++it)
            if ((*it)->layout.absolute == absolute)
                if (Node* found = (*it)->hit(x, y)) return found;
    return nullptr;
}

}  // namespace cx::gui
