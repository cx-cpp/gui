#include <cstdio>
#include <cstdlib>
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

namespace cx::gui {
struct FrameProbe {
    using Part = Window::FramePart;
    static Part at(Ui& ui, float x, float y) { return ui.framePart(x, y); }
};
}  // namespace cx::gui

using namespace cx::gui;
using namespace cx::gui::detail;
using Part = FrameProbe::Part;

static Font font;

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

static const TextCommand* text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return &t;
    return nullptr;
}

struct File {
    std::string name;
    bool changed = false;
};

static void testTabBar() {
    Window window{"titletabs", 600, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    std::vector<File> files{{"one"}, {"two"}, {"three"}};
    int page = 0, changes = 0, plus = 0;
    auto make = [&files](File& f) {
        return tab(f.name).closable([&files, &f] { files.erase(files.begin() + (&f - files.data())); }).dirty(f.changed);
    };
    ui.setTitleBar(titleBar(tabbar(page, files, make, [&] { ++changes; }), button(icon("plus")).onClick([&] { ++plus; })));
    ui.add(column(label("body")));
    ui.paint();
    const TextCommand* two = text(ui, "two");
    CHECK(two);
    if (!two) return;
    float tx = two->x + 5, ty = two->y + 5;
    CHECK(FrameProbe::at(ui, tx, ty) == Part::Content);
    click(ui, tx, ty);
    CHECK(page == 1 && changes == 1);
    const TextCommand* body = text(ui, "body");
    CHECK(body && body->y > ty);
    CHECK(FrameProbe::at(ui, 450, 10) == Part::Title);
    click(ui, 450, 10);
    CHECK(page == 1 && plus == 0);
    const TextCommand* three = text(ui, "three");
    float right = three ? three->x + font.measure("three", 16) + 40 : 0;
    CHECK(FrameProbe::at(ui, right + 2, ty) == Part::Content);
    click(ui, right + 2, ty);
    CHECK(plus == 1);
    files[0].changed = true;
    two = text(ui, "two");
    click(ui, two->x + 5, two->y + 5, MouseButton::Middle);
    CHECK(files.size() == 2 && files[1].name == "three" && page == 1 && changes == 2);
    files.push_back({"four"});
    CHECK(text(ui, "four"));
    std::vector<std::string> plain{"a", "b"};
    int pick = 0;
    Ui other{window, renderer};
    other.setFont(font, 16);
    other.add(column(tabbar(pick, plain, [](std::string& s) { return tab(s); }), label("below")));
    other.paint();
    const TextCommand* a = text(other, "a");
    const TextCommand* below = text(other, "below");
    CHECK(a && below && below->y - a->y < 45);
}

static void testMenuBarWidgets() {
    Window window{"titletabs", 600, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    int bold = 0, settings = 0, news = 0, heading = 0;
    std::vector<std::string> headings{"Body", "Title"};
    ui.setMenuBar(menuBar(
        menu("File", item("New").onClick([&] { ++news; })),
        menu("Edit", item("Undo")),
        button("B").onClick([&] { ++bold; }),
        combo(heading, headings),
        spacer(),
        button("Gear").onClick([&] { ++settings; })
    ));
    ui.add(column(label("body")));
    ui.paint();
    const TextCommand* b = text(ui, "B");
    const TextCommand* gear = text(ui, "Gear");
    CHECK(b && gear && gear->x > 500);
    if (!b || !gear) return;
    click(ui, b->x + 2, b->y + 5);
    click(ui, gear->x + 2, gear->y + 5);
    CHECK(bold == 1 && settings == 1);
    const TextCommand* file = text(ui, "File");
    click(ui, file->x + 2, file->y + 5);
    mouse(ui, EventType::MouseMove, b->x + 2, b->y + 5);
    CHECK(text(ui, "New"));
    const TextCommand* edit = text(ui, "Edit");
    mouse(ui, EventType::MouseMove, edit->x + 2, edit->y + 5);
    CHECK(text(ui, "Undo") && !text(ui, "New"));
    Event esc;
    esc.type = EventType::KeyDown;
    esc.key = Key::Escape;
    ui.handle(esc);
    const TextCommand* body_text = text(ui, "Body");
    CHECK(body_text);
    click(ui, body_text->x + 2, body_text->y + 5);
    const TextCommand* title = text(ui, "Title");
    CHECK(title);
    if (title) click(ui, title->x + 2, title->y + 5);
    CHECK(heading == 1);
}

static void testSpacer() {
    Window window{"titletabs", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    ui.setStyle("window { padding: 0; } row { gap: 0; } .main { flex: 1; }");
    ui.add(column(row(label("L"), spacer(), label("R")), spacer(), label("Bottom")).style("main"));
    ui.paint();
    const TextCommand* r = text(ui, "R");
    const TextCommand* bottom = text(ui, "Bottom");
    CHECK(r && r->x > 360);
    CHECK(bottom && bottom->y > 260);
}

int main() {
    const char* custom = std::getenv("CX_GUI_TEST_FONT");
    if (!font.load(custom ? custom : "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) return 77;
    testTabBar();
    testMenuBarWidgets();
    testSpacer();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
