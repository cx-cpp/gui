#include <SDL3/SDL.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cx/gui/ui.hpp>
#include <string>
#include <thread>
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

namespace cx::gui {
struct FrameProbe {
    static void theme(int dark) { Window::forceTheme(dark); }
};
}  // namespace cx::gui

static void send(Ui& ui, EventType type, float x = 0, float y = 0) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    ui.handle(e);
}

static void key(Ui& ui, Key k, bool alt = false, bool shift = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.alt = alt;
    e.shift = shift;
    ui.handle(e);
}

static bool hasText(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return true;
    return false;
}

static bool textStarts(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text.compare(0, s.size(), s) == 0) return true;
    return false;
}

static void testCloseRequest() {
    Window window("close", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    bool changed = true;
    int asked = 0;
    int closed = 0;
    ui.onClose([&] { ++closed; });
    ui.onCloseRequest([&] {
        ++asked;
        ui.close();
        return !changed;
    });
    send(ui, EventType::Close);
    CHECK(asked == 1 && !ui.closed());
    ui.close();
    CHECK(asked == 2 && !ui.closed());
    changed = false;
    ui.close();
    CHECK(asked == 3 && ui.closed());
    ui.close();
    CHECK(asked == 3);
}

static void testCloseRequestLater() {
    Window window("later", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    bool changed = true;
    int asked = 0;
    ui.onCloseRequest([&] {
        ++asked;
        if (changed)
            ui.every(5, [&] {
                changed = false;
                ui.close();
            });
        return !changed;
    });
    ui.every(1, [&] {
        if (asked == 0) ui.close();
    });
    ui.run();
    CHECK(asked == 2 && ui.closed());
}

static void testAppQuitAsks() {
    App app;
    Ui& a = app.open("quit-a", 200, 120);
    Ui& b = app.open("quit-b", 200, 120);
    bool keep = true;
    int asked_a = 0;
    a.onCloseRequest([&] {
        ++asked_a;
        return !keep;
    });
    int ticks = 0;
    std::size_t left = 0;
    b.every(5, [&] { app.quit(); });
    a.every(5, [&] {
        if (++ticks < 3) return;
        left = app.windows();
        keep = false;
        app.quit();
    });
    app.run();
    CHECK(asked_a == 2);
    CHECK(left == 1);
    CHECK(app.windows() == 0);
}

static void testPost() {
    Window window("post", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    std::vector<int> got;
    std::thread worker([&] {
        for (int i = 0; i < 100; ++i) ui.post([&got, i] { got.push_back(i); });
        ui.post([&] { ui.close(); });
    });
    ui.run();
    worker.join();
    CHECK(got.size() == 100);
    bool ordered = true;
    for (int i = 0; i < static_cast<int>(got.size()); ++i) ordered = ordered && got[i] == i;
    CHECK(ordered);
}

static void testPosterOutlivesWindow() {
    Poster post;
    CHECK(!post);
    CHECK(!post([] {}));
    std::atomic<int> runs{0};
    {
        App app;
        Ui& ui = app.open("poster", 200, 120);
        post = ui.poster();
        CHECK(post);
        CHECK(post([&] { ++runs; }));
        ui.every(5, [&] { ui.close(); });
        app.run();
    }
    CHECK(runs == 1);
    CHECK(!post);
    CHECK(!post([&] { ++runs; }));
    std::thread late([&] { post([&] { ++runs; }); });
    late.join();
    CHECK(runs == 1);
}

static void testPostDroppedAfterClose() {
    Window window("drop", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    Poster post = ui.poster();
    int runs = 0;
    ui.post([&] {
        ++runs;
        ui.close();
        post([&] { ++runs; });
    });
    ui.run();
    CHECK(runs == 1);
    CHECK(!post([&] { ++runs; }));
}

static void testInspector() {
    Window window("inspect", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    ui.add(column(button("Save", [] {}).style("primary")));
    CHECK(ui.setStyle("window{padding:0}\nbutton.primary{\n  color:#ff0000;\n}"));
    ui.paint();
    send(ui, EventType::MouseMove, 10, 10);
    CHECK(!textStarts(ui, "window > column > button.primary"));
    key(ui, Key::F12);
    CHECK(!textStarts(ui, "window > column > button.primary"));
    ui.inspect(true);
    CHECK(hasText(ui, "window > column > button.primary:hover"));
    CHECK(hasText(ui, "button.primary   style:2"));
    CHECK(hasText(ui, "  color: #ff0000;"));
    CHECK(textStarts(ui, "button   built-in") || textStarts(ui, "button:hover   built-in"));
    CHECK(textStarts(ui, "color #ff0000   background "));
    key(ui, Key::F12);
    CHECK(!textStarts(ui, "window > column"));
    key(ui, Key::F12);
    CHECK(textStarts(ui, "window > column"));
    send(ui, EventType::MouseLeave);
    CHECK(!textStarts(ui, "window > column"));
    ui.inspect(false);
    send(ui, EventType::MouseMove, 10, 10);
    key(ui, Key::F12);
    CHECK(!textStarts(ui, "window > column"));
}

static const TextCommand* findText(Ui& ui, const std::string& s) {
    ui.paint();
    for (const TextCommand& t : ui.drawList().texts())
        if (t.text == s) return &t;
    return nullptr;
}

static void clickText(Ui& ui, const std::string& s) {
    const TextCommand* t = findText(ui, s);
    CHECK(t);
    if (!t) return;
    float x = t->x + 2;
    float y = t->y + 4;
    send(ui, EventType::MouseDown, x, y);
    send(ui, EventType::MouseUp, x, y);
}

static void testAsk() {
    Window window("ask", 500, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    int behind = 0;
    ui.add(column(button("Behind", [&] { ++behind; })));
    ui.paint();
    std::vector<int> picks;
    ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int i) { picks.push_back(i); });
    CHECK(hasText(ui, "Save changes?") && hasText(ui, "Don't save"));
    const TextCommand* save = findText(ui, "Save");
    const TextCommand* cancel = findText(ui, "Cancel");
    CHECK(save && cancel && save->x < cancel->x);
    send(ui, EventType::Close);
    CHECK(!ui.closed());
    clickText(ui, "Don't save");
    CHECK((picks == std::vector<int>{1}));
    CHECK(!hasText(ui, "Save changes?"));
    ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int i) { picks.push_back(i); });
    key(ui, Key::Escape);
    CHECK((picks == std::vector<int>{1, 2}));
    ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int i) { picks.push_back(i); });
    key(ui, Key::Enter);
    CHECK((picks == std::vector<int>{1, 2, 0}));
    ui.ask("Again?", {"Yes", "No"}, [&](int i) {
        picks.push_back(i);
        if (i == 0) ui.ask("Really?", {"OK"}, [&](int j) { picks.push_back(10 + j); });
    });
    key(ui, Key::Enter);
    CHECK(hasText(ui, "Really?") && !hasText(ui, "Again?"));
    key(ui, Key::Enter);
    CHECK((picks == std::vector<int>{1, 2, 0, 0, 10}));
    ui.ask("Plain", {});
    CHECK(hasText(ui, "OK"));
    key(ui, Key::Enter);
    CHECK(!hasText(ui, "Plain"));
    clickText(ui, "Behind");
    CHECK(behind == 1);
}

