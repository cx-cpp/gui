#include <SDL3/SDL.h>

#include <cstdio>
#include <cstdlib>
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
#define PIXEL(p, x, y, r, g, b) checkPixel(__LINE__, (p).renderer.pixel(x, y), r, g, b)

using namespace cx::gui;
using namespace cx::gui::detail;

static void checkPixel(int line, Color c, int r, int g, int b) {
    if (std::abs(c.r - r) <= 1 && std::abs(c.g - g) <= 1 && std::abs(c.b - b) <= 1) return;
    std::printf("FAILED line %d: pixel %d %d %d, want %d %d %d\n", line, c.r, c.g, c.b, r, g, b);
    ++failed;
}

struct Page {
    Window window;
    Renderer renderer{window};
    Ui ui{window, renderer};
    Node* root = nullptr;

    Page(NodePtr node, const std::string& css, NodePtr bar = nullptr) : window("look", 300, 200) {
        root = node.get();
        ui.add(std::move(node));
        if (bar) ui.setMenuBar(std::move(bar));
        if (!ui.setStyle(css.empty() ? css : "button{border:none; border-radius:0; padding:6px 12px} " + css)) {
            std::printf("FAILED style: %s\n", ui.styleError().c_str());
            ++failed;
        }
        ui.paint();
    }
    void mouse(EventType type, float x, float y) {
        Event e;
        e.type = type;
        e.x = x;
        e.y = y;
        e.button = MouseButton::Left;
        ui.handle(e);
        ui.paint();
    }
};

static NodePtr b(const char* names = "") { return style(names, button("b", nullptr)); }

static void testColors() {
    const struct {
        const char* text;
        int r, g, b;
    } good[] = {{"#f80", 255, 136, 0},      {"#FF8000", 255, 128, 0},           {"#ff8000ff", 255, 128, 0},        {"rgb(1, 2, 3)", 1, 2, 3},
                {"rgb(1 2 3)", 1, 2, 3},    {"rgb(100%, 0%, 50%)", 255, 0, 128}, {"rgba(9,8,7,1)", 9, 8, 7},        {"rgb(300, -5, 0)", 255, 0, 0},
                {"hsl(0, 100%, 50%)", 255, 0, 0}, {"hsl(120deg 100% 25%)", 0, 128, 0}, {"hsl(210, 50%, 40%)", 51, 102, 153}, {"hsl(-120, 100%, 50%)", 0, 0, 255},
                {"RebeccaPurple", 102, 51, 153}, {"#0000", 0, 0, 0},              {"rgba(255,255,255,0.5)", 128, 128, 128}, {"rgb(255 255 255 / 50%)", 128, 128, 128}};
    for (const auto& g : good) {
        Page p(column(b()), std::string("window{padding:0; background:black} button{background:") + g.text + "}");
        PIXEL(p, 5, 5, g.r, g.g, g.b);
    }
    Window window("look", 100, 100);
    Renderer renderer(window);
    Ui ui(window, renderer);
    for (const char* bad : {"#12", "#ggg", "#", "rgb(1,2)", "rgb(1,2,3", "rgb(1,,2,3)", "rgb(1,2,3,4,5)", "rgb(a,b,c)", "rgb()", "hsl(1,2,3)", "blu", "red blue", "rgb(1,2,3) x", "cmyk(1,2,3)",
                            "rgb(1 2 3 4)", "rgb(1,2,3/4)", "rgb(1,2,3,)", "", "linear-gradient(red)"}) {
        bool ok = ui.setStyle(std::string("button{background:") + bad + "}");
        if (ok) std::printf("%s\n", bad);
        CHECK(!ok);
    }
    for (const char* bad : {"border:1px dotted red", "border:red blue", "border:1px 2px", "border:none red", "border:", "border-radius:-1px", "border-radius:1px 1px 1px 1px 1px", "border-width:10%", "opacity:x",
                            "opacity:1px", "font-size:0px", "font-size:-3px", "font-size:auto", "text-align:justify", "border-color:1px", "border-left:1px 1px"})
        CHECK(!ui.setStyle(std::string("button{") + bad + "}"));
}

