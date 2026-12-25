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

struct Fixture {
    Window window{"spin", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int count = 5;
    float scale = 1.5f;
    int changes = 0;
    bool never = false;

    Fixture() {
        ui.setFont(font, 16);
        ui.add(column(spin(count, 0, 10, [this] { ++changes; }), spin(scale, 0.5, 2, 0.1), enabled(never, spin(count, 0, 10))));
        CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
        ui.paint();
    }
};

static void testButtons() {
    Fixture f;
    CHECK(shows(f.ui, "5") && shows(f.ui, "1.5"));
    click(f.ui, 110, 8);
    CHECK(f.count == 6 && f.changes == 1 && shows(f.ui, "6"));
    click(f.ui, 110, 22);
    click(f.ui, 110, 22);
    CHECK(f.count == 4 && f.changes == 3);
    for (int i = 0; i < 20; ++i) click(f.ui, 110, 8);
    CHECK(f.count == 10 && f.changes == 9);
    click(f.ui, 110, 34);
    CHECK(std::abs(f.scale - 1.6f) < 1e-5f && shows(f.ui, "1.6"));
    click(f.ui, 110, 62);
    CHECK(f.count == 10);
}

static void testKeys() {
    Fixture f;
    key(f.ui, Key::Tab);
    key(f.ui, Key::Up);
    CHECK(f.count == 6);
    key(f.ui, Key::PageDown);
    CHECK(f.count == 0 && shows(f.ui, "0"));
    key(f.ui, Key::Down);
    CHECK(f.count == 0 && f.changes == 2);
    key(f.ui, Key::Tab);
    for (int i = 0; i < 3; ++i) key(f.ui, Key::Down);
    CHECK(std::abs(f.scale - 1.2f) < 1e-5f && shows(f.ui, "1.2"));
    key(f.ui, Key::Tab, true);
    key(f.ui, Key::A, false, true);
    type(f.ui, "7");
    CHECK(f.count == 0);
    key(f.ui, Key::Enter);
    CHECK(f.count == 7 && f.changes == 3);
    key(f.ui, Key::A, false, true);
    type(f.ui, "4x2");
    CHECK(shows(f.ui, "42"));
    key(f.ui, Key::Tab);
    CHECK(f.count == 10 && shows(f.ui, "10"));
    key(f.ui, Key::A, false, true);
    type(f.ui, "-");
    key(f.ui, Key::Tab, true);
    CHECK(std::abs(f.scale - 1.2f) < 1e-5f && shows(f.ui, "1.2"));
    key(f.ui, Key::Tab);
    key(f.ui, Key::A, false, true);
    type(f.ui, "0,75");
    click(f.ui, 300, 200);
    CHECK(std::abs(f.scale - 0.75f) < 1e-5f && shows(f.ui, "0.75"));
}

static void testOutside() {
    Fixture f;
    f.count = 3;
    CHECK(f.ui.needsRedraw() && shows(f.ui, "3"));
    CHECK(f.changes == 0);
}

static void testStyle() {
    Fixture f;
    CHECK(f.ui.setStyle("window{padding:0} column{gap:0} spin { width: 200px; } spin::up, spin::down { width: 40px; background: #ff0000; } spin::up:disabled { background: #00ff00; }"));
    f.count = 10;
    f.ui.paint();
    int red = 0;
    int green = 0;
    for (const RectCommand& r : f.ui.drawList().rects()) {
        if (r.color == (Color{255, 0, 0, 255}) && std::abs(r.width - 40) < 1) ++red;
        if (r.color == (Color{0, 255, 0, 255}) && std::abs(r.width - 40) < 1 && r.x > 150) ++green;
    }
    CHECK(green == 2 && red >= 3);
    click(f.ui, 180, 22);
    CHECK(f.count == 9);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testButtons();
    testKeys();
    testOutside();
    testStyle();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
