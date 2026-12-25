#include <cstdio>
#include <cstdlib>
#include <cx/gui/ui.hpp>
#include <filesystem>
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
#define RECT(n, x, y, w, h) checkRect(__LINE__, (n)->rect, x, y, w, h)

using namespace cx::gui;
using namespace cx::gui::detail;

static void checkPixel(int line, Color c, int r, int g, int b) {
    if (std::abs(c.r - r) <= 3 && std::abs(c.g - g) <= 3 && std::abs(c.b - b) <= 3) return;
    std::printf("FAILED line %d: pixel %d %d %d, want %d %d %d\n", line, c.r, c.g, c.b, r, g, b);
    ++failed;
}

static void checkRect(int line, const Rect& a, float x, float y, float w, float h) {
    if (std::abs(a.x - x) < 0.1f && std::abs(a.y - y) < 0.1f && std::abs(a.width - w) < 0.1f && std::abs(a.height - h) < 0.1f) return;
    std::printf("FAILED line %d: rect %g %g %g %g, want %g %g %g %g\n", line, a.x, a.y, a.width, a.height, x, y, w, h);
    ++failed;
}

static void put32(std::string& s, unsigned v) {
    for (int i = 24; i >= 0; i -= 8) s += static_cast<char>(v >> i & 255);
}

static void savePng(const std::string& path, int w, int h, Color (*at)(int, int)) {
    std::string raw;
    for (int y = 0; y < h; ++y) {
        raw += '\0';
        for (int x = 0; x < w; ++x) {
            Color c = at(x, y);
            for (unsigned char v : {c.r, c.g, c.b, c.a}) raw += static_cast<char>(v);
        }
    }
    std::string z = "\x78\x01";
    unsigned a = 1, b = 0;
    for (std::size_t i = 0; i < raw.size(); i += 60000) {
        std::size_t n = std::min<std::size_t>(60000, raw.size() - i);
        z += static_cast<char>(i + n == raw.size());
        z += static_cast<char>(n & 255);
        z += static_cast<char>(n >> 8);
        z += static_cast<char>(~n & 255);
        z += static_cast<char>(~n >> 8 & 255);
        z += raw.substr(i, n);
    }
    for (char c : raw) {
        a = (a + static_cast<unsigned char>(c)) % 65521;
        b = (b + a) % 65521;
    }
    put32(z, b << 16 | a);
    std::string out = "\x89PNG\r\n\x1a\n";
    auto chunk = [&](const std::string& kind, const std::string& data) {
        put32(out, static_cast<unsigned>(data.size()));
        out += kind + data + std::string(4, '\0');
    };
    std::string head;
    put32(head, static_cast<unsigned>(w));
    put32(head, static_cast<unsigned>(h));
    head += std::string("\x08\x06\0\0\0", 5);
    chunk("IHDR", head);
    chunk("IDAT", z);
    chunk("IEND", "");
    std::ofstream(std::filesystem::path(std::u8string(path.begin(), path.end())), std::ios::binary) << out;
}

static const std::string kDir = "cx_gui_test_images";
static const std::string kWide = kDir + "/Wide.png";
static const std::string kClear = kDir + "/clear.png";
static const std::string kTile = kDir + "/tile.png";
static const std::string kKorean = kDir + "/사진 (1).png";

struct Page {
    Window window;
    Renderer renderer{window};
    Ui ui{window, renderer};
    Node* root = nullptr;

    Page(NodePtr node, const std::string& css, bool good = true) : window("image", 300, 200) {
        root = node.get();
        ui.add(std::move(node));
        if (ui.setStyle("window{padding:0; background:black} column{gap:0} row{gap:0} " + css) != good) {
            std::printf("FAILED style: %s\n", ui.styleError().c_str());
            ++failed;
        }
        ui.paint();
    }
    Node* child(std::size_t i) const { return root->children[i].get(); }
};

static void testSizes() {
    Page p(column(image(kWide), style("w", image(kWide)), style("h", image(kWide)), style("m", image(kWide)), style("p", image(kWide))),
           ".w{width:40px} .h{height:10px} .m{max-height:20px} .p{padding:5px; width:50px}");
    RECT(p.child(0), 0, 0, 80, 40);
    RECT(p.child(1), 0, 40, 40, 20);
    RECT(p.child(2), 0, 60, 20, 10);
    RECT(p.child(3), 0, 70, 40, 20);
    RECT(p.child(4), 0, 90, 50, 30);
    PIXEL(p, 10, 10, 255, 0, 0);
    PIXEL(p, 70, 10, 0, 0, 255);
    PIXEL(p, 2, 92, 0, 0, 0);
    PIXEL(p, 7, 97, 255, 0, 0);
    Page big(column(style("box", column(image(kDir + "/big.png"))), row(image(kDir + "/big.png"))), ".box{width:100px}");
    RECT(big.child(0)->children[0], 0, 0, 100, 50);
    RECT(big.child(1)->children[0], 0, 50, 300, 150);
    PIXEL(big, 50, 25, 128, 128, 128);
    PIXEL(big, 150, 125, 128, 128, 128);
}

