#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <optional>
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

static void mouse(Ui& ui, EventType type, float x, float y, MouseButton button = MouseButton::Left) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = button;
    ui.handle(e);
}

static void click(Ui& ui, float x, float y) {
    mouse(ui, EventType::MouseDown, x, y);
    mouse(ui, EventType::MouseUp, x, y);
}

static void rightClick(Ui& ui, float x, float y) {
    mouse(ui, EventType::MouseDown, x, y, MouseButton::Right);
    mouse(ui, EventType::MouseUp, x, y, MouseButton::Right);
}

static void key(Ui& ui, Key k, bool shift = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.shift = shift;
    ui.handle(e);
}

static std::optional<TextCommand> text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return t;
    return std::nullopt;
}

static void press(Ui& ui, const std::string& s) {
    auto t = text(ui, s);
    CHECK(t);
    if (t) click(ui, t->x + 2, t->y + 4);
}

static Font font;

struct Fixture {
    Window window{"context", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int copies = 0;
    int deep = 0;
    int gone = 0;
    int area = 0;
    int other = 0;
    bool never = false;

    Fixture() {
        ui.setFont(font, 16);
        ui.add(column(contextmenu(button("Target", nullptr), item("Copy", "Ctrl+C", [this] { ++copies; }), separator(), menu("More", item("Deep", [this] { ++deep; })), enabled(never, item("Gone", [this] { ++gone; }))),
                      button("Other", [this] { ++other; }), contextmenu(label("Area"), item("Here", [this] { ++area; })),
                      enabled(never, contextmenu(button("Off", nullptr), item("Hidden", nullptr)))));
        CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
        ui.paint();
    }
};

static void testOpen() {
    Fixture f;
    CHECK(!text(f.ui, "Copy"));
    rightClick(f.ui, 20, 10);
    auto copy = text(f.ui, "Copy");
    CHECK(copy && copy->x > 20 && copy->x < 60 && copy->y > 10 && copy->y < 30);
    CHECK(text(f.ui, "Ctrl+C") && text(f.ui, "Ctrl+C")->x > copy->x);
    CHECK(text(f.ui, "More") && text(f.ui, "Gone"));
    press(f.ui, "Copy");
    CHECK(f.copies == 1 && !text(f.ui, "Copy"));
    rightClick(f.ui, 20, 10);
    press(f.ui, "Gone");
    CHECK(f.gone == 0 && text(f.ui, "Copy"));
    key(f.ui, Key::Escape);
    CHECK(!text(f.ui, "Copy"));
    rightClick(f.ui, 20, 10);
    click(f.ui, 380, 280);
    CHECK(!text(f.ui, "Copy") && f.other == 0);
    rightClick(f.ui, 20, 10);
    rightClick(f.ui, 380, 280);
    CHECK(!text(f.ui, "Copy"));
}

static void testSubmenu() {
    Fixture f;
    rightClick(f.ui, 20, 10);
    auto more = text(f.ui, "More");
    CHECK(more);
    if (!more) return;
    mouse(f.ui, EventType::MouseMove, more->x + 2, more->y + 4);
    auto deep = text(f.ui, "Deep");
    CHECK(deep && deep->x > more->x + 40);
    press(f.ui, "Deep");
    CHECK(f.deep == 1 && !text(f.ui, "Copy") && !text(f.ui, "Deep"));
}

static void testTargets() {
    Fixture f;
    rightClick(f.ui, 20, 45);
    CHECK(!text(f.ui, "Copy") && !text(f.ui, "Here"));
    rightClick(f.ui, 10, 72);
    CHECK(text(f.ui, "Here"));
    press(f.ui, "Here");
    CHECK(f.area == 1);
    rightClick(f.ui, 10, 98);
    CHECK(!text(f.ui, "Hidden"));
}

static void testEdges() {
    Window window{"edges", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    ui.add(contextmenu(column(label("Board")), item("Copy", "Ctrl+C", nullptr), item("Paste", nullptr), item("Gone", nullptr)));
    CHECK(ui.setStyle("window{padding:0} column{width:400px;height:300px}"));
    ui.paint();
    rightClick(ui, 20, 10);
    auto copy = text(ui, "Copy");
    CHECK(copy && copy->y > 10);
    key(ui, Key::Escape);
    rightClick(ui, 20, 295);
    copy = text(ui, "Copy");
    auto gone = text(ui, "Gone");
    CHECK(copy && gone && gone->y < 295 && copy->y > 150);
    key(ui, Key::Escape);
    rightClick(ui, 398, 10);
    auto ctrl = text(ui, "Ctrl+C");
    copy = text(ui, "Copy");
    CHECK(ctrl && copy && ctrl->x < 398 && copy->x < 330 && copy->y > 10);
}

static void testKeys() {
    Fixture f;
    key(f.ui, Key::Tab);
    key(f.ui, Key::F10, true);
    auto copy = text(f.ui, "Copy");
    CHECK(copy && copy->y > 32);
    key(f.ui, Key::Escape);
    CHECK(!text(f.ui, "Copy"));
    key(f.ui, Key::Menu);
    CHECK(text(f.ui, "Copy"));
    key(f.ui, Key::Escape);
    key(f.ui, Key::Tab);
    key(f.ui, Key::Menu);
    CHECK(!text(f.ui, "Copy"));
    key(f.ui, Key::F10);
    CHECK(!text(f.ui, "Copy"));
}

static void testStyle() {
    Fixture f;
    CHECK(f.ui.setStyle("window{padding:0} column{gap:0} column > button:first-child { color: #00ff00; } contextmenu item { color: #ff0000; } contextmenu menu::popup { background: #0000ff; }"));
    f.ui.paint();
    CHECK(text(f.ui, "Target") && text(f.ui, "Target")->color == (Color{0, 255, 0, 255}));
    rightClick(f.ui, 20, 10);
    CHECK(text(f.ui, "Copy") && text(f.ui, "Copy")->color == (Color{255, 0, 0, 255}));
    bool blue = false;
    for (const RectCommand& r : f.ui.drawList().rects()) blue = blue || (!r.is_shadow && r.color == (Color{0, 0, 255, 255}) && r.x >= 20);
    CHECK(blue);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testOpen();
    testSubmenu();
    testTargets();
    testEdges();
    testKeys();
    testStyle();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
