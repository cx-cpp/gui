// Renders the same UI with the OpenGL backend (headless: EGL pbuffer, Mesa llvmpipe works) and with the
// CPU rasteriser, then compares the pixels. Also checks that the backend restores the GL state it touches.
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "font_search.h"
#include "cx/gui/gui.h"
#include "cx/gui/backend/opengl.h"
#include "cx/gui/backend/software.h"

using namespace cx::gui;

static int failures = 0, checks = 0;
#define CHECK(c)                                                            \
    do {                                                                    \
        ++checks;                                                           \
        if (!(c)) {                                                         \
            ++failures;                                                     \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c);        \
        }                                                                   \
    } while (0)

static void* getProc(const char* n) { return (void*)eglGetProcAddress(n); }

struct Egl {
    EGLDisplay d = EGL_NO_DISPLAY;
    EGLContext c = EGL_NO_CONTEXT;
    EGLSurface s = EGL_NO_SURFACE;
    bool init(int w, int h, bool es = false) {
        auto getPlat = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
        d = getPlat ? getPlat(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr) : eglGetDisplay(EGL_DEFAULT_DISPLAY);
        EGLint maj, min;
        if (!eglInitialize(d, &maj, &min)) return false;
        eglBindAPI(es ? EGL_OPENGL_ES_API : EGL_OPENGL_API);
        EGLint cfgAttr[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, es ? EGL_OPENGL_ES3_BIT : EGL_OPENGL_BIT, EGL_RED_SIZE, 8,
                            EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
        EGLConfig cfg;
        EGLint n = 0;
        if (!eglChooseConfig(d, cfgAttr, &cfg, 1, &n) || n < 1) return false;
        EGLint ctxCore[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3, EGL_CONTEXT_OPENGL_PROFILE_MASK,
                            EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE};
        EGLint ctxEs[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE};
        c = eglCreateContext(d, cfg, EGL_NO_CONTEXT, es ? ctxEs : ctxCore);
        EGLint pb[] = {EGL_WIDTH, w, EGL_HEIGHT, h, EGL_NONE};
        s = eglCreatePbufferSurface(d, cfg, pb);
        return c != EGL_NO_CONTEXT && s != EGL_NO_SURFACE && eglMakeCurrent(d, s, s, c);
    }
};

static void buildUi(Context& ui, bool hover) {
    ui.newFrame();
    if (auto _ = ui.window("cx::gui", {.pos = {16, 16}, .width = 300})) {
        ui.label("OpenGL backend", {.cls = "heading"});
        ui.button("Default");
        ui.sameLine();
        ui.button("Primary", {.cls = "primary"});
        static bool chk = true;
        static float v = 0.4f;
        static std::string text = "한글 text";
        ui.checkbox("Check", chk);
        ui.slider("Value", v, 0.f, 1.f);
        ui.inputText("Name", text);
        ui.progress(0.6f);
    }
    (void)hover;
}

static std::vector<uint8_t> readback(int w, int h) {  // top-down RGBA
    std::vector<uint8_t> bottom_up((size_t)w * h * 4), out((size_t)w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, bottom_up.data());
    for (int y = 0; y < h; ++y) std::copy_n(&bottom_up[(size_t)(h - 1 - y) * w * 4], w * 4, &out[(size_t)y * w * 4]);
    return out;
}

int main(int argc, char** argv) {
    // Optional: test_gl <dir> also writes the CPU and GL images there, to look at them.
    const std::string outDir = argc > 1 ? argv[1] : "";
    const int W = 340, H = 300;
    Egl egl;
    if (!egl.init(W, H)) {
        std::printf("no headless OpenGL available: skipping GL tests\n");
        return 0;  // not a failure: the machine just cannot create a context
    }
    std::printf("GL: %s | %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));

    Context ui;
    if (!loadExampleFonts(ui.fonts)) { std::printf("no font\n"); return 1; }
    ui.style.addCss(theme::dark());
    ui.io.display_size = {(float)W, (float)H};
    for (int i = 0; i < 20; ++i) buildUi(ui, false), ui.render();
    buildUi(ui, false);
    const DrawData& dd = ui.render();
    CHECK(!dd.vtx.empty());

    gl::Renderer r;
    CHECK(r.init(getProc));
    if (!r.ready()) { std::printf("init failed: %s\n", r.error().c_str()); return 1; }

    // ---- 1. parity with the CPU rasteriser
    const Color clear = Color::hex(0x0b0c0f);
    glViewport(0, 0, W, H);
    glClearColor(clear.r, clear.g, clear.b, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    r.render(dd, ui.fonts, W, H);
    CHECK(glGetError() == 0);
    std::vector<uint8_t> gpu = readback(W, H);

    Image cpu;
    cpu.w = W; cpu.h = H;
    software::render(dd, ui.fonts, cpu, clear);
    long big = 0, nonbg = 0;
    int maxd = 0;
    double sum = 0;
    for (size_t i = 0; i < (size_t)W * H; ++i) {
        int dmax = 0;
        for (int c = 0; c < 3; ++c) dmax = std::max(dmax, std::abs((int)gpu[i * 4 + c] - (int)cpu.rgba[i * 4 + c]));
        maxd = std::max(maxd, dmax);
        sum += dmax;
        if (dmax > 8) ++big;
        if (cpu.rgba[i * 4] != (uint8_t)std::lround(clear.r * 255)) ++nonbg;
    }
    std::printf("parity: max channel diff %d, mean %.4f, pixels >8: %ld of %ld drawn\n", maxd, sum / ((double)W * H), big, nonbg);
    CHECK(nonbg > 20000);                 // something substantial was drawn
    CHECK(big * 1000 < nonbg);            // under 0.1% of drawn pixels differ noticeably
    CHECK(sum / ((double)W * H) < 0.15);  // and the average error is tiny

    if (!outDir.empty()) {
        software::savePng(cpu, (outDir + "/gl_parity_cpu.png").c_str());
        Image g; g.w = W; g.h = H; g.rgba = gpu;
        for (size_t i = 3; i < g.rgba.size(); i += 4) g.rgba[i] = 255;
        software::savePng(g, (outDir + "/gl_parity_gpu.png").c_str());
    }

    // ---- 1b. a second render with an unchanged atlas must look the same (the atlas texture has to be rebound every frame)
    glClear(GL_COLOR_BUFFER_BIT);
    r.render(dd, ui.fonts, W, H);
    std::vector<uint8_t> again = readback(W, H);
    long changed_px = 0;
    for (size_t i = 0; i < (size_t)W * H * 4; ++i) changed_px += again[i] != gpu[i];
    std::printf("second render differs in %ld bytes\n", changed_px);
    CHECK(changed_px == 0);
    // and with another texture bound by the application in between
    GLuint other = 0;
    glGenTextures(1, &other);
    glBindTexture(GL_TEXTURE_2D, other);
    glClear(GL_COLOR_BUFFER_BIT);
    r.render(dd, ui.fonts, W, H);
    GLint bound = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
    CHECK((GLuint)bound == other);  // the application's binding survives
    std::vector<uint8_t> third = readback(W, H);
    changed_px = 0;
    for (size_t i = 0; i < (size_t)W * H * 4; ++i) changed_px += third[i] != gpu[i];
    CHECK(changed_px == 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &other);

    // ---- 2. GL state is restored
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_SCISSOR_TEST);
    glScissor(5, 6, 7, 8);
    glViewport(1, 2, 30, 40);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_FALSE, GL_TRUE, GL_FALSE);
    glActiveTexture(GL_TEXTURE0 + 3);
    r.render(dd, ui.fonts, W, H);
    GLint vp[4], sb[4], at = 0;
    GLboolean cm[4];
    glGetIntegerv(GL_VIEWPORT, vp);
    glGetIntegerv(GL_SCISSOR_BOX, sb);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &at);
    glGetBooleanv(GL_COLOR_WRITEMASK, cm);
    CHECK(glIsEnabled(GL_DEPTH_TEST) && !glIsEnabled(GL_BLEND) && glIsEnabled(GL_SCISSOR_TEST) && !glIsEnabled(GL_CULL_FACE));
    CHECK(vp[0] == 1 && vp[1] == 2 && vp[2] == 30 && vp[3] == 40);
    CHECK(sb[0] == 5 && sb[1] == 6 && sb[2] == 7 && sb[3] == 8);
    CHECK(at == (GLint)(GL_TEXTURE0 + 3));
    CHECK(cm[0] && !cm[1] && cm[2] && !cm[3]);
    glActiveTexture(GL_TEXTURE0);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    CHECK(glGetError() == 0);

