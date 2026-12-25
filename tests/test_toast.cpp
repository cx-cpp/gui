#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <chrono>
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

static void testToast() {
    Window window{"toast", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    double now = 0;
    ui.setClock([&] { return now; });
    int presses = 0;
    int count = 3;
    ui.add(column(button("Under", [&] { ++presses; })));
    CHECK(ui.setStyle("window{padding:0} button{width:400px;height:300px}"));
    ui.paint();
    CHECK(!ui.needsRedraw());
    ui.toast("Saved");
    CHECK(ui.needsRedraw());
    auto saved = text(ui, "Saved");
    CHECK(saved && saved->x > 300 && saved->y > 240 && saved->color == (Color{255, 255, 255, 255}));
    ui.toast("Left ", count, " files", std::chrono::seconds(5));
    count = 9;
    auto left = text(ui, "Left 3 files");
    saved = text(ui, "Saved");
    CHECK(left && saved && saved->y < left->y);
    now = 2999;
    ui.paint();
    CHECK(!ui.needsRedraw());
    now = 3000;
    CHECK(ui.needsRedraw() && !text(ui, "Saved") && text(ui, "Left 3 files"));
    left = text(ui, "Left 3 files");
    mouse(ui, EventType::MouseMove, left->x + 4, left->y + 4);
    now = 9000;
    CHECK(text(ui, "Left 3 files"));
    mouse(ui, EventType::MouseMove, 10, 10);
    now = 9999;
    CHECK(text(ui, "Left 3 files"));
    now = 10000;
    CHECK(!text(ui, "Left 3 files"));
    ui.toast("Click me");
    auto me = text(ui, "Click me");
    click(ui, me->x + 4, me->y + 4);
    CHECK(!text(ui, "Click me") && presses == 0);
    click(ui, 10, 10);
    CHECK(presses == 1);
    for (int i = 0; i < 7; ++i) ui.toast("N", i);
    CHECK(!text(ui, "N0") && !text(ui, "N1") && text(ui, "N2") && text(ui, "N6"));
    CHECK(ui.setStyle("window{padding:0} button{width:400px;height:300px} toasts { padding: 0; gap: 0; } toast { background: #ff0000; color: #00ff00; max-width: none; }"));
    auto six = text(ui, "N6");
    CHECK(six && six->color == (Color{0, 255, 0, 255}));
    bool red = false;
    for (const RectCommand& r : ui.drawList().rects()) red = red || (r.color == (Color{255, 0, 0, 255}) && std::abs(r.x + r.width - 400) < 1 && r.y + r.height == 300);
    CHECK(red);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testToast();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
