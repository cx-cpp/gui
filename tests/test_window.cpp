#include <SDL3/SDL.h>

#include <cstdio>
#include <cx/gui/window.hpp>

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

static void testOpen() {
    Window window("test", 320, 200);
    CHECK(window.ok());
    CHECK(window.error().empty());
    CHECK(window.size().width == 320);
    CHECK(window.size().height == 200);
}

static void testOptions() {
    Window window("test", 300, 150, {.resizable = false, .borderless = true, .always_on_top = true});
    CHECK(window.ok());
    CHECK(window.size().width == 300);
}

static void testOpenAgain() {
    for (int i = 0; i < 3; ++i) {
        Window window("again", 100, 100);
        CHECK(window.ok());
    }
}

static void testWaitClose() {
    Window window("close", 200, 120);
    CHECK(window.ok());
    SDL_Event e{};
    e.type = SDL_EVENT_QUIT;
    CHECK(SDL_PushEvent(&e));
    window.waitClose();
    CHECK(window.ok());
}

static void testBadDriver() {
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
    {
        Window window("bad", 100, 100);
        CHECK(!window.ok());
        CHECK(!window.error().empty());
        CHECK(window.size().width == 0);
        window.waitClose();
    }
    SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

int main() {
    testOpen();
    testOptions();
    testOpenAgain();
    testWaitClose();
    testBadDriver();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
