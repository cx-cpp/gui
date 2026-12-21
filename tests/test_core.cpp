#include <cmath>
#include <functional>
#include <cstdio>
#include <string>
#include <type_traits>
#include <vector>

#include "font_search.h"
#include "cx/gui/gui.h"
#include "cx/gui/backend/software.h"

using namespace cx::gui;

static int failures = 0, checks = 0;
#define CHECK(c)                                                          \
    do {                                                                  \
        ++checks;                                                         \
        if (!(c)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } \
    } while (0)
#define NEAR(a, b, eps) CHECK(std::fabs((double)(a) - (double)(b)) <= (eps))

// ------------------------------------------------------------------ style

static void testStyle() {
    StyleSheet ss;
    CHECK(ss.addCss("button { radius: 7; background: #112233 #445566; padding: 10 5; }"
                    "button:hover { background: #ffffff; }"
                    "button.primary { radius: 3; }"
                    "button.primary:hover { radius: 4; }"));
    BoxStyle s = ss.resolve("button", "", 0);
    NEAR(s.radius, 7, 1e-6);
    NEAR(s.background.r, 0x11 / 255.0, 1e-4);
    NEAR(s.background2.b, 0x66 / 255.0, 1e-4);
    NEAR(s.padding.x, 10, 1e-6);
    NEAR(s.padding.y, 5, 1e-6);
    s = ss.resolve("button", "", StateHover);
    NEAR(s.background.r, 1, 1e-6);
    NEAR(s.background2.r, 1, 1e-6);  // single colour sets both gradient ends
    NEAR(s.radius, 7, 1e-6);
    NEAR(ss.resolve("button", "primary", 0).radius, 3, 1e-6);
    NEAR(ss.resolve("button", "x primary y", StateHover).radius, 4, 1e-6);
    NEAR(ss.resolve("slider", "", 0).radius, 0, 1e-6);  // other widgets untouched

    // class beats element regardless of source order
    StyleSheet sp;
    sp.addCss("button.x { radius: 1; } button { radius: 9; }");
    NEAR(sp.resolve("button", "x", 0).radius, 1, 1e-6);
    NEAR(sp.resolve("button", "", 0).radius, 9, 1e-6);

    // variables: later definitions win, code overrides win over everything
    StyleSheet sv;
    sv.addCss(":root { --c: #ff0000; } a { color: var(--c); }");
    NEAR(sv.resolve("a", "", 0).color.r, 1, 1e-6);
    sv.addCss(":root { --c: #0000ff; }");
    NEAR(sv.resolve("a", "", 0).color.b, 1, 1e-6);
    sv.setVariable("--c", "#00ff00");
    NEAR(sv.resolve("a", "", 0).color.g, 1, 1e-6);

    // units, functions, shadows
    StyleSheet su;
    CHECK(su.addCss("a { transition: 200ms; color: alpha(#ffffff, 0.25); shadow: 1 2 3 4 #000000; border: 2 #ff0000; }"));
    BoxStyle a = su.resolve("a", "", 0);
    NEAR(a.transition, 0.2, 1e-6);
    NEAR(a.color.a, 0.25, 1e-6);
    NEAR(a.shadow.offset.y, 2, 1e-6);
    NEAR(a.shadow.blur, 3, 1e-6);
    NEAR(a.shadow.spread, 4, 1e-6);
    NEAR(a.border_width, 2, 1e-6);

    // errors are reported with line numbers and do not break valid rules
    StyleSheet se;
    bool ok = se.addCss("a { radius: 5; }\n\nbutton {\n  radius: oops;\n  nonsense: 1;\n}\nb:wat { radius: 1; }");
    CHECK(!ok);
    CHECK(se.errors().size() == 3);
    bool line3 = false;
    for (auto& e : se.errors()) line3 |= e.find("line 3") != std::string::npos;
    CHECK(line3);
    NEAR(se.resolve("a", "", 0).radius, 5, 1e-6);

    // programmatic rules apply after CSS
    StyleSheet sc;
    sc.addCss("button { radius: 5; }");
    sc.rule("button:hover").radius = 2.f;
    NEAR(sc.resolve("button", "", 0).radius, 5, 1e-6);
    NEAR(sc.resolve("button", "", StateHover).radius, 2, 1e-6);

    // both built-in themes parse cleanly
    StyleSheet st;
    CHECK(st.addCss(theme::dark()));
    CHECK(st.errors().empty());
    StyleSheet sl;
    CHECK(sl.addCss(theme::light()));

    // interpolation
    BoxStyle x, y;
    x.radius = 0; y.radius = 10;
    x.background = {0, 0, 0, 0}; y.background = {1, 0, 0, 1};
    BoxStyle m = lerp(x, y, 0.5f);
    NEAR(m.radius, 5, 1e-6);
    NEAR(m.background.r, 1, 1e-6);  // fading from transparent keeps the target hue
    NEAR(m.background.a, 0.5, 1e-6);
}

// ------------------------------------------------------------------ text

static void testUtf8() {
    std::string s;
    for (uint32_t cp : {0x41u, 0xE9u, 0xD55Cu, 0x1F600u}) utf8Append(s, cp);
    size_t i = 0;
    CHECK(utf8Decode(s, i) == 0x41);
    CHECK(utf8Decode(s, i) == 0xE9);
    CHECK(utf8Decode(s, i) == 0xD55C);
    CHECK(utf8Decode(s, i) == 0x1F600);
    CHECK(i == s.size());
    std::string bad = "\xE0\x80";
    i = 0;
    CHECK(utf8Decode(bad, i) == 0xFFFD);
}

// ------------------------------------------------------------------ rendering

static void testRendering() {
    FontAtlas fonts;
    DrawList dl;
    Rect clip{{0, 0}, {64, 64}};
    dl.reset(clip, fonts.whiteUV());
    dl.addRect({{10, 10}, {50, 50}}, Color(1, 0, 0, 1), 8.f);
    DrawData dd;
    dd.vtx = dl.vtx; dd.idx = dl.idx; dd.cmds = dl.cmds; dd.display_size = {64, 64};
    Image img;
    software::render(dd, fonts, img, Color(0, 0, 0, 1));
    auto px = [&](int x, int y) { return &img.rgba[((size_t)y * img.w + x) * 4]; };
    CHECK(px(30, 30)[0] == 255 && px(30, 30)[1] == 0);   // inside: solid red
    CHECK(px(2, 2)[0] == 0);                             // outside: clear colour
    CHECK(px(10, 10)[0] < 40);                           // rounded corner leaves the pixel mostly empty
    CHECK(px(30, 10)[0] > 200);                          // straight edge pixel is covered
    CHECK(px(9, 30)[0] < 5);                             // just outside the straight edge

    // translucent fills must not show seams where triangles meet
    dl.reset(clip, fonts.whiteUV());
    dl.addRect({{8, 8}, {56, 56}}, Color(1, 1, 1, 0.5f), 10.f);
    dd.vtx = dl.vtx; dd.idx = dl.idx; dd.cmds = dl.cmds;
    software::render(dd, fonts, img, Color(0, 0, 0, 1));
    int lo = 255, hi = 0;
    for (int y = 16; y < 48; ++y)
        for (int x = 16; x < 48; ++x) { lo = std::min<int>(lo, px(x, y)[0]); hi = std::max<int>(hi, px(x, y)[0]); }
    CHECK(hi - lo <= 1);
    CHECK(lo >= 126 && hi <= 129);

    // clip rectangles are honoured
    dl.reset(clip, fonts.whiteUV());
    dl.pushClip({{0, 0}, {20, 64}});
    dl.addRect({{0, 0}, {64, 64}}, Color(0, 1, 0, 1), 0.f);
    dl.popClip();
    dd.vtx = dl.vtx; dd.idx = dl.idx; dd.cmds = dl.cmds;
    software::render(dd, fonts, img, Color(0, 0, 0, 1));
    CHECK(px(10, 30)[1] == 255);
    CHECK(px(30, 30)[1] == 0);
}

// ------------------------------------------------------------------ interaction

struct Harness {
    Context ui;
    int clicks_a = 0, clicks_b = 0, clicks_dis = 0;
    bool checked = false;
    float slider = 0;
    std::string text;
    bool text_changed = false;
    Rect rb, rc, rs, ri, rb2;

