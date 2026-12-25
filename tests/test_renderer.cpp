#include <SDL3/SDL.h>

#include <cstdio>
#include <cx/gui/renderer.hpp>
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

static void testCreate() {
    Window window("test", 200, 120);
    Renderer renderer(window);
    CHECK(renderer.ok());
    CHECK(renderer.error().empty());
}

static void testFillAndShow() {
    Window window("test", 200, 120);
    Renderer renderer(window);
    renderer.fill(11, 12, 15, 255);
    renderer.show();
    renderer.fill(11, 12, 15);
    renderer.show();
    renderer.fill(-50, 999, 15, 300);
    renderer.show();
    CHECK(renderer.ok());
}

static void testDraw() {
    Window window("test", 200, 120);
    Renderer renderer(window);
    DrawList list;
    list.rect(10, 10, 80, 30, {255, 255, 255, 255});
    list.rect(20, 20, 60, 20, {0, 0, 255, 128});
    renderer.fill(11, 12, 15, 255);
    renderer.draw(list);
    renderer.show();
    list.clear();
    renderer.draw(list);
    renderer.show();
    CHECK(renderer.ok());
}

static void testDrawOnBadWindow() {
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
    {
        Window window("bad", 100, 100);
        Renderer renderer(window);
        DrawList list;
        list.rect(0, 0, 10, 10, {});
        renderer.draw(list);
        CHECK(!renderer.ok());
    }
    SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

static bool same(Color c, int r, int g, int b, int a = 255, int tolerance = 1) {
    auto close = [tolerance](int x, int y) { return x - y <= tolerance && y - x <= tolerance; };
    return close(c.r, r) && close(c.g, g) && close(c.b, b) && close(c.a, a);
}

static void testPixels() {
    Window window("test", 200, 120);
    Renderer renderer(window);
    DrawList list;
    list.rect(10, 10, 80, 30, {255, 255, 255, 255});
    list.rect(20, 20, 60, 20, {0, 0, 255, 128});
    renderer.fill(11, 12, 15, 255);
    renderer.draw(list);
    CHECK(same(renderer.pixel(5, 5), 11, 12, 15));
    CHECK(same(renderer.pixel(50, 15), 255, 255, 255));
    CHECK(same(renderer.pixel(30, 30), 127, 127, 255, 255, 2));
    CHECK(same(renderer.pixel(100, 100), 11, 12, 15));
    CHECK(same(renderer.pixel(9, 10), 11, 12, 15));
    CHECK(same(renderer.pixel(10, 10), 255, 255, 255));
    CHECK(same(renderer.pixel(89, 39), 255, 255, 255, 255, 2) || same(renderer.pixel(89, 39), 127, 127, 255, 255, 2));
    CHECK(same(renderer.pixel(90, 40), 11, 12, 15));
    CHECK(same(renderer.pixel(5000, 5000), 0, 0, 0, 0));
    renderer.fill(200, 100, 50, 255);
    CHECK(same(renderer.pixel(5, 5), 200, 100, 50));
}

static void testPixelOnBadWindow() {
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
    {
        Window window("bad", 100, 100);
        Renderer renderer(window);
        CHECK(same(renderer.pixel(1, 1), 0, 0, 0, 0));
    }
    SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

static void testBadWindow() {
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
    {
        Window window("bad", 100, 100);
        CHECK(!window.ok());
        Renderer renderer(window);
        CHECK(!renderer.ok());
        CHECK(!renderer.error().empty());
        renderer.fill(1, 2, 3, 255);
        renderer.show();
    }
    SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

static void testTwoWindows() {
    Window a("a", 100, 100);
    Window b("b", 120, 90);
    Renderer ra(a);
    Renderer rb(b);
    CHECK(ra.ok());
    CHECK(rb.ok());
    ra.fill(255, 0, 0);
    rb.fill(0, 0, 255);
    ra.show();
    rb.show();
}

int main() {
    testCreate();
    testFillAndShow();
    testDraw();
    testPixels();
    testPixelOnBadWindow();
    testBadWindow();
    testDrawOnBadWindow();
    testTwoWindows();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
