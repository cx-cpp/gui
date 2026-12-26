#include <SDL3/SDL.h>

#include <cstdio>
#include <cx/gui/ui.hpp>
#include <stdexcept>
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

static Font font;

namespace cx::gui {
struct FrameProbe {
    using Part = Window::FramePart;
    static Part at(Ui& ui, float x, float y) { return ui.framePart(x, y); }
};
}  // namespace cx::gui


static void send(Ui& ui, EventType type, float x = 0, float y = 0) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    ui.handle(e);
}

static void typeText(Ui& ui, const std::string& text) {
    Event e;
    e.type = EventType::Text;
    e.text = text;
    ui.handle(e);
}

static void press(Ui& ui, Key k, bool ctrl = false, bool shift = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.ctrl = ctrl;
    e.shift = shift;
    ui.handle(e);
}

static const TextCommand* findText(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return &t;
    return nullptr;
}

static void clickText(Ui& ui, const std::string& s) {
    const TextCommand* t = findText(ui, s);
    CHECK(t);
    if (!t) return;
    float x = t->x + 2;
    float y = t->y + 4;
    send(ui, EventType::MouseDown, x, y);
    send(ui, EventType::MouseUp, x, y);
}

static NodePtr menuPart() {
    return menuBar(
        menu("File",
             item("Save").id("save").shortcut("Ctrl+S"),
             item("Open").id("open")),
        menu("View", check("Word wrap", true).id("word-wrap")));
}

static NodePtr bodyPart() {
    return column(
        textarea("Type here").id("editor"),
        input("Name").id("name"),
        combo({"Small", "Large"}, 1).id("size"),
        list({"a", "b", "c"}).id("pick"),
        slider(0, 100, 50).id("volume"),
        spin(0.0, 1.0, 0.5, 0.1).id("ratio"),
        checkbox("Bold").id("bold"),
        toggle("Dark", true).id("dark"),
        button("Go").id("go"),
        button("Styled").style("#styled"));
}

static void testOwnedValues() {
    Window window("owned", 500, 600);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    auto edit = textarea("Type here");
    auto wrap = check("Wrap", true);
    auto size = combo({"Small", "Large"}, 1);
    auto volume = slider(0, 100, 50);
    auto ratio = spin(0.0, 1.0, 0.25, 0.05);
    auto bold = checkbox("Bold");
    CHECK(edit && wrap && size && volume && ratio && bold);
    edit.setText("hello");
    CHECK(edit.text() == "hello");
    CHECK(wrap.checked() && !bold.checked());
    CHECK(size.index() == 1);
    CHECK(volume.value() == 50);
    volume.setValue(70.4);
    CHECK(volume.value() == 70);
    CHECK(ratio.value() == 0.25);
    ui.setMenuBar(menuBar(menu("View", wrap)));
    ui.add(column(edit, size, volume, ratio, bold));
    CHECK(findText(ui, "hello") && findText(ui, "Large"));
    clickText(ui, "Bold");
    CHECK(bold.checked());
    bold.setChecked(false);
    CHECK(!bold.checked());
    clickText(ui, "hello");
    press(ui, Key::End, true);
    typeText(ui, "!");
    CHECK(edit.text() == "hello!");
    size.setIndex(0);
    CHECK(findText(ui, "Small"));
    clickText(ui, "View");
    clickText(ui, "Wrap");
    CHECK(!wrap.checked());
    NodePtr again = edit;
    CHECK(!again);
}

static void testHandleAfterClose() {
    TextArea kept;
    CHECK(!kept && kept.text().empty());
    {
        Window window("gone", 300, 200);
        Renderer renderer(window);
        Ui ui(window, renderer);
        kept = textarea("x");
        kept.setText("abc");
        ui.add(kept);
        CHECK(kept && kept.text() == "abc");
    }
    CHECK(!kept && kept.text().empty());
    kept.setText("ignored");
    auto never = input("never added");
    never.setText("z");
    CHECK(never.text() == "z");
}

