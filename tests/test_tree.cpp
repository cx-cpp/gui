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

static std::optional<TextCommand> text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return t;
    return std::nullopt;
}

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

struct Fixture {
    Window window{"tree", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int picked = -1;
    int changes = 0;
    int opens = 0;
    std::vector<TreeNode> items = {{"src", {{"main"}, {"lib", {{"deep"}}}}, true}, {"docs", {{"guide", {}, false, 50}}}, {"readme"}};

    Fixture() {
        ui.setFont(font, 16);
        ui.add(column(tree(picked, items, 6, [this] { ++changes; }, [this] { ++opens; })));
        CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
        ui.paint();
    }
};

static void testTree() {
    Fixture f;
    CHECK(text(f.ui, "src") && text(f.ui, "main") && text(f.ui, "lib") && !text(f.ui, "deep") && !text(f.ui, "guide"));
    CHECK(text(f.ui, "main")->x > text(f.ui, "src")->x + 10);
    auto lib = text(f.ui, "lib");
    click(f.ui, lib->x + 2, lib->y + 4);
    CHECK(f.picked == 2 && f.changes == 1 && !f.items[0].children[1].open);
    click(f.ui, lib->x - 12, lib->y + 4);
    CHECK(f.items[0].children[1].open && text(f.ui, "deep") && f.picked == 2);
    key(f.ui, Key::Down);
    CHECK(f.picked == 3);
    key(f.ui, Key::Left);
    CHECK(f.picked == 2);
    key(f.ui, Key::Left);
    CHECK(!f.items[0].children[1].open && !text(f.ui, "deep"));
    key(f.ui, Key::Right);
    key(f.ui, Key::Right);
    CHECK(f.picked == 3);
    key(f.ui, Key::Home);
    key(f.ui, Key::Left);
    CHECK(!f.items[0].open && !text(f.ui, "main") && f.picked == 0);
    key(f.ui, Key::Down);
    key(f.ui, Key::Right);
    key(f.ui, Key::Down);
    CHECK(f.picked == 50 && text(f.ui, "guide"));
    key(f.ui, Key::Enter);
    CHECK(f.opens == 1);
    key(f.ui, Key::Up);
    key(f.ui, Key::Left);
    auto docs = text(f.ui, "docs");
    twice(f.ui, docs->x + 2, docs->y + 4);
    CHECK(f.items[1].open && f.opens == 2);
    key(f.ui, Key::R);
    CHECK(f.picked == 6);
    f.items.push_back({"extra"});
    CHECK(f.ui.needsRedraw() && text(f.ui, "extra"));
    key(f.ui, Key::End);
    CHECK(f.picked == 7);
    f.items[0].open = true;
    CHECK(f.ui.needsRedraw() && text(f.ui, "main"));
}

static void testStyle() {
    Fixture f;
    CHECK(f.ui.setStyle("window{padding:0} treeitem::indent { width: 40px; } treeitem:expanded { color: #ff0000; } treeitem::arrow { display: none; } tree { padding: 0; } treeitem { padding: 0; gap: 0; }"));
    CHECK(text(f.ui, "src")->x == 1 && text(f.ui, "main")->x == 41 && text(f.ui, "src")->color == (Color{255, 0, 0, 255}));
    CHECK(text(f.ui, "main")->color != (Color{255, 0, 0, 255}));
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testTree();
    testStyle();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