static void testFit() {
    const std::string box = "image{width:40px; height:40px; ";
    Page fill(column(image(kWide)), box + "}");
    PIXEL(fill, 5, 5, 255, 0, 0);
    PIXEL(fill, 35, 35, 0, 0, 255);
    Page cover(column(image(kWide)), box + "object-fit:cover; object-position:left}");
    PIXEL(cover, 1, 20, 255, 0, 0);
    PIXEL(cover, 38, 20, 255, 0, 0);
    Page right(column(image(kWide)), box + "object-fit:cover; object-position:100% 0}");
    PIXEL(right, 1, 20, 0, 0, 255);
    PIXEL(right, 41, 20, 0, 0, 0);
    Page contain(column(image(kWide)), box + "object-fit:contain}");
    PIXEL(contain, 20, 5, 0, 0, 0);
    PIXEL(contain, 5, 20, 255, 0, 0);
    PIXEL(contain, 20, 35, 0, 0, 0);
    Page down(column(image(kWide)), "image{width:100px; height:100px; object-fit:scale-down}");
    PIXEL(down, 5, 50, 0, 0, 0);
    PIXEL(down, 15, 50, 255, 0, 0);
    Page round(column(image(kWide)), "image{border-radius:20px; border:4px solid lime}");
    PIXEL(round, 1, 1, 0, 0, 0);
    PIXEL(round, 40, 1, 0, 255, 0);
    PIXEL(round, 6, 6, 0, 255, 0);
    PIXEL(round, 20, 20, 255, 0, 0);
    Page ring(column(image(kWide)), "window{background:white} image{width:100px; height:100px; object-fit:cover; object-position:left; border-radius:50%; border:4px solid #c80000}");
    for (int x = 8; x < 92; ++x)
        for (int y = 8; y < 92; ++y)
            if ((x - 49.5) * (x - 49.5) + (y - 49.5) * (y - 49.5) < 47 * 47) CHECK(ring.renderer.pixel(x, y).g < 60);
    Page edge(column(row(image(kWide), image(kWide), image(kWide))), "row{width:100%} image{flex:1; height:41px; object-fit:cover; border-radius:6px}");
    for (int x = 0; x < 300; ++x) CHECK(edge.renderer.pixel(x, 20).r + edge.renderer.pixel(x, 20).b > 250);
    for (int x : {0, 100, 200}) CHECK(edge.renderer.pixel(x, 5).r > 200);
}

static void testAlpha() {
    Page p(column(image(kClear)), "window{background:white}");
    PIXEL(p, 5, 5, 255, 127, 127);
    PIXEL(p, 15, 5, 255, 255, 255);
    Page faded(column(image(kWide)), "window{background:white} image{opacity:0.5; border-radius:10px}");
    PIXEL(faded, 20, 20, 255, 128, 128);
    PIXEL(faded, 0, 0, 255, 255, 255);
    Page scaled(column(image(kClear)), "window{background:white} image{width:200px}");
    for (int x = 0; x < 200; ++x) CHECK(scaled.renderer.pixel(x, 20).r >= 252);
}

