// cx::gui::Window: creation, failure reporting and use with sdl3::Backend. Runs on SDL's dummy video driver.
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
        cx::gui::Window window({.title = "test", .width = 320, .height = 200});
        CHECK(window.ok());
        CHECK(window.error().empty());
        CHECK(window.handle() != nullptr);
        SDL_Window* w = cx::gui::sdl3::sdlWindow(window);
        CHECK(w == window.handle());
        int width = 0, height = 0;
        SDL_GetWindowSize(w, &width, &height);
        CHECK(width == 320 && height == 200);
        CHECK(std::string(SDL_GetWindowTitle(w)) == "test");
        CHECK((SDL_GetWindowFlags(w) & SDL_WINDOW_RESIZABLE) != 0);

        SDL_Renderer* ren = SDL_CreateRenderer(w, nullptr);
        CHECK(ren != nullptr);
        {
            cx::gui::Context ui;
            cx::gui::sdl3::Backend backend(window, ren);
            backend.newFrame(ui);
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
        cx::gui::Window second({.resizable = false, .high_dpi = false});
        CHECK(second.ok());
        CHECK((SDL_GetWindowFlags(cx::gui::sdl3::sdlWindow(second)) & SDL_WINDOW_RESIZABLE) == 0);
    }

    {
        cx::gui::Window plain("plain", 400, 300);
        CHECK(plain.ok());
        int width = 0, height = 0;
        SDL_GetWindowSize(cx::gui::sdl3::sdlWindow(plain), &width, &height);
        CHECK(width == 400 && height == 300);
        CHECK((SDL_GetWindowFlags(cx::gui::sdl3::sdlWindow(plain)) & SDL_WINDOW_RESIZABLE) != 0);
    }

    {
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
        cx::gui::Window bad("bad", 100, 100);
        CHECK(!bad.ok());
        CHECK(!bad.error().empty());
        CHECK(bad.handle() == nullptr);
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE);
    }

    std::printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