    Harness() {
        loadExampleFonts(ui.fonts);
        ui.style.addCss(theme::dark());
        ui.io.display_size = {640, 480};
    }
    void frame(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ui.newFrame();
            if (auto _ = ui.window("A", {.pos = {20, 20}, .width = 300})) {
                clicks_a += ui.button("Go##a");
                rb = ui.lastItemRect();
                clicks_dis += ui.button("Off", {.disabled = true});
                ui.checkbox("Check", checked);
                rc = ui.lastItemRect();
                ui.slider("Level", slider, 0.f, 10.f, "%.1f");
                rs = ui.lastItemRect();
                text_changed |= ui.inputText("Name", text);
                ri = ui.lastItemRect();
            }
            // Same position, created later => on top of A. Its button covers A's.
            if (auto _ = ui.window("B", {.pos = {20, 20}, .width = 300})) {
                clicks_b += ui.button("Go##b");
                rb2 = ui.lastItemRect();
            }
            ui.render();
        }
    }
    void move(Vec2 p) { ui.io.mouse_pos = p; }
    void down() { ui.io.mouse_down[0] = true; }
    void up() { ui.io.mouse_down[0] = false; }
};

static void testInteraction() {
    Harness h;
    CHECK(h.ui.fonts.hasFonts());
    h.frame(3);

    // B is on top of A and starts at the same spot, so only B's button can be clicked.
    NEAR(h.rb.min.x, h.rb2.min.x, 1e-3);
    NEAR(h.rb.min.y, h.rb2.min.y, 1e-3);
    h.move(h.rb2.center());
    h.frame(2);
    h.down(); h.frame(2); h.up(); h.frame(2);
    CHECK(h.clicks_b == 1);
    CHECK(h.clicks_a == 0);

    // Clicking a window brings it to the front; drag B away so A is reachable.
    // Title bar is the top 40px of the window: grab it and move.
    h.move({150, 30});
    h.frame(2);
    h.down(); h.frame(1);
    h.move({150, 230}); h.frame(1);
    h.move({150, 330}); h.frame(1);
    h.up(); h.frame(3);
    CHECK(h.rb2.min.y > h.rb.min.y + 250);   // B moved down by ~300
    float movedBy = h.rb2.min.y - h.rb.min.y;
    NEAR(movedBy, 300, 1.0);
    CHECK(h.ui.wantCaptureMouse());           // pointer rests on B's title bar
    h.move({620, 460});
    h.frame(2);
    CHECK(!h.ui.wantCaptureMouse());          // pointer over empty space: game keeps the mouse
}

static void testWidgets() {
    Harness h;
    h.frame(3);
    // Move window B out of the way by never calling it: re-use A via a fresh harness path.
    // (Simplest: press on A's widgets while B is hidden behind via a separate context.)
    Context ui;
    loadExampleFonts(ui.fonts);
    ui.style.addCss(theme::dark());
    ui.io.display_size = {640, 480};
    int clicks = 0, dis = 0;
    bool checked = false;
    float slider = 0;
    std::string text;
    bool changed = false;
    Rect rb, rd, rc, rs, ri;
    auto frame = [&](int n = 1) {
        for (int i = 0; i < n; ++i) {
            ui.newFrame();
            if (auto _ = ui.window("A", {.pos = {20, 20}, .width = 300})) {
                clicks += ui.button("Go");
                rb = ui.lastItemRect();
                dis += ui.button("Off", {.disabled = true});
                rd = ui.lastItemRect();
                ui.checkbox("Check", checked);
                rc = ui.lastItemRect();
                ui.slider("Level", slider, 0.f, 10.f, "%.1f");
                rs = ui.lastItemRect();
                changed |= ui.inputText("Name", text);
                ri = ui.lastItemRect();
            }
            ui.render();
        }
    };
    auto move = [&](Vec2 p) { ui.io.mouse_pos = p; };
    auto down = [&] { ui.io.mouse_down[0] = true; };
    auto up = [&] { ui.io.mouse_down[0] = false; };
    auto click = [&](Vec2 p) { move(p); frame(2); down(); frame(2); up(); frame(2); };

    frame(3);
    click(rb.center());
    CHECK(clicks == 1);
    click(rb.center());
    CHECK(clicks == 2);

    // press inside, release outside: no click
    move(rb.center()); frame(2); down(); frame(2);
    move({400, 400}); frame(2); up(); frame(2);
    CHECK(clicks == 2);

    // press outside, release inside: no click
    move({400, 400}); frame(2); down(); frame(2);
    move(rb.center()); frame(2); up(); frame(2);
    CHECK(clicks == 2);

    click(rd.center());
    CHECK(dis == 0);

    click(rc.center());
    CHECK(checked);
    click(rc.center());
    CHECK(!checked);

    // slider: press at 50% and drag past both ends (clamped)
    move({rs.min.x + rs.width() * 0.5f - 0.0f, rs.center().y}); frame(2);
    down(); frame(2);
    // slider width is 62% of content width; the track rect is what lastItemRect returns incl. label
    CHECK(slider > 0.f);
    move({-500, rs.center().y}); frame(2);
    NEAR(slider, 0, 1e-6);
    move({5000, rs.center().y}); frame(2);
    NEAR(slider, 10, 1e-6);
    up(); frame(2);

    // text input: focus, type ASCII + Hangul, edit
    CHECK(!ui.wantCaptureKeyboard());
    click(ri.center());
    CHECK(ui.wantCaptureKeyboard());
    CHECK(ui.cursor() == Cursor::IBeam);  // pointer is over the text field
    ui.io.addUtf8("ab한");
    frame(2);
    CHECK(text == "ab한");
    CHECK(changed);
    ui.io.addKey(Key::Backspace);
    frame(2);
    CHECK(text == "ab");
    ui.io.addKey(Key::Left);
    frame(1);
    ui.io.addUtf8("X");
    frame(2);
    CHECK(text == "aXb");
    ui.io.addKey(Key::Home);
    frame(1);
    ui.io.addKey(Key::Delete);
    frame(2);
    CHECK(text == "Xb");
    ui.io.addKey(Key::End);
    frame(1);
    ui.io.addUtf8("글");
    frame(2);
    CHECK(text == "Xb글");
    ui.io.addKey(Key::Backspace);
    ui.io.addKey(Key::Backspace);
    frame(2);
    CHECK(text == "X");
    ui.io.addKey(Key::Escape);
    frame(2);
    CHECK(!ui.wantCaptureKeyboard());
    ui.io.addUtf8("zzz");  // not focused: ignored
    frame(2);
    CHECK(text == "X");

    // click inside a text field places the caret near the click
    text = "abcdef";
    click({ri.min.x + 3, ri.center().y});  // far left => caret at start
    ui.io.addUtf8("_");
    frame(2);
    CHECK(text == "_abcdef");
}

static void testDrawData() {
    Harness h;
    h.frame(4);
    const DrawData& d = h.ui.render();
    CHECK(!d.vtx.empty());
    CHECK(d.idx.size() % 3 == 0);
    bool inRange = true;
    for (uint32_t i : d.idx) inRange &= i < d.vtx.size();
    CHECK(inRange);
    uint32_t covered = 0;
    bool contiguous = true;
    for (auto& c : d.cmds) { contiguous &= c.idx_offset == covered; covered += c.idx_count; }
    CHECK(contiguous);
    CHECK(covered == d.idx.size());
}

// ------------------------------------------------------------------ scroll & resize

struct SW {
    Context ui;
    WindowOpts wo;
    int n;
    int clicks = 0, last = -1;
    std::vector<Rect> items;

    SW(WindowOpts o, int count) : wo(o), n(count), items(count) {
        loadExampleFonts(ui.fonts);
        ui.style.addCss(theme::dark());
        ui.io.display_size = {800, 600};
    }
    void frame(int k = 1) {
        for (int f = 0; f < k; ++f) {
            ui.newFrame();
            if (auto _ = ui.window("S", wo)) {
                for (int i = 0; i < n; ++i) {
                    char b[16];
                    std::snprintf(b, sizeof b, "Btn %d", i);
                    if (ui.button(b, {.width = -1})) { ++clicks; last = i; }
                    items[i] = ui.lastItemRect();
                }
            }
            ui.render();
        }
    }
    WindowInfo info() {
        WindowInfo wi;
        CHECK(ui.windowInfo("S", wi));
        return wi;
    }
    void move(Vec2 p) { ui.io.mouse_pos = p; }
    void down() { ui.io.mouse_down[0] = true; }
    void up() { ui.io.mouse_down[0] = false; }
    void drag(Vec2 from, Vec2 to) {
        move(from); frame(2);
        down(); frame(2);
        move(to); frame(3);
        up(); frame(3);
    }
    void click(Vec2 p) { drag(p, p); }
};

