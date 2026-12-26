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

static void key(Ui& ui, Key k, bool shift = false, bool repeat = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.shift = shift;
    e.repeat = repeat;
    ui.handle(e);
}

static const RectCommand* find(Ui& ui, float x, float y, float w, float h) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == x && r.y == y && r.width == w && r.height == h) return &r;
    return nullptr;
}

static const RectCommand* ringAt(Ui& ui, float x, float y) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == x && r.y == y && r.width == 16 && r.height == 16 && r.shape.outlined()) return &r;
    return nullptr;
}

static const RectCommand* ring(Ui& ui, float y) { return ringAt(ui, 12, y); }

static const RectCommand* dot(Ui& ui, float y) { return find(ui, 17, y + 5, 6, 6); }

struct Fixture {
    Window window{"radio", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int quality = 1;
    int theme = 0;
    int highs = 0;
    bool on = true;

    Fixture() {
        ui.add(column(radio("Low", quality, 0), radio("Medium", quality, 1), radio("High", quality, 2, [this] { ++highs; }), row(radio("Light", theme, 0), enabled(on, radio("Dark", theme, 1)))));
        ui.paint();
    }
};

static void testDraw() {
    Fixture f;
    for (float y : {14.f, 50.f, 86.f}) {
        const RectCommand* r = ring(f.ui, y);
        CHECK(r && r->shape.border[0] == 2 && r->shape.border[3] == 2 && r->shape.radius[0] == 8 && r->shape.radius[2] == 8);
        CHECK(r && r->color == (y == 50 ? Color{59, 108, 246, 255} : Color{154, 161, 172, 255}));
    }
    CHECK(!dot(f.ui, 14));
    const RectCommand* d = dot(f.ui, 50);
    CHECK(d && d->shape.radius[0] == 3 && !d->shape.outlined() && d->color == (Color{255, 255, 255, 255}));
    CHECK(!dot(f.ui, 86));
    CHECK(ring(f.ui, 122) && dot(f.ui, 122));
    CHECK(ringAt(f.ui, 180, 122) && !find(f.ui, 185, 127, 6, 6));
}

static void testClick() {
    Fixture f;
    click(f.ui, 20, 94);
    CHECK(f.quality == 2 && f.highs == 1);
    CHECK(f.ui.needsRedraw());
    CHECK(dot(f.ui, 86) && !dot(f.ui, 50));
    CHECK(!f.ui.needsRedraw());
    click(f.ui, 100, 94);
    CHECK(f.quality == 2 && f.highs == 1);
    click(f.ui, 20, 22);
    CHECK(f.quality == 0 && f.highs == 1);
    CHECK(dot(f.ui, 14) && !dot(f.ui, 86));
    click(f.ui, 190, 130);
    CHECK(f.theme == 1 && f.quality == 0);
    CHECK(!dot(f.ui, 122) && find(f.ui, 185, 127, 6, 6));
    click(f.ui, 380, 280);
    CHECK(f.quality == 0 && f.theme == 1);
}

static void testCodeChange() {
    Fixture f;
    f.quality = 2;
    CHECK(f.ui.needsRedraw());
    CHECK(dot(f.ui, 86) && !dot(f.ui, 50));
    CHECK(f.highs == 0);
    f.quality = 7;
    CHECK(f.ui.needsRedraw());
    CHECK(!dot(f.ui, 14) && !dot(f.ui, 50) && !dot(f.ui, 86));
    f.quality = -1;
    CHECK(!f.ui.needsRedraw());
}

static void testKeys() {
    Fixture f;
    CHECK(f.ui.setStyle("radio:focus::box{outline:2px solid #ff0000}"));
    key(f.ui, Key::Tab);
    const RectCommand* o = find(f.ui, 8, 10, 24, 24);
    CHECK(o && o->color == (Color{255, 0, 0, 255}) && o->shape.border[0] == 2 && o->shape.radius[0] == 12 && o->shape.radius[3] == 12);
    key(f.ui, Key::Space);
    CHECK(f.quality == 0);
    key(f.ui, Key::Tab);
    key(f.ui, Key::Tab);
    CHECK(find(f.ui, 8, 82, 24, 24) && !find(f.ui, 8, 10, 24, 24));
    key(f.ui, Key::Space, false, true);
    CHECK(f.quality == 0 && f.highs == 0);
    key(f.ui, Key::Space);
    CHECK(f.quality == 2 && f.highs == 1);
    key(f.ui, Key::Space);
    CHECK(f.highs == 1);
    key(f.ui, Key::Enter);
    key(f.ui, Key::Down);
    CHECK(f.quality == 2);
    key(f.ui, Key::Tab);
    key(f.ui, Key::Tab);
    CHECK(find(f.ui, 176, 118, 24, 24));
    key(f.ui, Key::Space);
    CHECK(f.theme == 1);
    f.on = false;
    f.theme = 0;
    key(f.ui, Key::Tab);
    CHECK(find(f.ui, 8, 10, 24, 24));
    key(f.ui, Key::Tab, true);
    CHECK(find(f.ui, 8, 118, 24, 24));
    key(f.ui, Key::Tab, true);
    CHECK(find(f.ui, 8, 82, 24, 24));
}

static void testDisabled() {
    Fixture f;
    f.on = false;
    f.ui.paint();
    click(f.ui, 190, 130);
    CHECK(f.theme == 0);
    const RectCommand* r = ringAt(f.ui, 180, 122);
    CHECK(r && r->color == (Color{216, 220, 227, 255}));
    f.theme = 1;
    const RectCommand* d = find(f.ui, 185, 127, 6, 6);
    CHECK(d && d->color == (Color{255, 255, 255, 255}));
    CHECK(f.ui.setStyle("radio:focus::box{outline:2px solid #ff0000}"));
    for (int i = 0; i < 4; ++i) {
        key(f.ui, Key::Tab);
        CHECK(!find(f.ui, 176, 118, 24, 24));
    }
    CHECK(find(f.ui, 8, 118, 24, 24));
    key(f.ui, Key::Tab);
    CHECK(find(f.ui, 8, 10, 24, 24) && !find(f.ui, 176, 118, 24, 24));
}

static void testCss() {
    Fixture f;
    CHECK(f.ui.setStyle("radio{color:#0000ff} radio:checked{color:#ff0000} radio:disabled{color:#00ff00} radio::box{border-color:currentcolor; background:none} "
                        "radio:checked::dot{background:currentcolor} radio:hover::box{background:#101010}"));
    const RectCommand* r = ring(f.ui, 14);
    CHECK(r && r->color == (Color{0, 0, 255, 255}));
    r = ring(f.ui, 50);
    CHECK(r && r->color == (Color{255, 0, 0, 255}));
    const RectCommand* d = dot(f.ui, 50);
    CHECK(d && d->color == (Color{255, 0, 0, 255}));
    f.on = false;
    r = ringAt(f.ui, 180, 122);
    CHECK(r && r->color == (Color{0, 255, 0, 255}));
    mouse(f.ui, EventType::MouseMove, 20, 22);
    const RectCommand* fill = find(f.ui, 12, 14, 16, 16);
    CHECK(fill && !fill->shape.outlined() && fill->color == (Color{16, 16, 16, 255}) && fill->shape.radius[0] == 8);

    CHECK(f.ui.setStyle("radio::box{border:none}"));
    CHECK(!ring(f.ui, 14));
    CHECK(f.ui.setStyle("radio::box{border:3px solid #123456}"));
    r = ring(f.ui, 14);
    CHECK(r && r->shape.border[1] == 3 && r->color == (Color{0x12, 0x34, 0x56, 255}));
}

static void testHover() {
    Fixture f;
    mouse(f.ui, EventType::MouseMove, 20, 22);
    bool filled = false;
    f.ui.paint();
    for (const RectCommand& r : f.ui.drawList().rects())
        if (r.x == 12 && r.y == 14 && r.width == 16 && r.shape.outlined() && r.color == (Color{107, 114, 128, 255})) filled = true;
    CHECK(filled);
}

static void testGap() {
    Font font;
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) return;
    Window window("gap", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int v = 0;
    ui.add(radio("Low", v, 0));
    ui.setFont(font, 16);
    ui.paint();
    CHECK(ui.drawList().texts().size() == 1 && ui.drawList().texts()[0].x == 36);
    CHECK(ui.setStyle("radio{gap:6px}"));
    ui.paint();
    CHECK(ui.drawList().texts().size() == 1 && ui.drawList().texts()[0].x == 34);
}

static const RectCommand* fill(Ui& ui, float x, float y, Color c) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == x && r.y == y && r.width == 400 && r.height == 40 && !r.shape.outlined() && r.color == c) return &r;
    return nullptr;
}

