#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <fstream>

static int failed = 0;
#define CHECK(c)                                               \
    do {                                                       \
        if (!(c)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #c); \
            ++failed;                                          \
        }                                                      \
    } while (0)

using namespace cx::gui;

static Event mouse(EventType type, float x, float y, MouseButton b = MouseButton::Left) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = b;
    return e;
}

static void move(Ui& ui, float x, float y) { ui.handle(mouse(EventType::MouseMove, x, y)); }

static void click(Ui& ui, float x, float y) {
    ui.handle(mouse(EventType::MouseDown, x, y));
    ui.handle(mouse(EventType::MouseUp, x, y));
}

static void key(Ui& ui, Key k) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    ui.handle(e);
}

static bool colorIs(Color c, int r, int g, int b) { return c.r == r && c.g == g && c.b == b; }

static bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

static bool has(const std::vector<RectCommand>& rects, float x, float y, float w, float h) {
    for (const RectCommand& r : rects)
        if (near(r.x, x) && near(r.y, y) && near(r.width, w) && near(r.height, h)) return true;
    return false;
}

static int indexOf(const std::vector<RectCommand>& rects, float x, float y, float w, float h) {
    for (std::size_t i = 0; i < rects.size(); ++i)
        if (near(rects[i].x, x) && near(rects[i].y, y) && near(rects[i].width, w) && near(rects[i].height, h)) return static_cast<int>(i);
    return -1;
}

static const Color kIdleButton{60, 64, 72, 255};

struct Fixture {
    Window window{"menu", 300, 200};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int a = 0;
    int b = 0;
    int news = 0;
    int opens = 0;
    int quits = 0;
    int zooms = 0;
    int abouts = 0;

    Fixture() {
        ui.setMenuBar(menuBar(menu("File", item("New", "Ctrl+N", [this] { ++news; }), item("Open", [this] { ++opens; }), separator(),
                                   item("Quit", [this] { ++quits; })),
                              menu("View", item("Zoom", [this] { ++zooms; })), menu("Help", item("About", [this] { ++abouts; }))));
        ui.add(column(row(button("A", [this] { ++a; }), button("B", [this] { ++b; }))));
        ui.paint();
    }

    const std::vector<RectCommand>& rects() { return ui.drawList().rects(); }
    bool filePanel() { return has(rects(), 4, 28, 160, 101); }
    bool viewPanel() { return has(rects(), 84, 28, 160, 36); }
    bool helpPanel() { return has(rects(), 140, 28, 160, 36); }
    void paint() { ui.paint(); }
};

static void testLayout() {
    Fixture f;
    const auto& r = f.rects();
    CHECK(r.size() == 3);
    CHECK(has(r, 8, 36, 160, 28));
    CHECK(has(r, 176, 36, 160, 28));
    CHECK(has(r, 0, 0, 300, 28));
    CHECK(colorIs(f.renderer.pixel(290, 14), 24, 26, 32));
    CHECK(!f.filePanel());
}

static void testOpenClose() {
    Fixture f;
    click(f.ui, 44, 14);
    CHECK(f.ui.needsRedraw());
    f.paint();
    CHECK(f.filePanel());
    CHECK(has(f.rects(), 3, 27, 162, 103));
    CHECK(has(f.rects(), 4, 0, 80, 28));
    CHECK(colorIs(f.renderer.pixel(84, 30), 34, 37, 44));
    CHECK(colorIs(f.renderer.pixel(10, 14), 60, 64, 72));
    CHECK(colorIs(f.renderer.pixel(20, 45), 34, 37, 44));

    click(f.ui, 44, 14);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 124, 14);
    f.paint();
    CHECK(!f.filePanel());
    CHECK(f.viewPanel());

    click(f.ui, 124, 14);
    f.paint();
    CHECK(!f.viewPanel());
}