static void testScroll() {
    // 12 buttons (~470px of content) in a window capped at 200px
    SW s({.pos = {50, 50}, .width = 300, .max_height = 200}, 12);
    s.frame(5);
    WindowInfo wi = s.info();
    NEAR(wi.size.y, 200, 0.5);
    CHECK(wi.max_scroll > 100);
    NEAR(wi.scroll, 0, 1e-3);
    float contentW = wi.size.x - 2 * s.ui.style.resolve("window", "", 0).padding.x;
    CHECK(s.items[0].width() < contentW - 6);  // widgets leave room for the scrollbar

    // one wheel notch = 48px, applied smoothly
    s.move({200, 150});
    s.frame(2);
    s.ui.io.mouse_wheel = -1;
    s.frame(60);
    NEAR(s.info().scroll, 48, 0.6);

    // item 0 slid under the title bar: its centre is outside the content area => not clickable
    s.click(s.items[0].center());
    CHECK(s.clicks == 0);
    // item 1 is visible
    s.click(s.items[1].center());
    CHECK(s.clicks == 1 && s.last == 1);

    // wheel far down clamps to max_scroll, far up clamps to 0
    s.move({200, 150});
    s.frame(2);
    s.ui.io.mouse_wheel = -100;
    s.frame(80);
    NEAR(s.info().scroll, s.info().max_scroll, 0.6);
    s.click(s.items[11].center());
    CHECK(s.last == 11);
    s.move({200, 150});
    s.frame(2);
    s.ui.io.mouse_wheel = 100;
    s.frame(80);
    NEAR(s.info().scroll, 0, 0.6);

    // wheel outside the window does nothing
    s.move({700, 500});
    s.frame(2);
    s.ui.io.mouse_wheel = -3;
    s.frame(40);
    NEAR(s.info().scroll, 0, 1e-3);

    // scrollbar: click on the track jumps there, dragging follows the mouse
    wi = s.info();
    float trackX = wi.pos.x + wi.size.x - 4 - 3;
    float yJump = wi.pos.y + wi.size.y - 4 - 12 - 20;
    s.move({trackX, yJump});
    s.frame(2);
    s.down();
    s.frame(2);
    CHECK(s.info().scroll > 0.4f * wi.max_scroll);
    s.move({trackX, wi.pos.y + wi.size.y + 200});
    s.frame(3);
    NEAR(s.info().scroll, wi.max_scroll, 0.6);
    s.move({trackX, wi.pos.y});  // far above => back to the top
    s.frame(3);
    NEAR(s.info().scroll, 0, 0.6);
    s.up();
    s.frame(3);

    // content that fits does not scroll
    SW f({.pos = {50, 50}, .width = 300}, 2);
    f.frame(5);
    NEAR(f.info().max_scroll, 0, 1e-3);
    f.move({200, 100});
    f.frame(2);
    f.ui.io.mouse_wheel = -5;
    f.frame(30);
    NEAR(f.info().scroll, 0, 1e-3);
}

static void testResize() {
    SW s({.pos = {50, 50}, .width = 300}, 3);
    s.frame(5);
    WindowInfo a = s.info();
    NEAR(a.size.x, 300, 0.5);
    NEAR(a.max_scroll, 0, 1e-3);

    // cursor shapes over the three resize zones and elsewhere
    s.move({a.pos.x + a.size.x - 5, a.pos.y + a.size.y - 5});
    s.frame(2);
    CHECK(s.ui.cursor() == Cursor::ResizeNWSE);
    s.move({a.pos.x + a.size.x - 2, a.pos.y + 60});
    s.frame(2);
    CHECK(s.ui.cursor() == Cursor::ResizeEW);
    s.move({a.pos.x + 60, a.pos.y + a.size.y - 2});
    s.frame(2);
    CHECK(s.ui.cursor() == Cursor::ResizeNS);
    s.move({a.pos.x + 60, a.pos.y + 60});
    s.frame(2);
    CHECK(s.ui.cursor() == Cursor::Arrow);

    // right edge: width only, height stays automatic
    s.drag({a.pos.x + a.size.x - 2, a.pos.y + 60}, {a.pos.x + a.size.x - 2 + 50, a.pos.y + 60});
    WindowInfo b = s.info();
    NEAR(b.size.x, 350, 1.0);
    NEAR(b.size.y, a.size.y, 0.5);
    NEAR(s.items[0].width(), b.size.x - 2 * s.ui.style.resolve("window", "", 0).padding.x, 1.0);  // widgets follow the new width

    // bottom edge: height only
    s.drag({b.pos.x + 60, b.pos.y + b.size.y - 2}, {b.pos.x + 60, b.pos.y + b.size.y - 2 + 70});
    WindowInfo c = s.info();
    NEAR(c.size.x, 350, 1.0);
    NEAR(c.size.y, b.size.y + 70, 1.0);

    // corner: both
    s.drag({c.pos.x + c.size.x - 5, c.pos.y + c.size.y - 5}, {c.pos.x + c.size.x - 5 + 30, c.pos.y + c.size.y - 5 + 20});
    WindowInfo d = s.info();
    NEAR(d.size.x, 380, 1.0);
    NEAR(d.size.y, c.size.y + 20, 1.0);

    // minimum size, and content that no longer fits scrolls
    s.drag({d.pos.x + d.size.x - 5, d.pos.y + d.size.y - 5}, {-2000, -2000});
    WindowInfo e = s.info();
    NEAR(e.size.x, 160, 0.5);
    NEAR(e.size.y, 80, 0.5);  // title 40 + 40
    CHECK(e.max_scroll > 20);
    // a button that is clipped away cannot be clicked: last item sits below the window bottom
    s.click({s.items[2].center().x, s.items[2].center().y});
    CHECK(s.clicks == 0);

    // growing again reveals everything and scrolling resets
    s.drag({e.pos.x + e.size.x - 5, e.pos.y + e.size.y - 5}, {e.pos.x + e.size.x - 5 + 300, e.pos.y + e.size.y - 5 + 300});
    WindowInfo g = s.info();
    CHECK(g.size.y > 300);
    NEAR(g.max_scroll, 0, 1e-3);
    NEAR(g.scroll, 0, 1e-3);

    // resizable = false: grip and edges do nothing
    SW fixed({.pos = {50, 50}, .width = 300, .resizable = false}, 3);
    fixed.frame(5);
    WindowInfo f0 = fixed.info();
    fixed.drag({f0.pos.x + f0.size.x - 5, f0.pos.y + f0.size.y - 5}, {f0.pos.x + 400, f0.pos.y + 400});
    NEAR(fixed.info().size.x, 300, 0.5);
    NEAR(fixed.info().size.y, f0.size.y, 0.5);
}


// ---------------------------------------------------------------- generic scene harness
struct Scene {
    Context ui;
    std::function<void()> body;
    WindowOpts wo{.pos = {20, 20}, .width = 300};
    Scene() {
        loadExampleFonts(ui.fonts);
        ui.style.addCss(theme::dark());
        ui.io.display_size = {800, 600};
    }
    void frame(int k = 1) {
        for (int f = 0; f < k; ++f) {
            ui.newFrame();
            if (auto _ = ui.window("W", wo)) {
                body();
            }
            ui.render();
            ui.io.mouse_wheel = ui.io.mouse_wheel_x = 0;  // wheel is a per-frame event
        }
    }
    WindowInfo info() { WindowInfo wi; CHECK(ui.windowInfo("W", wi)); return wi; }
    void move(Vec2 p) { ui.io.mouse_pos = p; }
    void down() { ui.io.mouse_down[0] = true; }
    void up() { ui.io.mouse_down[0] = false; }
    void click(Vec2 p) { move(p); frame(2); down(); frame(2); up(); frame(2); }
    void drag(Vec2 a, Vec2 b) { move(a); frame(2); down(); frame(2); move(b); frame(3); up(); frame(3); }
    void key(Key k, int n = 1) { for (int i = 0; i < n; ++i) ui.io.addKey(k); frame(1); }
    void type(const char* u8) { ui.io.addUtf8(u8); frame(1); }
};

