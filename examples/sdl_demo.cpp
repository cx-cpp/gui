// Interactive demo window. Edit examples/theme_custom.css while it runs to see live reload.
//   cx_gui_demo                       normal window
//   cx_gui_demo --gl                  draw with the OpenGL backend (cx::gui::gl::Renderer) instead of SDL_Renderer
//   cx_gui_demo --script out.bmp      headless self-test: scripted input, saves a screenshot, exits
//                                     (run with SDL_VIDEODRIVER=dummy)
// The same file builds against SDL3 (CX_GUI_DEMO_SDL3, the default) and SDL2 (CX_GUI_DEMO_SDL2): only the
// small `plat` layer below differs.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "demo_ui.h"
#include "font_search.h"
#include "cx/gui/backend/opengl.h"
#if CX_GUI_DEMO_SDL3
#include "cx/gui/backend/sdl3.h"
#include <SDL3/SDL_main.h>  // SDL3's replacement for linking SDL2main; must be included in the file with main()
namespace sdlb = cx::gui::sdl3;
#else
#include "cx/gui/backend/sdl2.h"
namespace sdlb = cx::gui::sdl2;
#endif

using namespace cx::gui;

// ---- the differences between SDL2 and SDL3 that the demo touches
namespace plat {
#if CX_GUI_DEMO_SDL3
constexpr SDL_Keycode kKeyA = SDLK_A, kKeyC = SDLK_C, kKeyZ = SDLK_Z;
constexpr SDL_Keymod kModCtrl = SDL_KMOD_LCTRL, kModNone = SDL_KMOD_NONE;
constexpr Uint32 kQuit = SDL_EVENT_QUIT;

inline bool init() { return SDL_Init(SDL_INIT_VIDEO); }  // SDL3 returns true on success
inline SDL_Window* createWindow(const char* title, int w, int h, bool gl) {
    return SDL_CreateWindow(title, w, h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (gl ? SDL_WINDOW_OPENGL : 0));
}
inline SDL_Renderer* createRenderer(SDL_Window* win, bool software) {
    SDL_Renderer* r = SDL_CreateRenderer(win, software ? "software" : nullptr);
    if (r && !software) SDL_SetRenderVSync(r, 1);
    return r;
}
inline void* glProc(const char* n) { return reinterpret_cast<void*>(SDL_GL_GetProcAddress(n)); }
inline void destroyGlContext(SDL_GLContext c) { SDL_GL_DestroyContext(c); }
inline SDL_Surface* newSurface(int w, int h) { return SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888); }
inline SDL_Surface* readRenderer(SDL_Renderer* ren, int, int) { return SDL_RenderReadPixels(ren, nullptr); }
inline void freeSurface(SDL_Surface* s) { SDL_DestroySurface(s); }

inline void pushMotion(Vec2 p) {
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_MOTION;
    e.motion.x = p.x;
    e.motion.y = p.y;
    SDL_PushEvent(&e);
}
inline void pushButton(Vec2 p, bool down) {
    SDL_Event e{};
    e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.down = down;
    e.button.x = p.x;
    e.button.y = p.y;
    SDL_PushEvent(&e);
}
inline void pushKey(SDL_Keycode k) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = k;
    e.key.down = true;
    SDL_PushEvent(&e);
}
// `s` must be a string literal (or otherwise outlive the event): SDL3 events carry a pointer, not a buffer.
inline void pushEditing(const char* s, int start) {
    SDL_Event e{};
    e.type = SDL_EVENT_TEXT_EDITING;
    e.edit.text = s;
    e.edit.start = start;
    SDL_PushEvent(&e);
}
inline void pushWheel(float x, float y) {
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_WHEEL;
    e.wheel.x = x;
    e.wheel.y = y;
    SDL_PushEvent(&e);
}
inline void pushText(const char* s) {  // same lifetime rule as pushEditing
    SDL_Event e{};
    e.type = SDL_EVENT_TEXT_INPUT;
    e.text.text = s;
    SDL_PushEvent(&e);
}
#else
constexpr SDL_Keycode kKeyA = SDLK_a, kKeyC = SDLK_c, kKeyZ = SDLK_z;
constexpr SDL_Keymod kModCtrl = KMOD_LCTRL, kModNone = KMOD_NONE;
constexpr Uint32 kQuit = SDL_QUIT;

inline bool init() { return SDL_Init(SDL_INIT_VIDEO) == 0; }  // SDL2 returns 0 on success
inline SDL_Window* createWindow(const char* title, int w, int h, bool gl) {
    return SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
                            SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (gl ? SDL_WINDOW_OPENGL : 0));
}
inline SDL_Renderer* createRenderer(SDL_Window* win, bool software) {
    Uint32 flags = software ? SDL_RENDERER_SOFTWARE : (SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    return SDL_CreateRenderer(win, -1, flags);
}
inline void* glProc(const char* n) { return SDL_GL_GetProcAddress(n); }
inline void destroyGlContext(SDL_GLContext c) { SDL_GL_DeleteContext(c); }
inline SDL_Surface* newSurface(int w, int h) { return SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); }
inline SDL_Surface* readRenderer(SDL_Renderer* ren, int w, int h) {
    SDL_Surface* s = newSurface(w, h);
    SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
    return s;
}
inline void freeSurface(SDL_Surface* s) { SDL_FreeSurface(s); }

