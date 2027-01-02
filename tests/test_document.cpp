#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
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
    Window window{"document", 640, 480};
    Renderer renderer{window};
    Font font;
    Ui ui{window, renderer};

    Fixture() {
        CHECK(font.load(font_path));
        ui.setFont(font, 16);
    }
    void show(NodePtr node) {
        ui.add(std::move(node));
        UiAccess::paint(ui);
    }
    void mouse(EventType type, float x, float y) {
        Event e;
        e.type = type;
        e.x = x;
        e.y = y;
        e.clicks = 1;
        e.button = MouseButton::Left;
        UiAccess::handle(ui, e);
    }
    void click(float x, float y) {
        mouse(EventType::MouseDown, x, y);
        mouse(EventType::MouseUp, x, y);
        UiAccess::paint(ui);
    }
    void key(Key k, bool ctrl = false, bool shift = false) {
        Event e;
        e.type = EventType::KeyDown;
        e.key = k;
        e.ctrl = ctrl;
        e.shift = shift;
        UiAccess::handle(ui, e);
        UiAccess::paint(ui);
    }
    void type(const std::string& text) {
        Event e;
        e.type = EventType::Text;
        e.text = text;
        UiAccess::handle(ui, e);
        UiAccess::paint(ui);
    }
};

static void testDocumentAlone() {
    Document doc;
    CHECK(doc.text().empty());
    CHECK(doc.lineCount() == 1);
    CHECK(doc.line(0).empty());
    CHECK(doc.version() == 0);
    int calls = 0;
    doc.onChange([&] { ++calls; });
    doc.setText("int a;\r\nint b;\n\nend");
    CHECK(doc.text() == "int a;\nint b;\n\nend");
    CHECK(doc.version() == 1);
    CHECK(calls == 1);
    CHECK(doc.lineCount() == 4);
    CHECK(doc.line(0) == "int a;");
    CHECK(doc.line(1) == "int b;");
    CHECK(doc.line(2).empty());
    CHECK(doc.line(3) == "end");
    CHECK(doc.line(4).empty());
    CHECK(doc.line(-1).empty());
    doc.setText("int a;\nint b;\n\nend");
    CHECK(doc.version() == 1);
    CHECK(calls == 1);
    doc.setText("x\n");
    CHECK(doc.lineCount() == 2);
    CHECK(doc.line(1).empty());
    int second = 0;
    doc.onChange([&] { ++second; });
    doc.setText("y");
    CHECK(calls == 2);
    CHECK(second == 1);
}

static void testMove() {
    std::vector<Document> docs;
    docs.emplace_back();
    docs.back().setText("first");
    docs.emplace_back();
    docs.back().setText("second");
    docs.emplace_back();
    CHECK(docs[0].text() == "first");
    CHECK(docs[1].text() == "second");
    Document moved = std::move(docs[0]);
    CHECK(moved.text() == "first");
    CHECK(docs[0].text().empty());
    docs[0].setText("again");
    CHECK(docs[0].text() == "again");
    CHECK(moved.text() == "first");
}

static void testEditorTyping() {
    Fixture f;
    Document doc;
    doc.setText("ab");
    int doc_calls = 0;
    int ui_calls = 0;
    doc.onChange([&] { ++doc_calls; });
    f.show(column({}, editor({"code", nullptr}, doc)));
    f.ui.onChange("code", [&](Ui&) { ++ui_calls; });
    f.ui.setFocus("code");
    UiAccess::paint(f.ui);
    f.key(Key::End, true);
    f.type("c");
    CHECK(doc.text() == "abc");
    CHECK(doc.version() == 2);
    CHECK(doc_calls == 1);
    CHECK(ui_calls == 1);
    f.key(Key::Enter);
    f.type("d");
    CHECK(doc.text() == "abc\nd");
    CHECK(doc.lineCount() == 2);
    CHECK(doc.line(1) == "d");
    CHECK(doc.version() == 4);
    f.key(Key::Z, true);
    CHECK(doc.text() != "abc\nd");
    int before = doc.version();
    doc.setText("new text");
    CHECK(doc.version() == before + 1);
    UiAccess::paint(f.ui);
    f.type("!");
    CHECK(doc.text().back() == '!');
    f.key(Key::Z, true);
    CHECK(doc.text() == "new text");
    f.key(Key::Z, true);
    CHECK(doc.text() != "new text");
    f.key(Key::Y, true);
    CHECK(doc.text() == "new text");
}