static void testHorizontalScroll() {
    Scene s;
    int clicks = 0;
    Rect wide;
    s.body = [&] {
        s.ui.label("row");
        clicks += s.ui.button("Wide##w", {.width = 700});
        wide = s.ui.lastItemRect();
    };
    s.frame(5);
    WindowInfo a = s.info();
    CHECK(a.max_scroll_x > 300);
    NEAR(a.scroll_x, 0, 1e-3);
    NEAR(a.max_scroll, 0, 1e-3);  // vertically everything fits

    // plain wheel over a window that only scrolls sideways moves sideways; a notch is 48px
    s.move({150, 100});
    s.frame(2);
    s.ui.io.mouse_wheel = -1;
    s.frame(60);
    NEAR(s.info().scroll_x, 48, 0.6);
    // true horizontal wheel
    s.ui.io.mouse_wheel_x = 2;
    s.frame(60);
    NEAR(s.info().scroll_x, 48 + 96, 0.6);
    s.ui.io.mouse_wheel_x = -50;
    s.frame(80);
    NEAR(s.info().scroll_x, 0, 0.6);
    s.ui.io.mouse_wheel = -100;
    s.frame(80);
    NEAR(s.info().scroll_x, a.max_scroll_x, 0.6);

    // the wide button slid left: its right part is still clickable, the left part is gone
    Rect r = wide;
    CHECK(r.min.x < a.pos.x);                      // scrolled out on the left
    s.click({r.max.x - 20, r.center().y});
    CHECK(clicks == 1);
    s.click({r.min.x + 10, r.center().y});          // far left of the window: not part of the window
    CHECK(clicks == 1);

    // scrollbar: drag the thumb to the far left
    WindowInfo b = s.info();
    float barY = b.pos.y + b.size.y - 4 - 3;
    float thumbX = b.pos.x + b.size.x - 40;
    s.drag({thumbX, barY}, {-500, barY});
    NEAR(s.info().scroll_x, 0, 0.6);
    // shift + wheel on a window that scrolls both ways goes sideways
    Scene t;
    t.body = [&] {
        for (int i = 0; i < 20; ++i) t.ui.label("line");
        t.ui.button("Wide2##w", {.width = 700});
    };
    t.wo.max_height = 200;
    t.frame(5);
    CHECK(t.info().max_scroll > 50 && t.info().max_scroll_x > 300);
    t.move({150, 120});
    t.frame(2);
    t.ui.io.shift = true;
    t.ui.io.mouse_wheel = -1;
    t.frame(60);
    NEAR(t.info().scroll_x, 48, 0.6);
    NEAR(t.info().scroll, 0, 1e-3);
    t.ui.io.shift = false;
    t.ui.io.mouse_wheel = -1;
    t.frame(60);
    NEAR(t.info().scroll, 48, 0.6);
}

static void testChild() {
    Scene s;
    int clicked = -1;
    std::vector<Rect> rows(30);
    Rect childRect;
    s.body = [&] {
        s.ui.label("top");
        if (auto _ = s.ui.child("c", {0, 120})) {
            childRect = s.ui.lastItemRect();
            for (int i = 0; i < 30; ++i) {
                char b[16];
                std::snprintf(b, sizeof b, "Row %d", i);
                if (s.ui.selectable(b, false)) clicked = i;
                rows[i] = s.ui.lastItemRect();
            }
        }
        childRect = s.ui.lastItemRect();
        s.ui.label("bottom");
    };
    s.frame(6);
    // the child is a fixed-size box in the window flow: the window itself needs no scrolling
    NEAR(childRect.height(), 120, 0.5);
    NEAR(s.info().max_scroll, 0, 1e-3);
    // rows outside the child's box are clipped away and cannot be clicked
    CHECK(rows[10].min.y > childRect.max.y);
    s.click(rows[10].center());
    CHECK(clicked == -1);
    s.click(rows[1].center());
    CHECK(clicked == 1);

    // wheel scrolls the child (not the window), 48px per notch
    s.move(childRect.center());
    s.frame(2);
    s.ui.io.mouse_wheel = -1;
    s.frame(60);
    float y0 = rows[0].min.y;
    s.ui.io.mouse_wheel = 1;
    s.frame(60);
    float y1 = rows[0].min.y;
    NEAR(y1 - y0, 48, 0.6);  // down 1 notch (-48) then up 1 notch (+48) relative to the shifted position
    NEAR(s.info().scroll, 0, 1e-3);
    // after scrolling down the previously hidden row 5 is clickable
    s.ui.io.mouse_wheel = -3;
    s.frame(80);
    clicked = -1;
    s.click(rows[5].center());
    CHECK(clicked == 5 || clicked == 4 || clicked == 6);  // visible rows only
    CHECK(clicked != -1);

    // at the end of the child the wheel chains to the parent window (when it can scroll)
    Scene t;
    t.wo.max_height = 260;
    Rect cr;
    t.body = [&] {
        for (int i = 0; i < 6; ++i) t.ui.label("filler");
        if (auto _ = t.ui.child("c", {0, 100})) {
            for (int i = 0; i < 8; ++i) t.ui.selectable("row", false, {});
        }
        cr = t.ui.lastItemRect();
        for (int i = 0; i < 6; ++i) t.ui.label("tail");
    };
    t.frame(6);
    CHECK(t.info().max_scroll > 30);
    t.move(cr.center());
    t.frame(2);
    t.ui.io.mouse_wheel = -100;
    t.frame(80);  // child hits its end, then the window scrolls
    t.ui.io.mouse_wheel = -100;
    t.frame(80);
    CHECK(t.info().scroll > 5);
}

static void testListBox() {
    Scene s;
    int sel = -1;
    bool changed = false;
    std::vector<std::string> items;
    for (int i = 0; i < 20; ++i) items.push_back("Item " + std::to_string(i));
    items[3] = "A very very long item that is wider than the list box so it scrolls sideways ........";
    Rect lr;
    s.body = [&] {
        changed |= s.ui.listBox("list", sel, items, {.height = 150});
        lr = s.ui.lastItemRect();
    };
    s.frame(6);
    NEAR(lr.height(), 150, 0.5);
    // click selects
    s.click({lr.min.x + 30, lr.min.y + 20});
    CHECK(changed);
    CHECK(sel == 0);
    int first = sel;
    // keyboard: Down moves, Up moves back, Home/End jump, clamped at the ends
    s.key(Key::Down);
    CHECK(sel == first + 1);
    s.key(Key::Up);
    CHECK(sel == first);
    s.key(Key::End);
    CHECK(sel == 19);
    s.key(Key::Down, 3);
    CHECK(sel == 19);
    s.frame(60);
    // the list scrolled so that the last item is visible: Home brings the first one back
    s.key(Key::Home);
    CHECK(sel == 0);
    s.frame(80);
    // arrows do nothing without focus
    s.click({700, 500});
    s.key(Key::Down);
    CHECK(sel == 0);
    // wide item makes the list scroll sideways
    s.move({lr.min.x + 30, lr.min.y + 30});
    s.frame(2);
    s.ui.io.mouse_wheel_x = 100;
    s.frame(80);
    CHECK(s.ui.wantCaptureMouse());
    // selection is drawn: the checked item style differs from a plain one (accent-ish background)
    CHECK(s.ui.style.resolve("item", "", StateChecked).background.r != s.ui.style.resolve("item", "", 0).background.r ||
          s.ui.style.resolve("item", "", StateChecked).background.b != s.ui.style.resolve("item", "", 0).background.b);
}

// ---------------------------------------------------------------- text editing
struct Field {
    Scene s;
    std::string text;
    bool multiline;
    Rect r;
    explicit Field(bool ml, std::string init = {}, bool wrap = true, float width = 300, float height = 110)
        : text(std::move(init)), multiline(ml) {
        s.wo.width = width + 60;
        s.body = [this, wrap, width, height] {
            if (multiline) s.ui.inputMultiline("Edit##f", text, {.width = width, .height = height, .wrap = wrap});
            else s.ui.inputText("Edit##f", text, {.width = width});
            r = s.ui.lastItemRect();
        };
        s.frame(4);
        s.click({r.min.x + 8, r.center().y});  // focus
    }
    float pad() { return 12.f; }
    // x position of the caret after n bytes of the first line (approximation through the font)
    float xOf(const std::string& prefix) { return r.min.x + s.ui.style.resolve("input", "", 0).padding.x + s.ui.fonts.measure(prefix, s.ui.style.resolve("input", "", 0).font_size).x; }
};

