#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cx/gui/font.hpp>
#include <cx/gui/ui.hpp>
#include <fstream>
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

static bool exists(const std::string& path) { return std::ifstream(path).good(); }

static std::string pick(const char* env, std::vector<std::string> candidates) {
    if (const char* e = std::getenv(env)) candidates.insert(candidates.begin(), e);
    for (const std::string& c : candidates)
        if (exists(c)) return c;
    return "";
}

static bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

static const char* kLatin = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
static const char* kLatinBold = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";

static void testFont(const std::string& latin) {
    Font none;
    CHECK(!none.ok());
    CHECK(none.measure("A", 16) == 0);
    CHECK(none.lineHeight(16) == 0);

    Font bad;
    CHECK(!bad.load("/no/such/font.ttf"));
    CHECK(!bad.ok());
    CHECK(!bad.error().empty());

    {
        std::ofstream("not_a_font.bin", std::ios::binary) << "this is not a font file at all, only text";
        Font garbage;
        CHECK(!garbage.load("not_a_font.bin"));
        CHECK(!garbage.error().empty());
        std::remove("not_a_font.bin");
        std::ofstream("empty_font.bin", std::ios::binary);
        Font empty;
        CHECK(!empty.load("empty_font.bin"));
        std::remove("empty_font.bin");
    }

    Font f;
    CHECK(f.load(latin));
    CHECK(f.ok());
    CHECK(f.error().empty());
    CHECK(f.lineHeight(16) == 16.f);
    CHECK(f.lineHeight(0) == 0.f);

    float a = f.measure("A", 16);
    CHECK(a > 0 && a < 16);
    CHECK(f.measure("", 16) == 0);
    CHECK(near(f.measure("AA", 16), 2 * a));
    CHECK(f.measure("A", 32) > a * 1.9f && f.measure("A", 32) < a * 2.1f);
    CHECK(f.measure("A", 0) == 0);
    CHECK(f.measure("A", -3) == 0);
    CHECK(f.measure("A", 100000) == 0);
    CHECK(f.measure("\xff\xfe", 16) >= 0);
    CHECK(f.measure("\xe2\x82", 16) >= 0);
    CHECK(f.measure("\xf0\x9f\x98\x80", 16) >= 0);
    CHECK(f.measure("가", 16) > 0);

    CHECK(!f.load("/no/such/font.ttf"));
    CHECK(!f.ok());
    CHECK(f.measure("A", 16) == 0);
    CHECK(f.load(latin));
    CHECK(near(f.measure("A", 16), a));
}

struct Canvas {
    Window window{"text", 240, 120};
    Renderer renderer{window};
};

static int lit(Renderer& r, int x0, int y0, int x1, int y1) {
    int n = 0;
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) {
            Color c = r.pixel(x, y);
            if (c.r > 128) ++n;
        }
    return n;
}

static long sumRed(Renderer& r, int x0, int y0, int x1, int y1) {
    long n = 0;
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) n += r.pixel(x, y).r;
    return n;
}

static bool findLit(Renderer& r, int x0, int y0, int x1, int y1, int& fx, int& fy) {
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
            if (r.pixel(x, y).r > 240) {
                fx = x;
                fy = y;
                return true;
            }
    return false;
}

static void render(Canvas& c, const Font& f, const char* text, Color color) {
    DrawList list;
    list.text(f, 10, 10, text, 32, color);
    c.renderer.fill(0, 0, 0);
    c.renderer.draw(list);
}

