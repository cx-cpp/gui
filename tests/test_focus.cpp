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

static void key(Ui& ui, Key k, bool shift = false, bool ctrl = false, bool repeat = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.shift = shift;
    e.ctrl = ctrl;
    e.repeat = repeat;
    ui.handle(e);
}

static void tabs(Ui& ui, int count, bool back = false) {
    for (int i = 0; i < count; ++i) key(ui, Key::Tab, back);
}

static const std::string kMarks =
    ".i:focus{outline:2px solid #010000} .k:focus{outline:2px solid #020000} .c:focus{outline:2px solid #030000} "
    ".s:focus{outline:2px solid #040000} .a:focus{outline:2px solid #050000} .b:focus{outline:2px solid #060000}";

static int focused(Ui& ui) {
    ui.paint();
    int found = 0;
    for (const RectCommand& r : ui.drawList().rects())
        if (r.shape.border[0] == 2 && r.color.g == 0 && r.color.b == 0 && r.color.r >= 1 && r.color.r <= 6) found = found ? -1 : r.color.r;
    return found;
}

static const RectCommand* box(Ui& ui, float x, float y, float w, float h, bool outlined = false) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == x && r.y == y && r.width == w && r.height == h && (!outlined || r.shape.outlined())) return &r;
    return nullptr;
}

