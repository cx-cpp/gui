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

static bool ring(Ui& ui) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (r.x == -4 && r.y == -4 && r.shape.border[0] == 2 && r.color == kAccent) return true;
    return false;
}

static void wheel(Ui& ui, float x, float y, float dy) {
    Event e;
    e.type = EventType::MouseWheel;
    e.x = x;
    e.y = y;
    e.dy = dy;
    ui.handle(e);
}

static void doubleClick(Ui& ui, float x, float y) {
    Event e;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    e.clicks = 2;
    e.type = EventType::MouseDown;
    ui.handle(e);
    e.type = EventType::MouseUp;
    ui.handle(e);
}

static bool picked(Ui& ui, const std::string& label) {
    const TextCommand* t = text(ui, label);
    return t && t->color == (Color{255, 255, 255, 255});
}



static Font font;


struct Fixture {
    Window window{"list", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int file = 0;
    int changes = 0;
    int opens = 0;
    bool on = true;
    std::vector<std::string> files{"main.cpp", "ui.cpp", "style.css", "README.md", "box.cpp", "css.cpp", "draw.cpp", "font.cpp", "image.cpp", "input.cpp"};

    Fixture(int rows = 4) {
        ui.setFont(font, 16);
        ui.add(column(enabled(on, list(file, files, rows, [this] { ++changes; }, [this] { ++opens; })), button("After", nullptr)));
        CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
        ui.paint();
    }
};

static void testLook() {
    Fixture f;
    const RectCommand* box = find(f.ui, 0, 0, 124.248f, 122);
    CHECK(box && box->color == (Color{255, 255, 255, 255}) && box->shape.radius[0] == 6);
    const RectCommand* row = find(f.ui, 5, 5, 105.248f, 28);
    CHECK(row && row->color == kAccent && row->shape.radius[0] == 4);
    CHECK(picked(f.ui, "main.cpp") && !picked(f.ui, "ui.cpp"));
    const TextCommand* ui = text(f.ui, "ui.cpp");
    CHECK(ui && ui->color == (Color{31, 35, 40, 255}) && std::abs(ui->x - 15) < 0.5f && std::abs(ui->y - 39) < 0.5f);
    CHECK(text(f.ui, "README.md") && !text(f.ui, "box.cpp"));
    const RectCommand* thumb = find(f.ui, 114.248f, 5, 5, 44.8f);
    CHECK(thumb && thumb->color == (Color{196, 201, 209, 255}));
    CHECK(text(f.ui, "After") && std::abs(text(f.ui, "After")->y - 128) < 0.5f);
    mouse(f.ui, EventType::MouseMove, 40, 45);
    CHECK(find(f.ui, 5, 33, 105.248f, 28) && find(f.ui, 5, 33, 105.248f, 28)->color == (Color{241, 243, 245, 255}));
}

static void testClick() {
    Fixture f;
    click(f.ui, 40, 72);
    CHECK(f.file == 2 && f.changes == 1 && f.opens == 0 && picked(f.ui, "style.css") && ring(f.ui));
    click(f.ui, 40, 72);
    CHECK(f.file == 2 && f.changes == 1);
    doubleClick(f.ui, 40, 100);
    CHECK(f.file == 3 && f.changes == 2 && f.opens == 1);
    click(f.ui, 20, 200);
    CHECK(!ring(f.ui) && f.file == 3);
    click(f.ui, 2, 2);
    CHECK(ring(f.ui) && f.file == 3);
}

static void testKeys() {
    Fixture f;
    key(f.ui, Key::Tab);
    CHECK(ring(f.ui));
    key(f.ui, Key::Tab);
    CHECK(!ring(f.ui));
    key(f.ui, Key::Tab);
    CHECK(ring(f.ui));
    key(f.ui, Key::Down);
    CHECK(f.file == 1 && f.changes == 1 && picked(f.ui, "ui.cpp"));
    key(f.ui, Key::End);
    CHECK(f.file == 9 && picked(f.ui, "input.cpp") && !text(f.ui, "main.cpp"));
    const TextCommand* last = text(f.ui, "input.cpp");
    CHECK(last && std::abs(last->y - 95) < 0.5f);
    key(f.ui, Key::Down);
    CHECK(f.file == 9 && f.changes == 2);
    key(f.ui, Key::Home);
    CHECK(f.file == 0 && picked(f.ui, "main.cpp") && !text(f.ui, "input.cpp"));
    key(f.ui, Key::Up);
    CHECK(f.file == 0 && f.changes == 3);
    key(f.ui, Key::PageDown);
    CHECK(f.file == 3);
    key(f.ui, Key::PageDown);
    CHECK(f.file == 6 && picked(f.ui, "draw.cpp"));
    key(f.ui, Key::PageUp);
    CHECK(f.file == 3);
    key(f.ui, Key::Enter);
    CHECK(f.opens == 1 && f.file == 3);
}

static void testLetters() {
    Fixture f;
    key(f.ui, Key::Tab);
    key(f.ui, Key::C);
    CHECK(f.file == 5);
    key(f.ui, Key::C);
    CHECK(f.file == 5);
    key(f.ui, Key::I);
    CHECK(f.file == 8);
    key(f.ui, Key::I);
    CHECK(f.file == 9);
    key(f.ui, Key::I);
    CHECK(f.file == 8);
    key(f.ui, Key::R);
    CHECK(f.file == 3 && picked(f.ui, "README.md"));
    key(f.ui, Key::Q);
    CHECK(f.file == 3 && f.changes == 5);
}

static void testCode() {
    Fixture f;
    f.file = 7;
    CHECK(f.ui.needsRedraw() && picked(f.ui, "font.cpp") && !text(f.ui, "main.cpp"));
    f.file = -1;
    f.ui.paint();
    bool accent = false;
    for (const RectCommand& r : f.ui.drawList().rects()) accent = accent || r.color == kAccent;
    CHECK(!accent && text(f.ui, "font.cpp"));
    key(f.ui, Key::Tab);
    key(f.ui, Key::Down);
    CHECK(f.file == 0 && picked(f.ui, "main.cpp"));
    f.file = 20;
    f.ui.paint();
    accent = false;
    for (const RectCommand& r : f.ui.drawList().rects()) accent = accent || (r.color == kAccent && r.height == 28);
    CHECK(!accent);
    key(f.ui, Key::Up);
    CHECK(f.file == 9 && f.changes == 2);
}

static void testLive() {
    Fixture f;
    f.files.push_back("new.txt");
    CHECK(f.ui.needsRedraw());
    key(f.ui, Key::Tab);
    key(f.ui, Key::End);
    CHECK(f.file == 10 && picked(f.ui, "new.txt"));
    f.files[10] = "renamed.txt";
    CHECK(f.ui.needsRedraw() && picked(f.ui, "renamed.txt"));
    f.files.resize(2);
    f.ui.paint();
    CHECK(text(f.ui, "ui.cpp") && !text(f.ui, "renamed.txt"));
    f.files.clear();
    f.ui.paint();
    key(f.ui, Key::Down);
    CHECK(f.file == 10 && !text(f.ui, "main.cpp"));
    f.files = {"a", "b"};
    f.ui.paint();
    CHECK(text(f.ui, "a") && text(f.ui, "b"));
    int pick = 1;
    Window window("braced", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    ui.add(list(pick, {"x", "y", "z"}));
    ui.paint();
    CHECK(picked(ui, "y") && text(ui, "z"));
}

static void testScroll() {
    Fixture f;
    wheel(f.ui, 40, 40, -1);
    const TextCommand* first = text(f.ui, "main.cpp");
    CHECK(!first || first->y < 11);
    CHECK(text(f.ui, "box.cpp"));
    wheel(f.ui, 40, 40, -100);
    CHECK(text(f.ui, "input.cpp") && std::abs(text(f.ui, "input.cpp")->y - 95) < 0.5f && f.file == 0);
    wheel(f.ui, 40, 200, 100);
    CHECK(text(f.ui, "input.cpp"));
    wheel(f.ui, 40, 40, 100);
    CHECK(text(f.ui, "main.cpp") && std::abs(text(f.ui, "main.cpp")->y - 11) < 0.5f);
    mouse(f.ui, EventType::MouseDown, 116, 20);
    mouse(f.ui, EventType::MouseMove, 116, 200);
    mouse(f.ui, EventType::MouseUp, 116, 200);
    CHECK(text(f.ui, "input.cpp") && std::abs(text(f.ui, "input.cpp")->y - 95) < 0.5f && f.file == 0 && f.changes == 0);
}

static void testDisabled() {
    Fixture f;
    f.on = false;
    f.ui.paint();
    key(f.ui, Key::Tab);
    CHECK(!ring(f.ui));
    click(f.ui, 40, 72);
    CHECK(f.file == 0 && f.changes == 0);
    const RectCommand* row = find(f.ui, 5, 5, 105.248f, 28);
    CHECK(row && row->color == (Color{216, 220, 227, 255}));
    const TextCommand* ui = text(f.ui, "ui.cpp");
    CHECK(ui && ui->color == (Color{182, 187, 196, 255}));
    const RectCommand* box = find(f.ui, 0, 0, 124.248f, 122);
    CHECK(box && box->color == (Color{243, 244, 246, 255}));
}

static void testStyle() {
    Fixture f;
    CHECK(f.ui.setStyle("window{padding:0} column{gap:0} list{width:300px; height:100px; padding:0; border:none; border-radius:0; background:#010101} "
                        "listitem{padding:2px 4px; border-radius:0; color:#00ff00} listitem:checked{background:#ff0000; color:#0000ff} list > scrollbar{width:10px; margin:0} scrollbar::thumb{background:#00ff00}"));
    f.ui.paint();
    const RectCommand* box = find(f.ui, 0, 0, 300, 100);
    CHECK(box && box->color == (Color{1, 1, 1, 255}));
    const RectCommand* thumb = nullptr;
    for (const RectCommand& r : f.ui.drawList().rects())
        if (r.color == (Color{0, 255, 0, 255})) thumb = &r;
    CHECK(thumb && thumb->x == 290 && thumb->width == 10);
    const RectCommand* row = nullptr;
    for (const RectCommand& r : f.ui.drawList().rects())
        if (r.color == (Color{255, 0, 0, 255})) row = &r;
    CHECK(row && row->x == 0 && row->y == 0 && row->width == 290 && row->shape.radius[0] == 0);
    const TextCommand* main = text(f.ui, "main.cpp");
    CHECK(main && main->color == (Color{0, 0, 255, 255}) && std::abs(main->x - 4) < 0.5f);
    const TextCommand* ui = text(f.ui, "ui.cpp");
    CHECK(ui && ui->color == (Color{0, 255, 0, 255}) && row && std::abs(ui->y - main->y - row->height) < 0.5f);
    CHECK(f.ui.setStyle("window{padding:0} list > scrollbar{display:none} listitem:hover{background:#123456}"));
    mouse(f.ui, EventType::MouseMove, 40, 45);
    const RectCommand* hover = find(f.ui, 5, 33, 105.248f, 28);
    CHECK(hover && hover->color == (Color{0x12, 0x34, 0x56, 255}));
}

static void testRows() {
    int pick = 0;
    Window window("rows", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    std::vector<std::string> few{"one", "two"};
    ui.add(column(list(pick, few), list(pick, few, 1)));
    CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
    ui.paint();
    bool tall = false;
    bool short_one = false;
    for (const RectCommand& r : ui.drawList().rects()) {
        tall = tall || (r.y == 0 && r.height == 178 && r.color == (Color{255, 255, 255, 255}));
        short_one = short_one || (r.y == 178 && r.height == 38 && r.color == (Color{255, 255, 255, 255}));
    }
    CHECK(tall && short_one);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testLook();
    testClick();
    testKeys();
    testLetters();
    testCode();
    testLive();
    testScroll();
    testDisabled();
    testStyle();
    testRows();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
