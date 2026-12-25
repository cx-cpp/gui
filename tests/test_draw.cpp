#include <cstdio>
#include <cx/gui/draw.hpp>

static int failed = 0;
#define CHECK(c)                                               \
    do {                                                       \
        if (!(c)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #c); \
            ++failed;                                          \
        }                                                      \
    } while (0)

using namespace cx::gui;
using namespace cx::gui::detail;

static void testRect() {
    DrawList list;
    CHECK(list.rects().empty());
    list.rect(20, 30, 100, 40, {255, 128, 0, 200});
    CHECK(list.rects().size() == 1);
    const RectCommand& r = list.rects()[0];
    CHECK(r.x == 20 && r.y == 30);
    CHECK(r.width == 100 && r.height == 40);
    CHECK(r.color.r == 255 && r.color.g == 128 && r.color.b == 0 && r.color.a == 200);
}

static void testOrder() {
    DrawList list;
    list.rect(1, 1, 1, 1, {1, 0, 0});
    list.rect(2, 2, 2, 2, {2, 0, 0});
    list.rect(3, 3, 3, 3, {3, 0, 0});
    CHECK(list.rects().size() == 3);
    CHECK(list.rects()[0].color.r == 1);
    CHECK(list.rects()[2].color.r == 3);
}

static void testClear() {
    DrawList list;
    list.rect(0, 0, 10, 10, {});
    list.clear();
    CHECK(list.rects().empty());
    list.rect(5, 5, 5, 5, {});
    CHECK(list.rects().size() == 1);
}

static void testDefaultColor() {
    Color c;
    CHECK(c.r == 0 && c.g == 0 && c.b == 0);
    CHECK(c.a == 255);
}

int main() {
    testRect();
    testOrder();
    testClear();
    testDefaultColor();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