inline void pushMotion(Vec2 p) {
    SDL_Event e{};
    e.type = SDL_MOUSEMOTION;
    e.motion.x = (int)p.x;
    e.motion.y = (int)p.y;
    SDL_PushEvent(&e);
}
inline void pushButton(Vec2 p, bool down) {
    SDL_Event e{};
    e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = (int)p.x;
    e.button.y = (int)p.y;
    SDL_PushEvent(&e);
}
inline void pushKey(SDL_Keycode k) {
    SDL_Event e{};
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = k;
    e.key.state = SDL_PRESSED;
    SDL_PushEvent(&e);
}
inline void pushEditing(const char* s, int start) {
    SDL_Event e{};
    e.type = SDL_TEXTEDITING;
    std::strncpy(e.edit.text, s, sizeof e.edit.text - 1);
    e.edit.start = start;
    SDL_PushEvent(&e);
}
inline void pushWheel(float x, float y) {
    SDL_Event e{};
    e.type = SDL_MOUSEWHEEL;
    e.wheel.preciseX = x;
    e.wheel.preciseY = y;
    SDL_PushEvent(&e);
}
inline void pushText(const char* s) {
    SDL_Event e{};
    e.type = SDL_TEXTINPUT;
    std::strncpy(e.text.text, s, sizeof e.text.text - 1);
    SDL_PushEvent(&e);
}
#endif
}  // namespace plat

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

    if (!plat::init()) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    if (useGl) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    }
    SDL_Window* win = plat::createWindow("cx::gui demo", 1120, 600, useGl);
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
        if (!glr.init([](const char* n) { return plat::glProc(n); })) {
            std::fprintf(stderr, "OpenGL renderer: %s\n", glr.error().c_str());
            return 1;
        }
        glb.clearColor = reinterpret_cast<decltype(glb.clearColor)>(plat::glProc("glClearColor"));
        glb.clear = reinterpret_cast<decltype(glb.clear)>(plat::glProc("glClear"));
        glb.readPixels = reinterpret_cast<decltype(glb.readPixels)>(plat::glProc("glReadPixels"));
    } else if (win) {
        ren = plat::createRenderer(win, scriptOut != nullptr);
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

    sdlb::Backend backend(win, ren);  // ren is null in GL mode: the backend only handles input, cursors and IME
    bool running = true;
    int frame = 0;
    int captured = 0;  // events the UI claimed (script mode check)
    // Saves the current frame as a BMP and prints what the scripted events did, then ends the run.
    auto capture = [&] {
        int w, h;
        backend.framebufferSize(w, h);
        SDL_Surface* s;
        if (ren) {
            s = plat::readRenderer(ren, w, h);
        } else {  // GL: read the back buffer (bottom-up RGBA) and flip it into the surface
            s = plat::newSurface(w, h);
            std::vector<uint8_t> px((size_t)w * h * 4);
            glb.readPixels(0, 0, w, h, 0x1908 /*GL_RGBA*/, 0x1401 /*GL_UNSIGNED_BYTE*/, px.data());
            for (int y = 0; y < h; ++y) {
                const uint8_t* src = &px[(size_t)(h - 1 - y) * w * 4];
                uint32_t* dst = (uint32_t*)((uint8_t*)s->pixels + (size_t)y * s->pitch);
                for (int x = 0; x < w; ++x) dst[x] = 0xFF000000u | ((uint32_t)src[x * 4] << 16) | ((uint32_t)src[x * 4 + 1] << 8) | src[x * 4 + 2];
            }
        }
        SDL_SaveBMP(s, scriptOut);
        plat::freeSurface(s);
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
            if (e.type == plat::kQuit) running = false;
            if (backend.processEvent(ui, e)) ++captured;
        }
        if (ui.style.reloadIfChanged()) {
            std::fprintf(stderr, "stylesheet reloaded\n");
            for (auto& err : ui.style.errors()) std::fprintf(stderr, "style error: %s\n", err.c_str());
        }

        if (scriptOut) {  // scripted input, injected as real SDL events
            auto r = [&](const char* n) { return st.rects.count(n) ? st.rects[n].center() : Vec2{}; };
            if (frame == 10) plat::pushMotion(r("primary"));
            if (frame == 20) plat::pushButton(r("primary"), true);
            if (frame == 24) plat::pushButton(r("primary"), false);
            if (frame == 30) plat::pushMotion(r("name"));
            if (frame == 34) plat::pushButton(r("name"), true);
            if (frame == 36) plat::pushButton(r("name"), false);
            if (frame == 40) plat::pushText(" 안녕");
            // text field: select all + copy through real key events (Ctrl held), IME preedit, sideways wheel
            if (frame == 44) plat::pushMotion(r("code"));
            if (frame == 46) plat::pushButton(r("code"), true);
            if (frame == 48) plat::pushButton(r("code"), false);
            if (frame == 49) plat::pushText("X");           // typed into the source field ...
            if (frame == 50) SDL_SetModState(plat::kModCtrl);
            if (frame == 52) plat::pushKey(plat::kKeyA);
            if (frame == 54) plat::pushKey(plat::kKeyC);
            if (frame == 56) SDL_SetModState(plat::kModNone);
            if (frame == 57) SDL_SetModState(plat::kModCtrl);
            if (frame == 58) plat::pushKey(plat::kKeyZ);    // ... and undone again with Ctrl+Z
            if (frame == 59) SDL_SetModState(plat::kModNone);
            if (frame == 60) plat::pushEditing("한", 1);
            if (frame == 64) plat::pushMotion(r("files"));
            if (frame == 66) plat::pushWheel(3.f, 0.f);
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
        plat::destroyGlContext(glctx);
    }
    if (ren) SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
