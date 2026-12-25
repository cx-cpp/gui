#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <optional>
#include <string>
#include <vector>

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

static void twice(Ui& ui, float x, float y) {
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

static std::optional<TextCommand> text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return t;
    return std::nullopt;
}

using Rows = std::vector<std::vector<std::string>>;

struct Fixture {
    Window window{"table", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int row = 0;
    int changes = 0;
    int opens = 0;
    Rows rows = {{"beta", "10"}, {"alpha", "9"}, {"gamma", "100"}, {"delta", "2"}};

    Fixture() {
        ui.setFont(font, 16);
        ui.add(column(table(row, {"Name", "Size"}, rows, 3, [this] { ++changes; }, [this] { ++opens; })));
        CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
        ui.paint();
    }
};

static void testSelect() {
    Fixture f;
    auto beta = text(f.ui, "beta");
    auto alpha = text(f.ui, "alpha");
    CHECK(beta && alpha && alpha->y > beta->y && !text(f.ui, "delta"));
    click(f.ui, alpha->x, alpha->y + 4);
    CHECK(f.row == 1 && f.changes == 1);
    twice(f.ui, alpha->x, alpha->y + 4);
    CHECK(f.opens == 1 && f.changes == 1);
    key(f.ui, Key::Down);
    key(f.ui, Key::Down);
    CHECK(f.row == 3 && f.changes == 3 && text(f.ui, "delta"));
    key(f.ui, Key::Home);
    CHECK(f.row == 0);
    key(f.ui, Key::Enter);
    CHECK(f.opens == 2);
    key(f.ui, Key::G);
    CHECK(f.row == 2);
    f.row = 3;
    CHECK(f.ui.needsRedraw() && text(f.ui, "delta"));
    f.rows.push_back({"epsilon", "7"});
    CHECK(f.ui.needsRedraw());
    key(f.ui, Key::End);
    CHECK(f.row == 4 && text(f.ui, "epsilon"));
}

static void testSort() {
    Fixture f;
    auto size = text(f.ui, "Size");
    click(f.ui, size->x + 2, size->y + 4);
    CHECK(text(f.ui, "delta") && text(f.ui, "alpha") && text(f.ui, "beta") && !text(f.ui, "gamma"));
    CHECK(text(f.ui, "delta")->y < text(f.ui, "alpha")->y && text(f.ui, "alpha")->y < text(f.ui, "beta")->y);
    click(f.ui, size->x + 2, size->y + 4);
    CHECK(text(f.ui, "gamma") && text(f.ui, "gamma")->y < text(f.ui, "beta")->y);
    CHECK(f.row == 0);
    key(f.ui, Key::Down);
    CHECK(f.row == 1);
    auto name = text(f.ui, "Name");
    click(f.ui, name->x + 2, name->y + 4);
    key(f.ui, Key::Home);
    CHECK(f.row == 1);
}

static void testResize() {
    Fixture f;
    float before = text(f.ui, "Size")->x;
    float edge = before - 10;
    mouse(f.ui, EventType::MouseMove, edge - 1, 10);
    CHECK(f.ui.cursor() == Cursor::ResizeX);
    mouse(f.ui, EventType::MouseDown, edge - 1, 10);
    mouse(f.ui, EventType::MouseMove, edge + 59, 10);
    mouse(f.ui, EventType::MouseUp, edge + 59, 10);
    CHECK(std::abs(text(f.ui, "Size")->x - (before + 60)) < 1.5f && std::abs(text(f.ui, "10")->x - (before + 60)) < 1.5f);
    mouse(f.ui, EventType::MouseDown, edge + 59, 10);
    mouse(f.ui, EventType::MouseMove, 0, 10);
    mouse(f.ui, EventType::MouseUp, 0, 10);
    CHECK(text(f.ui, "Size")->x < before && text(f.ui, "Size")->x > 40);
}

static void testStyle() {
    Fixture f;
    CHECK(f.ui.setStyle("window{padding:0} tablehead { background: #ff0000; } tablecolumn { color: #00ff00; } tablerow:checked { background: #0000ff; color: #ffff00; } tablerow { padding: 10px 0; }"));
    CHECK(text(f.ui, "Name")->color == (Color{0, 255, 0, 255}) && text(f.ui, "beta")->color == (Color{255, 255, 0, 255}));
    bool red = false;
    bool blue = false;
    for (const RectCommand& r : f.ui.drawList().rects()) {
        red = red || r.color == (Color{255, 0, 0, 255});
        blue = blue || (r.color == (Color{0, 0, 255, 255}) && r.height >= 36);
    }
    CHECK(red && blue);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testSelect();
    testSort();
    testResize();
    testStyle();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