    // ---- 3. HiDPI: the UI keeps its window coordinates (100x60), the framebuffer is 200x120
    {
        Context u2;
        loadExampleFonts(u2.fonts);
        u2.style.addCss(theme::dark());
        u2.io.display_size = {100, 60};
        for (int i = 0; i < 3; ++i) {
            u2.newFrame();
            if (auto _ = u2.window("Box", {.pos = {10, 10}, .width = 80, .resizable = false})) {
                u2.button("Hi");
            }
            u2.render();
        }
        const DrawData& d2 = u2.render();
        glViewport(0, 0, 200, 120);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        r.render(d2, u2.fonts, 200, 120);
        std::vector<uint8_t> full((size_t)W * H * 4);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, full.data());
        // framebuffer pixel (x, y counted from the top of the 200x120 area); GL row 0 is the bottom
        auto lum = [&](int x, int y_top) {
            const uint8_t* p = &full[((size_t)(119 - y_top) * W + x) * 4];
            return (int)p[0] + p[1] + p[2];
        };
        // the window covers UI x 10..90, y 10..(10+height). In framebuffer pixels: x 20..180, y 20..
        CHECK(lum(100, 50) > 30);     // inside the window (UI 50,25): lit
        CHECK(lum(10, 50) == 0);      // left of the window (UI x=5)
        CHECK(lum(190, 50) == 0);     // right of the window (UI x=95)
        CHECK(lum(100, 8) == 0);      // above the window (UI y=4)
        CHECK(lum(100, 60) > 30);     // window body at framebuffer y=60 (UI y=30)
        // find the window's left edge: the first lit pixel on a row must be at ~x=20, not ~x=10
        int first = -1;
        for (int x = 0; x < 200 && first < 0; ++x)
            if (lum(x, 60) > 30) first = x;
        CHECK(first >= 17 && first <= 22);
        CHECK(glGetError() == 0);
    }

    r.shutdown();
    CHECK(!r.ready());

    // ---- 4. OpenGL ES 3.0: same UI, ES shaders ("#version 300 es"), compared with the same CPU image
    {
        Egl es;
        if (!es.init(W, H, true)) {
            std::printf("no OpenGL ES 3 context available: skipping the ES check\n");
        } else {
            using ClearColorFn = void (*)(float, float, float, float);
            using ClearFn = void (*)(unsigned);
            using ReadFn = void (*)(int, int, int, int, unsigned, unsigned, void*);
            using GetStrFn = const unsigned char* (*)(unsigned);
            auto clearColor = (ClearColorFn)getProc("glClearColor");
            auto clearFn = (ClearFn)getProc("glClear");
            auto readFn = (ReadFn)getProc("glReadPixels");
            auto getStr = (GetStrFn)getProc("glGetString");
            std::printf("ES: %s\n", getStr(0x1F02 /*GL_VERSION*/));
            gl::Renderer re;
            CHECK(re.init(getProc, {.glsl_version = "#version 300 es"}));
            if (!re.ready()) std::printf("ES init failed: %s\n", re.error().c_str());
            else {
                clearColor(clear.r, clear.g, clear.b, 1.f);
                clearFn(0x4000 /*GL_COLOR_BUFFER_BIT*/);
                re.render(dd, ui.fonts, W, H);
                std::vector<uint8_t> bu((size_t)W * H * 4);
                readFn(0, 0, W, H, 0x1908, 0x1401, bu.data());
                long bigEs = 0;
                double sumEs = 0;
                for (int y = 0; y < H; ++y)
                    for (int x = 0; x < W; ++x) {
                        const uint8_t* a = &bu[((size_t)(H - 1 - y) * W + x) * 4];
                        const uint8_t* b = &cpu.rgba[((size_t)y * W + x) * 4];
                        int dm = std::max({std::abs(a[0] - b[0]), std::abs(a[1] - b[1]), std::abs(a[2] - b[2])});
                        sumEs += dm;
                        bigEs += dm > 8;
                    }
                std::printf("ES parity: mean %.4f, pixels >8: %ld\n", sumEs / ((double)W * H), bigEs);
                CHECK(bigEs * 1000 < nonbg);
                CHECK(sumEs / ((double)W * H) < 0.15);
                re.shutdown();
            }
        }
    }

    std::printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