static void testStates() {
    Page p(column(b("auto"), b("own")), "window{padding:0} column{gap:0} button{background:#646464} .own:hover{background:#0a141e} .own:active{background:#28323c}");
    PIXEL(p, 5, 5, 100, 100, 100);
    p.mouse(EventType::MouseMove, 5, 5);
    PIXEL(p, 5, 5, 116, 116, 116);
    p.mouse(EventType::MouseDown, 5, 5);
    PIXEL(p, 5, 5, 70, 70, 70);
    p.mouse(EventType::MouseUp, 5, 5);
    p.mouse(EventType::MouseMove, 5, 35);
    PIXEL(p, 5, 5, 100, 100, 100);
    PIXEL(p, 5, 35, 10, 20, 30);
    p.mouse(EventType::MouseDown, 5, 35);
    PIXEL(p, 5, 35, 40, 50, 60);
    CHECK(!p.ui.needsRedraw());

    bool on = false;
    Page d(column(enabled(on, b()), checkbox("c", on)), "window{padding:0} button{background:#646464} button:disabled{background:#050505} checkbox:checked::box{background:#00ff00}");
    PIXEL(d, 5, 5, 5, 5, 5);
    on = true;
    CHECK(d.ui.needsRedraw());
    d.ui.paint();
    PIXEL(d, 5, 5, 100, 100, 100);
    PIXEL(d, 12, 45, 0, 255, 0);
    PIXEL(d, 150, 40, 255, 255, 255);
}

static void testBorder() {
    Page p(column(b()), "window{padding:0; background:black} button{width:60px; height:40px; background:blue; border:3px solid red}");
    PIXEL(p, 0, 0, 255, 0, 0);
    PIXEL(p, 2, 20, 255, 0, 0);
    PIXEL(p, 3, 3, 0, 0, 255);
    PIXEL(p, 56, 36, 0, 0, 255);
    PIXEL(p, 57, 20, 255, 0, 0);
    PIXEL(p, 59, 39, 255, 0, 0);
    PIXEL(p, 60, 20, 0, 0, 0);

    Page s(column(b()), "window{padding:0; background:black} button{width:60px; height:40px; background:blue; border-left:4px solid lime; border-bottom:2px solid yellow}");
    PIXEL(s, 1, 10, 0, 255, 0);
    PIXEL(s, 4, 10, 0, 0, 255);
    PIXEL(s, 30, 0, 0, 0, 255);
    PIXEL(s, 59, 10, 0, 0, 255);
    PIXEL(s, 30, 39, 255, 255, 0);
    PIXEL(s, 30, 37, 0, 0, 255);

    Page t(column(b()), "window{padding:0; background:black} button{width:60px; height:40px; background:transparent; border:2px solid rgba(255,0,0,0.5)}");
    for (int x : {0, 1, 10, 58, 59}) PIXEL(t, x, 0, 128, 0, 0);
    for (int y : {0, 1, 2, 20, 38, 39}) PIXEL(t, 0, y, 128, 0, 0);
    PIXEL(t, 30, 20, 0, 0, 0);
}

