#pragma once
#include <string>
#include <vector>

namespace cx::gui {

namespace detail {

struct Length {
    enum class Unit { Auto, Px, Percent, Em };

    float value = 0;
    Unit unit = Unit::Auto;
};

struct Edges {
    float top = 0;
    float right = 0;
    float bottom = 0;
    float left = 0;
};

enum class Align { Auto, Start, Center, End, Stretch };
enum class Justify { Start, Center, End, Between, Around, Evenly };
enum class Flow { Auto, Row, Column, RowReverse, ColumnReverse };

struct Layout {
    Length width;
    Length height;
    Length min_width;
    Length min_height;
    Length max_width;
    Length max_height;
    Length margin[4]{{0, Length::Unit::Px}, {0, Length::Unit::Px}, {0, Length::Unit::Px}, {0, Length::Unit::Px}};
    Length padding[4];
    Length inset[4];
    Length row_gap;
    Length column_gap;
    Length basis;
    float grow = 0;
    float shrink = 1;
    Align align_items = Align::Auto;
    Align align_self = Align::Auto;
    Justify justify = Justify::Start;
    Flow flow = Flow::Auto;
    bool wrap = false;
    bool absolute = false;
    bool hidden = false;
};

}  // namespace detail

}  // namespace cx::gui