static void testFindAndOn() {
    Window window("ids", 600, 700);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    ui.setMenuBar(menuPart());
    ui.add(bodyPart());
    CHECK(ui.setStyle("#editor { color: #ff0000; }"));
    auto editor = ui.find<TextArea>("editor");
    CHECK(editor);
    editor.setText("from find");
    const TextCommand* t = findText(ui, "from find");
    CHECK(t && t->color == (Color{255, 0, 0, 255}));
    CHECK(ui.find<Combo>("size").index() == 1);
    CHECK(ui.find<List>("pick").index() == -1);
    CHECK(ui.find<Slider>("volume").value() == 50);
    CHECK(ui.find<Spin>("ratio").value() == 0.5);
    CHECK(ui.find<Check>("word-wrap").checked());
    CHECK(ui.find<Check>("dark").checked() && !ui.find<Check>("bold").checked());
    CHECK(ui.find<Input>("name"));
    CHECK(ui.find("go"));
    CHECK(ui.find("styled"));
    CHECK(ui.idError().empty());
    CHECK(!ui.find<Combo>("editor"));
    CHECK(ui.idError().find("'editor' is a textarea, not a combo") != std::string::npos);
    CHECK(!ui.find<TextArea>("missing"));
    CHECK(ui.idError().find("no widget has the id 'missing'") != std::string::npos);

    std::vector<std::string> ran;
    ui.on("save", [&] { ran.push_back("save"); });
    ui.on("go", [&] { ran.push_back("go"); });
    ui.on("bold", [&] { ran.push_back("bold"); });
    ui.on("name", "submit", [&] { ran.push_back("submit"); });
    ui.on("go", "hover", [&] { ran.push_back("never"); });
    CHECK(ui.idError().find("unknown event 'hover'") != std::string::npos);
    ui.paint();
    press(ui, Key::S, true);
    clickText(ui, "Go");
    clickText(ui, "Bold");
    clickText(ui, "Name");
    typeText(ui, "x");
    press(ui, Key::Enter);
    CHECK((ran == std::vector<std::string>{"save", "go", "bold", "submit"}));
    CHECK(ui.find<Input>("name").text() == "x");
}

