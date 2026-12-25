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

static void mouse(Ui& ui, EventType type, float x, float y, MouseButton button = MouseButton::Left) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = button;
    ui.handle(e);
}

static void click(Ui& ui, float x, float y, MouseButton button = MouseButton::Left) {
    mouse(ui, EventType::MouseDown, x, y, button);
    mouse(ui, EventType::MouseUp, x, y, button);
}

static void key(Ui& ui, Key k, bool shift = false, bool ctrl = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.shift = shift;
    e.ctrl = ctrl;
    ui.handle(e);
}

static void wheel(Ui& ui, float x, float y, float dy) {
    Event e;
    e.type = EventType::MouseWheel;
    e.x = x;
    e.y = y;
    e.dy = dy;
    ui.handle(e);
}

static const TextCommand* text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return &t;
    return nullptr;
}

static std::vector<const RectCommand*> marks(Ui& ui) {
    ui.paint();
    std::vector<const RectCommand*> out;
    for (const RectCommand& r : ui.drawList().rects())
        if (r.image && r.width == 8 && r.height == 8) out.push_back(&r);
    return out;
}

static std::vector<const RectCommand*> dots(Ui& ui) {
    ui.paint();
    std::vector<const RectCommand*> out;
    for (const RectCommand& r : ui.drawList().rects())
        if (!r.image && r.width == 8 && r.height == 8 && r.shape.radius[0] == 4) out.push_back(&r);
    return out;
}

static Font font;

struct File {
    std::string name;
    std::string text;
    bool changed = false;
};

