#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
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

static Font regular;
static Font bold;
static constexpr int kSize = 16;

static float wide(const std::string& s) { return regular.measure(s, kSize); }

static bool near(float a, float b) { return std::fabs(a - b) < 0.05f; }

struct View {
    Window window;
    Renderer renderer{window};
    Ui ui{window, renderer};
    Node* root = nullptr;

    View(NodePtr node, const std::string& css, int width = 400, int height = 300) : window("wrap", width, height) {
        root = node.get();
        ui.setFont(regular, kSize);
        ui.add(std::move(node));
        CHECK(ui.setStyle("window{padding:0;gap:0} label{padding:0} row,column{gap:0}" + css));
        ui.paint();
    }

    std::vector<std::string> lines() const {
        std::vector<std::string> out;
        for (const TextCommand& t : ui.drawList().texts()) out.push_back(t.text);
        return out;
    }
};

using Lines = std::vector<std::string>;

static std::string px(float v) { return std::to_string(v) + "px"; }

static void testWords() {
    View v(label("one two three four"), "label{width:" + px(wide("one two") + 1) + "}");
    CHECK((v.lines() == Lines{"one two", "three", "four"}));
    CHECK(near(v.root->rect.height, 48));
    const auto& t = v.ui.drawList().texts();
    CHECK(near(t[1].y - t[0].y, 16) && near(t[0].y, 0));

    View exact(label("one two"), "label{width:" + px(wide("one two")) + "}");
    CHECK((exact.lines() == Lines{"one two"}));
    View spaces(label("one   two"), "label{width:" + px(wide("one ")) + "}");
    CHECK((spaces.lines() == Lines{"one", "two"}));
}

static void testLongWord() {
    View v(label("abcdefgh"), "label{width:" + px(wide("abc") + 1) + "}");
    CHECK((v.lines() == Lines{"abc", "def", "gh"}));
    View mixed(label("a abcdefgh"), "label{width:" + px(wide("abcd") + 1) + "}");
    CHECK((mixed.lines() == Lines{"a", "abcd", "efgh"}));
    View tiny(label("ab"), "label{width:1px}");
    CHECK((tiny.lines() == Lines{"a", "b"}));
    View utf(label("éééé"), "label{width:" + px(wide("éé") + 1) + "}");
    CHECK((utf.lines() == Lines{"éé", "éé"}));
}

static void testNewlines() {
    View v(label("one\n\ntwo\r\nthree"), "");
    CHECK((v.lines() == Lines{"one", "two", "three"}));
    CHECK(near(v.root->rect.height, 64));
    CHECK(near(v.ui.drawList().texts()[1].y, 32));
    View one(label("one\ntwo"), "label{white-space:nowrap}");
    CHECK((one.lines() == Lines{"one two"}));
}

static void testParents() {
    std::string text = "some words that are too long for the small window";
    View v(column(label(text), button("OK", nullptr)), "", 150, 300);
    CHECK(v.lines().size() > 3);
    const Node& l = *v.root->children[0];
    CHECK(l.rect.width <= 150.01f);
    CHECK(near(l.rect.height, 16 * static_cast<float>(v.lines().size() - 1)));
    CHECK(near(v.root->children[1]->rect.y, l.rect.height));
    for (const TextCommand& t : v.ui.drawList().texts()) CHECK(t.x + wide(t.text) <= 150.05f);

    View cards(row(column(label(text)), column(label(text))), "row{flex-grow:1} column{flex:1}", 300, 300);
    CHECK(near(cards.root->children[0]->rect.width, 150) && near(cards.root->children[1]->rect.x, 150));
    CHECK(near(cards.root->children[0]->children[0]->rect.height, l.rect.height));

    View side(row(button("OK", nullptr), label(text)), "", 200, 300);
    float ok = side.root->children[0]->natural_width;
    CHECK(near(side.root->children[0]->rect.width, ok));
    CHECK(std::fabs(side.root->children[1]->rect.x - ok) <= 0.5f && ok + side.root->children[1]->rect.width <= 200.05f);

    int snug = static_cast<int>(std::ceil(wide("longest") + wide("a fixed button") + 24));
    View whole(row(label("longest word"), button("a fixed button", nullptr)), "", snug, 300);
    CHECK((whole.lines() == Lines{"longest", "word", "a fixed button"}));
    CHECK(whole.root->children[0]->rect.width >= wide("longest") - 0.05f);

    View corner(column(label(text)), "column{flex-grow:1} label{position:absolute;right:10px;top:0}", 150, 300);
    CHECK(near(corner.root->children[0]->rect.width, 140) && near(corner.root->children[0]->rect.x, 0));

    View scrolls(scroll(40, label(text)), "", 150, 300);
    CHECK(scrolls.root->rect.width <= 150.01f);
    for (const TextCommand& t : scrolls.ui.drawList().texts()) CHECK(t.x + wide(t.text) <= 140.05f);
}