static void testTextSelection() {
    Field f(false, "hello world foo");
    f.s.key(Key::End);
    CHECK(f.text == "hello world foo");
    // shift+Left x3 selects "foo", typing replaces it
    f.s.ui.io.shift = true;
    f.s.key(Key::Left, 3);
    f.s.ui.io.shift = false;
    f.s.type("bar");
    CHECK(f.text == "hello world bar");
    // Ctrl+A, Ctrl+C then End, Ctrl+V pastes the whole text again
    f.s.ui.io.ctrl = true;
    f.s.key(Key::A);
    f.s.key(Key::C);
    f.s.ui.io.ctrl = false;
    f.s.key(Key::End);
    f.s.ui.io.ctrl = true;
    f.s.key(Key::V);
    f.s.ui.io.ctrl = false;
    CHECK(f.text == "hello world barhello world bar");
    // Ctrl+X cuts the selection
    f.s.ui.io.ctrl = true;
    f.s.key(Key::A);
    f.s.key(Key::X);
    CHECK(f.text.empty());
    f.s.key(Key::V);  // and pastes it back
    f.s.ui.io.ctrl = false;
    CHECK(f.text == "hello world barhello world bar");

    // external clipboard callbacks are used when installed
    std::string clip = "from outside";
    f.s.ui.io.clipboard_get = [&] { return clip; };
    f.s.ui.io.clipboard_set = [&](const std::string& t) { clip = t; };
    f.s.ui.io.ctrl = true;
    f.s.key(Key::A);
    f.s.key(Key::C);
    CHECK(clip == "hello world barhello world bar");
    clip = "line1\r\nline2\tx";
    f.s.key(Key::A);
    f.s.key(Key::V);
    f.s.ui.io.ctrl = false;
    CHECK(f.text == "line1 line2 x");  // single line: newlines and tabs become spaces, CR dropped

    // Ctrl+Left / Ctrl+Backspace / Ctrl+Delete work by word
    f.text = "alpha beta gamma";
    f.s.key(Key::End);
    f.s.ui.io.ctrl = true;
    f.s.key(Key::Backspace);
    CHECK(f.text == "alpha beta ");
    f.s.key(Key::Left);
    f.s.key(Key::Delete);
    CHECK(f.text == "alpha ");
    f.s.ui.io.ctrl = false;

    // Hangul is edited per character, not per byte
    f.text = "가나다";
    f.s.key(Key::End);
    f.s.key(Key::Backspace);
    CHECK(f.text == "가나");
    f.s.key(Key::Left);
    f.s.type("라");
    CHECK(f.text == "가라나");
    f.s.key(Key::Delete);
    CHECK(f.text == "가라");
}

static void testMouseSelection() {
    Field f(false, "one two three");
    // double click selects a word: replace "two"
    Vec2 p{f.xOf("one t"), f.r.center().y};
    f.s.move(p);
    f.s.frame(30);  // let any previous click expire
    f.s.down(); f.s.frame(1); f.s.up(); f.s.frame(1);
    f.s.down(); f.s.frame(1); f.s.up(); f.s.frame(1);
    f.s.type("2");
    CHECK(f.text == "one 2 three");

    // triple click selects the whole line
    f.text = "one two three";
    f.s.move({f.xOf("one"), f.r.center().y});
    f.s.frame(30);
    for (int i = 0; i < 3; ++i) { f.s.down(); f.s.frame(1); f.s.up(); f.s.frame(1); }
    f.s.type("x");
    CHECK(f.text == "x");

    // drag selects: from before "two" to after it, then delete
    f.text = "one two three";
    f.s.frame(40);
    f.s.drag({f.xOf("one "), f.r.center().y}, {f.xOf("one two"), f.r.center().y});
    f.s.key(Key::Backspace);
    CHECK(f.text == "one  three");

    // shift+click extends the selection from the caret
    f.text = "abcdef";
    f.s.frame(40);
    f.s.click({f.xOf("a") , f.r.center().y});
    f.s.frame(40);
    f.s.ui.io.shift = true;
    f.s.click({f.xOf("abcd"), f.r.center().y});
    f.s.ui.io.shift = false;
    f.s.key(Key::Delete);
    CHECK(f.text.size() < 6 && f.text.front() == 'a' && f.text.back() == 'f');  // a range between the two clicks was removed
}

static void testMultiline() {
    Field f(true, "first\nsecond line\nthird");
    f.s.ui.io.ctrl = true;
    f.s.key(Key::End);
    f.s.ui.io.ctrl = false;
    CHECK(f.text == "first\nsecond line\nthird");
    // Enter inserts a newline and keeps focus
    f.s.key(Key::Enter);
    f.s.type("4th");
    CHECK(f.text == "first\nsecond line\nthird\n4th");
    CHECK(f.s.ui.wantCaptureKeyboard());
    // Up/Down move between lines and remember the column: from col 9 of "second line" to short "third" and back
    f.s.key(Key::Up);   // on "third", column clamped (3 chars of "4th" -> col 3)
    f.s.type("X");
    // the caret keeps its pixel x, so it lands on the closest boundary of "third" (font dependent: after "thi" or "thir")
    CHECK(f.text == "first\nsecond line\nthiXrd\n4th" || f.text == "first\nsecond line\nthirXd\n4th");
    f.text = "first\nsecond line\nab\nsecond line";
    f.s.ui.io.ctrl = true; f.s.key(Key::End); f.s.ui.io.ctrl = false;
    f.s.key(Key::Left, 2);        // column 9 on the last line
    f.s.key(Key::Up);             // "ab": clamped to its end
    f.s.key(Key::Up);             // "second line": back to column 9
    f.s.type("#");
    CHECK(f.text == "first\nsecond li#ne\nab\nsecond line" || f.text == "first\nsecond lin#e\nab\nsecond line" ||
          f.text == "first\nsecond l#ine\nab\nsecond line");
    // Home/End are per line, Ctrl+Home/End per document
    f.text = "aa\nbb\ncc";
    f.s.ui.io.ctrl = true; f.s.key(Key::Home); f.s.ui.io.ctrl = false;
    f.s.key(Key::Down);
    f.s.key(Key::End);
    f.s.type("!");
    CHECK(f.text == "aa\nbb!\ncc");
    f.s.key(Key::Home);
    f.s.type("^");
    CHECK(f.text == "aa\n^bb!\ncc");
    // pasting keeps newlines in a multiline field
    std::string clip = "x\r\ny";
    f.s.ui.io.clipboard_get = [&] { return clip; };
    f.s.ui.io.ctrl = true; f.s.key(Key::V); f.s.ui.io.ctrl = false;
    CHECK(f.text.find("x\ny") != std::string::npos);
    CHECK(f.text.find('\r') == std::string::npos);

    // many lines: a vertical scrollbar appears and the caret stays visible when moving down
    std::string many;
    for (int i = 0; i < 40; ++i) many += "line " + std::to_string(i) + "\n";
    Field g(true, many);
    g.s.ui.io.ctrl = true; g.s.key(Key::End); g.s.ui.io.ctrl = false;
    g.s.frame(5);
    CHECK(g.s.ui.imeRect().max.y <= g.r.max.y + 1);
    CHECK(g.s.ui.imeRect().min.y >= g.r.min.y - 1);
    // wheel over the field scrolls the field, not the window
    g.s.move(g.r.center());
    g.s.frame(2);
    g.s.ui.io.mouse_wheel = 100;
    g.s.frame(80);
    NEAR(g.s.info().scroll, 0, 1e-3);
    // a long line makes the field scroll sideways to keep the caret visible
    Field h(true, "", false);  // wrap off: the field scrolls sideways to keep the caret visible
    h.s.type("0123456789012345678901234567890123456789012345678901234567890123456789");
    CHECK(h.s.ui.imeRect().max.x <= h.r.max.x + 1);
}

static void ctrl(Field& f, Key k, bool shift = false) {
    f.s.ui.io.ctrl = true;
    f.s.ui.io.shift = shift;
    f.s.key(k);
    f.s.ui.io.ctrl = false;
    f.s.ui.io.shift = false;
}