static void testAskOnCloseRequest() {
    Window window("ask-close", 500, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    bool changed = true;
    int asked = 0;
    ui.onCloseRequest([&] {
        if (!changed) return true;
        ++asked;
        ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int picked) {
            if (picked == 2) return;
            changed = false;
            ui.close();
        });
        return false;
    });
    ui.paint();
    send(ui, EventType::Close);
    send(ui, EventType::Close);
    CHECK(asked == 1 && !ui.closed());
    key(ui, Key::Escape);
    CHECK(!ui.closed());
    send(ui, EventType::Close);
    CHECK(asked == 2);
    clickText(ui, "Don't save");
    CHECK(ui.closed());
}

static void pushDrop(SDL_WindowID id, const std::vector<std::string>& files, float x, float y) {
    SDL_Event begin{};
    begin.type = SDL_EVENT_DROP_BEGIN;
    begin.drop.windowID = id;
    SDL_PushEvent(&begin);
    for (const std::string& file : files) {
        SDL_Event e{};
        e.type = SDL_EVENT_DROP_FILE;
        e.drop.windowID = id;
        e.drop.x = x;
        e.drop.y = y;
        e.drop.data = file.c_str();
        SDL_PushEvent(&e);
    }
    SDL_Event done{};
    done.type = SDL_EVENT_DROP_COMPLETE;
    done.drop.windowID = id;
    done.drop.x = x;
    done.drop.y = y;
    SDL_PushEvent(&done);
}

