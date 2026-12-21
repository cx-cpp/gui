// Interactive demo window. Edit examples/theme_custom.css while it runs to see live reload.
//   sdl_demo                       normal window
//   sdl_demo --gl                  draw with the OpenGL backend (cx::gui::gl::Renderer) instead of SDL_Renderer
//   sdl_demo --script out.bmp      headless self-test: scripted input, saves a screenshot, exits
//                                  (run with SDL_VIDEODRIVER=dummy)
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "demo_ui.h"
#include "font_search.h"
#include "cx/gui/backend/opengl.h"
#include "cx/gui/backend/sdl2.h"

using namespace cx::gui;

static void pushMotion(Vec2 p) {
    SDL_Event e{};
    e.type = SDL_MOUSEMOTION;
    e.motion.x = (int)p.x;
    e.motion.y = (int)p.y;
    SDL_PushEvent(&e);
}
static void pushButton(Vec2 p, bool down) {
    SDL_Event e{};
    e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = (int)p.x;
    e.button.y = (int)p.y;
    SDL_PushEvent(&e);
}
static void pushKey(SDL_Keycode k) {
    SDL_Event e{};
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = k;
    e.key.state = SDL_PRESSED;
    SDL_PushEvent(&e);
}
static void pushEditing(const char* s, int start) {
    SDL_Event e{};
    e.type = SDL_TEXTEDITING;
    std::strncpy(e.edit.text, s, sizeof e.edit.text - 1);
    e.edit.start = start;
    SDL_PushEvent(&e);
}
static void pushWheel(float x, float y) {
    SDL_Event e{};
    e.type = SDL_MOUSEWHEEL;
    e.wheel.preciseX = x;
    e.wheel.preciseY = y;
    SDL_PushEvent(&e);
}
static void pushText(const char* s) {
    SDL_Event e{};
    e.type = SDL_TEXTINPUT;
    std::strncpy(e.text.text, s, sizeof e.text.text - 1);
    SDL_PushEvent(&e);
}

// The few plain GL 1.x calls the demo itself needs (the library loads its own).
struct GlBasics {
    void (*clearColor)(float, float, float, float) = nullptr;
    void (*clear)(unsigned) = nullptr;
    void (*readPixels)(int, int, int, int, unsigned, unsigned, void*) = nullptr;
};