static void testTwoEditors() {
    Fixture f;
    Document doc;
    doc.setText("hello\nworld");
    f.show(row({}, editor({"left", nullptr}, doc), editor({"right", nullptr}, doc)));
    f.ui.setFocus("right");
    UiAccess::paint(f.ui);
    f.key(Key::End, true);
    f.ui.setFocus("left");
    UiAccess::paint(f.ui);
    f.key(Key::Home, true);
    f.type("// ");
    CHECK(doc.text() == "// hello\nworld");
    f.ui.setFocus("right");
    UiAccess::paint(f.ui);
    f.type("!");
    CHECK(doc.text() == "// hello\nworld!");
    f.key(Key::Z, true);
    CHECK(doc.text() == "// hello\nworld");
    f.key(Key::Z, true);
    CHECK(doc.text() == "hello\nworld");
    f.ui.setFocus("left");
    UiAccess::paint(f.ui);
    f.key(Key::Y, true);
    CHECK(doc.text() == "// hello\nworld");
    doc.setText("a\nb");
    UiAccess::paint(f.ui);
    f.type("x");
    f.ui.setFocus("right");
    UiAccess::paint(f.ui);
    f.type("y");
    CHECK(doc.text().size() == 5);
    CHECK(doc.text().find('x') != std::string::npos);
    CHECK(doc.text().find('y') != std::string::npos);
    f.key(Key::Z, true);
    f.key(Key::Z, true);
    CHECK(doc.text() == "a\nb");
}

static void testCursorShift() {
    Fixture f;
    Document doc;
    doc.setText("one\ntwo");
    f.show(row({}, editor({"left", nullptr}, doc), editor({"right", nullptr}, doc)));
    f.ui.setFocus("right");
    UiAccess::paint(f.ui);
    f.key(Key::End, true);
    f.ui.setFocus("left");
    UiAccess::paint(f.ui);
    f.key(Key::Home, true);
    f.type("zero\n");
    f.ui.setFocus("right");
    UiAccess::paint(f.ui);
    f.type("!");
    CHECK(doc.text() == "zero\none\ntwo!");
    f.ui.setFocus("left");
    UiAccess::paint(f.ui);
    f.key(Key::Home, true);
    f.type("가");
    f.ui.setFocus("right");
    UiAccess::paint(f.ui);
    f.type("?");
    CHECK(doc.text() == "가zero\none\ntwo!?");
}

static void testDocumentOutlivesNothing() {
    Fixture f;
    auto doc = std::make_unique<Document>();
    doc->setText("kept");
    f.show(column({}, editor({"code", nullptr}, *doc)));
    doc.reset();
    f.ui.setFocus("code");
    UiAccess::paint(f.ui);
    f.type("x");
    UiAccess::paint(f.ui);
}

static void testStyle() {
    Fixture f;
    Document doc;
    CHECK(f.ui.setStyle("editor { background: #101010; } editor::caret { width: 3px; }"));
    f.show(column({}, editor({"code", "main"}, doc)));
    CHECK(f.ui.getError().empty());
}


static bool same(Color c, int r, int g, int b) { return c.r == r && c.g == g && c.b == b; }

static const TextCommand* textOf(Fixture& f, const std::string& text) {
    for (const TextCommand& t : UiAccess::drawList(f.ui).texts())
        if (t.text == text) return &t;
    return nullptr;
}