static void testLongWordInRow() {
    std::string word(60, 'a');
    std::string css = "row{flex-grow:1} column{flex:1;padding:10px}";
    View cards(row(column(label(word)), column(label("two words"), label("short"))), css, 300, 300);
    CHECK(near(cards.root->children[0]->rect.width, 150) && near(cards.root->children[1]->rect.x, 150));
    for (std::size_t i = 0; i + 3 < cards.ui.drawList().texts().size(); ++i) {
        const TextCommand& t = cards.ui.drawList().texts()[i];
        CHECK(t.x >= 10 && t.x + wide(t.text) <= 140.05f);
    }
    std::string joined;
    for (const std::string& line : cards.lines())
        if (line[0] == 'a') joined += line;
    CHECK(joined == word);

    int roomy = static_cast<int>(wide(word)) + 20 + 100;
    View equal(row(column(label(word)), column(label("two words"))), css, roomy, 300);
    CHECK(near(equal.root->children[0]->rect.width, static_cast<float>(roomy) / 2));
    CHECK(near(equal.root->children[1]->rect.width, static_cast<float>(roomy) / 2));
    View buttons(row(column(button("a wide button that stays whole", nullptr)), column(label("a"))), "column{flex:1}", 260, 300);
    CHECK(near(buttons.root->children[0]->rect.width, wide("a wide button that stays whole") + 24));
    View lines(row(column(label(word)), column(label("two words"))), css + "row{flex-wrap:wrap}", roomy, 300);
    CHECK(near(lines.root->children[0]->rect.y, 0) && lines.root->children[0]->rect.width >= wide(word));

    View pair(row(label("Name"), label(word)), "", 200, 300);
    CHECK(pair.lines()[0] == "Name");
    CHECK(near(pair.root->children[0]->rect.width, wide("Name")));
    CHECK(pair.root->children[1]->rect.x + pair.root->children[1]->rect.width <= 200.55f);

    View nested(row(column(row(column(label(word)), button("OK", nullptr))), column(label(word))), "column{flex:1}", 300, 300);
    CHECK(near(nested.root->children[1]->rect.x, 150));
    const Node& ok = *nested.root->children[0]->children[0]->children[1];
    CHECK(ok.rect.x + ok.rect.width <= 150.55f);

    View box(scroll(40, label(word)), "", 150, 300);
    CHECK(box.root->rect.width <= 150.01f && box.lines().size() > 1);
    View corner(column(label(word)), "column{flex-grow:1} label{position:absolute;left:10px;top:0}", 150, 300);
    CHECK(near(corner.root->children[0]->rect.width, 140));
    View kept(row(column(label(word))), "column{min-width:400px}", 300, 300);
    CHECK(near(kept.root->children[0]->rect.width, 400));
}

static void testLook() {
    View center(label("one three"), "label{text-align:center;width:" + px(wide("three") + 10) + "}");
    const auto& t = center.ui.drawList().texts();
    CHECK(t.size() == 2 && near(t[1].x, 5) && near(t[0].x, (wide("three") + 10 - wide("one")) / 2));

    for (const char* height : {"1.5", "24px", "150%", "1.5em"}) {
        View v(label("one\ntwo"), std::string("label{line-height:") + height + "}");
        CHECK(near(v.root->rect.height, 48));
        CHECK(near(v.ui.drawList().texts()[0].y, 4) && near(v.ui.drawList().texts()[1].y, 28));
    }
    View child(column(label("a")), "column{line-height:2} label{font-size:20px}");
    CHECK(near(child.root->rect.height, 40));
    View fixed(column(label("a")), "column{line-height:2em} label{font-size:20px}");
    CHECK(near(fixed.root->rect.height, 32));
    View plain(button("a", nullptr), "window{line-height:3}");
    CHECK(near(plain.root->rect.height, 28));
}