static void testHoverSwitch() {
    Fixture f;
    move(f.ui, 44, 14);
    f.paint();
    CHECK(!f.filePanel());
    CHECK(colorIs(f.renderer.pixel(10, 14), 75, 80, 90));

    click(f.ui, 44, 14);
    move(f.ui, 124, 14);
    CHECK(f.ui.needsRedraw());
    f.paint();
    CHECK(!f.filePanel());
    CHECK(f.viewPanel());

    move(f.ui, 130, 20);
    CHECK(!f.ui.needsRedraw());

    move(f.ui, 290, 14);
    f.paint();
    CHECK(f.viewPanel());
}

static void testItemClick() {
    Fixture f;
    click(f.ui, 44, 14);
    click(f.ui, 84, 46);
    CHECK(f.news == 1 && f.a == 0);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 84, 74);
    CHECK(f.opens == 1 && f.news == 1);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 84, 111);
    CHECK(f.quits == 1);

    click(f.ui, 44, 14);
    click(f.ui, 84, 92);
    f.paint();
    CHECK(f.filePanel());
    CHECK(f.news == 1 && f.opens == 1 && f.quits == 1);

    click(f.ui, 84, 30);
    f.paint();
    CHECK(f.filePanel());

    click(f.ui, 84, 46);
    CHECK(f.news == 2 && f.a == 0);
}

static void testOutsideClick() {
    Fixture f;
    click(f.ui, 44, 14);
    click(f.ui, 250, 50);
    CHECK(f.b == 0);
    f.paint();
    CHECK(!f.filePanel());
    click(f.ui, 250, 50);
    CHECK(f.b == 1);

    click(f.ui, 44, 14);
    click(f.ui, 250, 150);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 290, 14);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    f.ui.handle(mouse(EventType::MouseDown, 84, 46));
    f.ui.handle(mouse(EventType::MouseUp, 250, 150));
    CHECK(f.news == 0);
    f.paint();
    CHECK(f.filePanel());
}

static void testEscape() {
    Fixture f;
    key(f.ui, Key::Escape);
    CHECK(!f.ui.needsRedraw());

    click(f.ui, 44, 14);
    f.paint();
    key(f.ui, Key::A);
    CHECK(!f.ui.needsRedraw());
    key(f.ui, Key::Escape);
    CHECK(f.ui.needsRedraw());
    f.paint();
    CHECK(!f.filePanel());
    key(f.ui, Key::Escape);
    CHECK(!f.ui.needsRedraw());
}

static void testBlocking() {
    Fixture f;
    move(f.ui, 250, 50);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(250, 50), 75, 80, 90));

    click(f.ui, 44, 14);
    move(f.ui, 250, 50);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(250, 50), kIdleButton.r, kIdleButton.g, kIdleButton.b));

    move(f.ui, 20, 40);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(20, 40), 75, 80, 90));
    CHECK(colorIs(f.renderer.pixel(20, 100), 34, 37, 44));

    move(f.ui, 30, 30);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(20, 40), 34, 37, 44));
}

static void testRightEdge() {
    Fixture f;
    click(f.ui, 204, 14);
    f.paint();
    CHECK(f.helpPanel());
    CHECK(has(f.rects(), 139, 27, 162, 38));
    click(f.ui, 200, 46);
    CHECK(f.abouts == 1);
}

static void testOrder() {
    Fixture f;
    click(f.ui, 44, 14);
    f.paint();
    int a = indexOf(f.rects(), 8, 36, 160, 28);
    int bar = indexOf(f.rects(), 0, 0, 300, 28);
    int border = indexOf(f.rects(), 3, 27, 162, 103);
    int panel = indexOf(f.rects(), 4, 28, 160, 101);
    CHECK(a >= 0 && bar > a && border > bar && panel > border);
    const auto& items = f.ui.drawList().items();
    CHECK(!items.empty() && !items.back().is_text);
}

