#include <cstdio>
#include <cx/gui/ui.hpp>
#include <filesystem>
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

static Font font;

static bool near(float a, float b) { return a > b - 0.01f && a < b + 0.01f; }

static void click(Ui& ui, float x, float y) {
    for (EventType type : {EventType::MouseDown, EventType::MouseUp}) {
        Event e;
        e.type = type;
        e.x = x;
        e.y = y;
        e.button = MouseButton::Left;
        ui.handle(e);
    }
}

static std::vector<RectCommand> images(Ui& ui) {
    ui.paint();
    std::vector<RectCommand> found;
    for (const RectCommand& r : ui.drawList().rects())
        if (r.image) found.push_back(r);
    return found;
}

static bool solid(const RectCommand& r, Color c) {
    const std::vector<unsigned char>& p = r.image->pixels;
    for (std::size_t i = 0; i + 3 < p.size(); i += 4)
        if (p[i + 3] == 255 && p[i] == c.r && p[i + 1] == c.g && p[i + 2] == c.b) return true;
    return false;
}

static int inked(const RectCommand& r) {
    int count = 0;
    for (std::size_t i = 3; i < r.image->pixels.size(); i += 4) count += r.image->pixels[i] > 0;
    return count;
}

static const TextCommand* text(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return &t;
    return nullptr;
}

