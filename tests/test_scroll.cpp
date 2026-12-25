#include <SDL3/SDL.h>

#include <cstdio>
#include <cx/gui/ui.hpp>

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

static void mouse(Ui& ui, EventType type, float x, float y, float dy = 0) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.dy = dy;
    e.button = MouseButton::Left;
    ui.handle(e);
}

static void click(Ui& ui, float x, float y) {
    mouse(ui, EventType::MouseDown, x, y);
    mouse(ui, EventType::MouseUp, x, y);
}

static void wheel(Ui& ui, float x, float y, float dy) { mouse(ui, EventType::MouseWheel, x, y, dy); }

static void tab(Ui& ui) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = Key::Tab;
    ui.handle(e);
}

static bool has(Ui& ui, float x, float y, float w, float h) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == x && r.y == y && r.width == w && r.height == h) return true;
    return false;
}

static bool bar(Ui& ui, float x, float y, float w) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == x && r.y == y && r.width == w && r.color == (Color{196, 201, 209, 255})) return true;
    return false;
}

struct Fixture {
    Window window{"scroll", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int last = 0;
    int below = 0;

    Fixture() {
        ui.add(column(scroll(100, column(button("1", [this] { last = 1; }), button("2", [this] { last = 2; }), button("3", [this] { last = 3; }),
                                         button("4", [this] { last = 4; }), button("5", [this] { last = 5; }), button("6", [this] { last = 6; }))),
                      button("below", [this] { ++below; })));
        ui.paint();
    }
};

static void testWheel() {
    Fixture f;
    CHECK(bar(f.ui, 176, 8, 5));
    CHECK(has(f.ui, 8, 116, 160, 28));
    click(f.ui, 20, 20);
    CHECK(f.last == 1);
    f.ui.paint();
    wheel(f.ui, 20, 20, 1);
    CHECK(!f.ui.needsRedraw());
    wheel(f.ui, 20, 20, -1);
    CHECK(f.ui.needsRedraw());
    CHECK(has(f.ui, 8, -40, 160, 28));
    click(f.ui, 20, 10);
    CHECK(f.last == 2);
    wheel(f.ui, 20, 20, -100);
    CHECK(has(f.ui, 8, 80, 160, 28));
    f.ui.paint();
    wheel(f.ui, 20, 20, -1);
    CHECK(!f.ui.needsRedraw());
    click(f.ui, 20, 90);
    CHECK(f.last == 6);
    wheel(f.ui, 300, 200, 5);
    CHECK(has(f.ui, 8, 80, 160, 28));
}

static void testClipped() {
    Fixture f;
    click(f.ui, 20, 120);
    CHECK(f.below == 1 && f.last == 0);
    click(f.ui, 20, 112);
    CHECK(f.below == 1 && f.last == 0);
    f.ui.paint();
    CHECK(f.renderer.pixel(20, 112).r == 255);
    CHECK(f.renderer.pixel(20, 90).r == 246);
}

static void testThumb() {
    Fixture f;
    mouse(f.ui, EventType::MouseDown, 180, 20);
    CHECK(has(f.ui, 8, 8, 160, 28));
    mouse(f.ui, EventType::MouseMove, 180, 500);
    CHECK(has(f.ui, 8, 80, 160, 28));
    mouse(f.ui, EventType::MouseMove, 20, 20);
    CHECK(has(f.ui, 8, 8, 160, 28));
    mouse(f.ui, EventType::MouseUp, 20, 20);
    CHECK(f.last == 0);
    mouse(f.ui, EventType::MouseMove, 180, 500);
    CHECK(has(f.ui, 8, 8, 160, 28));
    click(f.ui, 180, 107);
    CHECK(has(f.ui, 8, 80, 160, 28));
}

static void testHoverAfterWheel() {
    Fixture f;
    mouse(f.ui, EventType::MouseMove, 20, 50);
    f.ui.paint();
    CHECK(f.renderer.pixel(20, 50).r == 236);
    wheel(f.ui, 20, 50, -1);
    f.ui.paint();
    CHECK(f.renderer.pixel(20, 50).r == 236);
    CHECK(f.renderer.pixel(20, 10).r == 246);
}

static void testNoOverflow() {
    Window window("scroll", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.add(column(scroll(100, button("a", nullptr)), button("b", nullptr)));
    ui.paint();
    CHECK(ui.drawList().rects().size() == 4);
    CHECK(ui.drawList().clips().empty());
    CHECK(has(ui, 8, 44, 160, 28));
    wheel(ui, 20, 20, -1);
    CHECK(!ui.needsRedraw());
}

static void testPage() {
    Window window("scroll", 300, 120);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int last = 0;
    ui.setMenuBar(menuBar(menu("File", item("x", nullptr))));
    for (int i = 1; i <= 5; ++i) ui.add(button("b", [&last, i] { last = i; }));
    CHECK(bar(ui, 293, 29, 5));
    wheel(ui, 200, 100, -100);
    CHECK(has(ui, 8, 84, 160, 28));
    click(ui, 20, 90);
    CHECK(last == 5);
    last = 0;
    click(ui, 20, 14);
    CHECK(last == 0);
    ui.paint();
    wheel(ui, 200, 100, 100);
    CHECK(!ui.needsRedraw());
    Event esc;
    esc.type = EventType::KeyDown;
    esc.key = Key::Escape;
    ui.handle(esc);
    wheel(ui, 200, 100, 100);
    CHECK(has(ui, 8, 37, 160, 28));
}

static void testNestedAndReveal() {
    Window window("scroll", 300, 150);
    Renderer renderer(window);
    Ui ui(window, renderer);
    std::string a, b, c;
    ui.add(column(input("a", a), scroll(64, column(button("1", nullptr), button("2", nullptr), button("3", nullptr), input("b", b))), button("4", nullptr), button("5", nullptr), input("c", c)));
    ui.paint();
    wheel(ui, 20, 50, -1);
    CHECK(has(ui, 8, 8, 160, 28));
    wheel(ui, 20, 50, -100);
    wheel(ui, 20, 50, -100);
    CHECK(!has(ui, 8, 8, 160, 28));
    wheel(ui, 280, 50, 100);
    CHECK(has(ui, 8, 8, 160, 28));

    for (int i = 0; i < 5; ++i) tab(ui);
    CHECK(has(ui, 8, 80, 160, 28));
    for (int i = 0; i < 3; ++i) tab(ui);
    CHECK(has(ui, 8, 114, 160, 28));
    tab(ui);
    CHECK(has(ui, 8, 8, 160, 28));
    ui.paint();
    wheel(ui, 280, 50, -100);
    CHECK(!has(ui, 8, 8, 160, 28));
    Event t;
    t.type = EventType::Text;
    t.text = "z";
    ui.handle(t);
    CHECK(a == "z");
    CHECK(has(ui, 8, 8, 160, 28));
}

static void testShrink() {
    Window window("scroll", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.add(scroll(-5, button("x", nullptr)));
    ui.paint();
    ui.add(scroll(50, nullptr));
    ui.add(scroll(50, column()));
    ui.paint();
    click(ui, 10, 10);
    wheel(ui, 10, 10, -1);
    ui.paint();
    CHECK(!ui.needsRedraw());
}

static void testKeepsFocus() {
    Window window("scroll", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    std::string a;
    ui.add(scroll(40, column(input("a", a), button("1", nullptr), button("2", nullptr))));
    ui.paint();
    tab(ui);
    click(ui, 180, 45);
    Event t;
    t.type = EventType::Text;
    t.text = "k";
    ui.handle(t);
    CHECK(a == "k");
}

int main() {
    testWheel();
    testClipped();
    testThumb();
    testHoverAfterWheel();
    testNoOverflow();
    testPage();
    testNestedAndReveal();
    testShrink();
    testKeepsFocus();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
