#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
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



static Font font;

struct Fixture {
    Window window{"tooltip", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    double now = 0;
    int count = 3;
    int saves = 0;
    bool never = false;
    bool flag = false;

    Fixture() {
        ui.setClock([this] { return now; });
        ui.setFont(font, 16);
        ui.add(column(row(tooltip("Save (Ctrl+S)", button("Save", [this] { ++saves; })), tooltip("Left: ", count, " files", button("Tidy", [this] { --count; })),
                          tooltip("first\nsecond", checkbox("Auto", flag))),
                      enabled(never, tooltip("Not now", button("Print", nullptr))),
                      button("Plain", nullptr)));
        CHECK(ui.setStyle("window{padding:0} column{gap:0} row{gap:0}"));
        ui.paint();
    }
};

static const RectCommand* tipBox(Ui& ui) {
    for (const RectCommand& r : ui.drawList().rects())
        if (!r.is_shadow && r.color == (Color{31, 41, 55, 255})) return &r;
    return nullptr;
}

static bool shown(Fixture& f, const std::string& label) {
    f.ui.paint();
    const TextCommand* t = text(f.ui, label);
    return t && t->size == 13 && t->color == (Color{255, 255, 255, 255});
}

static void testShow() {
    Fixture f;
    mouse(f.ui, EventType::MouseMove, 10, 10);
    f.ui.paint();
    f.now = 499;
    CHECK(!f.ui.needsRedraw() && !shown(f, "Save (Ctrl+S)"));
    f.now = 500;
    CHECK(f.ui.needsRedraw() && shown(f, "Save (Ctrl+S)"));
    const RectCommand* box = tipBox(f.ui);
    CHECK(box && box->x == 0 && box->y == 32 && box->shape.radius[0] == 6 && box->height == 25);
    mouse(f.ui, EventType::MouseMove, 80, 10);
    CHECK(shown(f, "Left: 3 files") && !text(f.ui, "Save (Ctrl+S)"));
    box = tipBox(f.ui);
    CHECK(box && std::abs(box->x + box->width / 2 - (58 + 53.0738f / 2)) < 1);
    f.count = 5;
    CHECK(f.ui.needsRedraw() && shown(f, "Left: 5 files"));
    mouse(f.ui, EventType::MouseMove, 120, 10);
    CHECK(shown(f, "first") && shown(f, "second") && text(f.ui, "second")->y > text(f.ui, "first")->y);
    mouse(f.ui, EventType::MouseMove, 20, 40);
    CHECK(shown(f, "Not now"));
    mouse(f.ui, EventType::MouseMove, 20, 70);
    f.now = 5000;
    f.ui.paint();
    CHECK(!tipBox(f.ui));
    mouse(f.ui, EventType::MouseMove, 20, 40);
    f.ui.paint();
    CHECK(!tipBox(f.ui));
    f.now = 5500;
    CHECK(shown(f, "Not now"));
}

static void testHide() {
    Fixture f;
    mouse(f.ui, EventType::MouseMove, 10, 10);
    f.now = 500;
    CHECK(shown(f, "Save (Ctrl+S)"));
    click(f.ui, 10, 10);
    f.ui.paint();
    CHECK(f.saves == 1 && !tipBox(f.ui));
    f.now = 5000;
    CHECK(!f.ui.needsRedraw() && !shown(f, "Save (Ctrl+S)"));
    mouse(f.ui, EventType::MouseMove, 12, 12);
    f.now = 6000;
    CHECK(!shown(f, "Save (Ctrl+S)"));
    mouse(f.ui, EventType::MouseMove, 80, 10);
    f.now = 6400;
    CHECK(!shown(f, "Left: 3 files"));
    f.now = 6500;
    CHECK(shown(f, "Left: 3 files"));
    key(f.ui, Key::A);
    f.ui.paint();
    CHECK(!tipBox(f.ui));
    mouse(f.ui, EventType::MouseMove, 10, 10);
    f.now = 7000;
    CHECK(shown(f, "Save (Ctrl+S)"));
    Event e;
    e.type = EventType::MouseWheel;
    e.x = 10;
    e.y = 10;
    e.dy = -1;
    f.ui.handle(e);
    f.ui.paint();
    CHECK(!tipBox(f.ui));
    mouse(f.ui, EventType::MouseMove, 80, 10);
    f.now = 8000;
    CHECK(shown(f, "Left: 3 files"));
    Event leave;
    leave.type = EventType::MouseLeave;
    f.ui.handle(leave);
    f.ui.paint();
    CHECK(!tipBox(f.ui));
}

static void testFocus() {
    Fixture f;
    key(f.ui, Key::Tab);
    f.ui.paint();
    CHECK(!tipBox(f.ui));
    f.now = 500;
    CHECK(f.ui.needsRedraw() && shown(f, "Save (Ctrl+S)"));
    key(f.ui, Key::Tab);
    f.ui.paint();
    CHECK(!tipBox(f.ui));
    f.now = 1000;
    CHECK(shown(f, "Left: 3 files"));
    key(f.ui, Key::Tab);
    key(f.ui, Key::Tab);
    f.ui.paint();
    f.now = 2000;
    CHECK(!f.ui.needsRedraw() && !tipBox(f.ui));
}

static void testEdges() {
    Window window("edges", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    double now = 0;
    ui.setClock([&] { return now; });
    ui.setFont(font, 16);
    ui.add(column(tooltip("Bottom tip", button("Bottom", nullptr))));
    CHECK(ui.setStyle("window{padding:272px 0 0 360px} button{width:40px}"));
    ui.paint();
    mouse(ui, EventType::MouseMove, 380, 285);
    now = 500;
    ui.paint();
    const RectCommand* box = tipBox(ui);
    CHECK(box && std::abs(box->y + box->height - 268) < 0.5f && std::abs(box->x + box->width - 400) < 0.5f);
}

static void testStyle() {
    Window window("style", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    double now = 0;
    ui.setClock([&] { return now; });
    ui.setFont(font, 16);
    ui.add(column(row(tooltip("one two three four", button("A", nullptr)), button("B", nullptr)), style("help", row(tooltip("Help", button("C", nullptr)))),
                  style("hidden", tooltip("Gone", button("D", nullptr)))));
    CHECK(ui.setStyle("window{padding:0} column{gap:0} row{gap:0} tooltip{show-delay:0ms; background:#ff0000; max-width:60px; padding:2px; border-radius:0; box-shadow:none} "
                      ".help tooltip{background:#00ff00} tooltip.hidden{display:none} row > button{color:#0000ff} button:first-child{border-color:#ff00ff}"));
    ui.paint();
    const TextCommand* a = text(ui, "A");
    CHECK(a && a->color == (Color{0, 0, 255, 255}));
    bool magenta = false;
    for (const RectCommand& r : ui.drawList().rects()) magenta = magenta || (r.color == (Color{255, 0, 255, 255}) && r.x == 0 && r.y == 0);
    CHECK(magenta);
    mouse(ui, EventType::MouseMove, 5, 5);
    CHECK(ui.needsRedraw());
    ui.paint();
    const RectCommand* box = nullptr;
    for (const RectCommand& r : ui.drawList().rects())
        if (r.color == (Color{255, 0, 0, 255})) box = &r;
    CHECK(box && box->width <= 60 && box->height == 30);
    int lines = 0;
    for (const TextCommand& t : ui.drawList().texts()) lines += t.size == 13 ? 1 : 0;
    CHECK(lines >= 2);
    mouse(ui, EventType::MouseMove, 5, 33);
    ui.paint();
    bool green = false;
    for (const RectCommand& r : ui.drawList().rects()) green = green || r.color == (Color{0, 255, 0, 255});
    CHECK(green && text(ui, "Help"));
    mouse(ui, EventType::MouseMove, 5, 61);
    now = 1000;
    ui.paint();
    CHECK(text(ui, "D") && !text(ui, "Gone"));
}

static void testLayers() {
    Window window("layers", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    double now = 0;
    ui.setClock([&] { return now; });
    ui.setFont(font, 16);
    int pick = 0;
    bool open = false;
    ui.add(column(tooltip("Pick one", combo(pick, {"alpha", "beta"})), tooltip("Behind", button("Back", nullptr)),
                  dialog(open, "Box", tooltip("Inside", button("Inner", nullptr)))));
    CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
    ui.paint();
    click(ui, 10, 10);
    mouse(ui, EventType::MouseMove, 10, 11);
    now = 1000;
    ui.paint();
    CHECK(text(ui, "beta") && !text(ui, "Pick one"));
    key(ui, Key::Escape);
    open = true;
    ui.paint();
    mouse(ui, EventType::MouseMove, 10, 40);
    now = 2000;
    ui.paint();
    CHECK(!text(ui, "Behind"));
    const TextCommand* inner = text(ui, "Inner");
    CHECK(inner);
    if (!inner) return;
    mouse(ui, EventType::MouseMove, inner->x + 5, inner->y + 5);
    now = 3000;
    ui.paint();
    const TextCommand* tip = text(ui, "Inside");
    CHECK(tip && tip->size == 13);
    bool last = !ui.drawList().texts().empty() && ui.drawList().texts().back().text == "Inside";
    CHECK(last);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testShow();
    testHide();
    testFocus();
    testEdges();
    testStyle();
    testLayers();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