int main(int argc, char** argv) {
    const char* scriptOut = nullptr;
    bool useGl = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--script") && i + 1 < argc) scriptOut = argv[++i];
        if (!std::strcmp(argv[i], "--gl")) useGl = true;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    if (useGl) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    }
    SDL_Window* win = SDL_CreateWindow("cx::gui demo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1120, 600,
                                       SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (useGl ? SDL_WINDOW_OPENGL : 0));
    SDL_Renderer* ren = nullptr;
    SDL_GLContext glctx = nullptr;
    gl::Renderer glr;
    GlBasics glb;
    if (win && useGl) {
        glctx = SDL_GL_CreateContext(win);
        if (!glctx) {
            std::fprintf(stderr, "SDL_GL_CreateContext: %s\n", SDL_GetError());
            return 1;
        }
        SDL_GL_SetSwapInterval(scriptOut ? 0 : 1);
        if (!glr.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); })) {
            std::fprintf(stderr, "OpenGL renderer: %s\n", glr.error().c_str());
            return 1;
        }
        glb.clearColor = reinterpret_cast<decltype(glb.clearColor)>(SDL_GL_GetProcAddress("glClearColor"));
        glb.clear = reinterpret_cast<decltype(glb.clear)>(SDL_GL_GetProcAddress("glClear"));
        glb.readPixels = reinterpret_cast<decltype(glb.readPixels)>(SDL_GL_GetProcAddress("glReadPixels"));
    } else if (win) {
        Uint32 flags = scriptOut ? SDL_RENDERER_SOFTWARE : (SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        ren = SDL_CreateRenderer(win, -1, flags);
    }
    if (!win || (!ren && !glctx)) {
        std::fprintf(stderr, "SDL window/renderer: %s\n", SDL_GetError());
        return 1;
    }

    Context ui;
    if (!loadExampleFonts(ui.fonts)) {
        std::fprintf(stderr, "no font found; set CX_GUI_FONT=/path/to/font.ttf\n");
        return 1;
    }
    DemoState st;
    st.custom_css_path = std::string(CX_GUI_EXAMPLES_DIR) + "/theme_custom.css";
    applyTheme(ui, st);
    for (auto& e : ui.style.errors()) std::fprintf(stderr, "style error: %s\n", e.c_str());

    sdl2::Backend backend(win, ren);  // ren is null in GL mode: the backend only handles input, cursors and IME
    bool running = true;
    int frame = 0;
    int captured = 0;  // events the UI claimed (script mode check)
    // Saves the current frame as a BMP and prints what the scripted events did, then ends the run.
    auto capture = [&] {
        int w, h;
        backend.framebufferSize(w, h);
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
        if (ren) {
            SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
        } else {  // GL: read the back buffer (bottom-up RGBA) and flip it into the surface
            std::vector<uint8_t> px((size_t)w * h * 4);
            glb.readPixels(0, 0, w, h, 0x1908 /*GL_RGBA*/, 0x1401 /*GL_UNSIGNED_BYTE*/, px.data());
            for (int y = 0; y < h; ++y) {
                const uint8_t* src = &px[(size_t)(h - 1 - y) * w * 4];
                uint32_t* dst = (uint32_t*)((uint8_t*)s->pixels + (size_t)y * s->pitch);
                for (int x = 0; x < w; ++x) dst[x] = 0xFF000000u | ((uint32_t)src[x * 4] << 16) | ((uint32_t)src[x * 4 + 1] << 8) | src[x * 4 + 2];
            }
        }
        SDL_SaveBMP(s, scriptOut);
        SDL_FreeSurface(s);
        char* clip = SDL_GetClipboardText();
        std::printf("clicks=%d name='%s' captured_events=%d\n", st.clicks, st.name.c_str(), captured);
        std::printf("clipboard_len=%zu code_len=%zu text_input=%d composition='%s'\n", std::strlen(clip), st.code.size(),
                    (int)ui.wantTextInput(), ui.io.composition.c_str());
        SDL_free(clip);
        running = false;
    };
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (backend.processEvent(ui, e)) ++captured;
        }
        if (ui.style.reloadIfChanged()) {
            std::fprintf(stderr, "stylesheet reloaded\n");
            for (auto& err : ui.style.errors()) std::fprintf(stderr, "style error: %s\n", err.c_str());
        }

        if (scriptOut) {  // scripted input, injected as real SDL events
            auto r = [&](const char* n) { return st.rects.count(n) ? st.rects[n].center() : Vec2{}; };
            if (frame == 10) pushMotion(r("primary"));
            if (frame == 20) pushButton(r("primary"), true);
            if (frame == 24) pushButton(r("primary"), false);
            if (frame == 30) pushMotion(r("name"));
            if (frame == 34) pushButton(r("name"), true);
            if (frame == 36) pushButton(r("name"), false);
            if (frame == 40) pushText(" 안녕");
            // text field: select all + copy through real key events (Ctrl held), IME preedit, sideways wheel
            if (frame == 44) pushMotion(r("code"));
            if (frame == 46) pushButton(r("code"), true);
            if (frame == 48) pushButton(r("code"), false);
            if (frame == 49) pushText("X");           // typed into the source field ...
            if (frame == 50) SDL_SetModState(KMOD_LCTRL);
            if (frame == 52) pushKey(SDLK_a);
            if (frame == 54) pushKey(SDLK_c);
            if (frame == 56) SDL_SetModState(KMOD_NONE);
            if (frame == 57) SDL_SetModState(KMOD_LCTRL);
            if (frame == 58) pushKey(SDLK_z);         // ... and undone again with Ctrl+Z
            if (frame == 59) SDL_SetModState(KMOD_NONE);
            if (frame == 60) pushEditing("한", 1);
            if (frame == 64) pushMotion(r("files"));
            if (frame == 66) pushWheel(3.f, 0.f);
            if (frame == 80 && ren) capture();  // GL captures after drawing, below
        }

        backend.newFrame(ui);
        ui.newFrame();
        demoUI(ui, st);
        if (ren) {
            SDL_SetRenderDrawColor(ren, 11, 12, 15, 255);
            SDL_RenderClear(ren);
            backend.render(ui);
            SDL_RenderPresent(ren);
        } else {
            int fw, fh;
            backend.framebufferSize(fw, fh);
            glb.clearColor(11 / 255.f, 12 / 255.f, 15 / 255.f, 1.f);
            glb.clear(0x4000 /*GL_COLOR_BUFFER_BIT*/);
            const DrawData& dd = backend.finishFrame(ui);
            glr.render(dd, ui.fonts, fw, fh);
            if (scriptOut && frame == 80) capture();  // read before the swap: the back buffer is undefined after it
            SDL_GL_SwapWindow(win);
        }
        ++frame;
    }
    if (glctx) {
        glr.shutdown();
        SDL_GL_DeleteContext(glctx);
    }
    if (ren) SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
