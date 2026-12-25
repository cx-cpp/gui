#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cx/gui/ui.hpp>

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

static std::string font_path;

struct Fixture {
    Window window{"input", 480, 200};
    Renderer renderer{window};
    Font font;
    Ui ui{window, renderer};
    std::string name;
    std::string other;
    bool on = true;
    int saves = 0;
    int plain = 0;
    int clicks = 0;

    explicit Fixture(std::string start = "") : name(std::move(start)) {
        CHECK(font.load(font_path));
        ui.setFont(font, 16);
        ui.setMenuBar(menuBar(menu("File", item("Save", "Ctrl+S", [this] { ++saves; }), item("Copy all", "Ctrl+C", [this] { ++plain; }),
                                   item("N", "N", [this] { ++plain; }), item("Del", "Del", [this] { ++plain; }), item("Reload", "F5", [this] { ++saves; }))));
        ui.add(column(enabled(on, input("Name", name)), input("Other", other), button("Go", [this] { ++clicks; })));
        ui.paint();
    }
    void mouse(EventType type, float x, float y, int count = 1, bool shift = false) {
        Event e;
        e.type = type;
        e.x = x;
        e.y = y;
        e.clicks = count;
        e.shift = shift;
        e.button = MouseButton::Left;
        ui.handle(e);
    }
    void click(float x, float y = 50, int count = 1, bool shift = false) {
        mouse(EventType::MouseDown, x, y, count, shift);
        mouse(EventType::MouseUp, x, y, count, shift);
        ui.paint();
    }
    void key(Key k, bool ctrl = false, bool shift = false) {
        Event e;
        e.type = EventType::KeyDown;
        e.key = k;
        e.ctrl = ctrl;
        e.shift = shift;
        ui.handle(e);
    }
    void type(const std::string& text) {
        Event e;
        e.type = EventType::Text;
        e.text = text;
        ui.handle(e);
    }
    void compose(const std::string& text) {
        Event e;
        e.type = EventType::Compose;
        e.text = text;
        ui.handle(e);
    }
    float at(const std::string& before) const { return 16 + font.measure(before, 16); }
    std::string shownText() {
        ui.paint();
        for (const TextCommand& t : ui.drawList().texts())
            if (t.y > 40 && t.y < 60) return t.text;
        return "";
    }
};

static void testTyping() {
    Fixture f;
    f.type("x");
    CHECK(f.name.empty());
    CHECK(f.shownText() == "Name");
    f.click(100);
    f.type("a");
    f.type("b");
    CHECK(f.name == "ab");
    CHECK(f.ui.needsRedraw());
    CHECK(f.shownText() == "ab");
    CHECK(!f.ui.needsRedraw());
    f.key(Key::Left);
    f.type("X");
    CHECK(f.name == "aXb");
    f.key(Key::Backspace);
    CHECK(f.name == "ab");
    f.key(Key::Delete);
    CHECK(f.name == "a");
    f.key(Key::Delete);
    f.key(Key::Backspace);
    f.key(Key::Backspace);
    CHECK(f.name.empty());
    f.type("one\r\ntwo\tx\x01");
    CHECK(f.name == "one two x");
}

static void testUtf8() {
    Fixture f("가나다");
    f.click(200);
    f.key(Key::Backspace);
    CHECK(f.name == "가나");
    f.key(Key::Left);
    f.type("é");
    CHECK(f.name == "가é나");
    f.key(Key::Home);
    f.key(Key::Delete);
    CHECK(f.name == "é나");
    Fixture bad("a\xFF\xE0z");
    bad.click(200);
    for (int i = 0; i < 6; ++i) bad.key(Key::Backspace);
    CHECK(bad.name.empty());
}

