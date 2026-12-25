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
#define RECT(n, X, Y, W, H) checkRect(__LINE__, #n, (n)->rect, X, Y, W, H)

using namespace cx::gui;
using namespace cx::gui::detail;

static void checkRect(int line, const char* what, const Rect& r, float x, float y, float w, float h) {
    if (std::abs(r.x - x) <= 0.6f && std::abs(r.y - y) <= 0.6f && std::abs(r.width - w) <= 0.6f && std::abs(r.height - h) <= 0.6f) return;
    std::printf("FAILED line %d: %s = %g %g %g %g, want %g %g %g %g\n", line, what, double(r.x), double(r.y), double(r.width), double(r.height), double(x), double(y), double(w), double(h));
    ++failed;
}

struct Page {
    Window window;
    Renderer renderer{window};
    Ui ui{window, renderer};
    Node* root = nullptr;

    Page(NodePtr node, const std::string& css, int w = 600, int h = 400) : window("css", w, h) {
        root = node.get();
        ui.add(std::move(node));
        if (!ui.setStyle(css)) {
            std::printf("FAILED style: %s\n", ui.styleError().c_str());
            ++failed;
        }
        ui.paint();
    }
    Node* at(std::size_t i) const { return root->children[i].get(); }
};

static NodePtr b(const char* names = "") { return style(names, button("b", nullptr)); }

static void testGrowAndFill() {
    Page p(row(style("side", column(b())), style("main", column(b()))),
           "window { padding: 0; gap: 0 } row { flex-grow: 1; gap: 0 } .side { width: 200px } .main { flex-grow: 1; align-items: center; justify-content: center }");
    RECT(p.root, 0, 0, 600, 400);
    RECT(p.at(0), 0, 0, 200, 400);
    RECT(p.at(1), 200, 0, 400, 400);
    RECT(p.at(1)->children[0], 320, 186, 160, 28);
}

static void testJustify() {
    auto run = [](const char* value, float x1, float x2) {
        Page p(row(b(), b()), std::string("window{padding:0} row{justify-content:") + value + "}");
        RECT(p.at(0), x1, 0, 160, 28);
        RECT(p.at(1), x2, 0, 160, 28);
    };
    run("start", 0, 168);
    run("center", 136, 304);
    run("flex-end", 272, 440);
    run("space-between", 0, 440);
    run("space-around", 68, 372);
    run("space-evenly", 90.67f, 349.33f);
}

static void testAlign() {
    Page p(row(b("a"), b("c"), b("d"), b("e")), "window{padding:0} row{height:100px} .c{align-self:center} .d{align-self:end} .e{align-self:stretch}", 700);
    RECT(p.at(0), 0, 0, 160, 28);
    RECT(p.at(1), 168, 36, 160, 28);
    RECT(p.at(2), 336, 72, 160, 28);
    RECT(p.at(3), 504, 0, 160, 100);
}

static void testGrowShares() {
    Page p(row(b("a"), b("c")), "window{padding:0} row{gap:0} .a{flex:1} .c{flex:2}");
    RECT(p.at(0), 0, 0, 200, 28);
    RECT(p.at(1), 200, 0, 400, 28);
    Page q(row(b("a"), b("c")), "window{padding:0} row{gap:0} .a{flex:1; max-width:100px} .c{flex:1}");
    RECT(q.at(0), 0, 0, 100, 28);
    RECT(q.at(1), 100, 0, 500, 28);
    Page r(row(b("a"), b("c")), "window{padding:0} row{gap:0} .a{flex-grow:0.5}");
    RECT(r.at(0), 0, 0, 300, 28);
    Page s(row(b("a"), b("c")), "window{padding:0} row{gap:0} .a{flex:1} .c{flex:9}");
    RECT(s.at(0), 0, 0, 160, 28);
    RECT(s.at(1), 160, 0, 440, 28);
}

static void testShrink() {
    Page p(row(b("a"), b("c")), "window{padding:0} row{gap:0} button{width:400px}");
    RECT(p.at(0), 0, 0, 300, 28);
    RECT(p.at(1), 300, 0, 300, 28);
    Page q(row(b("a"), b("c")), "window{padding:0} row{gap:0} button{width:400px} .a{flex-shrink:0}");
    RECT(q.at(0), 0, 0, 400, 28);
    RECT(q.at(1), 400, 0, 200, 28);
    Page r(row(b(), b()), "window{padding:0} row{gap:0}", 200);
    RECT(r.at(1), 160, 0, 160, 28);
}

static void testWrap() {
    Page p(column(row(b(), b(), b()), b("after")), "window{padding:0} row{flex-wrap:wrap; gap:4px 10px}", 340);
    Node* r = p.at(0);
    RECT(r, 0, 0, 340, 60);
    RECT(r->children[1], 170, 0, 160, 28);
    RECT(r->children[2], 0, 32, 160, 28);
    RECT(p.at(1), 0, 68, 160, 28);
}

