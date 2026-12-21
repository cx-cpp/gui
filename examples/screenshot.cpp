// Headless demo: runs the UI through a scripted interaction and writes PNG screenshots
// using the CPU rasteriser. Usage: screenshot [output_dir]
#include <cstdio>
#include <string>

#include "demo_ui.h"
#include "font_search.h"
#include "cx/gui/backend/software.h"

using namespace cx::gui;

struct Sim {
    Context ui;
    DemoState st;
    Image img;
    std::string out;

    void frame(int n = 1) {
        for (int i = 0; i < n; ++i) {
            ui.newFrame();
            demoUI(ui, st);
            ui.render();
        }
    }
    void move(Vec2 p) { ui.io.mouse_pos = p; }
    void press() { ui.io.mouse_down[0] = true; }
    void release() { ui.io.mouse_down[0] = false; }
    void click(const char* name) {
        move(st.rects.at(name).center());
        frame(2);
        press();
        frame(2);
        release();
        frame(2);
    }
    void drag(Vec2 from, Vec2 to) {
        move(from);
        frame(2);
        press();
        frame(2);
        for (int i = 1; i <= 10; ++i) {
            move(from + (to - from) * (i / 10.f));
            frame(1);
        }
        release();
        frame(30);
    }
    void shot(const char* file) {
        software::render(ui.render(), ui.fonts, img, Color::hex(0x0b0c0f));
        std::string p = out + "/" + file;
        std::printf("%s %s\n", software::savePng(img, p.c_str()) ? "wrote" : "FAILED", p.c_str());
    }
};

int main(int argc, char** argv) {
    Sim sim;
    sim.out = argc > 1 ? argv[1] : ".";
    if (!loadExampleFonts(sim.ui.fonts)) {
        std::fprintf(stderr, "no font found; set CX_GUI_FONT=/path/to/font.ttf\n");
        return 1;
    }
    sim.ui.io.display_size = {1120, 600};
    sim.st.custom_css_path = std::string(CX_GUI_EXAMPLES_DIR) + "/theme_custom.css";
    applyTheme(sim.ui, sim.st);
    for (auto& e : sim.ui.style.errors()) std::fprintf(stderr, "style error: %s\n", e.c_str());

    sim.frame(30);
    sim.shot("01_dark.png");

    sim.move(sim.st.rects.at("primary").center());
    sim.frame(30);
    sim.shot("02_hover_primary.png");

    sim.click("check_a");
    sim.click("name");
    sim.ui.io.addUtf8(" 안녕");
    sim.frame(3);
    sim.move({sim.st.rects["volume"].min.x + sim.st.rects["volume"].width() * 0.2f, sim.st.rects["volume"].center().y});
    sim.press();
    sim.frame(3);
    sim.release();
    sim.frame(30);
    sim.shot("03_focus_typing.png");

    sim.click("light");
    sim.frame(40);
    sim.shot("04_light.png");

    sim.click("Pink");
    sim.click("dark");
    sim.frame(40);
    sim.shot("05_dark_pink.png");

    // wheel-scroll the "Scrolling" window
    WindowInfo sc;
    sim.ui.windowInfo("Scrolling", sc);
    sim.move(sc.pos + Vec2(80, 90));
    sim.frame(3);
    sim.ui.io.mouse_wheel = -3;
    sim.frame(50);
    sim.shot("07_scrolled.png");

    // shrink the main window from its bottom-right corner: content no longer fits and scrolls
    WindowInfo w;
    sim.ui.windowInfo("cx::gui", w);
    Vec2 corner = w.pos + w.size - Vec2(6, 6);
    sim.drag(corner, corner + Vec2(-60, -250));
    sim.move(w.pos + Vec2(120, 200));
    sim.frame(3);
    sim.ui.io.mouse_wheel = -2;
    sim.frame(40);
    sim.shot("08_resized.png");

    // Editor window: list box selection, then select text in the multi-line field and copy/paste.
    sim.click("files");  // lands in the first rows of the list
    sim.ui.io.addKey(Key::Down);
    sim.frame(3);
    sim.click("code");
    sim.ui.io.ctrl = true;
    sim.ui.io.addKey(Key::A);
    sim.frame(2);
    sim.ui.io.ctrl = false;
    sim.shot("09_editor_select_all.png");
    // IME preedit: a half-composed Hangul syllable at the end of the text
    sim.ui.io.ctrl = true;
    sim.ui.io.addKey(Key::End);
    sim.ui.io.ctrl = false;
    sim.ui.io.addKey(Key::Right);
    sim.frame(2);
    sim.ui.io.setComposition("한", 1);
    sim.frame(3);
    sim.shot("10_editor_preedit.png");
    sim.ui.io.setComposition("", 0);
    // horizontal wheel over the file list scrolls it sideways (the last file name is very long)
    sim.move(sim.st.rects.at("files").center());
    sim.frame(3);
    sim.ui.io.mouse_wheel_x = 4;
    sim.frame(50);
    sim.shot("11_editor_hscroll.png");

    // wrapped notes: select a word by double click, type over it, undo, redo
    sim.click("notes");
    sim.ui.io.ctrl = true;
    sim.ui.io.addKey(Key::End);
    sim.ui.io.ctrl = false;
    sim.ui.io.addUtf8(" Edited!");
    sim.frame(3);
    sim.ui.io.ctrl = true;
    sim.ui.io.addKey(Key::Z);
    sim.frame(3);
    sim.ui.io.ctrl = false;
    sim.shot("12_notes_wrap_undo.png");
    return 0;
}
