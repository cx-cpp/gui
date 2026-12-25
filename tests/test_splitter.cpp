#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>

static int failed = 0;
#define CHECK(c)                                               \
    do {                                                       \
        if (!(c)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #c); \
            ++failed;                                          \
        }                                                      \
    } while (0)

using namespace cx::gui;

static void mouse(Ui& ui, EventType type, float x, float y) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    ui.handle(e);
}

static void click(Ui& ui, float x, float y) {
    mouse(ui, EventType::MouseDown, x, y);
    mouse(ui, EventType::MouseUp, x, y);
}

static void key(Ui& ui, Key k, bool shift = false, bool ctrl = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.shift = shift;
    e.ctrl = ctrl;
    ui.handle(e);
}

static void type(Ui& ui, const std::string& s) {
    Event e;
    e.type = EventType::Text;
    e.text = s;
    ui.handle(e);
}

static bool shows(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return true;
    return false;
}

static Font font;

static void drag(Ui& ui, float x0, float y0, float x1, float y1) {
    mouse(ui, EventType::MouseMove, x0, y0);
    mouse(ui, EventType::MouseDown, x0, y0);
    mouse(ui, EventType::MouseMove, x1, y1);
    mouse(ui, EventType::MouseUp, x1, y1);
}

static float handleAt(Ui& ui, bool vertical, float span) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (vertical ? r.height == 1 && r.width == span : r.width == 1 && r.height == span) return vertical ? r.y : r.x;
    return -1;
}

static void testHorizontal() {
    Window window{"split", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    float ratio = 0.25f;
    int presses = 0;
    ui.add(hsplit(button("Left", [&] { ++presses; }), button("Right", [&] { ++presses; }), ratio));
    CHECK(ui.setStyle("window{padding:0} hsplit{height:300px}"));
    CHECK(handleAt(ui, false, 300) == 100);
    drag(ui, 100, 150, 200, 150);
    CHECK(std::abs(ratio - 200.f / 399) < 0.01f && handleAt(ui, false, 300) == 200);
    drag(ui, 202, 150, 5, 150);
    CHECK(std::abs(ratio - 24.f / 399) < 0.01f && handleAt(ui, false, 300) == 24);
    drag(ui, 24, 150, 399, 150);
    CHECK(std::abs(ratio - 375.f / 399) < 0.01f && handleAt(ui, false, 300) == 375);
    key(ui, Key::Left);
    CHECK(handleAt(ui, false, 300) == 365);
    key(ui, Key::Home);
    CHECK(handleAt(ui, false, 300) == 24);
    ratio = 0.5f;
    CHECK(ui.needsRedraw() && handleAt(ui, false, 300) == 200);
    click(ui, 300, 150);
    CHECK(presses == 1);
}

static void testVertical() {
    Window window{"split", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    bool never = false;
    ui.add(column(vsplit(label("Top"), label("Bottom")), enabled(never, hsplit(label("A"), label("B")))));
    CHECK(ui.setStyle("window{padding:0} column{gap:0} vsplit{height:201px} hsplit{height:60px} vsplit > label:first-child{min-height:50px}"));
    CHECK(handleAt(ui, true, 400) == 100);
    drag(ui, 10, 100, 10, 20);
    CHECK(handleAt(ui, true, 400) == 50);
    drag(ui, 10, 50, 10, 300);
    CHECK(handleAt(ui, true, 400) == 200 - 24);
    float b = handleAt(ui, false, 60);
    drag(ui, 200, 230, 300, 230);
    CHECK(b == 200 && handleAt(ui, false, 60) == b);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testHorizontal();
    testVertical();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