static void testRadius() {
    Page p(column(b()), "window{padding:0; background:black} button{width:60px; height:40px; background:white; border-radius:10px 0 20px 5px}");
    PIXEL(p, 0, 0, 0, 0, 0);
    PIXEL(p, 59, 0, 255, 255, 255);
    PIXEL(p, 59, 39, 0, 0, 0);
    PIXEL(p, 56, 36, 0, 0, 0);
    PIXEL(p, 0, 39, 0, 0, 0);
    PIXEL(p, 2, 37, 255, 255, 255);
    int holes = 0;
    for (int y = 0; y < 40; ++y)
        for (int x = 0; x < 60; ++x)
            if (x >= 10 && x < 40) holes += p.renderer.pixel(x, y).r != 255;
    CHECK(holes == 0);

    Page a(column(b()), "window{padding:0; background:black} button{width:60px; height:40px; background:rgba(255,255,255,0.5); border-radius:12px 3px 7px 16px}");
    int brighter = 0;
    for (int y = 0; y < 40; ++y)
        for (int x = 0; x < 60; ++x) brighter += a.renderer.pixel(x, y).r > 129;
    CHECK(brighter == 0);

    Page r(column(b()), "window{padding:0; background:black} button{width:60px; height:40px; background:transparent; border:4px solid rgba(255,255,255,0.5); border-radius:12px 3px 0 16px}");
    int inside = 0;
    brighter = 0;
    for (int y = 0; y < 40; ++y)
        for (int x = 0; x < 60; ++x) {
            int v = r.renderer.pixel(x, y).r;
            brighter += v > 129;
            if (x >= 16 && x < 48 && y >= 4 && y < 36) inside += v != 0;
        }
    CHECK(brighter == 0 && inside == 0);
    for (int x = 12; x < 57; ++x) PIXEL(r, x, 1, 128, 128, 128);
    for (int y = 12; y < 24; ++y) PIXEL(r, 1, y, 128, 128, 128);

    Page big(column(b("pill"), b("circle")), "window{padding:0; background:black} button{background:white} .pill{width:100px; height:30px; border-radius:999px} .circle{width:40px; height:40px; border-radius:50%}");
    PIXEL(big, 0, 15, 255, 255, 255);
    PIXEL(big, 4, 2, 0, 0, 0);
    PIXEL(big, 50, 0, 255, 255, 255);
    PIXEL(big, 20, 58, 255, 255, 255);
    PIXEL(big, 4, 42, 0, 0, 0);
}

static void testBorderTakesSpace() {
    Page p(column(style("box", column(b())), style("abs", column(style("pin", b())))),
           "window{padding:0} column{gap:0} .box{border:5px solid red; padding:2px} .abs{width:100px; height:50px; border:4px solid red} .pin{position:absolute; top:0; right:0; width:20px}");
    const Rect& r = p.root->children[0]->children[0]->rect;
    CHECK(r.x == 7 && r.y == 7);
    CHECK(p.root->children[0]->rect.height == 42);
    const Rect& q = p.root->children[1]->children[0]->rect;
    CHECK(q.x == 76 && q.y == 46);
}

static void testOpacity() {
    Page p(column(style("half", column(b("in")))), "window{padding:0; background:black} button{background:white} .half{opacity:0.5} .in{opacity:50%}");
    PIXEL(p, 5, 5, 64, 64, 64);
}

static void testScrollBox() {
    Page p(column(style("s", scroll(60, column(b(), b(), b(), b())))), "window{padding:0; background:black} .s{background:#202020; padding:10px; border:2px solid red}");
    Node* s = p.root->children[0].get();
    CHECK(s->rect.height == 84);
    PIXEL(p, 0, 30, 255, 0, 0);
    PIXEL(p, 5, 5, 32, 32, 32);
    PIXEL(p, 20, 5, 32, 32, 32);
    PIXEL(p, 20, 14, 246, 247, 249);
    PIXEL(p, 20, 75, 32, 32, 32);
    Event e;
    e.type = EventType::MouseWheel;
    e.x = e.y = 20;
    e.dy = -100;
    p.ui.handle(e);
    p.ui.paint();
    PIXEL(p, 20, 5, 32, 32, 32);
    PIXEL(p, 20, 70, 246, 247, 249);
    PIXEL(p, 20, 74, 32, 32, 32);
}