static void testSelection() {
    Fixture f("hello world");
    f.click(f.at("hello"));
    f.key(Key::Right, false, true);
    f.key(Key::Right, false, true);
    f.type("-");
    CHECK(f.name == "hello-orld");
    f.key(Key::A, true);
    f.type("z");
    CHECK(f.name == "z");

    f.name = "one two three";
    f.ui.paint();
    f.click(f.at("one t"), 50, 2);
    f.type("2");
    CHECK(f.name == "one 2 three");
    f.click(f.at("one t"), 50, 3);
    f.type("all");
    CHECK(f.name == "all");

    f.name = "abcdef";
    f.ui.paint();
    f.mouse(EventType::MouseDown, f.at("ab"), 50);
    f.mouse(EventType::MouseMove, f.at("abcd"), 150);
    f.mouse(EventType::MouseUp, f.at("abcd"), 150);
    f.type("_");
    CHECK(f.name == "ab_ef");
    f.click(f.at("a"));
    f.click(f.at("ab_e"), 50, 1, true);
    f.key(Key::Delete);
    CHECK(f.name == "af");

    f.name = "one two three";
    f.ui.paint();
    f.mouse(EventType::MouseDown, f.at("one t"), 50, 2);
    f.mouse(EventType::MouseMove, f.at("one two thr"), 50);
    f.mouse(EventType::MouseUp, f.at("one two thr"), 50);
    f.type("X");
    CHECK(f.name == "one X");
    f.name = "one two three";
    f.ui.paint();
    f.mouse(EventType::MouseDown, f.at("one t"), 50, 2);
    f.mouse(EventType::MouseMove, 0, 50);
    f.mouse(EventType::MouseUp, 0, 50);
    f.type("X");
    CHECK(f.name == "X three");
}

static void testWords() {
    Fixture f("one two, three");
    f.click(200);
    f.key(Key::End);
    f.key(Key::Left, true);
    f.type("|");
    CHECK(f.name == "one two, |three");
    f.key(Key::Backspace);
    f.key(Key::Backspace, true);
    CHECK(f.name == "one twothree");
    f.key(Key::Home);
    f.key(Key::Delete, true);
    CHECK(f.name == "twothree");
    f.key(Key::Right, true, true);
    f.key(Key::Backspace);
    CHECK(f.name.empty());
}

static void testClipboard() {
    Fixture f("copy me");
    SDL_SetClipboardText("before");
    f.click(100);
    f.key(Key::Home);
    f.key(Key::C, true);
    CHECK(f.window.clipboard() == "before");
    f.key(Key::Right, true, true);
    f.key(Key::C, true);
    CHECK(f.window.clipboard() == "copy ");
    f.key(Key::X, true);
    CHECK(f.name == "me");
    f.key(Key::End);
    f.window.setClipboard("\n한글");
    f.key(Key::V, true);
    CHECK(f.name == "me 한글");
    CHECK(f.plain == 0);
}

static void testUndo() {
    Fixture f;
    f.click(100);
    for (const char* c : {"o", "n", "e", " ", "t", "w", "o"}) f.type(c);
    f.key(Key::Z, true);
    CHECK(f.name == "one ");
    f.key(Key::Z, true);
    CHECK(f.name.empty());
    f.key(Key::Z, true);
    f.key(Key::Y, true);
    CHECK(f.name == "one ");
    f.key(Key::Z, true, true);
    CHECK(f.name == "one two");
    f.key(Key::Y, true);
    f.key(Key::Backspace);
    f.key(Key::Backspace);
    CHECK(f.name == "one t");
    f.key(Key::Z, true);
    CHECK(f.name == "one two");
    f.key(Key::Backspace);
    f.key(Key::Y, true);
    CHECK(f.name == "one tw");
    f.name = "outside";
    f.key(Key::Z, true);
    CHECK(f.name == "outside");
}

static void testCompose() {
    Fixture f("ab");
    f.click(200);
    f.key(Key::Left);
    f.compose("ㅎ");
    CHECK(f.ui.needsRedraw());
    CHECK(f.shownText() == "aㅎb");
    CHECK(f.name == "ab");
    f.compose("한");
    f.key(Key::Backspace);
    CHECK(f.shownText() == "a한b");
    f.type("한");
    f.compose("");
    CHECK(f.name == "a한b");
    CHECK(f.shownText() == "a한b");

    f.compose("글");
    f.click(200);
    CHECK(f.name == "a한글b");
    f.compose("끝");
    f.click(100, 86);
    CHECK(f.name == "a한글b끝");
    f.type("o");
    CHECK(f.other == "o");

    f.key(Key::A, true);
    f.compose("새");
    CHECK(f.other.empty());
    f.click(20, 14);
    CHECK(f.other == "새");
    f.key(Key::Escape);
    f.key(Key::Z, true);
    f.key(Key::Z, true);
    CHECK(f.other == "o");
}

