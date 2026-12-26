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

using namespace cx::gui;

static Font font;
static bool has_font = false;

static void key(Ui& ui, Key k, bool ctrl = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.ctrl = ctrl;
    ui.handle(e);
}

static void type(Ui& ui, const std::string& text) {
    Event e;
    e.type = EventType::Text;
    e.text = text;
    ui.handle(e);
}

struct Fixture {
    Window window{"callbacks", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};

    explicit Fixture(NodePtr widget) {
        if (has_font) ui.setFont(font, 16);
        ui.add(column(std::move(widget)));
        ui.paint();
        key(ui, Key::Tab);
    }
};

static void testButton() {
    std::vector<int> order;
    Fixture a(button("A").onClick([&] { order.push_back(1); }));
    key(a.ui, Key::Space);
    CHECK(order == std::vector<int>{1});
    order.clear();
    Fixture b(button("B", [&] { order.push_back(1); }).onClick([&] { order.push_back(2); }).onClick([&] { order.push_back(3); }));
    key(b.ui, Key::Space);
    CHECK((order == std::vector<int>{1, 2, 3}));
    order.clear();
    Fixture c(button("C").tooltip("tip").onClick([&] { order.push_back(4); }));
    key(c.ui, Key::Space);
    CHECK(order == std::vector<int>{4});
    order.clear();
    Fixture d(button(icon("plus")).onClick([&] { order.push_back(5); }));
    key(d.ui, Key::Space);
    CHECK(order == std::vector<int>{5});
}