struct Fixture {
    Window window{"filetabs", 600, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    std::vector<File> files{{"a.cpp", "alpha"}, {"b.cpp", "beta"}, {"c.cpp", "gamma"}};
    int page = 0;
    int changes = 0;
    int closes = 0;
    bool keep = false;

    Fixture() {
        ui.setFont(font, 16);
        ui.add(tabs(
            page,
            files,
            [this](File& f) {
                return tab(f.name, label(f.text)).closable([this, &f] {
                    ++closes;
                    if (keep) return;
                    std::size_t i = static_cast<std::size_t>(&f - files.data());
                    files.erase(files.begin() + static_cast<std::ptrdiff_t>(i));
                }).dirty(f.changed);
            },
            [this] { ++changes; }
        ));
        CHECK(ui.setStyle("window{padding:0}"));
        ui.paint();
    }

    float closeX(const std::string& name) {
        const TextCommand* t = text(ui, name);
        float x = -1;
        for (const RectCommand* m : marks(ui))
            if (t && m->x > t->x && (x < 0 || m->x < x)) x = m->x;
        return x + 4;
    }
};

static void testBuild() {
    Fixture f;
    CHECK(text(f.ui, "a.cpp") && text(f.ui, "b.cpp") && text(f.ui, "c.cpp"));
    CHECK(text(f.ui, "alpha") && !text(f.ui, "beta"));
    CHECK(marks(f.ui).size() == 3);
    f.files[0].text = "changed";
    CHECK(f.ui.needsRedraw() && text(f.ui, "changed"));
    f.files.push_back({"d.cpp", "delta"});
    f.files.push_back({"e.cpp", "epsilon"});
    f.files.push_back({"f.cpp", "zeta"});
    f.ui.paint();
    CHECK(text(f.ui, "d.cpp") && text(f.ui, "f.cpp") && text(f.ui, "changed"));
    click(f.ui, text(f.ui, "e.cpp")->x, 10);
    CHECK(f.page == 4 && f.changes == 1 && text(f.ui, "epsilon"));
    f.files[4].text = "eps";
    CHECK(text(f.ui, "eps"));
}

static void testClose() {
    Fixture f;
    click(f.ui, text(f.ui, "b.cpp")->x, 10);
    CHECK(f.page == 1 && f.changes == 1);
    click(f.ui, f.closeX("b.cpp"), 16);
    CHECK(f.closes == 1 && f.files.size() == 2 && f.page == 1 && f.changes == 2);
    CHECK(!text(f.ui, "b.cpp") && text(f.ui, "gamma"));
    click(f.ui, f.closeX("a.cpp"), 16);
    CHECK(f.closes == 2 && f.files.size() == 1 && f.page == 0 && f.changes == 2 && text(f.ui, "gamma"));
    click(f.ui, f.closeX("c.cpp"), 16);
    CHECK(f.files.empty() && f.page == 0 && !text(f.ui, "gamma"));
    key(f.ui, Key::Tab, false, true);
    f.ui.paint();
}

static void testCloseLast() {
    Fixture f;
    click(f.ui, text(f.ui, "c.cpp")->x, 10);
    click(f.ui, f.closeX("c.cpp"), 16);
    CHECK(f.files.size() == 2 && f.page == 1 && text(f.ui, "beta"));
    click(f.ui, f.closeX("a.cpp"), 16);
    CHECK(f.files.size() == 1 && f.page == 0 && text(f.ui, "beta"));
}

static void testKeep() {
    Fixture f;
    f.keep = true;
    click(f.ui, f.closeX("a.cpp"), 16);
    CHECK(f.closes == 1 && f.files.size() == 3 && f.page == 0 && text(f.ui, "a.cpp"));
}

static void testMiddle() {
    Fixture f;
    click(f.ui, text(f.ui, "b.cpp")->x, 10, MouseButton::Middle);
    CHECK(f.closes == 1 && f.files.size() == 2 && !text(f.ui, "b.cpp") && f.page == 0);
}

static void testDirty() {
    Fixture f;
    CHECK(dots(f.ui).empty());
    f.files[1].changed = true;
    CHECK(f.ui.needsRedraw() && dots(f.ui).size() == 1 && marks(f.ui).size() == 2);
    mouse(f.ui, EventType::MouseMove, text(f.ui, "b.cpp")->x, 10);
    CHECK(dots(f.ui).empty() && marks(f.ui).size() == 3);
    mouse(f.ui, EventType::MouseMove, 590, 200);
    CHECK(dots(f.ui).size() == 1);
}

static void testFocus() {
    Fixture f;
    key(f.ui, Key::Tab);
    key(f.ui, Key::Right);
    CHECK(f.page == 1);
    click(f.ui, text(f.ui, "b.cpp")->x, 10, MouseButton::Middle);
    CHECK(f.page == 1 && text(f.ui, "gamma"));
    key(f.ui, Key::Left);
    CHECK(f.page == 0 && text(f.ui, "alpha"));
}

static void testOverflow() {
    Window window{"filetabs", 300, 200};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    std::vector<std::string> names;
    for (int i = 0; i < 12; ++i) names.push_back("file" + std::to_string(i) + ".cpp");
    int page = 11;
    ui.add(tabs(page, names, [](std::string& name) { return tab(name, label(name + " body")); }));
    CHECK(ui.setStyle("window{padding:0}"));
    const TextCommand* last = text(ui, "file11.cpp");
    CHECK(last && last->x > 0 && last->x < 300);
    float before = last->x;
    wheel(ui, 100, 10, 1);
    const TextCommand* moved = text(ui, "file11.cpp");
    CHECK(moved && moved->x > before);
    const TextCommand* body = text(ui, "file11.cpp body");
    CHECK(body && body->x == 0);
    page = 0;
    ui.paint();
    const TextCommand* first = text(ui, "file0.cpp");
    CHECK(first && first->x >= 0 && first->x < 300);
}

static void testFixed() {
    Window window{"filetabs", 400, 200};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    int page = 0;
    int closed = 0;
    ui.add(tabs(page, tab("One", label("1")).closable([&] { ++closed; }), tab("Two", label("2"))));
    CHECK(ui.setStyle("window{padding:0}"));
    CHECK(marks(ui).size() == 1);
    const TextCommand* one = text(ui, "One");
    float x = -1;
    for (const RectCommand* m : marks(ui)) x = m->x + 4;
    click(ui, x, 16);
    CHECK(closed == 1 && text(ui, "One") && one);
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testBuild();
    testClose();
    testCloseLast();
    testKeep();
    testMiddle();
    testDirty();
    testFocus();
    testOverflow();
    testFixed();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