static int rectsOf(Fixture& f, int r, int g, int b, float* y = nullptr) {
    int n = 0;
    for (const RectCommand& c : UiAccess::drawList(f.ui).rects())
        if (same(c.color, r, g, b) && !c.is_shadow) {
            ++n;
            if (y) *y = c.y;
        }
    return n;
}

static void testLineNumbers() {
    Fixture f;
    Document doc;
    doc.setText("a\nb\nc");
    f.show(column({}, editor({"code", nullptr}, doc)));
    const TextCommand* one = textOf(f, "1");
    const TextCommand* three = textOf(f, "3");
    const TextCommand* a = textOf(f, "a");
    CHECK(one && three && a);
    if (one && a) {
        CHECK(same(one->color, 0x9c, 0xa3, 0xaf));
        CHECK(a->x > one->x);
    }
    float with = a ? a->x : 0;
    CHECK(f.ui.setStyle("editor::line-number { display: none; }"));
    UiAccess::paint(f.ui);
    CHECK(!textOf(f, "1"));
    a = textOf(f, "a");
    CHECK(a && a->x < with);
    CHECK(f.ui.setStyle("editor::line-number { color: #ff0000; padding: 0 30px 0 0; }"));
    UiAccess::paint(f.ui);
    one = textOf(f, "1");
    a = textOf(f, "a");
    CHECK(one && same(one->color, 255, 0, 0));
    if (one && a) CHECK(a->x - one->x > 30);
    doc.setText("1\n2\n3\n4\n5\n6\n7\n8\n9\n10");
    f.ui.setFocus("code");
    UiAccess::paint(f.ui);
    f.key(Key::Home, true);
    CHECK(textOf(f, "10") == nullptr);
    f.key(Key::End, true);
    CHECK(textOf(f, "10") != nullptr);
}

static void testCurrentLine() {
    Fixture f;
    Document doc;
    doc.setText("one\ntwo\nthree");
    f.show(column({}, editor({"code", nullptr}, doc)));
    f.ui.setFocus("code");
    UiAccess::paint(f.ui);
    f.key(Key::Home, true);
    float first = 0;
    CHECK(rectsOf(f, 0xf3, 0xf4, 0xf6, &first) == 1);
    f.key(Key::Down);
    float second = 0;
    CHECK(rectsOf(f, 0xf3, 0xf4, 0xf6, &second) == 1);
    CHECK(second > first);
    CHECK(f.ui.setStyle("editor::current-line { background: #00ff00; }"));
    UiAccess::paint(f.ui);
    CHECK(rectsOf(f, 0, 255, 0) == 1);
    CHECK(f.ui.setStyle("editor::current-line { display: none; }"));
    UiAccess::paint(f.ui);
    CHECK(rectsOf(f, 0xf3, 0xf4, 0xf6) == 0);
}

static void testBrackets() {
    Fixture f;
    Document doc;
    doc.setText("f(a[b]c)\n{x}\nzz");
    f.show(column({}, editor({"code", nullptr}, doc)));
    f.ui.setFocus("code");
    UiAccess::paint(f.ui);
    f.key(Key::Home, true);
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 0);
    f.key(Key::Right);
    f.key(Key::Right);
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 2);
    f.key(Key::Right);
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 2);
    f.key(Key::End);
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 2);
    f.key(Key::Down);
    f.key(Key::Home);
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 2);
    f.type("(");
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 0);
    f.key(Key::Down);
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 0);
    CHECK(f.ui.setStyle("editor::bracket { display: none; }"));
    f.key(Key::End);
    CHECK(rectsOf(f, 0xdb, 0xe3, 0xf5) == 0);
}

