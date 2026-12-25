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

static std::optional<TextCommand> text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return t;
    return std::nullopt;
}

static void testStatus() {
    Window window{"status", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    int line = 3;
    int presses = 0;
    int inside = 0;
    bool ask = false;
    ui.add(column(button("Body", [&] { ++inside; }), dialog(ask, "Ask", label("Sure?"))));
    ui.setStatusBar(statusbar("Line ", line, label("UTF-8"), button("Bell", [&] { ++presses; })));
    CHECK(ui.setStyle("window{padding:0}"));
    auto status = text(ui, "Line 3");
    CHECK(status && status->y > 260 && status->size == 13);
    CHECK(text(ui, "UTF-8") && text(ui, "UTF-8")->x > status->x);
    line = 42;
    CHECK(ui.needsRedraw() && text(ui, "Line 42"));
    auto bell = text(ui, "Bell");
    click(ui, bell->x + 2, bell->y + 4);
    CHECK(presses == 1);
    key(ui, Key::Tab);
    key(ui, Key::Tab);
    key(ui, Key::Space);
    CHECK(presses == 2 && inside == 0);
    key(ui, Key::Tab);
    key(ui, Key::Space);
    CHECK(inside == 1);
    ask = true;
    ui.paint();
    click(ui, bell->x + 2, bell->y + 4);
    CHECK(presses == 2);
    ask = false;
    ui.paint();
    CHECK(ui.setStyle("window{padding:0} statusbar { background: #ff0000; padding: 10px; } statusbar label { color: #00ff00; }"));
    status = text(ui, "Line 42");
    CHECK(status && status->color == (Color{0, 255, 0, 255}) && status->x == 10);
    bool red = false;
    for (const RectCommand& r : ui.drawList().rects()) red = red || (r.color == (Color{255, 0, 0, 255}) && r.width == 400);
    CHECK(red);
    ui.setStatusBar(nullptr);
    CHECK(!text(ui, "Line 42"));
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testStatus();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