static void testEllipsis() {
    std::string css = "label{white-space:nowrap;text-overflow:ellipsis;width:" + px(wide("one two...") + 1) + "}";
    View v(label("one two three four"), css);
    CHECK((v.lines() == Lines{"one two..."}));
    View fits(label("one two"), css);
    CHECK((fits.lines() == Lines{"one two"}));
    View shrunk(row(label("one two three four"), button("OK", nullptr)), "label{white-space:nowrap;text-overflow:ellipsis}", 120, 100);
    CHECK(shrunk.root->children[1]->rect.x + shrunk.root->children[1]->rect.width <= 120.05f);
    CHECK(shrunk.lines()[0].find("...") != std::string::npos);
    View over(label("one two three four"), "label{white-space:nowrap}", 60, 100);
    CHECK((over.lines() == Lines{"one two three four"}));
}

static int ink(View& v) {
    int sum = 0;
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < 60; ++x) sum += 255 - v.renderer.pixel(x, y).r;
    return sum;
}

static void testBold() {
    View light(label("word"), "");
    View fake(label("word"), "label{font-weight:bold}");
    CHECK(fake.ui.drawList().texts()[0].heavy && fake.ui.drawList().texts()[0].font == &regular);
    CHECK(ink(fake) > ink(light) * 12 / 10);
    fake.ui.setBoldFont(bold);
    fake.ui.paint();
    CHECK(!fake.ui.drawList().texts()[0].heavy && fake.ui.drawList().texts()[0].font == &bold);
    CHECK(near(fake.root->rect.width, 400) || near(fake.root->rect.width, bold.measure("word", kSize)));
    CHECK(ink(fake) > ink(light) * 12 / 10);

    View inherited(column(label("a"), button("b", nullptr)), "column{font-weight:600} button{font-weight:normal}");
    CHECK(inherited.ui.drawList().texts()[0].heavy && !inherited.ui.drawList().texts()[1].heavy);
    View number(label("a"), "label{font-weight:500}");
    CHECK(!number.ui.drawList().texts()[0].heavy);
}

static void testErrors() {
    Window w("errors", 100, 100);
    Renderer r(w);
    Ui ui(w, r);
    for (const char* css : {"font-weight:heavy", "font-weight:0", "font-weight:700px", "line-height:0", "line-height:-1", "line-height:auto", "line-height:2pt", "white-space:pre", "text-overflow:dots"})
        CHECK(!ui.setStyle(std::string("label{") + css + "}"));
    CHECK(ui.setStyle(":root{--w:bold} label{font-weight:var(--w);line-height:normal;white-space:normal;text-overflow:clip}"));
}

static void testChanges() {
    std::string text = "short";
    View v(column(label(text), button("OK", nullptr)), "", 150, 300);
    float before = v.root->children[1]->rect.y;
    CHECK(!v.ui.needsRedraw());
    text = "a much longer text that needs several lines";
    CHECK(v.ui.needsRedraw());
    v.ui.paint();
    CHECK(v.root->children[1]->rect.y > before + 15);
    CHECK(!v.ui.needsRedraw());
}

static void testDefaultBold() {
    Font found;
    if (!found.loadDefault(true)) std::printf("no bold system font: %s\n", found.error().c_str());
}

int main() {
    if (!regular.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") || !bold.load("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")) {
        std::printf("skipped: DejaVu fonts are missing\n");
        return 0;
    }
    testWords();
    testLongWord();
    testNewlines();
    testParents();
    testLongWordInRow();
    testLook();
    testEllipsis();
    testBold();
    testErrors();
    testChanges();
    testDefaultBold();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