static void testTabAndIndent() {
    Fixture f;
    Document doc;
    doc.setText("    int a;");
    f.show(column({}, editor({"code", nullptr}, doc)));
    f.ui.setFocus("code");
    UiAccess::paint(f.ui);
    f.key(Key::End, true);
    f.key(Key::Enter);
    f.type("b");
    CHECK(doc.text() == "    int a;\n    b");
    f.key(Key::Home);
    f.key(Key::Enter);
    CHECK(doc.text() == "    int a;\n\n    b");
    f.key(Key::Home, true);
    f.key(Key::Tab);
    CHECK(doc.text() == "        int a;\n\n    b");
    f.key(Key::Right);
    f.key(Key::Tab);
    CHECK(doc.line(0) == "           int a;");
    CHECK(f.ui.setStyle("editor { tab-size: 2; }"));
    UiAccess::paint(f.ui);
    doc.setText("x");
    UiAccess::paint(f.ui);
    f.key(Key::End, true);
    f.key(Key::Tab);
    CHECK(doc.text() == "x ");
    f.key(Key::Tab);
    CHECK(doc.text() == "x   ");
    f.key(Key::Z, true);
    f.key(Key::Z, true);
    CHECK(doc.text() == "x");
    CHECK(!f.ui.setStyle("editor { tab-size: 0; }"));
    CHECK(!f.ui.setStyle("editor { tab-size: 2px; }"));
}

static void testColors() {
    Fixture f;
    Document doc;
    doc.setText("int a;\nreturn a;");
    doc.setColors(0, {{0, 3, "keyword"}, {4, 5, "name"}});
    doc.setColors(1, {{0, 6, "keyword"}});
    doc.setColors(5, {{0, 1, "keyword"}});
    CHECK(f.ui.setStyle("editor::token.keyword { color: #c678dd; } editor::token.name { color: #61afef; }"));
    f.show(row({}, editor({"left", nullptr}, doc), editor({"right", nullptr}, doc)));
    int keywords = 0;
    int names = 0;
    for (const TextCommand& t : UiAccess::drawList(f.ui).texts()) {
        if (t.text == "int" && same(t.color, 0xc6, 0x78, 0xdd)) ++keywords;
        if (t.text == "return" && same(t.color, 0xc6, 0x78, 0xdd)) ++keywords;
        if (t.text == "a" && same(t.color, 0x61, 0xaf, 0xef)) ++names;
    }
    CHECK(keywords == 4);
    CHECK(names == 2);
    f.ui.setFocus("left");
    UiAccess::paint(f.ui);
    f.key(Key::Home, true);
    f.type("// top\n");
    keywords = 0;
    for (const TextCommand& t : UiAccess::drawList(f.ui).texts())
        if ((t.text == "int" || t.text == "return") && same(t.color, 0xc6, 0x78, 0xdd)) ++keywords;
    CHECK(keywords == 4);
    f.key(Key::Down);
    f.key(Key::End);
    f.type(" b");
    keywords = 0;
    for (const TextCommand& t : UiAccess::drawList(f.ui).texts()) {
        if (t.text == "int" && same(t.color, 0xc6, 0x78, 0xdd)) ++keywords;
        if (t.text == "return" && same(t.color, 0xc6, 0x78, 0xdd)) ++keywords;
    }
    CHECK(keywords == 2);
    doc.onChange([&] { doc.setColors(1, {{0, 3, "keyword"}}); });
    f.type("c");
    keywords = 0;
    for (const TextCommand& t : UiAccess::drawList(f.ui).texts())
        if (t.text == "int" && same(t.color, 0xc6, 0x78, 0xdd)) ++keywords;
    CHECK(keywords == 2);
    doc.onChange(nullptr);
    doc.setColors(2, {{0, 6, "unknown"}, {2, 100, "keyword"}});
    UiAccess::paint(f.ui);
    const TextCommand* plain = textOf(f, "return");
    const TextCommand* rest = textOf(f, " a; bc");
    CHECK(plain && !same(plain->color, 0xc6, 0x78, 0xdd));
    CHECK(rest && same(rest->color, 0xc6, 0x78, 0xdd));
    doc.setText("가나다");
    doc.setColors(0, {{1, 4, "keyword"}});
    UiAccess::paint(f.ui);
    const TextCommand* mid = textOf(f, "나");
    CHECK(mid && same(mid->color, 0xc6, 0x78, 0xdd));
    CHECK(f.ui.setStyle("editor::token.keyword:hover { color: red; }"));
    CHECK(!f.ui.setStyle("textarea::token.keyword { color: red; }"));
}

