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

static const Color kAccent{59, 108, 246, 255};

static const RectCommand* find(Ui& ui, float x, float y, float w, float h) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (std::abs(r.x - x) < 0.5f && std::abs(r.y - y) < 0.5f && std::abs(r.width - w) < 0.5f && std::abs(r.height - h) < 0.5f) return &r;
    return nullptr;
}

static const TextCommand* text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return &t;
    return nullptr;
}

static bool ringAt(Ui& ui, float x) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (std::abs(r.x - x) < 0.5f && r.y == 0 && r.shape.border[0] == 2 && r.shape.border[1] == 2 && r.color == kAccent) return true;
    return false;
}

static bool inputFocused(Ui& ui) {
    const RectCommand* r = nullptr;
    ui.paint();
    for (const RectCommand& c : ui.drawList().rects())
        if (c.x == 0 && c.y == 45 && c.width == 200 && c.shape.outlined()) r = &c;
    return r && r->color == kAccent;
}


static Font font;

struct Fixture {
    Window window{"tabs", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int page = 0;
    int changes = 0;
    int count = 3;
    bool off = false;
    std::string name = "kept";
    bool flag = false;

    Fixture() {
        ui.setFont(font, 16);
        ui.add(column(tabs(page, tab("General", column(input("Name", name), checkbox("Flag", flag))), tab("Inbox ", count, column(button("Big", nullptr), button("Bigger", nullptr), button("Biggest", nullptr))),
                           enabled(off, tab("Locked", label("no"))), tab("About", label("cx")), [this] { ++changes; }),
                      button("After", nullptr)));
        CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
        ui.paint();
    }
};

static float buttonX(Ui& ui, const std::string& label) {
    const TextCommand* t = text(ui, label);
    return t ? t->x - 14 : -1;
}

static void testLook() {
    Fixture f;
    const RectCommand* bar = find(f.ui, 0, 0, 400, 33);
    CHECK(bar && bar->color == (Color{227, 230, 235, 255}) && bar->shape.border[2] == 1 && bar->shape.border[0] == 0);
    const TextCommand* general = text(f.ui, "General");
    CHECK(general && general->color == (Color{31, 35, 40, 255}) && std::abs(general->x - 14) < 0.5f && std::abs(general->y - 7) < 0.5f);
    const RectCommand* line = nullptr;
    for (const RectCommand& r : f.ui.drawList().rects())
        if (r.x == 0 && r.y == 0 && r.height == 32 && r.shape.border[2] == 2) line = &r;
    CHECK(line && line->color == kAccent && line->shape.border[0] == 0);
    const TextCommand* inbox = text(f.ui, "Inbox 3");
    CHECK(inbox && inbox->color == (Color{107, 114, 128, 255}));
    const TextCommand* locked = text(f.ui, "Locked");
    CHECK(locked && locked->color == (Color{182, 187, 196, 255}));
    CHECK(text(f.ui, "kept") && !text(f.ui, "Big") && !text(f.ui, "cx"));
    const TextCommand* after = text(f.ui, "After");
    CHECK(after && after->y == 135);
    mouse(f.ui, EventType::MouseMove, buttonX(f.ui, "About") + 5, 10);
    const TextCommand* about = text(f.ui, "About");
    CHECK(about && about->color == (Color{31, 35, 40, 255}));
    f.count = 12;
    CHECK(f.ui.needsRedraw() && text(f.ui, "Inbox 12"));
}

static void testClick() {
    Fixture f;
    click(f.ui, buttonX(f.ui, "Inbox 3") + 5, 10);
    CHECK(f.page == 1 && f.changes == 1);
    CHECK(text(f.ui, "Big") && text(f.ui, "Biggest") && !text(f.ui, "kept") && !text(f.ui, "Flag"));
    CHECK(text(f.ui, "After") && text(f.ui, "After")->y == 135);
    click(f.ui, buttonX(f.ui, "Inbox 3") + 5, 10);
    CHECK(f.page == 1 && f.changes == 1);
    click(f.ui, buttonX(f.ui, "Locked") + 5, 10);
    CHECK(f.page == 1 && f.changes == 1 && text(f.ui, "Big"));
    click(f.ui, 100, 58);
    CHECK(!inputFocused(f.ui));
    click(f.ui, buttonX(f.ui, "General") + 5, 10);
    CHECK(f.page == 0 && f.changes == 2 && text(f.ui, "kept"));
    click(f.ui, 10, 85);
    CHECK(f.flag);
    click(f.ui, buttonX(f.ui, "About") + 5, 10);
    click(f.ui, buttonX(f.ui, "General") + 5, 10);
    CHECK(f.flag && f.name == "kept" && f.changes == 4);
}

static void testCode() {
    Fixture f;
    f.page = 3;
    CHECK(f.ui.needsRedraw());
    CHECK(text(f.ui, "cx") && !text(f.ui, "kept"));
    const TextCommand* about = text(f.ui, "About");
    CHECK(about && about->color == (Color{31, 35, 40, 255}));
    f.page = 9;
    CHECK(text(f.ui, "kept") && !text(f.ui, "cx"));
    f.page = -1;
    CHECK(text(f.ui, "kept"));
    f.page = 2;
    CHECK(text(f.ui, "no"));
    CHECK(f.changes == 0);
}

static void testKeys() {
    Fixture f;
    key(f.ui, Key::Tab);
    CHECK(ringAt(f.ui, 0));
    key(f.ui, Key::Tab);
    CHECK(inputFocused(f.ui) && !ringAt(f.ui, 0));
    key(f.ui, Key::Tab, true);
    CHECK(ringAt(f.ui, 0));
    key(f.ui, Key::Right);
    float inbox = buttonX(f.ui, "Inbox 3");
    CHECK(f.page == 1 && f.changes == 1 && ringAt(f.ui, inbox) && !ringAt(f.ui, 0));
    key(f.ui, Key::Right);
    float about = buttonX(f.ui, "About");
    CHECK(f.page == 3 && ringAt(f.ui, about));
    key(f.ui, Key::Right);
    CHECK(f.page == 0 && ringAt(f.ui, 0));
    key(f.ui, Key::Left);
    CHECK(f.page == 3 && ringAt(f.ui, about) && f.changes == 4);
    key(f.ui, Key::Tab);
    CHECK(!ringAt(f.ui, about));
    key(f.ui, Key::Tab);
    CHECK(ringAt(f.ui, about));
    f.page = 9;
    key(f.ui, Key::Tab);
    CHECK(ringAt(f.ui, 0));
    key(f.ui, Key::Space);
    CHECK(f.page == 0 && f.changes == 4);
    key(f.ui, Key::Up);
    CHECK(f.page == 0 && ringAt(f.ui, 0));
}

static void testCtrlTab() {
    Fixture f;
    key(f.ui, Key::Tab);
    key(f.ui, Key::Tab);
    CHECK(inputFocused(f.ui));
    key(f.ui, Key::Tab, false, true);
    float inbox = buttonX(f.ui, "Inbox 3");
    CHECK(f.page == 1 && f.changes == 1 && ringAt(f.ui, inbox) && text(f.ui, "Big"));
    key(f.ui, Key::Tab, true, true);
    CHECK(f.page == 0 && ringAt(f.ui, 0));
    key(f.ui, Key::Tab, true, true);
    CHECK(f.page == 3);
    click(f.ui, 20, 145);
    key(f.ui, Key::Tab, false, true);
    CHECK(f.page == 0 && !ringAt(f.ui, 0));
    key(f.ui, Key::Tab, false, true);
    CHECK(f.page == 1 && f.changes == 5);
}

static void testStyle() {
    Fixture f;
    CHECK(f.ui.setStyle("window{padding:0} column{gap:0} tabs{gap:10px; padding:5px; background:#010101} tabbar{background:#102030; gap:6px; border:none} "
                        "tabbutton{padding:4px 8px; border-radius:6px; border:none; color:#00ff00} tabbutton:checked{background:#ff0000; color:#ffffff} tabpage{padding:0; background:#020202}"));
    f.ui.paint();
    const RectCommand* bar = find(f.ui, 5, 5, 390, 24);
    CHECK(bar && bar->color == (Color{16, 32, 48, 255}));
    const RectCommand* on = find(f.ui, 5, 5, 70.1678f, 24);
    CHECK(on && on->color == (Color{255, 0, 0, 255}) && on->shape.radius[0] == 6);
    const TextCommand* general = text(f.ui, "General");
    CHECK(general && std::abs(general->x - 13) < 0.5f && general->color == (Color{255, 255, 255, 255}));
    const TextCommand* inbox = text(f.ui, "Inbox 3");
    CHECK(inbox && std::abs(inbox->x - 89) < 0.5f && inbox->color == (Color{0, 255, 0, 255}));
    const RectCommand* page = find(f.ui, 5, 39, 390, 84);
    CHECK(page && page->color == (Color{2, 2, 2, 255}));
    CHECK(f.ui.setStyle("window{padding:0} column{gap:0} tabbar{display:none} tabpage{padding:0}"));
    const TextCommand* kept = text(f.ui, "kept");
    CHECK(kept && kept->y == 6 && !text(f.ui, "General"));
    CHECK(f.ui.setStyle("window{padding:0} column{gap:0} tabbutton:last-child{display:none} .big{display:none}"));
    CHECK(!text(f.ui, "About") && text(f.ui, "Locked"));
}

static void testNested() {
    Window window("nested", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    int outer = 0;
    int inner = 0;
    std::string a;
    std::string b;
    ui.add(tabs(outer, tab("Outer", tabs(inner, tab("One", input("a", a)), tab("Two", input("b", b)))), tab("Other", label("x"))));
    CHECK(ui.setStyle("window{padding:0}"));
    ui.paint();
    key(ui, Key::Tab);
    key(ui, Key::Tab);
    key(ui, Key::Tab);
    key(ui, Key::Tab, false, true);
    CHECK(inner == 1 && outer == 0);
    key(ui, Key::Tab, false, true);
    CHECK(inner == 0 && outer == 0);
    key(ui, Key::Tab, true);
    key(ui, Key::Tab, false, true);
    CHECK(outer == 1 && inner == 0);
    ui.paint();
    CHECK(text(ui, "x") && !text(ui, "One"));
}

static void testFixedEnabled() {
    Window window{"tabs", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    int page = 0;
    ui.add(tabs(page, tab("One", label("a")), tab("Two", label("b")).enabled(false), tab("Three", label("c")).enabled(true)));
    ui.paint();
    click(ui, buttonX(ui, "Two") + 5, 10);
    CHECK(page == 0);
    const TextCommand* two = text(ui, "Two");
    CHECK(two && two->color == (Color{182, 187, 196, 255}));
    click(ui, buttonX(ui, "Three") + 5, 10);
    CHECK(page == 2);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testLook();
    testClick();
    testCode();
    testKeys();
    testCtrlTab();
    testStyle();
    testNested();
    testFixedEnabled();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