static void testCenteredRowWraps() {
    Page p(column(row(b(), b(), b())), "window{padding:0} column{align-items:center} row{flex-wrap:wrap}", 340);
    RECT(p.at(0), 0, 0, 340, 64);
    RECT(p.at(0)->children[2], 0, 36, 160, 28);
    Page q(column(row(b(), b())), "window{padding:0} column{align-items:center}", 400);
    RECT(q.at(0), 36, 0, 328, 28);
}

static void testMarginPadding() {
    Page p(column(b("a"), b("c")), "window{padding:10px 20px} column{padding:5px 6px 7px 8px; gap:0} .a{margin:1px 2px 3px 4px} .c{margin-top:-2px}");
    RECT(p.root, 20, 10, 560, 70);
    RECT(p.at(0), 32, 16, 160, 28);
    RECT(p.at(1), 28, 45, 160, 28);
    Page q(row(b("a"), b("c")), "window{padding:0} .c{margin-left:auto}");
    RECT(q.at(1), 440, 0, 160, 28);
    Page r(column(b("a")), "window{padding:0} .a{margin:0 auto}");
    RECT(r.at(0), 220, 0, 160, 28);
}

static void testSizes() {
    Page p(column(b("a"), b("c"), b("d")), "window{padding:0} .a{width:50%; height:2em} .c{width:100%; max-width:300px} .d{min-width:250px; min-height:50px}");
    RECT(p.at(0), 0, 0, 300, 32);
    RECT(p.at(1), 0, 40, 300, 28);
    RECT(p.at(2), 0, 76, 250, 50);
    Page q(column(style("box", column(b("half")))), "window{padding:0} .box{height:100px} .half{height:50%}");
    RECT(q.at(0)->children[0], 0, 0, 160, 50);
}

static void testAbsolute() {
    Page p(style("box", column(b("a"), b("tr"), b("fill"), b("c"))),
           ".box{height:200px; width:300px} window{padding:0} .tr{position:absolute; top:5px; right:10px} .fill{position:absolute; inset:20px} .c{position:absolute; bottom:0; left:50%}");
    RECT(p.root, 0, 0, 300, 200);
    RECT(p.at(0), 0, 0, 160, 28);
    RECT(p.at(1), 130, 5, 160, 28);
    RECT(p.at(2), 20, 20, 260, 160);
    RECT(p.at(3), 150, 172, 160, 28);
}

