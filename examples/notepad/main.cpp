#include <cx/gui/ui.hpp>

#include <memory>
#include <string>

using namespace cx::gui;

NodePtr notepadMenu() {
    return menuBar(
        menu(
            "파일(&F)",
            item("새 창(&N)").id("new-window").shortcut("Ctrl+Shift+N"),
            item("열기(&O)...").id("open").shortcut("Ctrl+O"),
            item("저장(&S)").id("save").shortcut("Ctrl+S"),
            separator(),
            item("끝내기(&X)").id("quit")
        ),
        menu(
            "보기(&V)",
            check("상태 표시줄(&S)", true).id("show-status")
        )
    );
}

NodePtr notepadBody() {
    return textarea("내용을 입력하세요", 20).id("editor");
}

void notepadWindow(Ui& ui) {
    ui.setMenuBar(notepadMenu());
    ui.add(notepadBody());
    ui.watchStyle("assets/style.css");

    auto editor = ui.find<TextArea>("editor");
    auto status = ui.find<Check>("show-status");
    auto path = std::make_shared<std::string>();
    auto changed = std::make_shared<bool>(false);

    ui.setStatusBar(
        statusbar(
            label(LabelPart([path] { return path->empty() ? std::string("제목 없음") : *path; })),
            spacer(),
            label(LabelPart([changed] { return *changed ? std::string("수정됨") : std::string(); }))
        ).enabled([status] { return status.checked(); })
    );

    auto save = [&ui, editor, path, changed](std::function<void()> then) {
        auto write = [editor, path, changed, then](const std::string& to) {
            if (to.empty() || !writeText(to, editor.text())) return;
            *path = to;
            *changed = false;
            if (then) then();
        };
        if (path->empty())
            ui.saveFile({{"텍스트 문서", "txt"}}, "메모.txt", write);
        else
            write(*path);
    };

    ui.on("editor", [changed] { *changed = true; });
    ui.on("new-window", [&ui] { ui.app().open("메모장", 900, 600, notepadWindow); });
    ui.on("open", [&ui, editor, path, changed] {
        ui.openFile({{"텍스트 문서", "txt"}}, [editor, path, changed](const std::string& from) {
            std::string text;
            if (from.empty() || !readText(from, text)) return;
            editor.setText(text);
            *path = from;
            *changed = false;
        });
    });
    ui.on("save", [save] { save(nullptr); });
    ui.on("quit", [&ui] { ui.close(); });

    ui.onCloseRequest([&ui, changed, save] {
        if (!*changed) return true;
        ui.ask("변경 내용을 저장할까요?", {"저장", "저장 안 함", "취소"}, [&ui, changed, save](int picked) {
            if (picked == 0) save([&ui] { ui.close(); });
            if (picked == 1) {
                *changed = false;
                ui.close();
            }
        });
        return false;
    });
}

int main() {
    App app;
    app.open("메모장", 900, 600, notepadWindow);
    app.run();
}