static void testBackground() {
    const std::string box = "column{width:80px; height:80px; ";
    Page tile(column(), box + "background:url(" + kTile + ")}");
    for (int y = 0; y < 80; y += 7)
        for (int x = 0; x < 80; x += 7) PIXEL(tile, x, y, x / 4 % 2 ? 255 : 0, 255, 0);
    PIXEL(tile, 81, 5, 0, 0, 0);
    Page once(column(), box + "background:url('" + kTile + "') no-repeat right bottom blue}");
    PIXEL(once, 5, 5, 0, 0, 255);
    PIXEL(once, 73, 77, 0, 255, 0);
    PIXEL(once, 78, 77, 255, 255, 0);
    Page cover(column(), box + "background:URL(\"" + kWide + "\") left/cover}");
    PIXEL(cover, 75, 40, 255, 0, 0);
    Page contain(column(), box + "background:gray; background-image:url(" + kWide + "); background-size:contain; background-repeat:repeat-x; background-position:center}");
    PIXEL(contain, 5, 5, 128, 128, 128);
    PIXEL(contain, 5, 40, 255, 0, 0);
    PIXEL(contain, 75, 40, 0, 0, 255);
    Page sized(column(), box + "background:url(" + kWide + ") 10px 20px / 50% auto no-repeat}");
    PIXEL(sized, 9, 30, 0, 0, 0);
    PIXEL(sized, 11, 21, 255, 0, 0);
    PIXEL(sized, 48, 38, 0, 0, 255);
    PIXEL(sized, 48, 42, 0, 0, 0);
    Page window(column(), "window{background:url(" + kWide + ") center/cover}");
    PIXEL(window, 5, 195, 255, 0, 0);
    PIXEL(window, 295, 5, 0, 0, 255);
    Page reset(column(), box + "background:url(" + kWide + "); background:lime}");
    PIXEL(reset, 5, 5, 0, 255, 0);
    Page variable(column(), ":root{--back:url(" + kWide + ")} " + box + "background:var(--back) no-repeat}");
    PIXEL(variable, 5, 5, 255, 0, 0);
    Page korean(column(image(kKorean)), "window{background:url(\"" + kKorean + "\")}");
    RECT(korean.child(0), 0, 0, 80, 40);
    PIXEL(korean, 100, 5, 255, 0, 0);
}

static void testErrors() {
    Page p(column(image(kDir + "/none.png"), style("sized", image(""))), ".sized{width:30px; height:20px; background:lime}");
    RECT(p.child(0), 0, 0, 0, 0);
    PIXEL(p, 5, 5, 0, 255, 0);
    Page bad(column(image(kDir + "/broken.png")), "button{\ncolor:red;\nbackground:url(" + kDir + "/none.png)}", false);
    CHECK(bad.ui.styleError() == "line 3: cannot open the image: " + kDir + "/none.png");
    CHECK(!bad.ui.setStyle("button{background:url(" + kDir + "/broken.png)}"));
    CHECK(bad.ui.styleError() == "line 1: not a PNG or JPG image: " + kDir + "/broken.png");
    for (const char* value : {"url()", "url(", "url(\"\")", "url(X) url(X)", "url(X) left left", "url(X) top 5px 5px", "url(X) / cover", "url(X) left / ", "url(X) left / red", "url(X) red blue", "url(X) 1em"}) {
        std::string text = value;
        for (std::size_t at; (at = text.find('X')) != std::string::npos;) text.replace(at, 1, kWide);
        if (bad.ui.setStyle("button{background:" + text + "}")) {
            std::printf("FAILED accepted: %s\n", value);
            ++failed;
        }
    }
    CHECK(!bad.ui.setStyle("image{object-fit:big}"));
    CHECK(!bad.ui.setStyle("image{background-size:cover 5px}"));
}

static void testChange() {
    std::string path = kWide;
    Page p(column(image(path)), "");
    CHECK(!p.ui.needsRedraw());
    path = kClear;
    CHECK(p.ui.needsRedraw());
    p.ui.paint();
    RECT(p.child(0), 0, 0, 20, 10);
    CHECK(!p.ui.needsRedraw());
    path = kDir + "/none.png";
    p.ui.paint();
    CHECK(p.child(0)->rect.width == 0 && !p.ui.needsRedraw());
}

static void testStyleFolder() {
    std::ofstream(kDir + "/look.css") << "window{padding:0; background:url(Wide.png)}";
    Page p(column(), "");
    CHECK(p.ui.loadStyle(kDir + "/look.css"));
    p.ui.paint();
    PIXEL(p, 5, 5, 255, 0, 0);
    CHECK(!p.ui.setStyle("window{background:url(Wide.png)}"));
}

int main() {
    std::filesystem::create_directories(kDir);
    auto wide = [](int x, int) { return x < 40 ? Color{255, 0, 0, 255} : Color{0, 0, 255, 255}; };
    savePng(kWide, 80, 40, wide);
    savePng(kKorean, 80, 40, wide);
    savePng(kClear, 20, 10, [](int x, int) { return x < 10 ? Color{255, 0, 0, 128} : Color{0, 0, 0, 0}; });
    savePng(kTile, 8, 4, [](int x, int) { return x < 4 ? Color{0, 255, 0, 255} : Color{255, 255, 0, 255}; });
    savePng(kDir + "/big.png", 1200, 600, [](int x, int y) { return (x + y) % 2 ? Color{255, 255, 255, 255} : Color{0, 0, 0, 255}; });
    std::ofstream(kDir + "/broken.png") << "this is not an image";
    testSizes();
    testFit();
    testAlpha();
    testBackground();
    testErrors();
    testChange();
    testStyleFolder();
    std::filesystem::remove_all(kDir);
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
