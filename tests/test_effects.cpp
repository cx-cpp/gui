#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cx/gui/ui.hpp>
#include <thread>

static int failed = 0;
#define CHECK(c)                                               \
    do {                                                       \
        if (!(c)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #c); \
            ++failed;                                          \
        }                                                      \
    } while (0)
#define PIXEL(p, x, y, r, g, b) checkPixel(__LINE__, (p).renderer.pixel(x, y), r, g, b, 3)

using namespace cx::gui;
using namespace cx::gui::detail;

static void checkPixel(int line, Color c, int r, int g, int b, int slack) {
    if (std::abs(c.r - r) <= slack && std::abs(c.g - g) <= slack && std::abs(c.b - b) <= slack) return;
    std::printf("FAILED line %d: pixel %d %d %d, want %d %d %d\n", line, c.r, c.g, c.b, r, g, b);
    ++failed;
}

struct Page {
    double now = 0;
    Window window;
    Renderer renderer{window};
    Ui ui{window, renderer};
    Node* root = nullptr;

    Page(NodePtr node, const std::string& css, NodePtr bar = nullptr) : window("effects", 300, 200) {
        root = node.get();
        ui.setClock([this] { return now; });
        ui.add(std::move(node));
        if (bar) ui.setMenuBar(std::move(bar));
        if (!ui.setStyle("button{border:none; border-radius:0; padding:6px 12px} menubar{border:none} " + css)) {
            std::printf("FAILED style: %s\n", ui.styleError().c_str());
            ++failed;
        }
        ui.paint();
    }
    void at(double ms) {
        now = ms;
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
    Node* child(std::size_t i) const { return root->children[i].get(); }
};

static NodePtr b(const char* names = "") { return style(names, button("b", nullptr)); }
static const std::string kBase = "window{padding:0; background:black} column{gap:0} button{width:100px; height:100px} ";

static void testVariables() {
    Page p(column(b("a"), style("box", column(b("c"), b("d")))),
           "window{padding:0} column{gap:0} :root{--Main:#ff0000; --size:20px; --edge:2px solid var(--main)} .box{--main:#0000ff} button{background:var(--main); height:var(--size); width:var( --none , 50px)}"
           ".c{border:var(--edge)} .d{--main:lime !important; margin-left:var(--x, var(--size))}",
           menuBar(menu("File")));
    PIXEL(p, 5, 30, 255, 0, 0);
    CHECK(p.child(0)->rect.height == 20 && p.child(0)->rect.width == 50);
    PIXEL(p, 10, 60, 0, 0, 255);
    const Rect& d = p.child(1)->children[1]->rect;
    CHECK(d.x == 20);
    PIXEL(p, 25, static_cast<int>(d.y) + 5, 0, 255, 0);
    Page m(column(b()), "window{--bar:#010203} menubar{background:var(--bar)} :root > menubar{color:red}", menuBar(menu("File")));
    PIXEL(m, 250, 10, 1, 2, 3);

    CHECK(!p.ui.setStyle("button{\n color:var(--nope);\n width:var(--w);\n}\n:root{--w:red; --l:var(--l)}\nlabel{color:var(--l); wdth:var(--w); height:var(--w}"));
    CHECK(p.ui.styleError() == "line 6: unknown property 'wdth'\nline 2: unknown variable '--nope'\nline 3: bad value 'red' for width\nline 6: bad value 'var(--l)' for color\nline 6: bad value 'var(--w' for height");
    std::string bomb = ":root{--a:xxxxxxxxxx;";
    for (char c = 'b'; c < 'p'; ++c) bomb += std::string("--") + c + ":var(--" + char(c - 1) + ")var(--" + char(c - 1) + ")var(--" + char(c - 1) + ")var(--" + char(c - 1) + ");";
    Uint64 start = SDL_GetTicks();
    CHECK(!p.ui.setStyle(bomb + "} button{color:var(--o)}"));
    CHECK(SDL_GetTicks() - start < 500);
}

static void testGradient() {
    Page p(column(b()), kBase + "button{background:linear-gradient(to right, rgb(0,0,0), rgb(200,100,0))}");
    PIXEL(p, 0, 50, 1, 0, 0);
    PIXEL(p, 50, 10, 101, 50, 0);
    PIXEL(p, 99, 99, 199, 99, 0);
    PIXEL(p, 100, 50, 0, 0, 0);
    Page d(column(b()), kBase + "button{background:linear-gradient(white, black)}");
    PIXEL(d, 50, 0, 254, 254, 254);
    PIXEL(d, 50, 99, 1, 1, 1);
    Page u(column(b()), kBase + "button{background:linear-gradient(0deg, white, black)}");
    PIXEL(u, 50, 0, 1, 1, 1);
    Page s(column(b()), kBase + "button{background:linear-gradient(90deg, red 0 25%, lime 25px 50%, blue 50%)}");
    PIXEL(s, 20, 50, 255, 0, 0);
    PIXEL(s, 30, 50, 0, 255, 0);
    PIXEL(s, 45, 50, 0, 255, 0);
    PIXEL(s, 60, 50, 0, 0, 255);
    Page c(column(b()), kBase + "button{width:200px; background:linear-gradient(to top right, black, white)}");
    PIXEL(c, 1, 1, 128, 128, 128);
    PIXEL(c, 198, 98, 128, 128, 128);
    PIXEL(c, 198, 1, 253, 253, 253);
    Page t(column(b()), kBase + "window{background:white} button{background:linear-gradient(to right, transparent, red)}");
    PIXEL(t, 50, 50, 255, 128, 128);

    Page r(column(b()), kBase + "button{opacity:0.5; border-radius:30px 10px 0 50px; background:linear-gradient(37deg, white, white 30%, white)}");
    int over = 0, holes = 0;
    for (int y = 0; y < 100; ++y)
        for (int x = 0; x < 100; ++x) {
            int v = r.renderer.pixel(x, y).r;
            over += v > 131;
            holes += x >= 50 && x < 90 && v < 124;
        }
    CHECK(over == 0 && holes == 0);
    PIXEL(r, 1, 1, 0, 0, 0);

    Page h(column(b()), kBase + "button{background:linear-gradient(#646464, #646464)}");
    h.mouse(EventType::MouseMove, 5, 5);
    PIXEL(h, 50, 50, 116, 116, 116);
    Page w(column(b()), "window{background:linear-gradient(to right, black, white)}", menuBar(menu("File")));
    PIXEL(w, 150, 190, 128, 128, 128);

    for (const char* bad : {"linear-gradient()", "linear-gradient(red)", "linear-gradient(to up, red, blue)", "linear-gradient(45, red, blue)", "linear-gradient(red, blue", "linear-gradient(to left right, red, blue)",
                            "linear-gradient(red, 20%, blue)", "radial-gradient(red, blue)", "linear-gradient(red 1em, blue)"})
        CHECK(!w.ui.setStyle(std::string("button{background:") + bad + "}"));
}

static void testShadow() {
    const std::string at = "window{background:white} button{margin:50px; background:rgba(0,0,0,0)} ";
    Page p(column(b()), kBase + at + "button{box-shadow:10px 5px red}");
    PIXEL(p, 155, 100, 255, 0, 0);
    PIXEL(p, 100, 152, 255, 0, 0);
    PIXEL(p, 100, 100, 255, 255, 255);
    PIXEL(p, 155, 52, 255, 255, 255);
    PIXEL(p, 48, 100, 255, 255, 255);
    Page s(column(b()), kBase + at + "button{box-shadow:0 0 0 4px blue; border-radius:10px}");
    PIXEL(s, 47, 100, 0, 0, 255);
    PIXEL(s, 45, 100, 255, 255, 255);
    PIXEL(s, 46, 46, 255, 255, 255);
    Page f(column(b()), kBase + at + "button{box-shadow:0 0 20px black}");
    int before = 0;
    bool falling = true;
    for (int x = 150; x < 185; ++x) {
        int v = f.renderer.pixel(x, 100).r;
        falling = falling && v >= before;
        before = v;
    }
    CHECK(falling && before == 255);
    int edge = f.renderer.pixel(150, 100).r;
    CHECK(edge > 120 && edge < 150);
    for (int k = 0; k < 30; k += 3) {
        int v = f.renderer.pixel(150 + k, 100).r;
        CHECK(std::abs(f.renderer.pixel(49 - k, 100).r - v) <= 2);
        CHECK(std::abs(f.renderer.pixel(100, 150 + k).r - v) <= 2);
        CHECK(std::abs(f.renderer.pixel(100, 49 - k).r - v) <= 2);
    }
    Page small(column(b()), kBase + at + "button{width:10px; height:10px; box-shadow:0 0 0 2px red, 0 2px 30px 5px black}");
    PIXEL(small, 61, 55, 255, 0, 0);
    for (const char* extreme : {"99999px 0 0 red", "0 0 99999px red", "0 0 0 99999px red", "0 0 0 -500px red", "-5px -5px 3px red"}) {
        CHECK(p.ui.setStyle(kBase + "button{box-shadow:" + extreme + "}"));
        p.ui.paint();
    }
    for (const char* bad : {"red", "1px red", "1px 1px", "1px 1px -1px red", "inset 0 0 1px red", "1px 1px 1px 1px 1px red", "1px red 1px", "1em 1px red", "0 0 red,"})
        CHECK(!p.ui.setStyle(std::string("button{box-shadow:") + bad + "}"));
}

static void testTransition() {
    Page p(column(b("a"), b("c")), kBase + "button{background:#000000; height:40px} .a{transition:background 100ms linear, height 200ms linear 100ms} .a:hover{background:#c86432; height:80px} .c:hover{background:white}");
    CHECK(!p.ui.needsRedraw() && !p.ui.animating());
    p.mouse(EventType::MouseMove, 5, 5);
    PIXEL(p, 5, 5, 0, 0, 0);
    CHECK(p.ui.animating() && p.ui.needsRedraw());
    p.at(50);
    PIXEL(p, 5, 5, 100, 50, 25);
    CHECK(p.child(0)->rect.height == 40);
    p.at(100);
    PIXEL(p, 5, 5, 200, 100, 50);
    p.at(200);
    CHECK(p.child(0)->rect.height == 60);
    CHECK(p.ui.animating());
    p.at(300);
    CHECK(p.child(0)->rect.height == 80);
    CHECK(!p.ui.animating() && !p.ui.needsRedraw());
    p.mouse(EventType::MouseMove, 5, 110);
    PIXEL(p, 5, 110, 255, 255, 255);
    p.at(350);
    PIXEL(p, 5, 5, 100, 50, 25);
    p.mouse(EventType::MouseMove, 5, 5);
    p.at(400);
    PIXEL(p, 5, 5, 150, 75, 38);
    p.at(2000);
    p.mouse(EventType::MouseLeave, 0, 0);
    p.at(3000);
    CHECK(!p.ui.animating());

    Page e(column(b()), kBase + "button{background:black; transition:all 1s} button:hover{background:white}");
    e.mouse(EventType::MouseMove, 5, 5);
    e.at(500);
    int v = e.renderer.pixel(5, 5).r;
    CHECK(v > 200 && v < 208);

    Page a(column(b()), kBase + "button{transition:all 0.1s linear}");
    a.mouse(EventType::MouseMove, 5, 5);
    a.at(50);
    PIXEL(a, 5, 5, 241, 243, 246);

    Page s(column(b()), kBase + "window{background:white} button{margin:20px; transition:box-shadow 100ms linear, opacity 100ms linear} button:hover{box-shadow:0 0 0 10px red; opacity:0.5}");
    s.mouse(EventType::MouseMove, 50, 50);
    s.at(50);
    CHECK(s.ui.drawList().rects()[0].is_shadow && s.ui.drawList().rects()[0].shadow.spread == 5);
    s.mouse(EventType::MouseLeave, 0, 0);
    s.at(500);
    CHECK(!s.ui.drawList().rects()[0].is_shadow && !s.ui.animating());

    Page m(column(b()), "menu{transition:background 100ms linear} item{transition:background 100ms linear}", menuBar(menu("File", item("A", nullptr), item("B", nullptr))));
    m.mouse(EventType::MouseDown, 20, 14);
    m.mouse(EventType::MouseUp, 20, 14);
    m.mouse(EventType::MouseMove, 20, 45);
    m.at(500);
    PIXEL(m, 20, 45, 59, 108, 246);
    CHECK(!m.ui.animating());

    for (const char* bad : {"width", "1", "colr 1s", "all 1s 2s 3s", "all -1s", "all 1s bouncy", "all 1s cubic-bezier(1,2,3)", "all 1s cubic-bezier(2,0,1,1)", "all 1s,"})
        CHECK(!m.ui.setStyle(std::string("button{transition:") + bad + "}"));
    CHECK(m.ui.setStyle("button{transition:margin .2s cubic-bezier(.1,-1,.5,2), top 1s, gap 1s, row-gap 1s ease-in-out, border 1s, border-radius 1s}"));
}

static void testRunSleepsAfterTransition() {
    Window window("effects", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int paints = 0;
    ui.setClock([&] {
        ++paints;
        return static_cast<double>(SDL_GetTicks());
    });
    ui.add(column(b()));
    Font none;
    ui.setFont(none);
    ui.setStyle("button{transition:all 200ms} button:hover{background:red}");
    int before = paints;
    std::thread sender([] {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.x = e.motion.y = 20;
        SDL_PushEvent(&e);
        std::this_thread::sleep_for(std::chrono::milliseconds(850));
        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&quit);
    });
    ui.run();
    sender.join();
    int used = paints - before;
    if (used < 5 || used > 20) std::printf("paints: %d\n", used);
    CHECK(used >= 5 && used <= 20);
    CHECK(!ui.animating());
}

static void testCursor() {
    std::string text;
    bool off = false;
    Page p(column(b("p"), input("i", text), style("box", column(b("in"), style("w", b()))), enabled(off, b("off"))),
           "window{padding:0} column{gap:0} .p{cursor:pointer} .box{cursor:move} .w{cursor:wait} button:disabled{cursor:not-allowed} item{cursor:pointer}", menuBar(menu("File", item("A", nullptr))));
    auto over = [&](float x, float y) {
        p.mouse(EventType::MouseMove, x, y);
        return p.ui.cursor();
    };
    CHECK(over(5, 30) == Cursor::Pointer);
    CHECK(over(5, 65) == Cursor::Text);
    CHECK(over(5, 90) == Cursor::Move);
    CHECK(over(5, 120) == Cursor::Wait);
    CHECK(over(250, 120) == Cursor::Move);
    CHECK(over(5, 145) == Cursor::NotAllowed);
    CHECK(over(250, 190) == Cursor::Default);
    p.mouse(EventType::MouseMove, 5, 30);
    p.mouse(EventType::MouseLeave, 0, 0);
    CHECK(p.ui.cursor() == Cursor::Default);
    p.mouse(EventType::MouseDown, 20, 14);
    p.mouse(EventType::MouseUp, 20, 14);
    CHECK(over(20, 45) == Cursor::Pointer);
    CHECK(over(250, 100) == Cursor::Default);
    CHECK(!p.ui.setStyle("button{cursor:hand}"));
}

static void testAccentAndScrollbar() {
    bool on = true;
    Page p(column(checkbox("c", on), scroll(50, column(b(), b()))),
           "window{padding:0; accent-color:lime; scrollbar-color:#c80000 #0000c8} checkbox::box{border:1px solid red; border-radius:4px} column{gap:0}");
    PIXEL(p, 12, 7, 0, 255, 0);
    PIXEL(p, 4, 14, 255, 0, 0);
    const Rect& s = p.child(1)->rect;
    int x = static_cast<int>(s.x + s.width) - 5;
    PIXEL(p, x, static_cast<int>(s.y) + 2, 200, 0, 0);
    PIXEL(p, x, static_cast<int>(s.y + s.height) - 2, 0, 0, 200);
    Page w(column(b(), b(), b()), kBase + "window{scrollbar-color:#c80000 #0000c8}");
    PIXEL(w, 295, 2, 200, 0, 0);
    PIXEL(w, 295, 198, 0, 0, 200);
}

int main() {
    testVariables();
    testGradient();
    testShadow();
    testTransition();
    testRunSleepsAfterTransition();
    testCursor();
    testAccentAndScrollbar();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