static void testFont() {
    const char* path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    if (!std::ifstream(path).good()) {
        std::printf("note: no font found, font menu check skipped\n");
        return;
    }
    Font font;
    CHECK(font.load(path));
    Fixture f;
    f.ui.setFont(font, 16);
    f.paint();
    float file = font.measure("File", 16) + 24;
    float view = font.measure("View", 16) + 24;
    const auto& texts = f.ui.drawList().texts();
    CHECK(texts.size() == 3 + 2);
    CHECK(has(f.rects(), 0, 0, 300, 28));
    f.ui.handle(mouse(EventType::MouseMove, 10, 14));
    f.paint();
    CHECK(has(f.rects(), 4, 0, file, 28));

    click(f.ui, 10, 14);
    f.paint();
    float width = 24 + font.measure("New", 16) + 32 + font.measure("Ctrl+N", 16);
    CHECK(width > font.measure("File", 16) + 24);
    CHECK(has(f.rects(), 4, 28, width, 101));
    bool found_label = false;
    bool found_shortcut = false;
    for (const TextCommand& t : f.ui.drawList().texts()) {
        if (t.text == "New" && near(t.x, 4 + 12) && near(t.y, 32 + 6)) found_label = true;
        if (t.text == "Ctrl+N" && near(t.x, 4 + width - 12 - font.measure("Ctrl+N", 16)) && near(t.y, 32 + 6)) found_shortcut = true;
    }
    CHECK(found_label);
    CHECK(found_shortcut);
    (void)view;

    f.ui.setFont(font, 32);
    f.paint();
    CHECK(has(f.rects(), 0, 0, 300, 44));
}

static void testReplace() {
    Fixture f;
    move(f.ui, 44, 14);
    click(f.ui, 44, 14);
    int calls = 0;
    f.ui.setMenuBar(menuBar(menu("Only", item("Go", [&] { ++calls; }))));
    f.paint();
    CHECK(f.rects().size() == 3);
    click(f.ui, 44, 14);
    click(f.ui, 44, 46);
    CHECK(calls == 1);

    f.ui.setMenuBar(nullptr);
    f.paint();
    CHECK(has(f.rects(), 8, 8, 160, 28));
    click(f.ui, 20, 20);
    CHECK(f.a == 1);
    key(f.ui, Key::Escape);
    click(f.ui, 44, 14);
}

static void testEmpty() {
    Window window("menu", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setMenuBar(menuBar());
    ui.paint();
    CHECK(has(ui.drawList().rects(), 0, 0, 300, 28));
    click(ui, 10, 10);

    ui.setMenuBar(menuBar(menu("Empty")));
    ui.paint();
    click(ui, 44, 14);
    ui.paint();
    CHECK(has(ui.drawList().rects(), 4, 28, 80, 8));
    click(ui, 44, 14);
    ui.paint();
    CHECK(!has(ui.drawList().rects(), 4, 28, 80, 8));
}

static void push(SDL_Event s) { CHECK(SDL_PushEvent(&s)); }

static SDL_Event button(SDL_EventType type, float x, float y) {
    SDL_Event s{};
    s.type = type;
    s.button.button = SDL_BUTTON_LEFT;
    s.button.x = x;
    s.button.y = y;
    return s;
}

static void testRun() {
    Fixture f;
    push(button(SDL_EVENT_MOUSE_BUTTON_DOWN, 44, 14));
    push(button(SDL_EVENT_MOUSE_BUTTON_UP, 44, 14));
    push(button(SDL_EVENT_MOUSE_BUTTON_DOWN, 84, 46));
    push(button(SDL_EVENT_MOUSE_BUTTON_UP, 84, 46));
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    push(quit);
    f.ui.run();
    CHECK(f.news == 1);
    CHECK(f.ui.closed());
}

int main() {
    testLayout();
    testOpenClose();
    testHoverSwitch();
    testItemClick();
    testOutsideClick();
    testEscape();
    testBlocking();
    testRightEdge();
    testOrder();
    testFont();
    testReplace();
    testEmpty();
    testRun();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