static void testWindowAndMenu() {
    int runs = 0;
    Page p(column(b()), "window{background:#102030} menubar{background:#eeeeee} menu{background:#fafafa} menu::popup{background:#fafafa; border:2px solid #ff0000; border-radius:0; box-shadow:none} menu:active{background:#00ff00} item:hover{background:#0000ff} .gone{display:none}",
           menuBar(menu("File", item("New", [&] { ++runs; }), style("gone", item("Hidden", nullptr)), item("Quit", nullptr)), menu("Edit")));
    PIXEL(p, 250, 150, 16, 32, 48);
    PIXEL(p, 2, 14, 238, 238, 238);
    p.mouse(EventType::MouseMove, 20, 14);
    PIXEL(p, 20, 14, 219, 219, 219);
    p.mouse(EventType::MouseDown, 20, 14);
    PIXEL(p, 20, 14, 0, 255, 0);
    p.mouse(EventType::MouseUp, 20, 14);
    PIXEL(p, 20, 26, 219, 219, 219);
    PIXEL(p, 50, 45, 250, 250, 250);
    PIXEL(p, 4, 50, 255, 0, 0);
    PIXEL(p, 20, 96, 255, 0, 0);
    PIXEL(p, 20, 99, 16, 32, 48);
    p.mouse(EventType::MouseMove, 50, 45);
    PIXEL(p, 50, 45, 0, 0, 255);
    p.mouse(EventType::MouseDown, 50, 45);
    p.mouse(EventType::MouseUp, 50, 45);
    CHECK(runs == 1);
    CHECK(!p.ui.needsRedraw());
}

static bool testText() {
    const char* path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    if (!std::ifstream(path).good()) return false;
    Font font;
    CHECK(font.load(path));
    std::string value;
    bool off = false;
    Page p(column(label("aa"), b("big"), enabled(off, b()), enabled(off, b("off")), input("hint", value), style("small", column(label("x")))),
           "window{padding:0; color:#102030; font-size:20px; text-align:right} label{width:200px} .big{font-size:1.5em; color:red; text-align:left; width:200px}"
           ".off:disabled{color:lime} input{text-align:center} .small{font-size:50%}",
           menuBar(menu("File")));
    p.ui.setFont(font, 16);
    p.ui.paint();
    const auto& t = p.ui.drawList().texts();
    CHECK(t.size() == 7);
    if (t.size() != 7) return true;
    CHECK(t[0].size == 20 && t[0].color == (Color{16, 32, 48, 255}));
    CHECK(std::abs(t[0].x + font.measure("aa", 20) - 200) < 1);
    CHECK(t[1].size == 30 && t[1].color == (Color{255, 0, 0, 255}) && t[1].x == 12);
    CHECK(t[2].color == (Color{182, 187, 196, 255}));
    CHECK(t[3].color == (Color{0, 255, 0, 255}));
    CHECK(std::abs(t[4].x + font.measure("hint", 20) / 2 - 100) < 1);
    CHECK(t[5].size == 10);
    CHECK(t[6].size == 20 && t[6].color == (Color{16, 32, 48, 255}));

    Event e;
    e.type = EventType::KeyDown;
    e.key = Key::Tab;
    p.ui.handle(e);
    p.ui.handle(e);
    e.type = EventType::Text;
    e.text = "abc";
    p.ui.handle(e);
    p.ui.paint();
    const TextCommand& typed = p.ui.drawList().texts()[4];
    CHECK(typed.text == "abc" && std::abs(typed.x + font.measure("abc", 20) / 2 - 100) < 1);
    const Rect in = p.root->children[4]->rect;
    p.mouse(EventType::MouseDown, typed.x + 1, in.y + 5);
    p.mouse(EventType::MouseUp, typed.x + 1, in.y + 5);
    e.text = "Z";
    p.ui.handle(e);
    CHECK(value == "Zabc");
    return true;
}

static void testDefaultsUntouched() {
    std::string v;
    Page p(column(b(), input("h", v)), "");
    PIXEL(p, 20, 20, 246, 247, 249);
    PIXEL(p, 8, 58, 201, 206, 214);
    PIXEL(p, 20, 58, 255, 255, 255);
    PIXEL(p, 290, 190, 255, 255, 255);
}

int main() {
    testColors();
    testStates();
    testBorder();
    testRadius();
    testBorderTakesSpace();
    testOpacity();
    testScrollBox();
    testWindowAndMenu();
    testDefaultsUntouched();
    if (!testText()) std::printf("note: no font found, text check skipped\n");
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