static void testEnter() {
    Window window("enter", 300, 200);
    Renderer renderer(window);
    Font font;
    CHECK(font.load(font_path));
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    std::string text;
    std::string plain;
    std::vector<std::string> sent;
    int menu_runs = 0;
    ui.setMenuBar(menuBar(menu("File", item("Run", "Enter", [&] { ++menu_runs; }))));
    ui.add(column(input("Text", text, [&] {
                      sent.push_back(text);
                      text.clear();
                  }),
                  input("Plain", plain), label("Sent: ", text)));
    ui.paint();
    auto send = [&](EventType type, const std::string& value, Key key = Key::None, bool repeat = false, bool ctrl = false) {
        Event e;
        e.type = type;
        e.text = value;
        e.key = key;
        e.repeat = repeat;
        e.ctrl = ctrl;
        ui.handle(e);
    };
    auto enter = [&](bool repeat = false, bool ctrl = false) { send(EventType::KeyDown, "", Key::Enter, repeat, ctrl); };
    using Sent = std::vector<std::string>;

    send(EventType::KeyDown, "", Key::Tab);
    send(EventType::Text, "hello");
    enter();
    CHECK((sent == Sent{"hello"}));
    CHECK(ui.needsRedraw() && text.empty());
    ui.paint();
    send(EventType::Text, "again");
    CHECK(text == "again");
    enter(true);
    enter(false, true);
    CHECK(sent.size() == 1);
    enter();
    CHECK((sent == Sent{"hello", "again"}));

    send(EventType::Compose, "한");
    send(EventType::Compose, "");
    send(EventType::Text, "한");
    enter();
    CHECK(sent.size() == 3 && sent.back() == "한");

    send(EventType::Text, "안");
    send(EventType::Compose, "녕");
    enter();
    CHECK(sent.size() == 3);
    send(EventType::Compose, "");
    send(EventType::Text, "녕");
    CHECK(sent.size() == 4 && sent.back() == "안녕");
    send(EventType::Text, "a");
    CHECK(sent.size() == 4);
    text.clear();

    send(EventType::Compose, "かな");
    enter();
    send(EventType::Compose, "");
    send(EventType::Text, "かな");
    CHECK(sent.size() == 4 && text == "かな");
    text.clear();

    send(EventType::Compose, "글");
    enter();
    send(EventType::KeyDown, "", Key::Left);
    send(EventType::Text, "글");
    CHECK(sent.size() == 4 && text == "글");
    CHECK(menu_runs == 0);

    send(EventType::KeyDown, "", Key::Tab);
    send(EventType::Text, "x");
    enter();
    CHECK(sent.size() == 4 && menu_runs == 1);
}

static void testFocus() {
    Fixture f;
    f.key(Key::Tab);
    f.type("1");
    f.key(Key::Tab);
    f.type("2");
    CHECK(f.name == "1" && f.other == "2");
    f.key(Key::Tab);
    f.key(Key::Tab);
    f.type("3");
    CHECK(f.name == "3");
    f.key(Key::Tab, false, true);
    f.key(Key::Tab, false, true);
    f.type("4");
    CHECK(f.other == "4");
    f.click(400, 180);
    f.type("5");
    CHECK(f.other == "4");
    f.click(100);
    f.click(40, 122);
    CHECK(f.clicks == 1);
    f.type("6");
    CHECK(f.name == "3");

    f.click(100);
    f.on = false;
    f.type("7");
    CHECK(f.name == "3");
    f.on = true;
    f.type("8");
    CHECK(f.name == "3");
    f.on = false;
    f.key(Key::Tab);
    f.type("9");
    CHECK(f.other == "9");
}

static void testShortcuts() {
    Fixture f("abc");
    f.click(200);
    f.key(Key::S, true);
    f.key(Key::F5);
    CHECK(f.saves == 2);
    f.key(Key::N);
    f.key(Key::Delete);
    CHECK(f.plain == 0);
    f.click(400, 180);
    f.key(Key::N);
    f.key(Key::Delete);
    CHECK(f.plain == 2);
    CHECK(f.name == "abc");
}

