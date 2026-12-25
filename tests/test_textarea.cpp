#include <SDL3/SDL.h>

#include <cmath>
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
    Window window{"textarea", 480, 400};
    Renderer renderer{window};
    Font font;
    Ui ui{window, renderer};
    std::string memo;
    std::string other;
    int changes = 0;
    float x0 = 0;
    float y0 = 0;
    float step = 0;

    explicit Fixture(std::string start = "", int rows = 4, const std::string& css = "") : memo(std::move(start)) {
        CHECK(font.load(font_path));
        ui.setFont(font, 16);
        if (!css.empty()) CHECK(ui.setStyle(css));
        ui.add(column(textarea("Memo", memo, rows, [this] { ++changes; }), input("Other", other)));
        ui.paint();
        CHECK(!ui.drawList().texts().empty());
        x0 = ui.drawList().texts().front().x;
        y0 = ui.drawList().texts().front().y;
        step = font.lineHeight(16);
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
    float rowY(int row) const { return y0 + static_cast<float>(row) * step + step / 2; }
    float at(const std::string& before) const { return x0 + font.measure(before, 16); }
    void click(const std::string& before, int row, int count = 1, bool shift = false) {
        mouse(EventType::MouseDown, at(before), rowY(row), count, shift);
        mouse(EventType::MouseUp, at(before), rowY(row), count, shift);
        ui.paint();
    }
    void key(Key k, bool ctrl = false, bool shift = false) {
        Event e;
        e.type = EventType::KeyDown;
        e.key = k;
        e.ctrl = ctrl;
        e.shift = shift;
        ui.handle(e);
        ui.paint();
    }
    void type(const std::string& text) {
        Event e;
        e.type = EventType::Text;
        e.text = text;
        ui.handle(e);
        ui.paint();
    }
    void compose(const std::string& text) {
        Event e;
        e.type = EventType::Compose;
        e.text = text;
        ui.handle(e);
        ui.paint();
    }
    void wheel(float dy) {
        Event e;
        e.type = EventType::MouseWheel;
        e.x = x0 + 4;
        e.y = rowY(0);
        e.dy = dy;
        ui.handle(e);
        ui.paint();
    }
    std::vector<TextCommand> rows() {
        ui.paint();
        std::vector<TextCommand> out;
        for (const TextCommand& t : ui.drawList().texts())
            if (t.x == x0 && t.text != "Other" && t.text != other) out.push_back(t);
        return out;
    }
    bool shows(const std::string& text) {
        for (const TextCommand& t : rows())
            if (t.text == text) return true;
        return false;
    }
    float caretY() {
        ui.paint();
        float height = font.lineHeight(16) + 2;
        for (const RectCommand& r : ui.drawList().rects())
            if (std::abs(r.width - 1.5f) < 0.01f && std::abs(r.height - height) < 0.01f) return r.y;
        return -1;
    }
};

static void testTyping() {
    Fixture f;
    CHECK(f.shows("Memo"));
    f.click("", 0);
    f.type("a");
    f.type("b");
    f.key(Key::Enter);
    f.type("cd");
    CHECK(f.memo == "ab\ncd");
    CHECK(f.changes == 4);
    CHECK(f.shows("ab") && f.shows("cd"));
    f.key(Key::Home);
    f.key(Key::Backspace);
    CHECK(f.memo == "abcd");
    CHECK(f.changes == 5);
    f.key(Key::Left);
    f.key(Key::Left);
    f.key(Key::Left);
    f.key(Key::Left);
    f.key(Key::Left);
    f.key(Key::Backspace);
    CHECK(f.changes == 5);
    f.memo.clear();
    f.ui.paint();
    CHECK(f.shows("Memo"));
    CHECK(f.changes == 5);
    f.type("x\r\ny\tz\x01");
    CHECK(f.memo == "x\ny    z");
    f.key(Key::Z, true);
    CHECK(f.memo.empty());
    f.key(Key::Y, true);
    CHECK(f.memo == "x\ny    z");
}