static void testDuplicateIds() {
    Window window("dupe", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.add(column(button("A").id("x"), button("B").id("x")));
    CHECK(ui.idError().find("the id 'x' is used by 2 widgets") != std::string::npos);
    CHECK(!ui.find("x"));
}

static void testBoundStillWorks() {
    Window window("bound", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    std::string text = "start";
    bool flag = false;
    int index = 0;
    std::vector<std::string> names{"a", "b"};
    ui.add(column(textarea("t", text).id("t"), checkbox("c", flag).id("c"), combo(index, names).id("k")));
    ui.find<TextArea>("t").setText("changed");
    ui.find<Check>("c").setChecked(true);
    ui.find<Combo>("k").setIndex(1);
    CHECK(text == "changed" && flag && index == 1);
}

static void notepad(Ui& ui) {
    ui.setMenuBar(menuPart());
    ui.add(bodyPart());
}

static void testAppOpenBuild() {
    App app;
    int built = 0;
    Ui& first = app.open("build-a", 300, 200, [&](Ui& ui) {
        ++built;
        notepad(ui);
    });
    CHECK(built == 1 && first.find<TextArea>("editor"));
    CHECK(&first.app() == &app);
    Ui& second = first.app().open("build-b", 300, 200, {.resizable = false}, notepad);
    CHECK(second.find<TextArea>("editor") && first.find<TextArea>("editor"));
    second.find<TextArea>("editor").setText("two");
    CHECK(first.find<TextArea>("editor").text().empty());
    first.every(5, [&] { app.quit(); });
    app.run();
    Window window("alone", 200, 100);
    Renderer renderer(window);
    Ui alone(window, renderer);
    bool threw = false;
    try {
        alone.app();
    } catch (const std::logic_error&) {
        threw = true;
    }
    CHECK(threw);
}

static void testItemsOn() {
    Window window("items", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    std::vector<std::string> recent{"a.txt", "R&D.txt"};
    std::vector<std::string> picked;
    ui.setMenuBar(menuBar(menu("File", menu("Recent", items(recent).id("recent")), item("Quit").id("quit"))));
    ui.on("recent", [&](const std::string& path) { picked.push_back(path); });
    ui.on("recent", [&](const std::string& path) { picked.push_back("again " + path); });
    ui.on("quit", [&](const std::string&) { picked.push_back("never"); });
    CHECK(ui.idError().find("'quit' does not pass text") != std::string::npos);
    ui.paint();
    clickText(ui, "File");
    clickText(ui, "Recent");
    CHECK(findText(ui, "R&D.txt"));
    clickText(ui, "R&D.txt");
    CHECK((picked == std::vector<std::string>{"R&D.txt", "again R&D.txt"}));
    recent.push_back("c.txt");
    clickText(ui, "File");
    clickText(ui, "Recent");
    clickText(ui, "c.txt");
    CHECK(picked.size() == 4 && picked[2] == "c.txt");
}

static void testOpenNew() {
    App app;
    int built = 0;
    std::vector<Ui*> made;
    Ui& first = app.open("again", 320, 200, {.resizable = false}, [&](Ui& ui) {
        ++built;
        made.push_back(&ui);
        ui.add(textarea("Text").id("editor"));
    });
    Ui& plain = app.open("plain", 300, 180);
    CHECK(first.openNew());
    CHECK(built == 2 && app.windows() == 3);
    Ui& second = *made.back();
    CHECK(&second != &first && second.find<TextArea>("editor"));
    std::string a = first.windowState();
    std::string b = second.windowState();
    int ax = 0, ay = 0, aw = 0, ah = 0, bx = 0, by = 0, bw = 0, bh = 0, m = 0;
    CHECK(std::sscanf(a.c_str(), "%d %d %d %d %d", &ax, &ay, &aw, &ah, &m) == 5);
    CHECK(std::sscanf(b.c_str(), "%d %d %d %d %d", &bx, &by, &bw, &bh, &m) == 5);
    CHECK(aw == 320 && ah == 200 && bw == 320 && bh == 200);
    CHECK(second.openNew() && built == 3 && app.windows() == 4);
    CHECK(plain.openNew() && built == 3 && app.windows() == 5);
    first.every(5, [&] { app.quit(); });
    app.run();
    Window window("single", 200, 100);
    Renderer renderer(window);
    Ui alone(window, renderer);
    CHECK(!alone.openNew());
}

static Component testMenubar(std::vector<std::string>& ran) {
    return Component(
        [] {
            return menuBar(
                menu("File",
                     item("New Window").id("new-window"),
                     item("Close").id("close"))
            );
        },
        [&ran](Ui& ui) {
            ran.push_back("behave");
            ui.on("new-window", [&ui] { ui.openNew(); });
            ui.on("close", [&ui] { ui.close(); });
        }
    );
}

static void testComponents() {
    std::vector<std::string> ran;
    {
        App app;
        Ui& first = app.open("parts-a", 300, 200);
        app.add(testMenubar(ran));
        app.add(Component([] { return statusbar("Ready"); }));
        app.add(Component([] { return label("Body").id("body"); }));
        CHECK(ran.size() == 1);
        CHECK(first.find("new-window") && first.find("body"));
        CHECK(first.openNew());
        CHECK(ran.size() == 2 && app.windows() == 2);
        Ui& child = app.open("parts-child", 200, 100, {.parent = &first});
        CHECK(ran.size() == 2 && !child.find("new-window"));
        first.every(5, [&] { app.quit(); });
        app.run();
    }
    {
        App app;
        int built = 0;
        app.add(Component(
            [] { return menuBar(menu("File", item("Close").id("close"))); },
            [&built](Ui& ui) {
                ++built;
                int count = 0;
                SDL_Window** windows = SDL_GetWindows(&count);
                CHECK(count == 1 && std::string(SDL_GetWindowTitle(windows[0])) == "cx_gui_test_widgets");
                int w = 0, h = 0;
                SDL_GetWindowSize(windows[0], &w, &h);
                CHECK(w == 960 && h == 640);
                SDL_free(windows);
                ui.every(5, [&ui] { ui.close(); });
            }
        ));
        CHECK(app.windows() == 0);
        app.run();
        CHECK(built == 1 && app.windows() == 0);
    }
}

static void testAppSettings() {
    {
        std::FILE* f = std::fopen("app_style_test.css", "w");
        std::fputs("button { background: #ff0000; }", f);
        std::fclose(f);
        App notepad("Notepad", 400, 300);
        CHECK(notepad.watchStyle("app_style_test.css"));
        int opened = 0;
        notepad.add(Component([] { return button("Go"); }, [&](Ui& ui) {
            ++opened;
            CHECK(ui.styleError().empty());
            if (opened == 1) {
                int count = 0;
                SDL_Window** windows = SDL_GetWindows(&count);
                CHECK(count == 1 && std::string(SDL_GetWindowTitle(windows[0])) == "Notepad");
                int w = 0, h = 0;
                SDL_GetWindowSize(windows[0], &w, &h);
                CHECK(w == 400 && h == 300);
                SDL_free(windows);
                ui.openNew();
                ui.every(5, [&notepad] { notepad.quit(); });
            }
        }));
        notepad.run();
        CHECK(opened == 2);
        std::remove("app_style_test.css");
    }
    {
        App app;
        Ui& ui = app.open("styled", 200, 100);
        CHECK(!app.loadStyle("no_such_style.css"));
        CHECK(app.styleError().find("no_such_style.css") != std::string::npos);
        CHECK(ui.styleError() == app.styleError());
    }
}

static Component titlePart() {
    return Component(
        [] {
            return titleBar(
                icon("file"),
                tabbar({"Untitled"}).id("tabs"),
                button(icon("plus")).id("new-tab")
            );
        },
        [](Ui& ui) {
            auto tabs = ui.find<TabBar>("tabs");
            ui.on("new-tab", [tabs] { tabs.add("Untitled"); });
        }
    );
}

static void middleClickText(Ui& ui, const std::string& s, int nth = 0) {
    ui.paint();
    const TextCommand* t = nullptr;
    for (const TextCommand& c : ui.drawList().texts())
        if (c.text == s && nth-- == 0) {
            t = &c;
            break;
        }
    CHECK(t);
    if (!t) return;
    Event e;
    e.x = t->x + 2;
    e.y = t->y + 4;
    e.button = MouseButton::Middle;
    e.type = EventType::MouseDown;
    ui.handle(e);
    e.type = EventType::MouseUp;
    ui.handle(e);
}

static void testOwnedTabBar() {
    App app;
    std::vector<Ui*> opened;
    app.add(titlePart());
    app.add(Component(nullptr, [&opened](Ui& ui) { opened.push_back(&ui); }));
    Ui& first = app.open("tabs-a", 600, 300);
    CHECK(first.openNew() && opened.size() == 2);
    Ui& second = *opened.back();
    first.setFont(font, 16);
    second.setFont(font, 16);
    auto a = first.find<TabBar>("tabs");
    auto b = second.find<TabBar>("tabs");
    CHECK(a && b && a.size() == 1 && b.size() == 1 && a.index() == 0);
    int changes = 0;
    std::vector<int> closed;
    first.on("tabs", [&] { ++changes; });
    first.on("tabs", "close", [&](int i) { closed.push_back(i); });
    a.add("notes.txt");
    a.add("todo.txt");
    CHECK(a.size() == 3 && a.index() == 2 && b.size() == 1 && changes == 0);
    CHECK(findText(first, "notes.txt") && findText(first, "todo.txt") && !findText(second, "notes.txt"));
    clickText(first, "notes.txt");
    CHECK(a.index() == 1 && changes == 1);
    const TextCommand* notes = findText(first, "notes.txt");
    CHECK(notes && FrameProbe::at(first, notes->x + 2, notes->y + 4) == FrameProbe::Part::Content);
    CHECK(FrameProbe::at(first, 450, 10) == FrameProbe::Part::Title);
    a.setText(1, "renamed.txt");
    a.setDirty(1, true);
    CHECK(a.text(1) == "renamed.txt" && findText(first, "renamed.txt") && !findText(first, "notes.txt"));
    int at_close = -1;
    first.on("tabs", "close", [&](int) { at_close = changes; });
    middleClickText(first, "renamed.txt");
    CHECK(a.size() == 2 && a.text(0) == "Untitled" && a.text(1) == "todo.txt");
    CHECK(closed.size() == 1 && closed[0] == 1 && a.index() == 1 && changes == 2 && at_close == 1);
    clickText(first, "Untitled");
    CHECK(a.index() == 0 && changes == 3);
    a.remove(0);
    CHECK(a.size() == 1 && a.index() == 0 && a.text(0) == "todo.txt" && closed.size() == 1);
    a.remove(0);
    a.add("x");
    CHECK(a.size() == 1 && a.index() == 0 && findText(first, "x") && !findText(first, "todo.txt"));
    a.remove(0);
    CHECK(a.size() == 0 && a.index() == -1);
    a.setIndex(3);
    a.setText(5, "none");
    CHECK(a.index() == -1 && a.text(5).empty());
    std::vector<std::string> names{"p", "q"};
    int page = 0;
    first.add(tabbar(page, names, [](std::string& n) { return tab(n); }).id("bound"));
    CHECK(!first.find<TabBar>("bound") && first.idError().find("'bound' is a tabs, not a tabbar") != std::string::npos);
    first.on("new-tab", "close", [](int) {});
    first.on("tabs", "click", [](int) {});
    CHECK(first.idError().find("'new-tab' has no tabs to close") != std::string::npos);
    CHECK(first.idError().find("only close does") != std::string::npos);
    clickText(second, "Untitled");
    CHECK(b.size() == 1);
    first.every(5, [&] { app.quit(); });
    app.run();
}

static void testLinkedPages() {
    App app;
    std::vector<Ui*> opened;
    app.add(Component(
        [] {
            return titleBar(
                tabbar({"Untitled"}).pages("documents").id("tabs"),
                button("New").id("new-tab")
            );
        },
        [](Ui& ui) {
            auto tabs = ui.find<TabBar>("tabs");
            ui.on("new-tab", [tabs] { tabs.add("Untitled"); });
        }
    ));
    app.add(Component(
        [] { return pages([] { return textarea(""); }).id("documents"); },
        [&opened](Ui& ui) {
            ui.find<Pages>("documents").current<TextArea>().setText("hello");
            opened.push_back(&ui);
        }
    ));
    Ui& first = app.open("pages-a", 600, 400);
    CHECK(first.openNew() && opened.size() == 2);
    Ui& second = *opened.back();
    first.setFont(font, 16);
    second.setFont(font, 16);
    auto tabs = first.find<TabBar>("tabs");
    auto documents = first.find<Pages>("documents");
    CHECK(documents && documents.size() == 1 && documents.current<TextArea>().text() == "hello");
    auto one = documents.at<TextArea>(0);
    one.setText("first");
    tabs.add("b.txt");
    auto two = documents.current<TextArea>();
    CHECK(documents.size() == 2 && two && two.text().empty());
    two.setText("second");
    CHECK(findText(first, "second") && !findText(first, "first"));
    clickText(first, "Untitled");
    CHECK(documents.current<TextArea>().text() == "first" && findText(first, "first") && !findText(first, "second"));
    const TextCommand* body = findText(first, "first");
    send(first, EventType::MouseDown, body->x + 40, body->y + 4);
    send(first, EventType::MouseUp, body->x + 40, body->y + 4);
    press(first, Key::End);
    typeText(first, "!");
    CHECK(one.text() == "first!");
    clickText(first, "b.txt");
    CHECK(findText(first, "second"));
    clickText(first, "Untitled");
    clickText(first, "first!");
    press(first, Key::Z, true);
    CHECK(one.text() == "first");
    CHECK(second.find<Pages>("documents").size() == 1 && second.find<Pages>("documents").current<TextArea>().text() == "hello");
    middleClickText(first, "Untitled");
    CHECK(documents.size() == 1 && !one && documents.current<TextArea>().text() == "second" && findText(first, "second"));
    tabs.remove(0);
    CHECK(documents.size() == 0 && !documents.current<TextArea>() && two);
    first.paint();
    CHECK(!two);
    tabs.add("c.txt");
    CHECK(documents.size() == 1 && documents.current<TextArea>().text().empty());
    CHECK(!documents.at<Input>(0) && first.idError().find("page 0 of 'documents' is a textarea, not a input") != std::string::npos);
    first.add(tabbar({"x"}).pages("missing").id("lonely"));
    first.add(tabbar({"y"}).pages("tabs").id("wrong"));
    CHECK(first.idError().find("no widget has the id 'missing'") != std::string::npos);
    CHECK(first.idError().find("'tabs' is a tabs, not a pages") != std::string::npos);
    first.every(5, [&] { app.quit(); });
    app.run();
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testOwnedValues();
    testHandleAfterClose();
    testFindAndOn();
    testDuplicateIds();
    testBoundStillWorks();
    testAppOpenBuild();
    testItemsOn();
    testOpenNew();
    testComponents();
    testAppSettings();
    testOwnedTabBar();
    testLinkedPages();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