static SDL_WindowID windowId(const char* title) {
    int count = 0;
    SDL_Window** windows = SDL_GetWindows(&count);
    SDL_WindowID id = 0;
    for (int i = 0; windows && i < count; ++i)
        if (std::strcmp(SDL_GetWindowTitle(windows[i]), title) == 0) id = SDL_GetWindowID(windows[i]);
    SDL_free(windows);
    return id;
}

static void pump(Window& window, Ui& ui) {
    Event e;
    while (window.pollEvent(e)) ui.handle(e);
}

static void testDrop() {
    Window window("drop-files", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    std::vector<std::string> on_window;
    std::vector<std::string> on_button;
    bool off = false;
    ui.onDrop([&](const std::vector<std::string>& files) { on_window = files; });
    ui.add(column(button("Drop here", [] {}).onDrop([&](const std::vector<std::string>& files) { on_button = files; }), button("Off").enabled(off).onDrop([&](const std::vector<std::string>& files) { on_button = {"off"}; on_button.insert(on_button.end(), files.begin(), files.end()); })));
    CHECK(ui.setStyle("window{padding:0} column{gap:0}"));
    ui.paint();
    pump(window, ui);
    SDL_WindowID id = windowId("drop-files");
    std::vector<std::string> two{"C:/문서/a.txt", "C:/문서/b.txt"};
    std::vector<std::string> one{"c.png"};
    std::vector<std::string> other{"d.txt"};
    pushDrop(id, two, 10, 10);
    pump(window, ui);
    CHECK((on_button == std::vector<std::string>{"C:/문서/a.txt", "C:/문서/b.txt"}));
    CHECK(on_window.empty());
    pushDrop(id, one, 300, 250);
    pump(window, ui);
    CHECK((on_window == std::vector<std::string>{"c.png"}));
    on_window.clear();
    on_button.clear();
    const TextCommand* t = findText(ui, "Off");
    CHECK(t);
    if (t) {
        pushDrop(id, other, t->x + 2, t->y + 4);
        pump(window, ui);
    }
    CHECK(on_button.empty() && (on_window == std::vector<std::string>{"d.txt"}));
}

static void testClipboard() {
    Window window("clip", 200, 100);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setClipboard("C:/경로/파일.txt");
    CHECK(ui.clipboard() == "C:/경로/파일.txt");
}

static void testWindowState() {
    Window window("state", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    std::string first = ui.windowState();
    int x = 0, y = 0, w = 0, h = 0, m = -1;
    CHECK(std::sscanf(first.c_str(), "%d %d %d %d %d", &x, &y, &w, &h, &m) == 5);
    CHECK(w == 400 && h == 300 && m == 0);
    CHECK(ui.restoreWindowState("100 80 500 320 0"));
    CHECK(ui.windowState() == "100 80 500 320 0");
    CHECK(ui.restoreWindowState("90000 90000 500 320 0"));
    std::string moved = ui.windowState();
    CHECK(std::sscanf(moved.c_str(), "%d %d %d %d %d", &x, &y, &w, &h, &m) == 5);
    SDL_Rect area{};
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area);
    CHECK(x >= area.x && y >= area.y && x + w <= area.x + area.w && y + h <= area.y + area.h && w == 500);
    CHECK(ui.restoreWindowState("0 0 50000 40000 0"));
    std::string big = ui.windowState();
    CHECK(std::sscanf(big.c_str(), "%d %d %d %d %d", &x, &y, &w, &h, &m) == 5);
    CHECK(w <= area.w && h <= area.h);
    CHECK(!ui.restoreWindowState(""));
    CHECK(!ui.restoreWindowState("1 2 3"));
    CHECK(!ui.restoreWindowState("1 2 0 4 0"));
    CHECK(!ui.restoreWindowState("1 2 3 4 0 x"));
}

static bool hasFill(Ui& ui, Color c) {
    ui.paint();
    for (const RectCommand& r : ui.drawList().rects())
        if (!r.is_shadow && r.color == c) return true;
    return false;
}

static void testDarkMedia() {
    Window window("media", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    ui.add(column(button("Go", [] {})));
    FrameProbe::theme(0);
    CHECK(ui.setStyle(":root { --panel: #00ff00; }\nbutton { background: var(--panel); }\n@media (prefers-color-scheme: dark) {\n  :root { --panel: #0000ff; }\n  label { color: #ffffff; }\n}"));
    CHECK(ui.styleError().empty());
    CHECK(hasFill(ui, Color{0, 255, 0, 255}));
    FrameProbe::theme(1);
    CHECK(hasFill(ui, Color{0, 0, 255, 255}) && !hasFill(ui, Color{0, 255, 0, 255}));
    SDL_Event changed{};
    changed.type = SDL_EVENT_SYSTEM_THEME_CHANGED;
    SDL_PushEvent(&changed);
    Event e;
    bool woke = false;
    while (window.pollEvent(e)) woke = woke || e.type == EventType::Expose;
    CHECK(woke);
    CHECK(hasFill(ui, Color{0, 255, 0, 255}));
    CHECK(!ui.setStyle("@media (max-width: 600px) { button { color: red; } }"));
    CHECK(ui.styleError().find("line 1") != std::string::npos);
    CHECK(!ui.setStyle("@media (prefers-color-scheme: dark) {\n button { colr: red; }\n}"));
    CHECK(ui.styleError().find("line 2") != std::string::npos);
    FrameProbe::theme(0);
}

static void keyUp(Ui& ui, Key k) {
    Event e;
    e.type = EventType::KeyUp;
    e.key = k;
    ui.handle(e);
}

static int underlines(Ui& ui) {
    ui.paint();
    int count = 0;
    for (const RectCommand& r : ui.drawList().rects())
        if (!r.is_shadow && r.height >= 1 && r.height <= 2 && r.width > 2 && r.width < 20 && r.shape.radius[0] == 0) ++count;
    return count;
}

static void testMnemonics() {
    Window window("keys", 500, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setFont(font, 16);
    std::vector<std::string> ran;
    bool wrap = false;
    ui.setMenuBar(menuBar(
        menu("&File",
             item("&New", [&] { ran.push_back("new"); }),
             item("Save && E&xit", [&] { ran.push_back("exit"); }),
             menu("&Recent", item("&1 a.txt", [&] { ran.push_back("one"); }))),
        menu("&View", check("&Wrap", wrap)),
        menu("Tools & more", item("Run", [&] { ran.push_back("run"); }))));
    std::string typed;
    ui.add(column(input("type", typed)));
    ui.paint();
    CHECK(hasText(ui, "File") && hasText(ui, "View") && hasText(ui, "Tools & more"));
    CHECK(underlines(ui) == 0);
    key(ui, Key::Alt);
    CHECK(underlines(ui) == 2);
    key(ui, Key::F, true);
    CHECK(hasText(ui, "New") && hasText(ui, "Save & Exit"));
    keyUp(ui, Key::Alt);
    CHECK(underlines(ui) >= 3);
    key(ui, Key::X);
    CHECK((ran == std::vector<std::string>{"exit"}));
    CHECK(!hasText(ui, "New"));
    CHECK(underlines(ui) == 0);
    key(ui, Key::Alt);
    keyUp(ui, Key::Alt);
    CHECK(underlines(ui) == 2);
    key(ui, Key::V);
    CHECK(hasText(ui, "Wrap"));
    key(ui, Key::W);
    CHECK(wrap && !hasText(ui, "Wrap"));
    key(ui, Key::F, true);
    key(ui, Key::R);
    CHECK(hasText(ui, "1 a.txt"));
    key(ui, Key::Num1);
    CHECK((ran == std::vector<std::string>{"exit", "one"}));
    key(ui, Key::Alt);
    keyUp(ui, Key::Alt);
    key(ui, Key::Escape);
    CHECK(underlines(ui) == 0);
    key(ui, Key::Alt);
    key(ui, Key::Tab);
    keyUp(ui, Key::Alt);
    CHECK(underlines(ui) == 0);
    key(ui, Key::Q, true);
    CHECK(!hasText(ui, "New"));
}

int main() {
    if (!font.load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        std::printf("no font, skipped\n");
        return 77;
    }
    testCloseRequest();
    testCloseRequestLater();
    testAppQuitAsks();
    testPost();
    testPosterOutlivesWindow();
    testPostDroppedAfterClose();
    testInspector();
    testAsk();
    testAskOnCloseRequest();
    testDrop();
    testClipboard();
    testWindowState();
    testDarkMedia();
    testMnemonics();
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
