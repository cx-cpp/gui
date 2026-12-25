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

using namespace cx::gui;
using namespace cx::gui::detail;

static bool is(const Node& n, float x, float y, float w, float h) {
    auto near = [](float a, float b) { return std::fabs(a - b) < 0.01f; };
    return near(n.rect.x, x) && near(n.rect.y, y) && near(n.rect.width, w) && near(n.rect.height, h);
}

static void lay(Node& root, const TextStyle& style = {}) {
    root.measure(style);
    root.place(8, 8);
}

static void testRow() {
    NodePtr root = row(button("A", nullptr), button("B", nullptr), button("C", nullptr));
    lay(*root);
    CHECK(is(*root, 8, 8, 160 * 3 + 16, 28));
    CHECK(is(*root->children[0], 8, 8, 160, 28));
    CHECK(is(*root->children[1], 176, 8, 160, 28));
    CHECK(is(*root->children[2], 344, 8, 160, 28));
}

static void testRowInColumn() {
    bool flag = false;
    NodePtr root = column(row(button("A", nullptr), button("B", nullptr)), checkbox("C", flag));
    lay(*root);
    CHECK(is(*root, 8, 8, 328, 28 + 8 + 28));
    CHECK(is(*root->children[0], 8, 8, 328, 28));
    CHECK(is(*root->children[0]->children[0], 8, 8, 160, 28));
    CHECK(is(*root->children[0]->children[1], 176, 8, 160, 28));
    CHECK(is(*root->children[1], 8, 44, 160, 28));
}

static void testColumnInRow() {
    NodePtr root = row(column(button("A", nullptr), button("B", nullptr)), button("C", nullptr));
    lay(*root);
    CHECK(is(*root, 8, 8, 160 + 8 + 160, 64));
    CHECK(is(*root->children[0], 8, 8, 160, 64));
    CHECK(is(*root->children[0]->children[0], 8, 8, 160, 28));
    CHECK(is(*root->children[0]->children[1], 8, 44, 160, 28));
    CHECK(is(*root->children[1], 176, 8, 160, 28));
}

static void testDeep() {
    NodePtr root = column(row(column(button("A", nullptr), button("B", nullptr)), button("C", nullptr)), button("D", nullptr));
    lay(*root);
    CHECK(is(*root, 8, 8, 328, 64 + 8 + 28));
    CHECK(is(*root->children[0]->children[0]->children[0], 8, 8, 160, 28));
    CHECK(is(*root->children[0]->children[0]->children[1], 8, 44, 160, 28));
    CHECK(is(*root->children[0]->children[1], 176, 8, 160, 28));
    CHECK(is(*root->children[1], 8, 80, 160, 28));

    NodePtr nested = button("X", nullptr);
    for (int i = 0; i < 50; ++i) nested = (i % 2 == 0) ? row(std::move(nested)) : column(std::move(nested));
    lay(*nested);
    CHECK(is(*nested, 8, 8, 160, 28));
}

static void testEmpty() {
    NodePtr r = row();
    NodePtr c = column();
    lay(*r);
    lay(*c);
    CHECK(is(*r, 8, 8, 0, 0));
    CHECK(is(*c, 8, 8, 0, 0));
    NodePtr one = row(row());
    lay(*one);
    CHECK(is(*one, 8, 8, 0, 0));
}

static void testFont() {
    const char* path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    if (!std::ifstream(path).good()) {
        std::printf("note: no font found, font layout check skipped\n");
        return;
    }
    Font font;
    CHECK(font.load(path));
    TextStyle style{&font, 16};
    NodePtr root = row(button("Hi", nullptr), button("Open", nullptr));
    lay(*root, style);
    float w1 = font.measure("Hi", 16) + 24;
    float w2 = font.measure("Open", 16) + 24;
    CHECK(is(*root->children[0], 8, 8, w1, 28));
    CHECK(is(*root->children[1], std::round(8 + w1 + 8), 8, w2, 28));
    CHECK(is(*root, 8, 8, w1 + 8 + w2, 28));

    lay(*root);
    CHECK(is(*root->children[0], 8, 8, 160, 28));
    CHECK(is(*root->children[1], 176, 8, 160, 28));

    TextStyle big{&font, 32};
    lay(*root, big);
    CHECK(is(*root, 8, 8, font.measure("Hi", 32) + 24 + 8 + font.measure("Open", 32) + 24, 44));
}

static Event mouse(EventType type, float x, float y) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    return e;
}

static void click(Ui& ui, float x, float y) {
    ui.handle(mouse(EventType::MouseDown, x, y));
    ui.handle(mouse(EventType::MouseUp, x, y));
}

static void testClicks() {
    Window window("layout", 600, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int a = 0;
    int b = 0;
    int c = 0;
    int d = 0;
    ui.add(column(row(button("A", [&] { ++a; }), button("B", [&] { ++b; }), button("C", [&] { ++c; })), button("D", [&] { ++d; })));
    ui.paint();
    CHECK(ui.drawList().rects().size() == 8);

    click(ui, 88, 22);
    CHECK(a == 1 && b == 0 && c == 0 && d == 0);
    click(ui, 256, 22);
    CHECK(a == 1 && b == 1 && c == 0 && d == 0);
    click(ui, 424, 22);
    CHECK(a == 1 && b == 1 && c == 1 && d == 0);
    click(ui, 88, 58);
    CHECK(a == 1 && b == 1 && c == 1 && d == 1);

    click(ui, 172, 22);
    click(ui, 340, 22);
    click(ui, 588, 22);
    click(ui, 88, 40);
    click(ui, 300, 58);
    CHECK(a == 1 && b == 1 && c == 1 && d == 1);

    ui.handle(mouse(EventType::MouseDown, 88, 22));
    ui.handle(mouse(EventType::MouseUp, 256, 22));
    CHECK(a == 1 && b == 1);
    CHECK(ui.needsRedraw());
}

static void testPaintOrder() {
    Window window("layout", 600, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    bool flag = true;
    ui.add(row(button("A", nullptr), column(button("B", nullptr), checkbox("C", flag))));
    ui.paint();
    const auto& r = ui.drawList().rects();
    CHECK(r.size() == 7);
    CHECK(r[0].x == 8 && r[0].y == 8);
    CHECK(r[2].x == 176 && r[2].y == 8);
    CHECK(r[4].x == 180 && r[4].y == 50);
    CHECK(r[6].x == 183 && r[6].y == 54 && r[6].image);
    CHECK(renderer.pixel(20, 20).r == 246);
    CHECK(renderer.pixel(186, 53).b == 246);
}

int main() {
    testRow();
    testRowInColumn();
    testColumnInRow();
    testDeep();
    testEmpty();
    testFont();
    testClicks();
    testPaintOrder();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