static void testUndoRedo() {
    // typing runs merge into one step; undo and redo walk through them
    Field f(false, "");
    f.s.type("a"); f.s.type("b"); f.s.type("c");
    CHECK(f.text == "abc");
    ctrl(f, Key::Z);
    CHECK(f.text.empty());
    ctrl(f, Key::Z);               // nothing left: harmless
    CHECK(f.text.empty());
    ctrl(f, Key::Z, true);         // Ctrl+Shift+Z = redo
    CHECK(f.text == "abc");
    ctrl(f, Key::Z);
    ctrl(f, Key::Y);               // Ctrl+Y = redo
    CHECK(f.text == "abc");

    // moving the caret ends a run: "ab", Left, "X" are two steps
    ctrl(f, Key::Z);
    f.s.type("a"); f.s.type("b");
    f.s.key(Key::Left);
    f.s.type("X");
    CHECK(f.text == "aXb");
    ctrl(f, Key::Z);
    CHECK(f.text == "ab");
    ctrl(f, Key::Z);
    CHECK(f.text.empty());

    // a run of Backspace is one step
    f.s.type("hello");
    f.s.key(Key::End);
    f.s.key(Key::Backspace, 3);
    CHECK(f.text == "he");
    ctrl(f, Key::Z);
    CHECK(f.text == "hello");
    ctrl(f, Key::Z);
    CHECK(f.text.empty());
    ctrl(f, Key::Y);
    CHECK(f.text == "hello");
    ctrl(f, Key::Y);
    CHECK(f.text == "he");

    // replacing a selection: undo restores the text and the selection
    ctrl(f, Key::Z);
    ctrl(f, Key::Z);
    f.s.type("one two");
    f.s.ui.io.shift = true;
    f.s.key(Key::Left, 3);
    f.s.ui.io.shift = false;
    f.s.type("2");
    CHECK(f.text == "one 2");
    ctrl(f, Key::Z);
    CHECK(f.text == "one two");
    f.s.type("!");                 // "two" is selected again, so this replaces it
    CHECK(f.text == "one !");
    ctrl(f, Key::Z);

    // a new edit after an undo clears the redo history
    ctrl(f, Key::Z);
    f.s.type("a");
    ctrl(f, Key::Z);
    f.s.type("b");
    ctrl(f, Key::Y);
    CHECK(f.text == "b");

    // cut can be undone
    ctrl(f, Key::A);
    ctrl(f, Key::X);
    CHECK(f.text.empty());
    ctrl(f, Key::Z);
    CHECK(f.text == "b");

    // Hangul syllables undo as one run too (undoing the cut selected "b" again, so move the caret first)
    f.s.key(Key::End);
    f.s.type("한"); f.s.type("글");
    CHECK(f.text == "b한글");
    ctrl(f, Key::Z);
    CHECK(f.text == "b");

    // the application replaced the text behind our back: the history is dropped, nothing breaks
    f.s.type("xyz");
    f.text = "completely different";
    ctrl(f, Key::Z);
    CHECK(f.text == "completely different");
    ctrl(f, Key::Y);
    CHECK(f.text == "completely different");

    // while an IME composition is active the keys belong to the IME
    f.s.type("q");
    f.s.ui.io.setComposition("한", 1);
    f.s.frame(2);
    std::string before = f.text;
    ctrl(f, Key::Z);
    CHECK(f.text == before);
    f.s.ui.io.setComposition("", 0);
    f.s.frame(2);

    // multi-line: Enter is its own step
    Field m(true, "");
    m.s.type("a");
    m.s.key(Key::Enter);
    m.s.type("b");
    CHECK(m.text == "a\nb");
    ctrl(m, Key::Z);
    CHECK(m.text == "a\n");
    ctrl(m, Key::Z);
    CHECK(m.text == "a");
    ctrl(m, Key::Z);
    CHECK(m.text.empty());
}

static void testWrap() {
    const std::string sentence = "the quick brown fox jumps over the lazy dog while the five boxing wizards jump quickly";
    // narrow field: wraps
    Field w(true, sentence, true, 180, 110);
    ctrl(w, Key::Home);
    float y0 = w.s.ui.imeRect().min.y;
    float lh = w.s.ui.fonts.lineHeight(w.s.ui.style.resolve("input", "", 0).font_size);
    ctrl(w, Key::End);
    CHECK(w.s.ui.imeRect().min.y > y0 + 1.5f * lh);            // the end is on the third line or later
    CHECK(w.s.ui.imeRect().max.x <= w.r.max.x + 1);             // and nothing scrolled out sideways

    // the same text in a wide field fits on one line; with wrap off it never wraps either
    Field wide(true, sentence, true, 700, 110);
    ctrl(wide, Key::Home);
    float yw = wide.s.ui.imeRect().min.y;
    ctrl(wide, Key::End);
    NEAR(wide.s.ui.imeRect().min.y, yw, 0.5);
    Field nowrap(true, sentence, false, 180, 110);
    ctrl(nowrap, Key::Home);
    float yn = nowrap.s.ui.imeRect().min.y;
    ctrl(nowrap, Key::End);
    NEAR(nowrap.s.ui.imeRect().min.y, yn, 0.5);

    // Down/Up move between wrapped lines; Home/End work per visual line, and End stays on the wrapped line
    ctrl(w, Key::Home);
    w.s.key(Key::End);
    NEAR(w.s.ui.imeRect().min.y, y0, 0.5);                      // End on line 1 keeps the caret on line 1
    ctrl(w, Key::Home);
    w.s.key(Key::Down);
    NEAR(w.s.ui.imeRect().min.y, y0 + lh, 0.5);
    w.s.key(Key::Up);
    NEAR(w.s.ui.imeRect().min.y, y0, 0.5);

    // breaks happen between words: the start of line 2 is preceded by a space
    w.s.key(Key::Down);
    w.s.key(Key::Home);
    w.s.type("#");
    size_t at = w.text.find('#');
    CHECK(at != std::string::npos && at > 0 && w.text[at - 1] == ' ' && w.text[at + 1] != ' ');
    ctrl(w, Key::Z);
    CHECK(w.text == sentence);

    // selecting across the wrap and copying yields exactly the text (the wrap inserts nothing)
    std::string clip;
    w.s.ui.io.clipboard_set = [&](const std::string& t) { clip = t; };
    w.s.ui.io.clipboard_get = [&] { return clip; };
    ctrl(w, Key::A);
    ctrl(w, Key::C);
    CHECK(clip == sentence);

    // a word wider than the field is broken between characters
    Field longw(true, "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ", true, 180, 110);
    ctrl(longw, Key::Home);
    float yl = longw.s.ui.imeRect().min.y;
    ctrl(longw, Key::End);
    CHECK(longw.s.ui.imeRect().min.y > yl + 0.5f * lh);
    CHECK(longw.s.ui.imeRect().max.x <= longw.r.max.x + 1);

    // triple click selects the whole paragraph, not just the visual line
    Field para(true, sentence + "\nsecond", true, 180, 110);
    const float px = para.r.min.x + 20, py = para.r.min.y + 12 + lh * 0.5f;
    para.s.frame(40);
    para.s.move({px, py});
    para.s.frame(2);
    for (int i = 0; i < 3; ++i) { para.s.down(); para.s.frame(1); para.s.up(); para.s.frame(1); }
    para.s.type("X");
    CHECK(para.text == "X\nsecond");

    // many wrapped lines: scrollbar, caret kept visible, wheel scrolls the field
    std::string many;
    for (int i = 0; i < 30; ++i) many += "word" + std::to_string(i) + " ";
    Field lots(true, many, true, 180, 110);
    ctrl(lots, Key::End);
    CHECK(lots.s.ui.imeRect().max.y <= lots.r.max.y + 1 && lots.s.ui.imeRect().min.y >= lots.r.min.y - 1);
    ctrl(lots, Key::Home);
    CHECK(lots.s.ui.imeRect().min.y >= lots.r.min.y - 1);
}

