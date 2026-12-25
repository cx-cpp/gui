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

int main() {
    Window window{"dialog", 300, 200};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int calls = 0;
    std::string one = "x";
    std::vector<std::string> many = {"x"};
    ui.openFile({{"Images", "*.png; *.jpg"}, {"All", "*"}}, [&](const std::string& path) {
        ++calls;
        one = path;
    });
    ui.openFiles([&](const std::vector<std::string>& paths) {
        ++calls;
        many = paths;
    });
    ui.saveFile({{"Text", "txt"}}, "memo.txt", [&](const std::string&) { ++calls; });
    ui.openFolder([&](const std::string&) { ++calls; });
    ui.saveFile(nullptr);
    CHECK(calls == 0);
    Event e;
    int exposes = 0;
    for (int i = 0; i < 50 && calls < 4; ++i)
        while (window.pollEvent(e)) {
            if (e.type == EventType::Expose) ++exposes;
            ui.handle(e);
        }
    CHECK(calls == 4 && one.empty() && many.empty() && exposes >= 4);
    if (failed) {
        std::printf("%d FAILED\n", failed);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
