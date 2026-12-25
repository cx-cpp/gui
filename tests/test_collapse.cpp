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

static void testCollapse() {
    Window window{"collapse", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    bool open = true;
    bool flag = false;
    bool never = false;
    int count = 3;
    int presses = 0;
    ui.add(column(collapse("General", column(checkbox("Auto", flag), button("Inner", [&] { ++presses; })), open), collapse("More (", count, ")", button("Hidden", [&] { ++presses; })),
                  enabled(never, collapse("Off", label("Gone"))), button("After", [&] { ++presses; })));
    CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
    CHECK(text(ui, "Auto") && text(ui, "More (3)") && !text(ui, "Hidden"));
    float after = text(ui, "After")->y;
    auto head = text(ui, "General");
    click(ui, head->x, head->y + 4);
    CHECK(!open && !text(ui, "Auto") && text(ui, "After")->y < after);
    key(ui, Key::Space);
    CHECK(open && text(ui, "Auto"));
    key(ui, Key::Left);
    CHECK(!open);
    key(ui, Key::Right);
    CHECK(open);
    key(ui, Key::Tab);
    key(ui, Key::Tab);
    key(ui, Key::Tab);
    key(ui, Key::Tab);
    key(ui, Key::Space);
    CHECK(presses == 1);
    head = text(ui, "More (3)");
    click(ui, head->x, head->y + 4);
    CHECK(text(ui, "Hidden"));
    count = 5;
    CHECK(ui.needsRedraw() && text(ui, "More (5)"));
    head = text(ui, "Off");
    click(ui, head->x, head->y + 4);
    CHECK(!text(ui, "Gone"));
    key(ui, Key::Tab, true);
    key(ui, Key::Space);
    CHECK(presses == 2);
}

static void testStyle() {
    Window window{"collapse", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    ui.add(column(collapse("Head", label("Body"))));
    CHECK(ui.setStyle("window{padding:0} collapse::header { background: #ff0000; padding: 10px; } collapse::arrow { display: none; } collapse:checked::body { background: #00ff00; padding: 20px; } collapse:checked::header { background: #0000ff; }"));
    auto head = text(ui, "Head");
    CHECK(head && head->x == 10);
    bool red = false;
    for (const RectCommand& r : ui.drawList().rects()) red = red || r.color == (Color{255, 0, 0, 255});
    CHECK(red);
    click(ui, 12, 12);
    auto body = text(ui, "Body");
    CHECK(body && body->x == 20);
    bool green = false;
    bool blue = false;
    for (const RectCommand& r : ui.drawList().rects()) {
        green = green || r.color == (Color{0, 255, 0, 255});
        blue = blue || r.color == (Color{0, 0, 255, 255});
    }
    CHECK(green && blue);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testCollapse();
    testStyle();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