static void testItems() {
    Window window{"callbacks", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int saves = 0, news = 0, quits = 0;
    bool changed = false;
    bool dark = false;
    int darks = 0;
    std::string text = "abc";
    ui.setMenuBar(menuBar(menu(
        "File",
        item("New", "Ctrl+N").onClick([&] { ++news; }),
        item("Save", "Ctrl+S").enabled([&] { return changed; }).onClick([&] { ++saves; }),
        item("Clear", std::string("Ctrl+L")).enabled([&] { return !text.empty(); }).onClick([&] { text.clear(); }),
        item("Quit").onClick([&] { ++quits; }),
        check("Dark", "Ctrl+D", dark).onChange([&] { ++darks; })
    )));
    ui.paint();
    key(ui, Key::N, true);
    key(ui, Key::S, true);
    CHECK(news == 1 && saves == 0);
    changed = true;
    key(ui, Key::S, true);
    CHECK(saves == 1);
    key(ui, Key::L, true);
    CHECK(text.empty());
    text = "x";
    key(ui, Key::L, true);
    CHECK(text.empty());
    key(ui, Key::D, true);
    CHECK(dark && darks == 1 && quits == 0);
}

static void mouse(Ui& ui, EventType t, float x, float y, MouseButton b = MouseButton::Left) {
    Event e;
    e.type = t;
    e.x = x;
    e.y = y;
    e.button = b;
    ui.handle(e);
}

static bool drawn(Ui& ui, const std::string& s) {
    ui.paint();
    for (const auto& t : ui.drawList().texts())
        if (t.text == s) return true;
    return false;
}

static void testShortcut() {
    Window window{"callbacks", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    if (has_font) ui.setFont(font, 16);
    int times = 0, a = 0, b = 0, copies = 0;
    bool wrap = false;
    ui.setMenuBar(menuBar(menu(
        "Edit",
        item("Time/Date").shortcut("F5").onClick([&] { ++times; }),
        item("Old", "Ctrl+A", [&] { ++a; }).shortcut("Ctrl+B"),
        item("Plain", [&] { ++b; }).shortcut("Ctrl+P").shortcut(""),
        check("Wrap", wrap).shortcut("Alt+W")
    )));
    ui.add(contextmenu(label("Area"), item("Copy").shortcut("Ctrl+C").onClick([&] { ++copies; })));
    ui.paint();
    key(ui, Key::F5);
    CHECK(times == 1);
    key(ui, Key::A, true);
    CHECK(a == 0);
    key(ui, Key::B, true);
    CHECK(a == 1);
    key(ui, Key::P, true);
    CHECK(b == 0);
    Event alt;
    alt.type = EventType::KeyDown;
    alt.key = Key::W;
    alt.alt = true;
    ui.handle(alt);
    CHECK(wrap);
    if (!has_font) return;
    mouse(ui, EventType::MouseDown, 20, 12);
    mouse(ui, EventType::MouseUp, 20, 12);
    CHECK(drawn(ui, "F5") && drawn(ui, "Ctrl+B") && !drawn(ui, "Ctrl+A") && drawn(ui, "Alt+W") && !drawn(ui, "Ctrl+P"));
    key(ui, Key::Escape);
    mouse(ui, EventType::MouseDown, 20, 60, MouseButton::Right);
    mouse(ui, EventType::MouseUp, 20, 60, MouseButton::Right);
    CHECK(drawn(ui, "Ctrl+C"));
}

static void press(Ui& ui, Key k, bool ctrl, bool shift = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.ctrl = ctrl;
    e.shift = shift;
    ui.handle(e);
}

static void testPlusMinus() {
    Window window{"callbacks", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int in = 0, out = 0, plus = 0, big = 0, named = 0;
    bool flag = false;
    ui.setMenuBar(menuBar(
        menu(
            "View",
            item("Zoom in", "Ctrl++", [&] { ++in; }),
            item("Zoom out").shortcut("ctrl+MINUS").onClick([&] { ++out; }),
            item("Bigger", "Ctrl+Shift++", [&] { ++big; }),
            item("Named", "Alt+Plus", [&] { ++named; })
        ),
        menu(
            "Bad",
            item("Unknown", "Ctrl+Foo", [&] { ++plus; }),
            item("Empty", "Ctrl+", [&] { ++plus; }),
            check("Check", "Hyper+Q", flag),
            item("Removed", "Ctrl+Bar").shortcut(""),
            item("Fixed", "Ctrl+Baz").shortcut("F2")
        )
    ));
    ui.paint();
    press(ui, Key::Equal, true);
    press(ui, Key::Equal, true, true);
    press(ui, Key::Plus, true);
    CHECK(in == 2 && big == 1);
    press(ui, Key::Minus, true);
    CHECK(out == 1);
    press(ui, Key::Minus, true, true);
    CHECK(out == 1);
    Event alt;
    alt.type = EventType::KeyDown;
    alt.key = Key::Plus;
    alt.alt = true;
    ui.handle(alt);
    CHECK(named == 1);
    CHECK(ui.shortcutError() == "Unknown shortcut: Ctrl+Foo (Unknown)\nUnknown shortcut: Ctrl+ (Empty)\nUnknown shortcut: Hyper+Q (Check)\n");
    CHECK(plus == 0);
    Ui other{window, renderer};
    int zoom = 0;
    other.setMenuBar(menuBar(menu("View", item("Zoom in").shortcut("Ctrl++").onClick([&] { ++zoom; }))));
    other.paint();
    press(other, Key::Equal, true, true);
    press(other, Key::Equal, true);
    press(other, Key::Plus, true);
    CHECK(zoom == 3 && other.shortcutError().empty());
}

static void testEnabled() {
    int a = 0, b = 0, c = 0, d = 0, e = 0;
    bool on = false;
    bool flag = true;
    Fixture f(column(
        button("A", [&] { ++a; }).enabled([&] { return on; }),
        enabled([&] { return on; }, button("B", [&] { ++b; })),
        button("C", [&] { ++c; }).enabled([&] { return true; }).enabled(flag),
        button("D", [&] { ++d; }).enabled(flag).enabled(false)
    ));
    key(f.ui, Key::Space);
    CHECK(a == 0 && b == 0 && c == 1);
    key(f.ui, Key::Tab);
    key(f.ui, Key::Space);
    CHECK(c == 2 && d == 0);
    Fixture g(button("E", [&] { ++e; }).enabled([&] { return on; }));
    key(g.ui, Key::Space);
    CHECK(e == 0);
    on = true;
    g.ui.paint();
    key(g.ui, Key::Tab);
    key(g.ui, Key::Space);
    CHECK(e == 1);
    flag = false;
    Fixture h(button("F", [&] { ++d; }).enabled(false).enabled(flag));
    key(h.ui, Key::Space);
    CHECK(d == 0);
    flag = true;
    h.ui.paint();
    key(h.ui, Key::Tab);
    key(h.ui, Key::Space);
    CHECK(d == 1);
}

static void testToggles() {
    bool agree = false, wifi = false;
    int size = 0, checks = 0, toggles = 0, radios = 0, items = 0;
    Fixture a(checkbox("Agree", agree).onChange([&] { ++checks; }));
    key(a.ui, Key::Space);
    CHECK(agree && checks == 1);
    Fixture b(toggle("Wi-Fi", wifi, [&] { ++toggles; }).onChange([&] { ++toggles; }));
    key(b.ui, Key::Space);
    CHECK(wifi && toggles == 2);
    Fixture c(radio("Large", size, 2).onChange([&] { ++radios; }));
    key(c.ui, Key::Space);
    CHECK(size == 2 && radios == 1);
    Fixture d(radio(size, 3, label("Item")).onChange([&] { ++items; }));
    key(d.ui, Key::Space);
    CHECK(size == 3 && items == 1);
}

static void testText() {
    if (!has_font) return;
    std::string name, notes;
    int submits = 0, edits = 0, notes_edits = 0;
    Fixture a(input("Name", name).onSubmit([&] { ++submits; }).onChange([&] { ++edits; }));
    type(a.ui, "ab");
    CHECK(name == "ab" && edits == 1);
    key(a.ui, Key::Backspace);
    CHECK(name == "a" && edits == 2);
    key(a.ui, Key::Enter);
    CHECK(submits == 1);
    Fixture b(textarea("Notes", notes).onChange([&] { ++notes_edits; }));
    type(b.ui, "x");
    CHECK(notes == "x" && notes_edits == 1);
}

static void testValues() {
    int volume = 5, count = 1, spins = 0, slides = 0;
    Fixture a(slider(volume, 0, 10).onChange([&] { ++slides; }));
    key(a.ui, Key::Right);
    CHECK(volume == 6 && slides == 1);
    Fixture b(spin(count, 0, 10).onChange([&] { ++spins; }).onSubmit([&] { spins += 100; }));
    key(b.ui, Key::Up);
    CHECK(count == 2 && spins == 1);
}

static void testLists() {
    std::vector<std::string> names{"a", "b", "c"};
    int pick = 0, changes = 0, opens = 0;
    Fixture a(list(pick, names).onChange([&] { ++changes; }).onOpen([&] { ++opens; }));
    key(a.ui, Key::Down);
    key(a.ui, Key::Enter);
    CHECK(pick == 1 && changes == 1 && opens == 1);
    std::vector<TreeNode> nodes{{"src", {{"main.cpp"}}, true}, {"README.md"}};
    int node = 0, tree_changes = 0, tree_opens = 0;
    Fixture b(tree(node, nodes).onChange([&] { ++tree_changes; }).onOpen([&] { ++tree_opens; }));
    key(b.ui, Key::Down);
    key(b.ui, Key::Enter);
    CHECK(node == 1 && tree_changes == 1 && tree_opens == 1);
    std::vector<std::vector<std::string>> rows{{"a", "1"}, {"b", "2"}};
    int row_pick = 0, row_changes = 0, row_opens = 0;
    Fixture c(table(row_pick, {"Name", "Size"}, rows).onChange([&] { ++row_changes; }).onOpen([&] { ++row_opens; }));
    key(c.ui, Key::Down);
    key(c.ui, Key::Enter);
    CHECK(row_pick == 1 && row_changes == 1 && row_opens == 1);
    std::vector<std::string> sizes{"S", "M", "L"};
    int size = 0, combos = 0;
    Fixture d(combo(size, sizes).onChange([&] { ++combos; }));
    key(d.ui, Key::Down);
    key(d.ui, Key::Down);
    key(d.ui, Key::Enter);
    CHECK(size == 1 && combos == 1);
}

static void testTabs() {
    int page = 0, changes = 0;
    Fixture a(tabs(page, tab("One", label("1")), tab("Two", label("2"))).onChange([&] { ++changes; }));
    key(a.ui, Key::Right);
    CHECK(page == 1 && changes == 1);
    std::vector<std::string> files{"a", "b"};
    int file = 0, file_changes = 0;
    Fixture b(tabs(file, files, [](std::string& name) { return tab(name, label(name)); }).onChange([&] { ++file_changes; }));
    key(b.ui, Key::Right);
    CHECK(file == 1 && file_changes == 1);
}

static void testIgnored() {
    int n = 0;
    Fixture a(label("Text").onClick([&] { ++n; }).onChange([&] { ++n; }).onSubmit([&] { ++n; }).onOpen([&] { ++n; }));
    key(a.ui, Key::Space);
    key(a.ui, Key::Enter);
    CHECK(n == 0);
}

int main() {
    const char* custom = std::getenv("CX_GUI_TEST_FONT");
    has_font = font.load(custom ? custom : "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    testButton();
    testItems();
    testEnabled();
    testToggles();
    testText();
    testValues();
    testLists();
    testTabs();
    testIgnored();
    testShortcut();
    testPlusMinus();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