static void testIme() {
    Field f(false, "ab");
    f.s.key(Key::End);
    CHECK(f.s.ui.wantTextInput());
    float before = f.s.ui.imeRect().min.x;
    // composing: text is untouched, caret rect moves right of the preedit, editing keys are ignored
    f.s.ui.io.setComposition("한", 1);
    f.s.frame(2);
    CHECK(f.text == "ab");
    CHECK(f.s.ui.imeRect().min.x > before + 5);
    f.s.key(Key::Backspace);  // belongs to the IME while composing
    CHECK(f.text == "ab");
    f.s.ui.io.setComposition("한글", 2);
    f.s.frame(2);
    float wide = f.s.ui.imeRect().min.x;
    f.s.ui.io.setComposition("한", 1);
    f.s.frame(2);
    CHECK(f.s.ui.imeRect().min.x < wide);
    // commit: the backend sends the final text and clears the composition
    f.s.ui.io.setComposition("", 0);
    f.s.type("한글");
    CHECK(f.text == "ab한글");
    f.s.key(Key::Backspace);
    CHECK(f.text == "ab한");
    // the preedit is drawn: the draw list gets more vertices while composing than without
    size_t base = f.s.ui.render().vtx.size();
    f.s.ui.io.setComposition("가나다", 3);
    f.s.frame(2);
    size_t comp = f.s.ui.render().vtx.size();
    CHECK(comp > base);
    f.s.ui.io.setComposition("", 0);
    // losing focus ends text input
    f.s.click({700, 500});
    CHECK(!f.s.ui.wantTextInput());
    // a field that is not focused never shows a stale preedit
    f.s.ui.io.setComposition("x", 1);
    f.s.frame(2);
    CHECK(f.text == "ab한");
}

static void testTitleBar() {
    Context ui;
    loadExampleFonts(ui.fonts);
    ui.style.addCss(theme::dark());
    ui.io.display_size = {800, 600};
    bool open = true;
    bool shown = false;
    WindowOpts wo{.pos = {20, 20}, .width = 300, .open = &open, .collapsible = true};
    auto frame = [&](int k = 1) {
        for (int f = 0; f < k; ++f) {
            ui.newFrame();
            {
                auto w = ui.window("T", wo);
                shown = static_cast<bool>(w);
                if (shown) ui.label("hello");
            }
            ui.render();
        }
    };
    auto info = [&] { WindowInfo wi; CHECK(ui.windowInfo("T", wi)); return wi; };
    auto click = [&](Vec2 p) {
        ui.io.mouse_pos = p;
        frame(2);
        ui.io.mouse_down[0] = true;
        frame(2);
        ui.io.mouse_down[0] = false;
        frame(2);
    };

    frame(4);
    CHECK(shown);
    const float full_h = info().size.y;
    CHECK(full_h > 45);

    // the title bar is 40 px: the arrow is centred at x = 40 and the close button at x = 300
    click({40, 40});
    CHECK(!shown);
    NEAR(info().size.y, 40, 0.5);
    NEAR(info().size.x, 300, 0.5);
    CHECK(info().max_scroll < 0.5f && info().max_scroll_x < 0.5f);
    click({40, 40});
    CHECK(shown);
    NEAR(info().size.y, full_h, 0.5);

    click({300, 40});
    CHECK(!open);
    frame(3);
    CHECK(!shown);
    open = true;
    frame(3);
    CHECK(shown);
    NEAR(info().pos.x, 20, 0.5);

    // dragging the title bar moves the window, and pressing on the buttons does not
    ui.io.mouse_pos = {150, 30};
    frame(2);
    ui.io.mouse_down[0] = true;
    frame(2);
    ui.io.mouse_pos = {250, 80};
    frame(3);
    ui.io.mouse_down[0] = false;
    frame(3);
    NEAR(info().pos.x, 120, 1.0);
    NEAR(info().pos.y, 70, 1.0);

    // without a title bar there is no title, no buttons and no dragging
    WindowOpts plain{.pos = {20, 20}, .width = 300, .open = &open, .collapsible = true, .title_bar = false};
    bool pshown = false;
    auto pframe = [&](int k = 1) {
        for (int f = 0; f < k; ++f) {
            ui.newFrame();
            {
                auto w = ui.window("P", plain);
                pshown = static_cast<bool>(w);
                if (pshown) ui.label("hello");
            }
            ui.render();
        }
    };
    pframe(4);
    CHECK(pshown);
    WindowInfo pi;
    CHECK(ui.windowInfo("P", pi));
    CHECK(pi.size.y < full_h - 30);
    ui.io.mouse_pos = {300, 30};
    pframe(2);
    ui.io.mouse_down[0] = true;
    pframe(2);
    ui.io.mouse_down[0] = false;
    pframe(2);
    CHECK(open);
    CHECK(pshown);
    ui.io.mouse_pos = {150, 30};
    pframe(2);
    ui.io.mouse_down[0] = true;
    pframe(2);
    ui.io.mouse_pos = {250, 80};
    pframe(3);
    ui.io.mouse_down[0] = false;
    pframe(3);
    CHECK(ui.windowInfo("P", pi));
    NEAR(pi.pos.x, 20, 0.5);
    NEAR(pi.pos.y, 20, 0.5);
}

static size_t vertexCount(Context& ui) { return ui.render().vtx.size(); }

static void testRadioTabsTree() {
    Scene s;
    int mode = 0, tab = 0;
    bool open = false;
    Rect r0, r1, bar, node, child, after;
    s.body = [&] {
        s.ui.radioButton("A", mode, 0);
        r0 = s.ui.lastItemRect();
        s.ui.radioButton("B", mode, 1);
        r1 = s.ui.lastItemRect();
        s.ui.tabBar("tabs", tab, {"One", "Two", "Three"});
        bar = s.ui.lastItemRect();
        {
            auto tree = s.ui.treeNode("Node", open);
            node = s.ui.lastItemRect();
            if (tree) {
                s.ui.label("child");
                child = s.ui.lastItemRect();
            }
        }
        s.ui.label("after");
        after = s.ui.lastItemRect();
    };
    s.frame(4);
    s.click({r1.min.x + 6, r1.center().y});
    CHECK(mode == 1);
    s.click({r0.min.x + 6, r0.center().y});
    CHECK(mode == 0);
    s.click({r0.min.x + 6, r0.center().y});
    CHECK(mode == 0);

    s.click({bar.min.x + 90, bar.center().y});
    CHECK(tab == 1);
    s.click({bar.min.x + 160, bar.center().y});
    CHECK(tab == 2);
    s.click({bar.min.x + 10, bar.center().y});
    CHECK(tab == 0);

    const float after_closed = after.min.y;
    CHECK(!open);
    s.click({node.min.x + 30, node.center().y});
    CHECK(open);
    s.frame(2);
    CHECK(child.min.x > node.min.x + 10);
    NEAR(after.min.x, bar.min.x, 0.5);
    CHECK(after.min.y > after_closed + 10);
    s.click({node.min.x + 30, node.center().y});
    CHECK(!open);
}

static void testComboAndPopup() {
    Scene s;
    int sel = 0;
    std::vector<std::string> items = {"alpha", "beta", "gamma"};
    Rect field;
    s.body = [&] {
        s.ui.combo("Mode", sel, items);
        field = s.ui.lastItemRect();
    };
    s.frame(4);
    const size_t closed = vertexCount(s.ui);
    const float rowH = s.ui.fonts.lineHeight(14.f) + 10.f;
    const Vec2 first{field.min.x + 30, field.max.y + 2 + 6 + rowH * 0.5f};

    s.click({field.min.x + 20, field.center().y});
    CHECK(vertexCount(s.ui) > closed + 100);
    s.click({first.x, first.y + rowH + 2});
    CHECK(sel == 1);
    CHECK(vertexCount(s.ui) < closed + 100);

    s.click({field.min.x + 20, field.center().y});
    CHECK(vertexCount(s.ui) > closed + 100);
    s.key(Key::Escape);
    s.frame(2);
    CHECK(vertexCount(s.ui) < closed + 100);

    s.click({field.min.x + 20, field.center().y});
    CHECK(vertexCount(s.ui) > closed + 100);
    s.click({700, 500});
    CHECK(vertexCount(s.ui) < closed + 100);
    s.click({field.min.x + 20, field.center().y});
    CHECK(vertexCount(s.ui) > closed + 100);
    s.click({field.min.x + 20, field.center().y});  // the field toggles it closed
    CHECK(vertexCount(s.ui) < closed + 100);
    CHECK(sel == 1);

    Scene p;
    Rect b;
    int inside = 0;
    p.body = [&] {
        if (p.ui.button("Open")) p.ui.openPopup("p");
        b = p.ui.lastItemRect();
        if (auto _ = p.ui.popup("p")) {
            ++inside;
            p.ui.label("inside");
        }
    };
    p.frame(4);
    CHECK(!p.ui.popupOpen("p") && inside == 0);
    p.click(b.center());
    CHECK(p.ui.popupOpen("p") && inside > 0);
    p.click({700, 500});
    CHECK(!p.ui.popupOpen("p"));
    p.click(b.center());
    CHECK(p.ui.popupOpen("p"));
    p.ui.closePopup();
    p.frame(2);
    CHECK(!p.ui.popupOpen("p"));
}