static void testWidget() {
    Window window{"radio", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int value = 1;
    int changes = 0;
    bool pressed = false;
    bool off = false;
    ui.add(column(
        radio(value, 1, column(label("")).style("box")),
        radio(value, 2, column(button("in", [&] { pressed = true; })).style("box"), [&] { ++changes; }),
        radio("Text", value, 3),
        enabled(off, radio(value, 4, column(label("")).style("box")))
    ));
    ui.setStyle("window { padding: 0; } column { gap: 0; } .box { width: 100px; height: 30px; } radioitem { padding: 5px; border-radius: 0; } radioitem:checked { background: #ff0000; } radioitem:hover { background: #00ff00; }");
    CHECK(ui.styleError().empty());
    Color red{255, 0, 0, 255};
    Color green{0, 255, 0, 255};
    CHECK(fill(ui, 0, 0, red));
    CHECK(!fill(ui, 0, 40, red));
    click(ui, 50, 60);
    CHECK(value == 2 && changes == 1 && !pressed);
    CHECK(fill(ui, 0, 40, red) || fill(ui, 0, 40, green));
    CHECK(!fill(ui, 0, 0, red));
    click(ui, 50, 60);
    CHECK(value == 2 && changes == 1);
    mouse(ui, EventType::MouseMove, 50, 20);
    CHECK(fill(ui, 0, 0, green));
    mouse(ui, EventType::MouseMove, 300, 250);
    CHECK(fill(ui, 0, 40, red));
    value = 1;
    CHECK(fill(ui, 0, 0, red) && !fill(ui, 0, 40, red));
    key(ui, Key::Space);
    CHECK(value == 2 && changes == 2);
    key(ui, Key::Tab);
    key(ui, Key::Space);
    CHECK(value == 3);
    key(ui, Key::Tab, true);
    key(ui, Key::Space, false, true);
    CHECK(value == 3);
    key(ui, Key::Space);
    CHECK(value == 2 && changes == 3);
    click(ui, 50, 140);
    CHECK(value == 2);
    off = true;
    click(ui, 50, 140);
    CHECK(value == 4 && changes == 3);
    ui.setStyle("radio:checked { background: #ff0000; } window { padding: 0; } column { gap: 0; } .box { width: 100px; height: 30px; } radioitem { padding: 5px; border-radius: 0; }");
    value = 1;
    CHECK(fill(ui, 0, 0, red));
}

int main() {
    testDraw();
    testClick();
    testCodeChange();
    testKeys();
    testDisabled();
    testCss();
    testHover();
    testGap();
    testWidget();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
