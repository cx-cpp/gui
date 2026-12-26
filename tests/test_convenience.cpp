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
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