static void testRenderer(const std::string& latin, const std::string& bold) {
    Canvas c;
    CHECK(c.renderer.ok());
    Font f;
    CHECK(f.load(latin));

    render(c, f, "H", Color{255, 255, 255, 255});
    CHECK(lit(c.renderer, 10, 10, 60, 50) > 20);
    CHECK(lit(c.renderer, 0, 60, 240, 120) == 0);
    CHECK(c.renderer.pixel(200, 100).r == 0);

    long first = sumRed(c.renderer, 0, 0, 80, 60);
    render(c, f, "H", Color{255, 255, 255, 255});
    CHECK(sumRed(c.renderer, 0, 0, 80, 60) == first);

    render(c, f, "H", Color{255, 0, 0, 255});
    int rx = 0;
    int ry = 0;
    CHECK(findLit(c.renderer, 10, 10, 60, 50, rx, ry));
    Color red = c.renderer.pixel(rx, ry);
    CHECK(red.r > 240 && red.g < 20 && red.b < 20);

    render(c, f, "H", Color{255, 255, 255, 128});
    Color half = c.renderer.pixel(rx, ry);
    CHECK(half.r > 100 && half.r < 160);

    render(c, f, "", Color{255, 255, 255, 255});
    CHECK(lit(c.renderer, 0, 0, 240, 120) == 0);
    render(c, f, " ", Color{255, 255, 255, 255});
    CHECK(lit(c.renderer, 0, 0, 240, 120) == 0);

    DrawList zero;
    zero.text(f, 10, 10, "H", 0, Color{255, 255, 255, 255});
    zero.text(f, 10, 10, "H", -5, Color{255, 255, 255, 255});
    c.renderer.fill(0, 0, 0);
    c.renderer.draw(zero);
    CHECK(lit(c.renderer, 0, 0, 240, 120) == 0);

    Font unloaded;
    DrawList none;
    none.text(unloaded, 10, 10, "H", 32, Color{255, 255, 255, 255});
    c.renderer.fill(0, 0, 0);
    c.renderer.draw(none);
    CHECK(lit(c.renderer, 0, 0, 240, 120) == 0);

    render(c, f, "H", Color{255, 255, 255, 255});
    CHECK(findLit(c.renderer, 10, 10, 60, 50, rx, ry));
    DrawList under;
    under.text(f, 10, 10, "H", 32, Color{255, 255, 255, 255});
    under.rect(0, 0, 100, 60, Color{0, 0, 255, 255});
    c.renderer.fill(0, 0, 0);
    c.renderer.draw(under);
    Color covered = c.renderer.pixel(rx, ry);
    CHECK(covered.r == 0 && covered.g == 0 && covered.b == 255);

    DrawList over;
    over.rect(0, 0, 100, 60, Color{0, 0, 255, 255});
    over.text(f, 10, 10, "H", 32, Color{255, 255, 255, 255});
    c.renderer.fill(0, 0, 0);
    c.renderer.draw(over);
    Color above = c.renderer.pixel(rx, ry);
    CHECK(above.r > 240 && above.g > 240 && above.b > 240);

    if (!bold.empty()) {
        render(c, f, "H", Color{255, 255, 255, 255});
        long regular = sumRed(c.renderer, 0, 0, 80, 60);
        CHECK(f.load(bold));
        render(c, f, "H", Color{255, 255, 255, 255});
        long heavier = sumRed(c.renderer, 0, 0, 80, 60);
        CHECK(heavier > regular);
    } else {
        std::printf("note: no bold font found, reload check skipped\n");
    }
}

static void testKorean(const std::string& korean) {
    if (korean.empty()) {
        std::printf("note: no Korean font found, Korean check skipped\n");
        return;
    }
    Canvas c;
    Font f;
    CHECK(f.load(korean));
    CHECK(f.measure("가", 32) > 10);
    CHECK(near(f.measure("가나", 32), 2 * f.measure("가", 32)));
    render(c, f, "가", Color{255, 255, 255, 255});
    CHECK(lit(c.renderer, 10, 10, 60, 50) > 30);
    render(c, f, "가나다", Color{255, 255, 255, 255});
    CHECK(lit(c.renderer, 10, 10, 120, 50) > 60);
}

static Event mouse(EventType type, float x, float y) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    return e;
}

