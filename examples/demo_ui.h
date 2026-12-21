#pragma once
// The demo UI shared by the headless screenshot tool and the SDL window demo.
#include <map>
#include <string>
#include <vector>

#include "cx/gui/gui.h"

struct DemoState {
    bool check_a = true, check_b = false, check_c = true;
    float volume = 0.65f, brightness = 42.f, radius = 7.f, thin = 0.4f;
    std::string name = "cx::gui";
    std::string note = "한글도 입력돼요";
    bool open_adv = true;
    float progress = 0.62f;
    int clicks = 0;
    int theme = 0;   // 0 dark, 1 light
    int accent = 0;
    int file_sel = 2;
    std::string notes = "Long lines wrap at word boundaries and Ctrl+Z / Ctrl+Y undo and redo. 긴 문장은 단어 단위로 줄바꿈돼요.";
    std::string code = "// 여러 줄 입력\nint main() {\n    puts(\"hello, cx::gui\");\n    return 0;\n}\n";
    std::string custom_css_path;  // optional user stylesheet, reloaded live
    std::map<std::string, cx::gui::Rect> rects;  // widget rectangles, so scripts can click them
};

inline void applyTheme(cx::gui::Context& ui, DemoState& s) {
    using namespace cx::gui;
    ui.style.clear();
    ui.style.addCss(s.theme == 0 ? theme::dark() : theme::light());
    if (!s.custom_css_path.empty()) ui.style.addFile(s.custom_css_path);
    static const Color accents[] = {Color::hex(0x5b8cff), Color::hex(0x2fbf71), Color::hex(0xff5fa2), Color::hex(0xff9f43)};
    ui.style.setAccent(s.theme == 1 && s.accent == 0 ? Color::hex(0x3d74f5) : accents[s.accent]);
    for (const char* w : {"button", "input", "slider", "header"}) ui.style.rule(w).radius = s.radius;
}

inline void demoUI(cx::gui::Context& ui, DemoState& s) {
    using namespace cx::gui;
    auto rec = [&](const char* name) { s.rects[name] = ui.lastItemRect(); };

    if (auto _ = ui.window("cx::gui", {.pos = {28, 28}, .width = 372})) {
        ui.label("Widgets", {.cls = "heading"});
        ui.label("Immediate-mode API, CSS-like styling", {.cls = "muted"});
        ui.separator();

        if (ui.button("Default")) s.clicks++;
        rec("default");
        ui.sameLine();
        if (ui.button("Primary", {.cls = "primary"})) s.clicks++;
        rec("primary");
        ui.sameLine();
        if (ui.button("Danger", {.cls = "danger"})) s.clicks++;
        ui.sameLine();
        ui.button("Disabled", {.disabled = true});
        char buf[64];
        std::snprintf(buf, sizeof buf, "Clicked %d times", s.clicks);
        ui.label(buf, {.cls = "muted"});

        ui.checkbox("Anti-aliasing", s.check_a);
        rec("check_a");
        ui.checkbox("Soft shadows", s.check_b);
        ui.checkbox("Hot reload styles", s.check_c);

        ui.slider("Volume", s.volume, 0.f, 1.f, "%.2f");
        rec("volume");
        ui.slider("Brightness", s.brightness, 0.f, 100.f, "%.0f%%");

        ui.inputText("Name", s.name);
        rec("name");
        ui.inputText("Note", s.note);
        ui.progress(s.progress);

        if (ui.header("Advanced", s.open_adv)) {
            ui.label("Hover, press and focus states animate", {.cls = "muted"});
            ui.slider("Thin slider##thin", s.thin, 0.f, 1.f, "%.2f", {.cls = "thin"});
        }
    }

    if (auto _ = ui.window("Theme", {.pos = {428, 28}, .width = 304})) {
        ui.label("Base theme", {.cls = "muted"});
        if (ui.button("Dark", {.width = 129})) { s.theme = 0; applyTheme(ui, s); }
        rec("dark");
        ui.sameLine();
        if (ui.button("Light", {.width = 129})) { s.theme = 1; applyTheme(ui, s); }
        rec("light");
        ui.label("Accent colour", {.cls = "muted"});
        const char* names[] = {"Blue", "Green", "Pink", "Orange"};
        for (int i = 0; i < 4; ++i) {
            if (i) ui.sameLine(6);
            if (ui.button(names[i], {.cls = "ghost", .width = 66})) { s.accent = i; applyTheme(ui, s); }
            rec(names[i]);
        }
        if (ui.slider("Corner radius", s.radius, 0.f, 16.f, "%.0f")) applyTheme(ui, s);
        rec("radius");
    }

    if (auto _ = ui.window("Custom classes", {.pos = {428, 262}, .width = 304})) {
        ui.label("From theme_custom.css", {.cls = "muted"});
        ui.button("Pill", {.cls = "pill"});
        ui.sameLine();
        ui.button("Neon", {.cls = "neon"});
        ui.sameLine();
        ui.button("Outline", {.cls = "outline"});
        ui.checkbox("Round check##round", s.check_b, {.cls = "round"});
    }

    // Taller than max_height, so it scrolls (wheel, scrollbar drag, or track click).
    if (auto _ = ui.window("Scrolling", {.pos = {428, 426}, .width = 304, .max_height = 168})) {
        for (int i = 1; i <= 18; ++i) {
            char line[64];
            std::snprintf(line, sizeof line, "Entry %02d  -  scroll with the mouse wheel", i);
            ui.label(line, {.cls = i % 3 == 0 ? "accent" : "muted"});
        }
    }

    // Child regions, list box and multi-line text field (selection, copy/paste, Hangul composition).
    if (auto _ = ui.window("Editor", {.pos = {760, 28}, .width = 330, .resizable = true})) {
        ui.label("Files", {.cls = "muted"});
        static const std::vector<std::string> files = {"main.cpp", "context.cpp", "textedit.cpp", "scroll.cpp", "theme.cpp",
                                                        "style.cpp", "font.cpp", "draw.cpp", "README.md", "CMakeLists.txt",
                                                        "a_rather_long_file_name_that_needs_sideways_scrolling.cpp"};
        ui.listBox("files", s.file_sel, files, {.height = 100});
        rec("files");
        ui.label("Source", {.cls = "muted"});
        ui.inputMultiline("##code", s.code, {.width = -1, .height = 104, .wrap = false});  // code: no wrapping
        rec("code");
        ui.label("Notes (wrapped)", {.cls = "muted"});
        ui.inputMultiline("##notes", s.notes, {.width = -1, .height = 74});
        rec("notes");
        ui.label("Log (child region)", {.cls = "muted"});
        if (auto _ = ui.child("log", {0, 78})) {
            for (int i = 1; i <= 14; ++i) {
                char line[96];
                std::snprintf(line, sizeof line, "[%02d] a wide log line that scrolls both ways, entry number %d ........", i, i);
                ui.selectable(line, i == 3);
            }
        }
    }
}
