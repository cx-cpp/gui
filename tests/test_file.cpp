#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <filesystem>
#include <fstream>
#include <thread>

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
namespace fs = std::filesystem;

static void save(const fs::path& path, const std::string& text) { std::ofstream(path, std::ios::binary) << text; }

static void sleep(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

static std::string page(const char* color) { return std::string("window{background:") + color + "}"; }

struct Page {
    Window window{"file", 200, 100};
    Renderer renderer{window};
    Ui ui{window, renderer};

    Page() { ui.add(column()); }
    Color color() {
        ui.paint();
        return renderer.pixel(100, 50);
    }
    bool waitReload(int ms) {
        for (int i = 0; i < ms; i += 10) {
            if (ui.checkStyle()) return true;
            sleep(10);
        }
        return false;
    }
};

static void testFinds(const fs::path& here) {
    fs::path program = SDL_GetBasePath();
    fs::create_directories(program / "cx_assets");
    fs::create_directories(here / "cx_assets");
    save(program / "cx_assets" / "both.css", page("red"));
    save(here / "cx_assets" / "both.css", page("lime"));
    save(program / "cx_assets" / "only.css", page("blue"));
    save(here / "cx_assets" / u8"모양 (1).css", page("#010203"));
    Page p;
    CHECK(p.ui.loadStyle("cx_assets/both.css"));
    CHECK((p.color() == Color{0, 255, 0, 255}));
    CHECK(p.ui.loadStyle("cx_assets/only.css"));
    CHECK((p.color() == Color{0, 0, 255, 255}));
    CHECK(p.ui.loadStyle("cx_assets/모양 (1).css"));
    CHECK((p.color() == Color{1, 2, 3, 255}));
    CHECK(!p.ui.loadStyle("cx_assets/none.css"));
    CHECK(p.ui.styleError() == "cannot open the style file: cx_assets/none.css");
    CHECK((p.color() == Color{1, 2, 3, 255}));
    Font font;
    CHECK(!font.load("cx_assets/none.ttf"));
    fs::remove_all(program / "cx_assets");
}

static void testDefaultFont() {
    Font font;
    CHECK(font.loadDefault());
    CHECK(font.ok() && font.measure("Hello", 16) > 10);
    Page p;
    p.ui.add(button("a much longer button label than the fixed one", nullptr));
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    SDL_PushEvent(&quit);
    p.ui.run();
    CHECK(!p.ui.drawList().texts().empty());
}

static void testWatch() {
    Page p;
    CHECK(!p.ui.watchStyle("live.css"));
    save("live.css", page("red"));
    CHECK(p.waitReload(1500));
    CHECK((p.color() == Color{255, 0, 0, 255}));
    CHECK(!p.waitReload(700));
    CHECK(!p.ui.needsRedraw());
    save("live.css", page("lime"));
    CHECK(p.waitReload(1500));
    CHECK(p.ui.needsRedraw());
    CHECK((p.color() == Color{0, 255, 0, 255}));
    save("live.css", "window{background:blue; colr:red}");
    CHECK(p.waitReload(1500));
    CHECK(p.ui.styleError() == "line 1: unknown property 'colr'");
    CHECK((p.color() == Color{0, 0, 255, 255}));
    fs::remove("live.css");
    CHECK(!p.waitReload(1200));
    CHECK((p.color() == Color{0, 0, 255, 255}));
    save("live.css", page("red"));
    CHECK(p.waitReload(1500));
    CHECK(p.ui.loadStyle("live.css"));
}

static void testImport() {
    fs::create_directories("imp/dialogs/more");
    save("imp/style.css", "window{background:red}\n@import \"dialogs/a.css\";\n");
    save("imp/dialogs/a.css", "window{background:lime}\n");
    Page p;
    CHECK(p.ui.loadStyle("imp/style.css"));
    CHECK((p.color() == Color{0, 255, 0, 255}));
    save("imp/style.css", "@import url(dialogs/a.css);\nwindow{background:red}");
    CHECK(p.ui.loadStyle("imp/style.css"));
    CHECK((p.color() == Color{255, 0, 0, 255}));
    save("imp/dialogs/a.css", "@import 'more/c.css';");
    save("imp/dialogs/more/c.css", "window{background:var(--paint)}");
    save("imp/style.css", "window{--paint:#010203}\n@import \"dialogs/a.css\";");
    CHECK(p.ui.loadStyle("imp/style.css"));
    CHECK(p.ui.styleError().empty());
    CHECK((p.color() == Color{1, 2, 3, 255}));
    save("imp/style.css", "@import \"dialogs/none.css\";\nwindow{background:blue}");
    CHECK(!p.ui.loadStyle("imp/style.css"));
    CHECK(p.ui.styleError() == "line 1: cannot open the imported file: dialogs/none.css");
    CHECK((p.color() == Color{0, 0, 255, 255}));
    save("imp/dialogs/a.css", "window{background:lime;\ncolr:red}");
    save("imp/style.css", "@import \"dialogs/a.css\";");
    CHECK(!p.ui.loadStyle("imp/style.css"));
    CHECK(p.ui.styleError() == "dialogs/a.css line 2: unknown property 'colr'");
    CHECK((p.color() == Color{0, 255, 0, 255}));
    save("imp/a.css", "@import \"b.css\";\nwindow{background:red}");
    save("imp/b.css", "window{background:lime}\n@import \"a.css\";");
    CHECK(!p.ui.loadStyle("imp/a.css"));
    CHECK(p.ui.styleError() == "b.css line 2: import cycle: imp/a.css -> b.css -> a.css");
    CHECK((p.color() == Color{255, 0, 0, 255}));
    save("imp/self.css", "@import \"self.css\";\nwindow{background:blue}");
    CHECK(!p.ui.loadStyle("imp/self.css"));
    CHECK(p.ui.styleError() == "line 1: import cycle: imp/self.css -> self.css");
    CHECK((p.color() == Color{0, 0, 255, 255}));
    save("imp/style.css", "@import \"dialogs/a.css\"\nwindow{background:red}");
    CHECK(!p.ui.loadStyle("imp/style.css"));
    CHECK(p.ui.styleError().find("line 1: missing ';' after @import") == 0);
    CHECK((p.color() == Color{255, 0, 0, 255}));
    save("imp/style.css", "@import \"dialogs/a.css\" screen;\nwindow{background:red}");
    CHECK(!p.ui.loadStyle("imp/style.css"));
    CHECK(p.ui.styleError() == "line 1: @import conditions are not supported: 'screen'");
    fs::remove_all("imp");
}

static void testWatchImport() {
    fs::create_directories("wi/parts");
    save("wi/style.css", "@import \"parts/p.css\";\n@import \"parts/later.css\";");
    save("wi/parts/p.css", page("red"));
    Page p;
    CHECK(!p.ui.watchStyle("wi/style.css"));
    CHECK((p.color() == Color{255, 0, 0, 255}));
    sleep(50);
    save("wi/parts/p.css", page("lime"));
    CHECK(p.waitReload(1500));
    CHECK((p.color() == Color{0, 255, 0, 255}));
    CHECK(!p.waitReload(700));
    save("wi/parts/later.css", page("blue"));
    CHECK(p.waitReload(1500));
    CHECK(p.ui.styleError().empty());
    CHECK((p.color() == Color{0, 0, 255, 255}));
    fs::remove_all("wi");
}

static void testRun() {
    save("run.css", page("red"));
    Page p;
    int paints = 0;
    p.ui.setClock([&] {
        ++paints;
        return 0.0;
    });
    Font none;
    p.ui.setFont(none);
    CHECK(p.ui.watchStyle("run.css"));
    paints = 0;
    std::thread editor([] {
        sleep(700);
        save("run.css", page("lime"));
        sleep(1100);
        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&quit);
    });
    p.ui.run();
    editor.join();
    if (paints != 3) std::printf("layouts: %d\n", paints);
    CHECK(paints == 3);
    CHECK((p.renderer.pixel(100, 50) == Color{0, 255, 0, 255}));
}

int main() {
    fs::path here = fs::temp_directory_path() / ("cx_gui_file_" + std::to_string(SDL_GetPerformanceCounter()));
    fs::path before = fs::current_path();
    fs::create_directories(here);
    fs::current_path(here);
    testFinds(here);
    testDefaultFont();
    testWatch();
    testImport();
    testWatchImport();
    testRun();
    fs::current_path(before);
    fs::remove_all(here);
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