static void testUi(const std::string& latin) {
    Window window("text", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    Font font;
    CHECK(font.load(latin));
    bool flag = false;
    int clicks = 0;

    ui.add(column(button("Hi", [&] { ++clicks; }), checkbox("Ok", flag)));
    ui.paint();
    CHECK(ui.drawList().texts().empty());
    CHECK(ui.drawList().rects().size() == 4);

    ui.setFont(font, 16);
    CHECK(ui.needsRedraw());
    ui.paint();

    float hi = font.measure("Hi", 16);
    float ok = font.measure("Ok", 16);
    const auto& rects = ui.drawList().rects();
    const auto& texts = ui.drawList().texts();
    CHECK(rects.size() == 4);
    CHECK(texts.size() == 2);
    CHECK(near(rects[0].width, hi + 24) && near(rects[0].height, 28));
    CHECK(near(rects[0].x, 8) && near(rects[0].y, 8));
    CHECK(near(rects[2].x, 12) && near(rects[2].y, 50));
    CHECK(texts[0].text == "Hi" && texts[0].size == 16);
    CHECK(near(texts[0].x, 20) && near(texts[0].y, 14));
    CHECK(texts[1].text == "Ok");
    CHECK(near(texts[1].x, 8 + 4 + 16 + 8) && near(texts[1].y, 44 + 6));
    CHECK(ui.drawList().items().size() == 6);

    CHECK(!ui.needsRedraw());
    ui.handle(mouse(EventType::MouseDown, 20, 20));
    ui.handle(mouse(EventType::MouseUp, 20, 20));
    CHECK(clicks == 1);
    ui.handle(mouse(EventType::MouseDown, 20, 50));
    ui.handle(mouse(EventType::MouseUp, 20, 50));
    CHECK(flag);
    ui.paint();

    bool changed = false;
    for (int y = 8; y < 36 && !changed; ++y)
        for (int x = 8; x < 8 + static_cast<int>(hi) + 24; ++x) {
            Color p = renderer.pixel(x, y);
            if (p.r != 60 || p.g != 64 || p.b != 72) {
                changed = true;
                break;
            }
        }
    CHECK(changed);

    ui.setFont(font, 32);
    ui.paint();
    CHECK(near(ui.drawList().rects()[0].height, 44));
    CHECK(near(ui.drawList().rects()[0].width, font.measure("Hi", 32) + 24));
    (void)ok;

    Window bad_window("bad", 100, 100);
    Renderer bad_renderer(bad_window);
    Ui bad_ui(bad_window, bad_renderer);
    Font unloaded;
    bad_ui.setFont(unloaded, 16);
    bad_ui.add(button("X", nullptr));
    bad_ui.paint();
    CHECK(bad_ui.drawList().texts().empty());
    CHECK(near(bad_ui.drawList().rects()[0].width, 160));
}

static void testLabelText() {
    Window window("label", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    Font font;
    CHECK(font.load(kLatin));
    ui.setFont(font, 16);
    int clicks = 9;
    int hits = 0;
    double ratio = 0.5;
    ui.add(row(label("Clicked ", clicks, " times, ", ratio), button("Go", [&] { ++hits; })));
    ui.paint();
    const auto& t = ui.drawList().texts();
    CHECK(t.size() == 2);
    CHECK(t[0].text == "Clicked 9 times, 0.5");
    CHECK(t[0].x == 8 && t[0].y == t[1].y);
    float before = ui.drawList().rects()[0].x;
    clicks = 1000;
    ui.paint();
    CHECK(ui.drawList().texts()[0].text == "Clicked 1000 times, 0.5");
    CHECK(ui.drawList().rects()[0].x > before);
}

int main() {
    std::string latin = pick("CX_GUI_TEST_FONT", {kLatin});
    if (latin.empty()) {
        std::printf("SKIPPED: no font found; set CX_GUI_TEST_FONT to a TTF file\n");
        return 77;
    }
    std::string bold = pick("CX_GUI_TEST_FONT_BOLD", {kLatinBold});
    std::string korean = pick("CX_GUI_TEST_FONT_KOREAN", {"/usr/share/fonts/truetype/nanum/NanumGothic.ttf", "/usr/share/fonts/truetype/nanum/NanumBarunGothic.ttf"});

    testFont(latin);
    testRenderer(latin, bold);
    testKorean(korean);
    testUi(latin);
    testLabelText();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
