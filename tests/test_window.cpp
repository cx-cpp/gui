// cx::gui::Window: creation, failure reporting and use with sdl::Backend. Runs on SDL's dummy video driver.
#include <cstdio>

#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

static int checks = 0, failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        ++checks;                                                            \
        if (!(cond)) {                                                       \
            ++failures;                                                      \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);      \
        }                                                                    \
    } while (0)

int main() {
    {
        cx::gui::Window window("test", 320, 200);
        CHECK(window.ok());
        CHECK(window.error().empty());
        CHECK(window.handle() != nullptr);
        SDL_Window* w = cx::gui::sdl::sdlWindow(window);
        CHECK(w == window.handle());
        int width = 0, height = 0;
        SDL_GetWindowSize(w, &width, &height);
        CHECK(width == 320 && height == 200);
        CHECK(std::string(SDL_GetWindowTitle(w)) == "test");
        const SDL_WindowFlags f = SDL_GetWindowFlags(w);
        CHECK((f & SDL_WINDOW_RESIZABLE) != 0);
        CHECK((f & SDL_WINDOW_BORDERLESS) == 0);
        CHECK((f & SDL_WINDOW_ALWAYS_ON_TOP) == 0);

        SDL_Renderer* ren = SDL_CreateRenderer(w, nullptr);
        CHECK(ren != nullptr);
        {
            cx::gui::Context ui;
            cx::gui::sdl::Backend backend(window, ren);
            backend.sync(ui);
            CHECK(ui.io.display_size.x == 320.f && ui.io.display_size.y == 200.f);
            ui.newFrame();
            if (ui.begin("t")) { ui.label("x"); ui.end(); }
            const cx::gui::DrawData& d = backend.finishFrame(ui);
            CHECK(d.display_size.x == 320.f);
        }
        SDL_DestroyRenderer(ren);
    }
    CHECK((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0);  // the destructor stopped the video subsystem

    {
        cx::gui::Window w("options", 200, 100, {.resizable = false, .high_dpi = false, .borderless = true, .always_on_top = true});
        CHECK(w.ok());
        const SDL_WindowFlags f = SDL_GetWindowFlags(cx::gui::sdl::sdlWindow(w));
        CHECK((f & SDL_WINDOW_RESIZABLE) == 0);
        CHECK((f & SDL_WINDOW_BORDERLESS) != 0);
        CHECK((f & SDL_WINDOW_ALWAYS_ON_TOP) != 0);
        CHECK((f & SDL_WINDOW_HIGH_PIXEL_DENSITY) == 0);
    }

    {
        cx::gui::Window w("size", 400, 300);
        CHECK(w.ok());
        w.setPosition(50, 60);
        w.setMinSize(250, 150);
        SDL_Window* sw = cx::gui::sdl::sdlWindow(w);
        int x = 0, y = 0, mw = 0, mh = 0;
        SDL_GetWindowPosition(sw, &x, &y);
        SDL_GetWindowMinimumSize(sw, &mw, &mh);
        CHECK(x == 50 && y == 60);
        CHECK(mw == 250 && mh == 150);
    }

    {
        cx::gui::Window w("every option", 200, 100, {.fullscreen = true, .maximized = true, .transparent = true});
        CHECK(w.ok());
    }

    {
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
        cx::gui::Window bad("bad", 100, 100);
        CHECK(!bad.ok());
        CHECK(!bad.error().empty());
        CHECK(bad.handle() == nullptr);
        bad.setPosition(1, 2);  // no window: must not crash
        bad.setMinSize(1, 2);
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE);
    }

    {
        cx::gui::Window window("renderer", 200, 100);
        cx::gui::sdl::Renderer renderer(window);
        CHECK(renderer.ok());
        CHECK(renderer.error().empty());
        SDL_Renderer* ren = cx::gui::sdl::sdlRenderer(renderer);
        CHECK(ren != nullptr && ren == renderer.handle());
        CHECK(SDL_GetRenderWindow(ren) == cx::gui::sdl::sdlWindow(window));
        {
            cx::gui::Context ui;
            cx::gui::sdl::Backend backend(window, renderer);  // takes the Renderer directly
            backend.sync(ui);
            ui.newFrame();
            if (ui.begin("t")) { ui.label("x"); ui.end(); }
            renderer.fill(11, 12, 15, 255);
            backend.draw(ui);
            renderer.show();
        }
    }

    {
        cx::gui::Window window("software", 100, 100);
        cx::gui::sdl::Renderer renderer(window, "software");
        CHECK(renderer.ok());
        CHECK(std::string(SDL_GetRendererName(cx::gui::sdl::sdlRenderer(renderer))) == "software");
    }

    {
        cx::gui::Window window("fill", 64, 64);
        cx::gui::sdl::Renderer renderer(window, "software");
        CHECK(renderer.ok());
        auto pixel = [&](Uint8& r, Uint8& g, Uint8& b, Uint8& a) {
            SDL_Surface* s = SDL_RenderReadPixels(cx::gui::sdl::sdlRenderer(renderer), nullptr);
            const bool got = s != nullptr && SDL_ReadSurfacePixel(s, 5, 5, &r, &g, &b, &a);
            if (s) SDL_DestroySurface(s);
            return got;
        };
        Uint8 r = 0, g = 0, b = 0, a = 0;
        renderer.fill(11, 12, 15, 255);
        CHECK(pixel(r, g, b, a));
        CHECK(r == 11 && g == 12 && b == 15 && a == 255);
        renderer.fill(200, 100, 50, 255);  // a second fill replaces the first
        CHECK(pixel(r, g, b, a));
        CHECK(r == 200 && g == 100 && b == 50);
        renderer.fill(-5, 300, 15, 255);  // out-of-range values are clamped to 0-255
        CHECK(pixel(r, g, b, a));
        CHECK(r == 0 && g == 255 && b == 15);
        renderer.show();
    }

    {
        cx::gui::Window window("unknown driver", 100, 100);
        cx::gui::sdl::Renderer renderer(window, "no_such_driver");
        CHECK(!renderer.ok());
        CHECK(!renderer.error().empty());
        CHECK(renderer.handle() == nullptr);
    }

    {
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
        cx::gui::Window bad("bad", 100, 100);
        cx::gui::sdl::Renderer renderer(bad);  // no window: must report, not crash
        CHECK(!renderer.ok());
        CHECK(!renderer.error().empty());
        CHECK(renderer.handle() == nullptr);
        renderer.fill(1, 2, 3, 255);  // no renderer: must not crash
        renderer.show();
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE);
    }

    {
        cx::gui::Window window("events", 200, 100);
        cx::gui::Context ui;
        cx::gui::sdl::Backend backend(window);
        CHECK(!backend.pollEvents(ui).close());  // nothing pending
        SDL_Event motion = {};
        motion.type = SDL_EVENT_MOUSE_MOTION;
        motion.motion.x = 12.f;
        motion.motion.y = 34.f;
        SDL_PushEvent(&motion);
        CHECK(!backend.pollEvents(ui).close());
        CHECK(ui.io.mouse_pos.x == 12.f && ui.io.mouse_pos.y == 34.f);  // the event reached the UI
        SDL_Event quit = {};
        quit.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&quit);
        CHECK(backend.pollEvents(ui).close());
        CHECK(!backend.pollEvents(ui).close());  // the quit was consumed
    }

    std::printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