struct Fixture {
    Window window{"focus", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    std::string name;
    bool agree = false;
    int quality = 0;
    int volume = 50;
    int cancels = 0;
    int sends = 0;

    Fixture() {
        ui.add(column(style("i", input("Name", name)), style("k", checkbox("Agree", agree)), style("c", combo(quality, {"Low", "Medium", "High"})), style("s", slider(volume, 0, 100)),
                      row(style("a", button("Cancel", [this] { ++cancels; })), enabled(agree, style("b", button("Send", [this] { ++sends; }))))));
        CHECK(ui.setStyle(kMarks));
        ui.paint();
    }
};

static void testOrder() {
    Fixture f;
    CHECK(focused(f.ui) == 0);
    for (int expected : {1, 2, 3, 4, 5, 1, 2}) {
        key(f.ui, Key::Tab);
        CHECK(focused(f.ui) == expected);
    }
    for (int expected : {1, 5, 4, 3}) {
        key(f.ui, Key::Tab, true);
        CHECK(focused(f.ui) == expected);
    }
    f.agree = true;
    tabs(f.ui, 2);
    CHECK(focused(f.ui) == 5);
    key(f.ui, Key::Tab);
    CHECK(focused(f.ui) == 6);
    key(f.ui, Key::Tab);
    CHECK(focused(f.ui) == 1);
    key(f.ui, Key::Tab, true);
    CHECK(focused(f.ui) == 6);
}

static void testKeys() {
    Fixture f;
    tabs(f.ui, 5);
    CHECK(focused(f.ui) == 5);
    key(f.ui, Key::Space);
    CHECK(f.cancels == 1);
    key(f.ui, Key::Enter);
    CHECK(f.cancels == 2);
    key(f.ui, Key::Enter, false, false, true);
    key(f.ui, Key::Space, false, false, true);
    key(f.ui, Key::Enter, false, true);
    key(f.ui, Key::A);
    CHECK(f.cancels == 2);
    CHECK(focused(f.ui) == 5);

    tabs(f.ui, 3, true);
    CHECK(focused(f.ui) == 2);
    key(f.ui, Key::Space);
    CHECK(f.agree);
    key(f.ui, Key::Space, false, false, true);
    key(f.ui, Key::Enter);
    CHECK(f.agree);
    key(f.ui, Key::Space);
    CHECK(!f.agree);
    key(f.ui, Key::Space);
    CHECK(f.agree);
    CHECK(f.cancels == 2 && f.quality == 0 && f.volume == 50);

    tabs(f.ui, 4);
    CHECK(focused(f.ui) == 6);
    key(f.ui, Key::Enter);
    CHECK(f.sends == 1);
    f.agree = false;
    key(f.ui, Key::Enter);
    key(f.ui, Key::Space);
    CHECK(f.sends == 1);
    CHECK(focused(f.ui) == 0);
    CHECK(f.name.empty());
}

static void testClick() {
    Fixture f;
    click(f.ui, 20, 58);
    CHECK(f.agree);
    CHECK(focused(f.ui) == 2);
    click(f.ui, 20, 144);
    CHECK(f.cancels == 1);
    CHECK(focused(f.ui) == 5);
    key(f.ui, Key::Tab);
    CHECK(focused(f.ui) == 6);
    click(f.ui, 190, 144);
    CHECK(f.sends == 1);
    CHECK(focused(f.ui) == 6);
    key(f.ui, Key::Space);
    CHECK(f.sends == 2);
    click(f.ui, 380, 280);
    CHECK(focused(f.ui) == 0);
    key(f.ui, Key::Space);
    CHECK(f.sends == 2 && f.cancels == 1);
}

static void testTitleBar() {
    Window window("title", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int clicks = 0;
    int pages = 0;
    bool keep = false;
    std::string search;
    ui.setTitleBar(titleBar(style("a", button("mine", [&] { ++clicks; })), style("k", checkbox("keep", keep)), style("i", input("Search", search))));
    ui.add(style("b", button("page", [&] { ++pages; })));
    CHECK(ui.setStyle("titlebar { padding: 0; gap: 10px; height: 50px; } titlebar > button { width: 60px; height: 20px; } titlebar > checkbox { width: 60px; height: 20px; } "
                      "titlebar input { width: 80px; height: 20px; } " +
                      kMarks));
    ui.paint();
    key(ui, Key::Tab);
    CHECK(focused(ui) == 1);
    key(ui, Key::Tab);
    CHECK(focused(ui) == 6);
    key(ui, Key::Tab);
    CHECK(focused(ui) == 1);
    click(ui, 30, 25);
    CHECK(clicks == 1);
    CHECK(focused(ui) == 0);
    click(ui, 100, 25);
    CHECK(keep);
    CHECK(focused(ui) == 0);
    key(ui, Key::Space);
    key(ui, Key::Enter);
    CHECK(clicks == 1 && keep && pages == 0);
}

static void testOutline() {
    Window window("outline", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.add(button("x", nullptr));
    CHECK(ui.setStyle("button{border-radius:4px} button:focus{outline:3px solid #ff0000; outline-offset:2px}"));
    CHECK(!box(ui, 3, 3, 170, 38));
    key(ui, Key::Tab);
    const RectCommand* ring = box(ui, 3, 3, 170, 38);
    CHECK(ring && ring->color == (Color{255, 0, 0, 255}));
    CHECK(ring && ring->shape.border[0] == 3 && ring->shape.border[3] == 3 && ring->shape.radius[0] == 9 && ring->shape.radius[2] == 9);

    CHECK(ui.setStyle("button{color:#123456} button:focus{outline:2px}"));
    ring = box(ui, 4, 4, 168, 36);
    CHECK(ring && ring->color == (Color{0x12, 0x34, 0x56, 255}) && ring->shape.border[1] == 2 && ring->shape.radius[0] == 10);

    CHECK(ui.setStyle("button:focus{outline-style:solid; outline-color:#00ff00}"));
    ring = box(ui, 4, 4, 168, 36);
    CHECK(ring && ring->color == (Color{0, 255, 0, 255}) && ring->shape.border[0] == 2);

    CHECK(ui.setStyle("button:focus{outline-width:4px; outline-style:solid; outline-color:#00ff00; outline-offset:-6px}"));
    ring = box(ui, 10, 10, 156, 24);
    CHECK(ring && ring->shape.border[2] == 4);

    CHECK(ui.setStyle("button{outline:2px solid #0000ff} button:focus{outline:none}"));
    CHECK(!box(ui, 6, 6, 164, 32));
    click(ui, 380, 280);
    ring = box(ui, 6, 6, 164, 32);
    CHECK(ring && ring->color == (Color{0, 0, 255, 255}));
    CHECK(ui.setStyle("button{outline:2px solid #0000ff; outline-style:none}"));
    CHECK(!box(ui, 6, 6, 164, 32));

    CHECK(!ui.setStyle("button{outline:2px dashed red}"));
    CHECK(ui.styleError().find("outline") != std::string::npos);
    CHECK(!ui.setStyle("button{outline-width:-1px}"));
    CHECK(!ui.setStyle("button{outline-style:dotted}"));
    CHECK(!ui.setStyle("button{outline-offset:10%}"));
    CHECK(!ui.setStyle("button{outline-color:nope}"));
}

static void testShapes() {
    Window window("shapes", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    bool on = false;
    ui.add(column(checkbox("c", on), button("b", nullptr)));
    CHECK(ui.setStyle("checkbox:focus::box{outline:2px solid #ff0000} button{border:1px solid}"));
    const RectCommand* edge = box(ui, 8, 44, 160, 28, true);
    CHECK(edge && edge->shape.border[0] == 1 && edge->color != (Color{91, 140, 255, 255}));
    key(ui, Key::Tab);
    const RectCommand* ring = box(ui, 8, 10, 24, 24);
    CHECK(ring && ring->shape.border[0] == 2 && ring->color == (Color{255, 0, 0, 255}));
    key(ui, Key::Tab);
    CHECK(!box(ui, 8, 10, 24, 24));
    edge = box(ui, 8, 44, 160, 28, true);
    CHECK(edge && edge->shape.border[0] == 1 && edge->color == (Color{91, 140, 255, 255}));
}

int main() {
    testOrder();
    testKeys();
    testClick();
    testTitleBar();
    testOutline();
    testShapes();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