static void testVertical() {
    Fixture f("abcdef\nab\nabcdef");
    f.click("abcd", 0);
    f.key(Key::Down);
    f.key(Key::Down);
    f.type("X");
    CHECK(f.memo == "abcdef\nab\nabcdXef");
    f.key(Key::Up);
    f.type("Y");
    CHECK(f.memo == "abcdef\nabY\nabcdXef");
    f.key(Key::Up);
    f.key(Key::Up);
    f.type("S");
    CHECK(f.memo == "Sabcdef\nabY\nabcdXef");
    f.key(Key::Down);
    f.key(Key::Down);
    f.key(Key::Down);
    f.type("E");
    CHECK(f.memo == "Sabcdef\nabY\nabcdXefE");
    f.memo = "abcdef\nabcdef";
    f.ui.paint();
    f.click("ab", 0);
    f.key(Key::Down, false, true);
    f.key(Key::X, true);
    CHECK(f.memo == "abcdef");
    CHECK(f.window.clipboard() == "cdef\nab");
    f.key(Key::Z, true);
    CHECK(f.memo == "abcdef\nabcdef");
}

static void testHomeEnd() {
    Fixture f("one\ntwo\nthree");
    f.click("t", 1);
    f.key(Key::Home);
    f.type("[");
    f.key(Key::End);
    f.type("]");
    CHECK(f.memo == "one\n[two]\nthree");
    f.key(Key::End, true);
    f.type("!");
    f.key(Key::Home, true);
    f.type("^");
    CHECK(f.memo == "^one\n[two]\nthree!");
    f.key(Key::End, false, true);
    f.key(Key::Delete);
    CHECK(f.memo == "^\n[two]\nthree!");
}

static void testSelection() {
    Fixture f("hello world\nsecond line");
    f.click("hello wo", 0, 2);
    f.type("there");
    CHECK(f.memo == "hello there\nsecond line");
    f.click("sec", 1, 3);
    f.type("x");
    CHECK(f.memo == "hello there\nx");
    f.key(Key::A, true);
    f.key(Key::C, true);
    CHECK(f.window.clipboard() == "hello there\nx");
    f.window.setClipboard("p\r\nq");
    f.key(Key::V, true);
    CHECK(f.memo == "p\nq");
    f.memo = "abc\ndef";
    f.ui.paint();
    f.mouse(EventType::MouseDown, f.at("a"), f.rowY(0));
    f.mouse(EventType::MouseMove, f.at("de"), f.rowY(1));
    f.mouse(EventType::MouseUp, f.at("de"), f.rowY(1));
    f.ui.paint();
    f.key(Key::C, true);
    CHECK(f.window.clipboard() == "bc\nde");
    f.key(Key::Right, true);
    f.key(Key::Left, true, true);
    f.key(Key::C, true);
    CHECK(f.window.clipboard() == "def");
}

static void testWrap() {
    std::string text = "aaaa bbbb cccc dddd eeee ffff";
    Fixture f(text, 4, "textarea { width: 120px; }");
    std::vector<TextCommand> lines = f.rows();
    CHECK(lines.size() > 1);
    std::string joined;
    for (const TextCommand& t : lines) {
        joined += t.text;
        std::string shown = t.text;
        while (!shown.empty() && shown.back() == ' ') shown.pop_back();
        CHECK(f.font.measure(shown, 16) <= 102.5f);
    }
    CHECK(joined == text);
    std::string first = lines[0].text;
    f.click("a", 0);
    f.key(Key::End);
    CHECK(std::abs(f.caretY() - (f.y0 - 1)) < 0.01f);
    f.type("X");
    CHECK(f.memo.substr(0, first.size() + 1) == first + "X");
    f.memo = text;
    f.ui.paint();
    f.click("a", 0);
    f.key(Key::Down);
    CHECK(std::abs(f.caretY() - (f.y0 + f.step - 1)) < 0.01f);
    f.mouse(EventType::MouseDown, f.x0 + 110, f.rowY(0));
    f.mouse(EventType::MouseUp, f.x0 + 110, f.rowY(0));
    CHECK(std::abs(f.caretY() - (f.y0 - 1)) < 0.01f);

    std::string word = "abcdefghijklmnopqrstuvwxyz0123456789";
    Fixture g(word, 4, "textarea { width: 120px; }");
    std::vector<TextCommand> pieces = g.rows();
    CHECK(pieces.size() > 1);
    joined.clear();
    for (const TextCommand& t : pieces) {
        joined += t.text;
        CHECK(g.font.measure(t.text, 16) <= 102.5f);
    }
    CHECK(joined == word);

    Fixture h("가나다라마바사아자차카타파하 가나다라마바사", 4, "textarea { width: 120px; }");
    joined.clear();
    for (const TextCommand& t : h.rows()) joined += t.text;
    CHECK(joined == h.memo);
}

