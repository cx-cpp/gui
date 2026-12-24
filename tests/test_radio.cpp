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

static const RectCommand* ring(Ui& ui, float y) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == 12 && r.y == y && r.width == 20 && r.height == 20 && r.shape.outlined()) return &r;
    return nullptr;
}

static const RectCommand* dot(Ui& ui, float y) { return find(ui, 17, y + 5, 10, 10); }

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
    for (float y : {12.f, 48.f, 84.f}) {
        const RectCommand* r = ring(f.ui, y);
        CHECK(r && r->shape.border[0] == 2 && r->shape.border[3] == 2 && r->shape.radius[0] == 10 && r->shape.radius[2] == 10);
        CHECK(r && r->color == (Color{230, 232, 236, 255}));
    }
    CHECK(!dot(f.ui, 12));
    const RectCommand* d = dot(f.ui, 48);
    CHECK(d && d->shape.radius[0] == 5 && !d->shape.outlined() && d->color == (Color{230, 232, 236, 255}));
    CHECK(!dot(f.ui, 84));
    CHECK(ring(f.ui, 120) && dot(f.ui, 120));
    CHECK(find(f.ui, 180, 120, 20, 20) && !find(f.ui, 185, 125, 10, 10));
}

static void testClick() {
    Fixture f;
    click(f.ui, 20, 94);
    CHECK(f.quality == 2 && f.highs == 1);
    CHECK(f.ui.needsRedraw());
    CHECK(dot(f.ui, 84) && !dot(f.ui, 48));
    CHECK(!f.ui.needsRedraw());
    click(f.ui, 100, 94);
    CHECK(f.quality == 2 && f.highs == 1);
    click(f.ui, 20, 22);
    CHECK(f.quality == 0 && f.highs == 1);
    CHECK(dot(f.ui, 12) && !dot(f.ui, 84));
    click(f.ui, 190, 130);
    CHECK(f.theme == 1 && f.quality == 0);
    CHECK(!dot(f.ui, 120) && find(f.ui, 185, 125, 10, 10));
    click(f.ui, 380, 280);
    CHECK(f.quality == 0 && f.theme == 1);
}

static void testCodeChange() {
    Fixture f;
    f.quality = 2;
    CHECK(f.ui.needsRedraw());
    CHECK(dot(f.ui, 84) && !dot(f.ui, 48));
    CHECK(f.highs == 0);
    f.quality = 7;
    CHECK(f.ui.needsRedraw());
    CHECK(!dot(f.ui, 12) && !dot(f.ui, 48) && !dot(f.ui, 84));
    f.quality = -1;
    CHECK(!f.ui.needsRedraw());
}

static void testKeys() {
    Fixture f;
    CHECK(f.ui.setStyle("radio:focus::box{outline:2px solid #ff0000}"));
    key(f.ui, Key::Tab);
    const RectCommand* o = find(f.ui, 10, 10, 24, 24);
    CHECK(o && o->color == (Color{255, 0, 0, 255}) && o->shape.border[0] == 2 && o->shape.radius[0] == 12 && o->shape.radius[3] == 12);
    key(f.ui, Key::Space);
    CHECK(f.quality == 0);
    key(f.ui, Key::Tab);
    key(f.ui, Key::Tab);
    CHECK(find(f.ui, 10, 82, 24, 24) && !find(f.ui, 10, 10, 24, 24));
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
    CHECK(find(f.ui, 178, 118, 24, 24));
    key(f.ui, Key::Space);
    CHECK(f.theme == 1);
    f.on = false;
    f.theme = 0;
    key(f.ui, Key::Tab);
    CHECK(find(f.ui, 10, 10, 24, 24));
    key(f.ui, Key::Tab, true);
    CHECK(find(f.ui, 10, 118, 24, 24));
    key(f.ui, Key::Tab, true);
    CHECK(find(f.ui, 10, 82, 24, 24));
}

static void testDisabled() {
    Fixture f;
    f.on = false;
    f.ui.paint();
    click(f.ui, 190, 130);
    CHECK(f.theme == 0);
    const RectCommand* r = find(f.ui, 180, 120, 20, 20);
    CHECK(r && r->color == (Color{105, 109, 118, 255}));
    f.theme = 1;
    const RectCommand* d = find(f.ui, 185, 125, 10, 10);
    CHECK(d && d->color == (Color{105, 109, 118, 255}));
    CHECK(f.ui.setStyle("radio:focus::box{outline:2px solid #ff0000}"));
    for (int i = 0; i < 4; ++i) {
        key(f.ui, Key::Tab);
        CHECK(!find(f.ui, 178, 118, 24, 24));
    }
    CHECK(find(f.ui, 10, 118, 24, 24));
    key(f.ui, Key::Tab);
    CHECK(find(f.ui, 10, 10, 24, 24) && !find(f.ui, 178, 118, 24, 24));
}

static void testCss() {
    Fixture f;
    CHECK(f.ui.setStyle("radio{color:#0000ff} radio:checked{color:#ff0000} radio:disabled{color:#00ff00} radio:hover::box{background:#101010}"));
    const RectCommand* r = ring(f.ui, 12);
    CHECK(r && r->color == (Color{0, 0, 255, 255}));
    r = ring(f.ui, 48);
    CHECK(r && r->color == (Color{255, 0, 0, 255}));
    const RectCommand* d = dot(f.ui, 48);
    CHECK(d && d->color == (Color{255, 0, 0, 255}));
    f.on = false;
    r = find(f.ui, 180, 120, 20, 20);
    CHECK(r && r->color == (Color{0, 255, 0, 255}));
    mouse(f.ui, EventType::MouseMove, 20, 22);
    const RectCommand* fill = find(f.ui, 12, 12, 20, 20);
    CHECK(fill && !fill->shape.outlined() && fill->color == (Color{16, 16, 16, 255}) && fill->shape.radius[0] == 10);

    CHECK(f.ui.setStyle("radio::box{border:none}"));
    CHECK(!ring(f.ui, 12));
    CHECK(f.ui.setStyle("radio::box{border:3px solid #123456}"));
    r = ring(f.ui, 12);
    CHECK(r && r->shape.border[1] == 3 && r->color == (Color{0x12, 0x34, 0x56, 255}));
}

static void testHover() {
    Fixture f;
    mouse(f.ui, EventType::MouseMove, 20, 58);
    bool filled = false;
    f.ui.paint();
    for (const RectCommand& r : f.ui.drawList().rects())
        if (r.x == 12 && r.y == 48 && r.width == 20 && !r.shape.outlined() && r.color == (Color{75, 80, 90, 255})) filled = true;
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
    CHECK(ui.drawList().texts().size() == 1 && ui.drawList().texts()[0].x == 40);
    CHECK(ui.setStyle("radio{gap:6px}"));
    ui.paint();
    CHECK(ui.drawList().texts().size() == 1 && ui.drawList().texts()[0].x == 38);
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
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