static void testTooltip() {
    Scene s;
    Rect b;
    s.body = [&] {
        s.ui.button("Hover me");
        b = s.ui.lastItemRect();
        s.ui.tooltip("a tooltip");
    };
    s.frame(4);
    const size_t base = vertexCount(s.ui);
    s.move(b.center());
    s.frame(10);
    CHECK(vertexCount(s.ui) <= base + 5);  // not yet: the mouse has not rested long enough
    s.frame(40);
    CHECK(vertexCount(s.ui) > base + 50);
    s.move({700, 500});
    s.frame(3);
    CHECK(vertexCount(s.ui) <= base + 5);
}

static void testMenuBar() {
    Scene s;
    int opened = 0, copied = 0;
    Rect bar;
    s.body = [&] {
        if (auto _ = s.ui.menuBar()) {
            bar = s.ui.lastItemRect();
            if (auto _ = s.ui.menu("File")) {
                if (s.ui.menuItem("Open", "Ctrl+O")) ++opened;
                s.ui.menuItem("Save");
            }
            if (auto _ = s.ui.menu("Edit")) {
                if (s.ui.menuItem("Copy")) ++copied;
            }
        }
        s.ui.label("body");
    };
    s.frame(4);
    const size_t closed = vertexCount(s.ui);
    const float rowH = s.ui.fonts.lineHeight(14.f) + 10.f;
    const float y0 = bar.max.y + 2 + 6 + rowH * 0.5f;
    s.click({bar.min.x + 20, bar.center().y});
    CHECK(vertexCount(s.ui) > closed + 100);
    s.click({bar.min.x + 40, y0});
    CHECK(opened == 1);
    CHECK(vertexCount(s.ui) < closed + 100);
    // with one menu open, moving onto another title opens that one
    s.click({bar.min.x + 20, bar.center().y});
    s.move({bar.min.x + 70, bar.center().y});
    s.frame(3);
    s.click({bar.min.x + 70 + 5, y0});
    CHECK(copied == 1);
    CHECK(opened == 1);
}

static void testColumns() {
    Scene s;
    Rect cell[2][3], after, wide[2];
    s.body = [&] {
        if (auto _ = s.ui.columns(3)) {
            for (int r = 0; r < 2; ++r)
                for (int c = 0; c < 3; ++c) {
                    s.ui.label("cell");
                    cell[r][c] = s.ui.lastItemRect();
                    s.ui.nextColumn();
                }
        }
        s.ui.label("after");
        after = s.ui.lastItemRect();
        if (auto _ = s.ui.columns(2, {1.f, 3.f})) {
            s.ui.button("narrow", {.width = -1});
            wide[0] = s.ui.lastItemRect();
            s.ui.nextColumn();
            s.ui.button("wide", {.width = -1});
            wide[1] = s.ui.lastItemRect();
        }
    };
    s.frame(4);
    NEAR(cell[0][0].min.y, cell[0][2].min.y, 0.5);
    CHECK(cell[0][1].min.x > cell[0][0].min.x + 20 && cell[0][2].min.x > cell[0][1].min.x + 20);
    NEAR(cell[0][1].min.x - cell[0][0].min.x, cell[0][2].min.x - cell[0][1].min.x, 0.5);
    NEAR(cell[1][0].min.x, cell[0][0].min.x, 0.5);
    CHECK(cell[1][0].min.y > cell[0][0].min.y + 10);
    NEAR(after.min.x, cell[0][0].min.x, 0.5);
    CHECK(after.min.y > cell[1][0].max.y);
    NEAR(wide[1].width() / wide[0].width(), 3.0, 0.1);
    CHECK(wide[1].min.x > wide[0].max.x);

    Scene t;
    Rect name1, size1, row2;
    t.body = [&] {
        if (auto _ = t.ui.table({"Name", "Size"})) {
            t.ui.label("a.txt");
            name1 = t.ui.lastItemRect();
            t.ui.nextColumn();
            t.ui.label("12 KB");
            size1 = t.ui.lastItemRect();
            t.ui.nextColumn();
            t.ui.label("b.txt");
            row2 = t.ui.lastItemRect();
            t.ui.nextColumn();
            t.ui.label("3 KB");
            t.ui.nextColumn();
        }
    };
    t.frame(4);
    NEAR(name1.min.y, size1.min.y, 0.5);
    CHECK(size1.min.x > name1.min.x + 20);
    CHECK(row2.min.y > name1.min.y + 10);
    NEAR(row2.min.x, name1.min.x, 0.5);
}

static void testColorEdit() {
    Scene s;
    Color col{1, 0, 0, 1};
    bool changed = false;
    Rect sw;
    s.body = [&] {
        changed |= s.ui.colorEdit("Tint", col);
        sw = s.ui.lastItemRect();
    };
    s.frame(4);
    CHECK(!changed);
    const size_t closed = vertexCount(s.ui);
    s.click({sw.min.x + 10, sw.center().y});
    CHECK(vertexCount(s.ui) > closed + 20);
    // popup: padding 6, the square is 140 px tall and the hue bar follows after 2 px of spacing
    const Vec2 pos{sw.min.x, sw.max.y + 2};
    const float sx = pos.x + 6, sy = pos.y + 6, sw_ = 220.f - 12.f;
    s.click({sx + sw_ * 0.5f, sy + 70.f});
    CHECK(changed);
    NEAR(col.r, 0.5, 0.05);
    NEAR(col.g, 0.25, 0.05);
    NEAR(col.b, 0.25, 0.05);
    const float hy = sy + 140.f + 2.f + 8.f;
    s.click({sx + sw_ * 0.5f, hy});
    NEAR(col.r, 0.25, 0.05);
    NEAR(col.g, 0.5, 0.05);
    NEAR(col.b, 0.5, 0.05);
    NEAR(col.a, 1.0, 1e-6);
}

static void testWindowScope() {
    static_assert(!std::is_copy_constructible_v<Scope>);
    static_assert(!std::is_copy_assignable_v<Scope>);
    Context ui;
    loadExampleFonts(ui.fonts);
    ui.style.addCss(theme::dark());
    ui.io.display_size = {800, 600};
    bool open = true;
    bool a_shown = false, b_shown = false, c_shown = false, moved_ok = false, empty_after_move = false;
    auto frame = [&] {
        ui.newFrame();
        {
            auto a = ui.window("A", {.pos = {20, 20}, .width = 200});
            a_shown = static_cast<bool>(a);
            ui.label("in A");
        }
        if (auto b = ui.window("B", {.pos = {300, 20}, .width = 200})) {
            b_shown = true;
            ui.label("in B");
        }
        {
            auto c = ui.window("C", {.pos = {20, 300}, .width = 200, .open = &open});
            c_shown = static_cast<bool>(c);
        }
        {
            Scope first = ui.window("M", {.pos = {300, 300}, .width = 200});
            Scope second = std::move(first);
            empty_after_move = !first;
            moved_ok = static_cast<bool>(second);
            ui.label("in M");
        }
        ui.render();
    };
    frame();
    frame();
    CHECK(a_shown && b_shown && c_shown);
    CHECK(moved_ok && empty_after_move);
    WindowInfo ia, ib, im;
    CHECK(ui.windowInfo("A", ia) && ui.windowInfo("B", ib) && ui.windowInfo("M", im));
    CHECK(ia.pos.x == 20.f && ib.pos.x == 300.f && im.pos.y == 300.f);
    CHECK(ia.size.x == 200.f && ib.size.x == 200.f);
    open = false;
    frame();
    CHECK(!c_shown);
    CHECK(a_shown && b_shown);
    open = true;
    frame();
    CHECK(c_shown);
}

int main() {
    testScroll();
    testResize();
    testStyle();
    testUtf8();
    testRendering();
    testDrawData();
    testInteraction();
    testWidgets();
    testHorizontalScroll();
    testChild();
    testListBox();
    testTextSelection();
    testMouseSelection();
    testMultiline();
    testIme();
    testUndoRedo();
    testWrap();
    testTitleBar();
    testRadioTabsTree();
    testComboAndPopup();
    testTooltip();
    testMenuBar();
    testColumns();
    testColorEdit();
    testWindowScope();
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
