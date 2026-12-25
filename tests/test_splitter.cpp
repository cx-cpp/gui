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
using namespace cx::gui::detail;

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

static void doubleClick(Ui& ui, float x, float y) {
    click(ui, x, y);
    Event e;
    e.type = EventType::MouseDown;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    e.clicks = 2;
    ui.handle(e);
    mouse(ui, EventType::MouseUp, x, y);
}

static bool hasColor(Ui& ui, Color c) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.color == c) return true;
    return false;
}

static void testMinAndCollapse() {
    Window window{"split", 400, 400};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    float ratio = 0.7f;
    bool closed = false;
    ui.add(column(vsplit(label("Edit"), label("Panel"), ratio).minSize(100, 60).collapsible(Pane::Second, closed)));
    CHECK(ui.setStyle("window{padding:0} column{gap:0} vsplit{height:301px} vsplit:collapsed::handle{background:#ff0000}"));
    CHECK(handleAt(ui, true, 400) == 210);
    drag(ui, 10, 210, 10, 290);
    CHECK(handleAt(ui, true, 400) == 240);
    drag(ui, 10, 240, 10, 20);
    CHECK(handleAt(ui, true, 400) == 100);
    float kept = ratio;
    CHECK(!hasColor(ui, Color{255, 0, 0, 255}));
    doubleClick(ui, 10, 100);
    CHECK(closed);
    CHECK(handleAt(ui, true, 400) == -1 || !shows(ui, "Panel"));
    CHECK(!shows(ui, "Panel") && shows(ui, "Edit"));
    CHECK(hasColor(ui, Color{255, 0, 0, 255}));
    CHECK(ratio == kept);
    closed = false;
    CHECK(shows(ui, "Panel"));
    CHECK(handleAt(ui, true, 400) == 100);
    closed = true;
    CHECK(!shows(ui, "Panel"));
    drag(ui, 10, 299, 10, 150);
    CHECK(!closed && shows(ui, "Panel"));
    CHECK(handleAt(ui, true, 400) == 100);
    click(ui, 10, 100);
    key(ui, Key::Enter);
    CHECK(closed);
    key(ui, Key::Enter);
    CHECK(!closed);
    CHECK(ui.setStyle("window{padding:0} column{gap:0} vsplit{height:121px}"));
    CHECK(handleAt(ui, true, 400) == 100);
    CHECK(ui.setStyle("window{padding:0} column{gap:0} vsplit{height:51px}"));
    CHECK(handleAt(ui, true, 400) == 50);
}

static void testCollapseSides() {
    Window window{"split", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    float ratio = 0.5f;
    ui.add(column(hsplit(label("Side"), label("Main"), ratio), hsplit(label("Fixed"), label("Other")).collapsible(Pane::None)));
    CHECK(ui.setStyle("window{padding:0} column{gap:0} hsplit{height:100px}"));
    CHECK(handleAt(ui, false, 100) == 200);
    doubleClick(ui, 200, 50);
    CHECK(!shows(ui, "Side") && shows(ui, "Main"));
    doubleClick(ui, 0, 50);
    CHECK(shows(ui, "Side"));
    CHECK(ratio == 0.5f);
    doubleClick(ui, 200, 150);
    CHECK(shows(ui, "Fixed") && shows(ui, "Other"));
    bool hidden = true;
    ui.add(label("x").minSize(1, 2).collapsible(Pane::First, hidden));
    CHECK(shows(ui, "x"));
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testHorizontal();
    testVertical();
    testMinAndCollapse();
    testCollapseSides();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
