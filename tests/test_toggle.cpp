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

static const RectCommand* thumb(Ui& ui, float row) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (!r.is_shadow && r.width == 16 && r.height == 16 && r.y > row && r.y < row + 30 && r.color == (Color{255, 255, 255, 255})) return &r;
    return nullptr;
}

static void testToggle() {
    Window window{"toggle", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    bool on = false;
    bool other = true;
    bool never = false;
    int changes = 0;
    ui.add(column(toggle("Wifi", on, [&] { ++changes; }), toggle("Sound", other), enabled(never, toggle("Off", other))));
    CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
    const RectCommand* t = thumb(ui, 0);
    CHECK(t && t->x < 10);
    float left = t ? t->x : 0;
    click(ui, 20, 12);
    CHECK(on && changes == 1);
    t = thumb(ui, 0);
    CHECK(t && t->x == left + 14);
    key(ui, Key::Space);
    CHECK(!on && changes == 2);
    key(ui, Key::Tab);
    key(ui, Key::Space);
    CHECK(!other);
    key(ui, Key::Tab);
    key(ui, Key::Space);
    CHECK(!other && on && changes == 3);
    on = false;
    click(ui, 20, 64);
    CHECK(!other);
    bool accent = false;
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects()) accent = accent || (r.color == (Color{59, 108, 246, 255}) && r.width == 34);
    CHECK(!accent);
    on = true;
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects()) accent = accent || (r.color == (Color{59, 108, 246, 255}) && r.width == 34);
    CHECK(accent && shows(ui, "Wifi"));
}

static void testStyle() {
    Window window{"toggle", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    bool on = true;
    ui.add(column(toggle("", on)));
    CHECK(ui.setStyle("window{padding:0} toggle::track { width: 60px; height: 24px; padding: 4px; background: #00ff00; } toggle:checked::track { background: #ff0000; } toggle::thumb { width: 16px; height: 16px; background: #0000ff; }"));
    ui.paint();
    bool red = false;
    bool blue = false;
    for (const RectCommand& r : ui.drawList().rects()) {
        red = red || (r.color == (Color{255, 0, 0, 255}) && r.width == 60);
        blue = blue || (r.color == (Color{0, 0, 255, 255}) && r.x == 4 + 60 - 4 - 16 + 0);
    }
    CHECK(red && blue);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testToggle();
    testStyle();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