static void testBuiltin() {
    Window window{"icon", 900, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    std::vector<std::string> names{"file", "file-new", "folder", "folder-open", "save", "download", "upload", "copy", "cut", "paste", "undo", "redo", "edit", "trash", "plus", "minus", "close", "check", "search", "refresh", "settings", "filter", "sort", "arrow-up", "arrow-down", "arrow-left", "arrow-right", "chevron-up", "chevron-down", "chevron-left", "chevron-right", "info", "warning", "error", "success", "help", "menu", "more", "home", "user", "lock", "unlock", "eye", "eye-off"};
    std::vector<NodePtr> icons;
    for (const std::string& name : names) icons.push_back(icon(name));
    ui.add(row(std::move(icons)));
    CHECK(ui.setStyle("window{padding:0} row{gap:2px}"));
    CHECK(ui.iconError().empty());
    std::vector<RectCommand> shown = images(ui);
    CHECK(shown.size() == names.size());
    bool all = true;
    for (const RectCommand& r : shown) all = all && r.width == 16 && r.height == 16 && inked(r) > 20;
    CHECK(all);
    CHECK(shown.size() > 1 && near(shown[0].x, 0) && near(shown[1].x, 18));
    CHECK(shown.size() > 31 && solid(shown[0], Color{31, 35, 40, 255}) && solid(shown[31], Color{59, 108, 246, 255}) && solid(shown[32], Color{217, 119, 6, 255}));
    CHECK(solid(shown[33], Color{229, 72, 77, 255}) && solid(shown[34], Color{22, 163, 74, 255}) && solid(shown[35], Color{107, 114, 128, 255}));
}

static void testUnknown() {
    Window window{"icon", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    ui.add(row(icon("no-such-icon"), label("after")));
    CHECK(ui.setStyle("window{padding:0} row{gap:0}"));
    CHECK(ui.iconError().find("no-such-icon") != std::string::npos);
    CHECK(images(ui).empty());
    const TextCommand* t = text(ui, "after");
    CHECK(t && near(t->x, 16));
}

static void testStyle() {
    Window window{"icon", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    bool never = false;
    ui.add(row(icon("save"), style("big", icon("save")), icon("warning"), style("red", icon("info")), enabled(never, icon("error"))));
    CHECK(ui.setStyle("window{padding:0} row{gap:0} .big { icon-size: 32px; stroke-width: 4px; } icon.warning { color: #00ff00; } .red { color: #ff0000; }"));
    std::vector<RectCommand> shown = images(ui);
    CHECK(shown.size() == 5);
    if (shown.size() == 5) {
        CHECK(near(shown[1].width, 32) && near(shown[1].x, 16));
        CHECK(inked(shown[1]) > inked(shown[0]) * 4);
        CHECK(solid(shown[2], Color{0, 255, 0, 255}) && solid(shown[3], Color{255, 0, 0, 255}) && solid(shown[4], Color{182, 187, 196, 255}));
    }
    CHECK(ui.setStyle("window{padding:0; font-size: 20px} row{gap:0}"));
    shown = images(ui);
    CHECK(!shown.empty() && shown[0].width == 20);
}

static void testButton() {
    Window window{"icon", 600, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    int clicks = 0;
    ui.add(row(button(icon("save"), "Save", [&] { ++clicks; }), button(icon("settings"), [&] { ++clicks; }), style("danger", button(icon("warning"), "Warn", [] {})), button(icon("warning"), "Plain", [] {})));
    CHECK(ui.setStyle("window{padding:0} row{gap:0} button{padding:4px 10px; border-width:0} .danger { color: #ffffff; background: #e5484d; }"));
    std::vector<RectCommand> shown = images(ui);
    const TextCommand* save = text(ui, "Save");
    CHECK(shown.size() == 4 && save);
    if (shown.size() == 4 && save) {
        CHECK(near(shown[0].x, 10) && near(save->x, 10 + 16 + 6));
        CHECK(shown[1].x > save->x + 20);
        CHECK(solid(shown[2], Color{255, 255, 255, 255}) && !solid(shown[2], Color{217, 119, 6, 255}));
        CHECK(solid(shown[3], Color{217, 119, 6, 255}));
        click(ui, shown[1].x + 8, shown[1].y + 8);
        click(ui, shown[0].x, shown[0].y + 8);
    }
    CHECK(clicks == 2);
}

static void testIconOnlyButton() {
    Window window{"icon", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    ui.add(row(button(icon("settings"), [] {}), label("next")));
    CHECK(ui.setStyle("window{padding:0} row{gap:0} button{padding:4px 10px; border-width:0}"));
    std::vector<RectCommand> shown = images(ui);
    const TextCommand* next = text(ui, "next");
    CHECK(shown.size() == 1 && near(shown[0].x, 10) && next && near(next->x, 36));
}

static void testParts() {
    Window window{"icon", 600, 400};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    bool on = false;
    bool open = false;
    int page = 0;
    ui.add(column(toggle(icon("eye"), "Show", on), collapse(icon("settings"), "Settings", label("inside"), open), tabs(page, tab(icon("home"), "Home", label("a")), tab("Plain", label("b")))));
    CHECK(ui.setStyle("window{padding:0} column{gap:0} button icon, toggle icon { icon-size: 18px; }"));
    std::vector<RectCommand> shown = images(ui);
    int icons = 0;
    for (const RectCommand& r : shown) icons += r.width == 18 || r.width == 16;
    CHECK(icons >= 3);
    const TextCommand* show = text(ui, "Show");
    const TextCommand* settings = text(ui, "Settings");
    const TextCommand* home = text(ui, "Home");
    bool eye = false;
    bool gear = false;
    bool house = false;
    for (const RectCommand& r : shown) {
        if (show && r.width == 18 && r.x < show->x && r.x + 18 <= show->x) eye = true;
        if (settings && r.width == 16 && r.x + 16 <= settings->x && r.y < settings->y + 20) gear = true;
        if (home && r.width == 16 && r.x + 16 <= home->x && r.y > (settings ? settings->y + 10 : 0)) house = true;
    }
    CHECK(eye && gear && house);
    if (show) click(ui, show->x, show->y + 8);
    CHECK(on);
}

static void testMenu() {
    Window window{"icon", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    ui.setMenuBar(menuBar(menu("File", item(icon("save"), "Save", "Ctrl+S", [] {}), item("Plain", [] {}))));
    CHECK(ui.setStyle("window{padding:0}"));
    const TextCommand* file = text(ui, "File");
    if (file) click(ui, file->x + 4, file->y + 6);
    const TextCommand* save = text(ui, "Save");
    float save_x = save ? save->x : -1;
    const TextCommand* plain = text(ui, "Plain");
    CHECK(save && plain && near(save_x, plain->x));
    std::vector<RectCommand> shown = images(ui);
    bool before = false;
    for (const RectCommand& r : shown) before = before || (r.width == 16 && r.x + 16 < save_x);
    CHECK(before);
}

static void testFiles() {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / "cx_gui_icon_test";
    std::filesystem::create_directories(folder);
    std::string svg = (folder / "dot.svg").string();
    std::ofstream(svg) << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 10 10\"><circle cx=\"5\" cy=\"5\" r=\"4\" fill=\"#123456\"/></svg>";
    Window window{"icon", 400, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    ui.setFont(font, 16);
    ui.add(row(icon(svg), icon(CX_GUI_SOURCE_DIR "/examples/player/assets/logo.png"), icon((folder / "missing.svg").string())));
    CHECK(ui.setStyle("window{padding:0; color: #ff0000} row{gap:0} icon{icon-size: 20px}"));
    CHECK(ui.iconError().find("missing.svg") != std::string::npos);
    std::vector<RectCommand> shown = images(ui);
    CHECK(shown.size() == 2);
    if (shown.size() == 2) {
        CHECK(shown[0].width == 20 && solid(shown[0], Color{255, 0, 0, 255}));
        CHECK(shown[1].x >= 20 && shown[1].width <= 20 && !solid(shown[1], Color{255, 0, 0, 255}));
    }
    std::filesystem::remove_all(folder);
}

static void testChain() {
    Window window{"icon", 700, 400};
    Renderer renderer{window};
    Ui ui{window, renderer};
    double now = 0;
    ui.setClock([&] { return now; });
    ui.setFont(font, 16);
    int clicks = 0;
    bool never = false;
    bool on = false;
    bool open = true;
    int page = 0;
    NodePtr save = button("Save", [&] { ++clicks; }).icon("save").style("one").style("two");
    NodePtr locked = button("Lock", [&] { ++clicks; }).icon("lock").enabled(never);
    NodePtr tipped = button("Tip", [&] { ++clicks; }).tooltip("Tip ", clicks).icon("refresh");
    ui.add(column(row(std::move(save), std::move(locked), std::move(tipped), label("plain").icon("save"), icon("trash").style("big")),
                  toggle("Show", on).icon("eye"),
                  collapse("Settings", label("inside"), open).icon("settings"),
                  tabs(page, tab("Home", label("a")).icon("home"), tab("Plain", label("b"))),
                  style("old", button(icon("user"), "Old", [&] { ++clicks; }))));
    CHECK(ui.setStyle("window{padding:0} column{gap:0} row{gap:0} button{padding:4px 10px; border-width:0} .one { background: #00ff00; } .two { color: #ff0000; } .big { icon-size: 30px; } .old { color: #0000ff; }"));
    std::vector<RectCommand> shown = images(ui);
    int sized16 = 0;
    bool big = false;
    for (const RectCommand& r : shown) {
        sized16 += near(r.width, 16);
        big = big || near(r.width, 30);
    }
    CHECK(sized16 == 7 && big);
    CHECK(!shown.empty() && solid(shown[0], Color{255, 0, 0, 255}));
    bool green = false;
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects()) green = green || r.color == (Color{0, 255, 0, 255});
    CHECK(green);
    bool blue = false;
    for (const RectCommand& r : shown) blue = blue || solid(r, Color{0, 0, 255, 255});
    CHECK(blue);
    const TextCommand* lock = text(ui, "Lock");
    float lock_x = lock ? lock->x : 0;
    float lock_y = lock ? lock->y : 0;
    click(ui, lock_x, lock_y + 8);
    CHECK(clicks == 0);
    const TextCommand* tip = text(ui, "Tip");
    float tip_x = tip ? tip->x : 0;
    float tip_y = tip ? tip->y : 0;
    Event move;
    move.type = EventType::MouseMove;
    move.x = tip_x + 4;
    move.y = tip_y + 8;
    ui.handle(move);
    ui.paint();
    now = 600;
    CHECK(text(ui, "Tip 0") != nullptr);
    click(ui, tip_x + 4, tip_y + 8);
    CHECK(clicks == 1);
    CHECK(ui.iconError().empty());
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("SKIPPED: no test font\n");
        return 77;
    }
    testBuiltin();
    testUnknown();
    testStyle();
    testButton();
    testIconOnlyButton();
    testParts();
    testMenu();
    testFiles();
    testChain();
    std::printf(failed ? "%d FAILED\n" : "all passed\n", failed);
    return failed ? 1 : 0;
}