static void testAbsoluteClicksOnTop() {
    Window window("css", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int top = 0, under = 0;
    ui.add(column(style("over", button("o", [&] { ++top; })), button("u", [&] { ++under; })));
    ui.setStyle("window{padding:0} .over{position:absolute; top:0; left:0}");
    ui.paint();
    Event e;
    e.type = EventType::MouseDown;
    e.button = MouseButton::Left;
    e.x = e.y = 10;
    ui.handle(e);
    e.type = EventType::MouseUp;
    ui.handle(e);
    CHECK(top == 1 && under == 0);
    CHECK(ui.drawList().rects().size() == 4);
}

static void testDisplayNone() {
    Window window("css", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    std::string a, c;
    int n = 1;
    bool on = true;
    ui.add(column(style("gone", input("a", a)), input("c", c), style("gone", label(n)), enabled(on, style("auto", button("x", nullptr)))));
    ui.setStyle(".gone{display:none} .auto:disabled{display:none}");
    ui.paint();
    CHECK(ui.drawList().rects().size() == 4);
    n = 2;
    CHECK(!ui.needsRedraw());
    Event e;
    e.type = EventType::KeyDown;
    e.key = Key::Tab;
    ui.handle(e);
    e.type = EventType::Text;
    e.text = "k";
    ui.handle(e);
    CHECK(a.empty() && c == "k");
    ui.paint();
    std::size_t before = ui.drawList().rects().size();
    on = false;
    CHECK(ui.needsRedraw());
    ui.paint();
    CHECK(!ui.needsRedraw());
    CHECK(ui.drawList().rects().size() == before - 2);
    on = true;
    CHECK(ui.needsRedraw());
    ui.paint();
    CHECK(ui.drawList().rects().size() == before);
}

static void testDirection() {
    Page p(row(b("a"), b("c")), "window{padding:0} row{flex-direction:column}");
    RECT(p.at(1), 0, 36, 160, 28);
    Page q(row(b("a"), b("c")), "window{padding:0} row{flex-direction:row-reverse}");
    RECT(q.at(0), 440, 0, 160, 28);
    RECT(q.at(1), 272, 0, 160, 28);
}

static void testSelectors() {
    const char* css =
        "window{padding:0; gap:0} button{width:10px; min-width:0} .a{width:20px} button.a.x{width:30px} #id{width:40px} button{width:50px}"
        "row > button{height:11px} scroll button{height:22px} column row button:first-child{height:33px}"
        ".imp{width:60px !important} #id.imp{width:70px} *{flex-shrink:0} label, .last:last-child{height:44px}";
    Page p(column(row(b("a"), b("a x"), b("#id a"), b("#id imp"), b("last")), scroll(200, column(b())), label("t")), css);
    Node* r = p.at(0);
    RECT(r->children[0], 0, 0, 20, 33);
    CHECK(r->children[1]->rect.width == 30 && r->children[1]->rect.height == 11);
    CHECK(r->children[2]->rect.width == 40);
    CHECK(r->children[3]->rect.width == 60);
    CHECK(r->children[4]->rect.width == 50 && r->children[4]->rect.height == 44);
    CHECK(p.at(1)->children[0]->children[0]->rect.height == 22);
    CHECK(p.at(2)->rect.height == 44);
}

static void testStates() {
    Page p(column(b("a"), b("c")), "window{padding:0} button:hover{height:60px} button:active{height:80px}");
    Event e;
    e.type = EventType::MouseMove;
    e.x = e.y = 10;
    p.ui.handle(e);
    p.ui.paint();
    RECT(p.at(0), 0, 0, 160, 60);
    e.type = EventType::MouseDown;
    e.button = MouseButton::Left;
    p.ui.handle(e);
    p.ui.paint();
    RECT(p.at(0), 0, 0, 160, 80);
    bool on = false;
    Page q(column(checkbox("k", on)), "window{padding:0} :checked{height:90px}");
    RECT(q.at(0), 0, 0, 160, 28);
    on = true;
    CHECK(q.ui.needsRedraw());
    q.ui.paint();
    RECT(q.at(0), 0, 0, 160, 90);
}

static void testScroll() {
    Page p(row(style("list", scroll(50, column(b(), b(), b(), b("wide")))), b("r")), "window{padding:0} row{height:100px} .list{flex:1; height:100%} .wide{width:100%}");
    RECT(p.at(0), 0, 0, 432, 100);
    RECT(p.at(0)->children[0], 0, 0, 419, 136);
    RECT(p.at(0)->children[0]->children[3], 0, 108, 419, 28);
    Page q(column(b(), style("rest", scroll(5000, column(b(), b(), b(), b(), b(), b(), b(), b())))), "window{padding:0} column{height:200px} .rest > column{height:auto}");
    RECT(q.at(1), 0, 36, 160, 164);
}

static void testPageScrollsWithStyle() {
    Page p(column(b(), b("big")), "window{padding:0} .big{height:500px; align-self:stretch}", 300, 200);
    RECT(p.root, 0, 0, 293, 536);
    RECT(p.at(1), 0, 36, 293, 500);
}

static void testErrors() {
    Window window("css", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    NodePtr node = b();
    Node* n = node.get();
    ui.add(std::move(node));
    CHECK(!ui.setStyle("/* a\n b */\nbutton {\n  width: 50px;\n  wdith: 3px;\n  height: tall;\n  min-width: 0\n}\ndiv { width: 1px }\nbutton:hovr { width: 2px }\nbutton { height 5px }"));
    CHECK(ui.styleError() ==
          "line 5: unknown property 'wdith'\nline 6: bad value 'tall' for height\nline 9: unknown widget 'div'\nline 10: unknown state ':hovr'\nline 11: expected ':' in 'height 5px'");
    CHECK(n->rect.width == 50);
    for (const char* bad : {"button {", "button", "}", "{}", "a{b{c}}", "@media x { button { width: 1px } }", "/* open", "button > { width:1px }", "> button{}", "button,{width:1px}",
                            "button{width:-5px}", "button{width:5}", "button{flex:}", "button{margin:1px 1px 1px 1px 1px}", "button..a{}", "button{width:99999999px}", "button{padding:auto}"}) {
        bool good = ui.setStyle(bad);
        if (good) std::printf("%s\n", bad);
        CHECK(!good);
        ui.paint();
    }
    CHECK(ui.setStyle(""));
    ui.paint();
    CHECK(n->rect.width == 160);
    CHECK(ui.setStyle("\xEF\xBB\xBF" "BUTTON { WIDTH: 70PX; }\r\n"));
    CHECK(n->rect.width == 70);
}

static void testFile() {
    Window window("css", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    NodePtr node = b();
    Node* n = node.get();
    ui.add(std::move(node));
    CHECK(!ui.loadStyle("no/such/file.css"));
    CHECK(!ui.styleError().empty());
    std::ofstream("cx_gui_test.css") << "button { width: 77px; }";
    CHECK(ui.loadStyle("cx_gui_test.css"));
    CHECK(ui.styleError().empty() && n->rect.width == 77);
    std::remove("cx_gui_test.css");
    ui.paint();
    CHECK(!ui.needsRedraw());
}

static void testDeep() {
    NodePtr node = b();
    for (int i = 0; i < 60; ++i) node = i % 2 ? row(std::move(node)) : column(std::move(node), b());
    Uint64 start = SDL_GetTicks();
    Page p(std::move(node), "row{flex-wrap:wrap; padding:1px} column{padding:1px; align-items:center} row > column button{width:50%}");
    CHECK(SDL_GetTicks() - start < 2000);
}

int main() {
    testGrowAndFill();
    testJustify();
    testAlign();
    testGrowShares();
    testShrink();
    testWrap();
    testCenteredRowWraps();
    testMarginPadding();
    testSizes();
    testAbsolute();
    testAbsoluteClicksOnTop();
    testDisplayNone();
    testDirection();
    testSelectors();
    testStates();
    testScroll();
    testPageScrollsWithStyle();
    testErrors();
    testFile();
    testDeep();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