static void testMenuWhileFocused() {
    Fixture f("abc");
    f.click(200);
    f.click(20, 14);
    f.type("x");
    f.key(Key::Backspace);
    CHECK(f.name == "abc");
    f.key(Key::Escape);
    f.type("x");
    CHECK(f.name == "abcx");
}

static void testScrollAndClip() {
    Fixture f;
    f.click(100);
    for (int i = 0; i < 60; ++i) f.type("W");
    f.ui.paint();
    const DrawList& list = f.ui.drawList();
    bool clipped = false;
    for (const DrawItem& item : list.items())
        if (item.is_text && list.texts()[item.index].text == f.name) {
            clipped = item.clip >= 0;
            CHECK(list.texts()[item.index].x < 0);
        }
    CHECK(clipped);
    bool outside = false;
    for (int x = 209; x < 300; ++x)
        for (int y = 40; y < 64; ++y) outside = outside || f.renderer.pixel(x, y).r != 255;
    CHECK(!outside);
    CHECK(list.clips().size() == 2);
    f.key(Key::Home);
    f.ui.paint();
    bool at_start = false;
    for (const TextCommand& t : f.ui.drawList().texts()) at_start = at_start || (t.text == f.name && t.x == 16);
    CHECK(at_start);
}

static void testRedrawRules() {
    Fixture f("abc");
    f.click(200);
    CHECK(!f.ui.needsRedraw());
    f.key(Key::End);
    f.key(Key::Right);
    f.key(Key::N);
    f.compose("");
    f.type("");
    CHECK(!f.ui.needsRedraw());
    f.key(Key::Left);
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    f.name = "longer text";
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    f.name = "";
    f.key(Key::Backspace);
    f.type("k");
    CHECK(f.name == "k");
}

static void testWindowEvents() {
    Window window("w", 200, 100);
    Event e;
    while (window.pollEvent(e)) {
    }
    SDL_Event s{};
    s.type = SDL_EVENT_TEXT_EDITING;
    s.edit.text = "한";
    CHECK(SDL_PushEvent(&s));
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::Compose && e.text == "한");
    SDL_Event b{};
    b.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    b.button.button = SDL_BUTTON_LEFT;
    b.button.clicks = 2;
    CHECK(SDL_PushEvent(&b));
    CHECK(window.pollEvent(e));
    CHECK(e.clicks == 2);
    int count = 0;
    SDL_Window** all = SDL_GetWindows(&count);
    CHECK(count == 1);
    Renderer renderer(window);
    std::string value;
    Ui ui(window, renderer);
    ui.add(input("", value));
    ui.paint();
    CHECK(!SDL_TextInputActive(all[0]));
    Event tab;
    tab.type = EventType::KeyDown;
    tab.key = Key::Tab;
    ui.handle(tab);
    CHECK(SDL_TextInputActive(all[0]));
    SDL_free(all);
}

static void testClipNesting() {
    DrawList list;
    list.pushClip(0, 0, 100, 50);
    list.pushClip(80, 40, 100, 100);
    list.rect(0, 0, 1, 1, Color{});
    list.pushClip(300, 300, 10, 10);
    list.popClip();
    list.popClip();
    list.rect(0, 0, 1, 1, Color{});
    list.popClip();
    list.popClip();
    list.rect(0, 0, 1, 1, Color{});
    CHECK(list.items()[0].clip == 1 && list.items()[1].clip == 0 && list.items()[2].clip == -1);
    const ClipRect& c = list.clips()[1];
    CHECK(c.x == 80 && c.y == 40 && c.width == 20 && c.height == 10);
    CHECK(list.clips()[2].width == 0 && list.clips()[2].height == 0);
}

int main() {
    const char* custom = std::getenv("CX_GUI_TEST_FONT");
    font_path = custom ? custom : "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    Font probe;
    if (!probe.load(font_path)) return 77;
    testTyping();
    testUtf8();
    testSelection();
    testWords();
    testClipboard();
    testUndo();
    testCompose();
    testEnter();
    testFocus();
    testShortcuts();
    testMenuWhileFocused();
    testScrollAndClip();
    testRedrawRules();
    testWindowEvents();
    testClipNesting();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