static void testEditorHandle() {
    Fixture f;
    Document doc;
    doc.setText("alpha beta\nalpha");
    f.show(row({}, editor({"left", nullptr}, doc), editor({"right", nullptr}, doc), textarea({"notes", nullptr}, "", "")));
    Editor left = f.ui.findEditor("left");
    Editor right = f.ui.findEditor("right");
    CHECK(left);
    CHECK(right);
    CHECK(!f.ui.findEditor("notes"));
    CHECK(!f.ui.findEditor("missing"));
    CHECK(!Editor());
    CHECK(left.goToLine(2));
    CHECK(left.getCursorLine() == 2);
    CHECK(left.getCursorColumn() == 1);
    CHECK(!left.goToLine(9));
    CHECK(left.find("beta", FindOptions{}));
    CHECK(left.getSelection() == "beta");
    CHECK(left.getCursorLine() == 1);
    CHECK(left.getCursorColumn() == 11);
    left.replace("gamma");
    CHECK(doc.text() == "alpha gamma\nalpha");
    UiAccess::paint(f.ui);
    CHECK(left.canUndo());
    CHECK(right.canUndo());
    CHECK(!left.canRedo());
    left.undo();
    CHECK(doc.text() == "alpha beta\nalpha");
    UiAccess::paint(f.ui);
    CHECK(right.canRedo());
    right.redo();
    CHECK(doc.text() == "alpha gamma\nalpha");
    UiAccess::paint(f.ui);
    CHECK(right.replaceAll("alpha", "x", FindOptions{}) == 2);
    CHECK(doc.text() == "x gamma\nx");
    UiAccess::paint(f.ui);
    left.selectAll();
    CHECK(left.getSelection() == "x gamma\nx");
    Editor none;
    none.undo();
    none.replace("z");
    CHECK(!none.find("x", FindOptions{}));
    CHECK(none.getCursorLine() == 0);
    CHECK(doc.text() == "x gamma\nx");
}

static void testSaved() {
    Fixture f;
    Document doc;
    CHECK(!doc.getModified());
    doc.setText("saved");
    CHECK(doc.getModified());
    doc.setSaved();
    CHECK(!doc.getModified());
    f.show(row({}, editor({"left", nullptr}, doc), editor({"right", nullptr}, doc)));
    f.ui.setFocus("left");
    UiAccess::paint(f.ui);
    f.key(Key::End, true);
    f.type("!");
    CHECK(doc.text() == "saved!");
    CHECK(doc.getModified());
    f.key(Key::Z, true);
    CHECK(doc.text() == "saved");
    CHECK(!doc.getModified());
    f.ui.setFocus("right");
    UiAccess::paint(f.ui);
    f.type("?");
    CHECK(doc.getModified());
    doc.setSaved();
    CHECK(!doc.getModified());
    f.ui.findEditor("left").undo();
    CHECK(doc.text() == "saved");
    CHECK(doc.getModified());
    f.ui.findEditor("left").redo();
    CHECK(!doc.getModified());
}

int main() {
    const char* custom = std::getenv("CX_GUI_TEST_FONT");
    font_path = custom ? custom : "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    Font probe;
    if (!probe.load(font_path)) return 77;
    testDocumentAlone();
    testMove();
    testEditorTyping();
    testTwoEditors();
    testCursorShift();
    testDocumentOutlivesNothing();
    testStyle();
    testLineNumbers();
    testCurrentLine();
    testBrackets();
    testTabAndIndent();
    testColors();
    testEditorHandle();
    testSaved();
    if (failed) std::printf("%d checks failed\n", failed);
    return failed ? 1 : 0;
}