static void testScroll() {
    std::string text;
    for (int i = 0; i < 10; ++i) text += (i ? "\nl" : "l") + std::to_string(i);
    Fixture f(text, 3);
    CHECK(f.shows("l0") && f.shows("l2"));
    f.click("l", 0);
    f.key(Key::End, true);
    CHECK(f.shows("l9"));
    CHECK(!f.shows("l0"));
    CHECK(!f.ui.needsRedraw());
    f.wheel(10);
    CHECK(f.shows("l0"));
    CHECK(!f.shows("l9"));
    f.wheel(10);
    f.type("Z");
    CHECK(f.memo.substr(f.memo.size() - 3) == "l9Z");
    CHECK(f.shows("l9Z"));
    f.key(Key::PageUp);
    f.key(Key::PageUp);
    f.key(Key::PageUp);
    f.key(Key::PageUp);
    f.type("T");
    CHECK(f.memo.substr(0, 3) == "Tl0");
    CHECK(f.shows("Tl0"));
}

static void testFocusAndTab() {
    Fixture f("text");
    f.key(Key::Tab);
    f.type("1");
    CHECK(f.memo == "1");
    f.key(Key::Tab);
    f.type("2");
    CHECK(f.memo == "1");
    CHECK(f.other == "2");
    f.key(Key::Tab, false, true);
    f.type("3");
    CHECK(f.memo == "3");
}

static void testCompose() {
    Fixture f;
    f.click("", 0);
    f.compose("한");
    CHECK(f.shows("한"));
    CHECK(f.memo.empty());
    f.key(Key::Enter);
    f.type("한");
    CHECK(f.memo == "한\n");
    f.compose("か");
    f.key(Key::Enter);
    f.type("か");
    CHECK(f.memo == "한\nか");
    f.compose("글");
    f.click("", 0);
    CHECK(f.memo == "한\nか글");
}

static void testStyle() {
    Fixture f("", 8, "textarea:placeholder { color: #ff0000; } input:placeholder { color: #00ff00; } textarea { height: 200px; }");
    bool red = false;
    bool green = false;
    bool tall = false;
    for (const TextCommand& t : f.ui.drawList().texts()) {
        if (t.text == "Memo") red = t.color.r == 255 && t.color.g == 0;
        if (t.text == "Other") green = t.color.g == 255 && t.color.r == 0;
    }
    for (const RectCommand& r : f.ui.drawList().rects()) tall = tall || r.height == 200;
    CHECK(red);
    CHECK(green);
    CHECK(tall);
    f.memo = "Memo";
    f.ui.paint();
    for (const TextCommand& t : f.ui.drawList().texts())
        if (t.text == "Memo") CHECK(t.color.r != 255 || t.color.g != 0);

    Fixture g("", 8);
    float expected = std::ceil(g.font.lineHeight(16) * 8) + 12;
    bool found = false;
    for (const RectCommand& r : g.ui.drawList().rects()) found = found || std::abs(r.height - expected) < 0.01f;
    CHECK(found);
}

int main() {
    const char* custom = std::getenv("CX_GUI_TEST_FONT");
    font_path = custom ? custom : "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    Font probe;
    if (!probe.load(font_path)) return 77;
    testTyping();
    testVertical();
    testHomeEnd();
    testSelection();
    testWrap();
    testScroll();
    testFocusAndTab();
    testCompose();
    testStyle();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
