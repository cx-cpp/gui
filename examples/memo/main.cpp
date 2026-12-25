#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>

using namespace cx::gui;

int main() {
    Window window("Memo", 480, 360);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) {
        std::printf(
            "%s\n%s\n",
            window.error().c_str(),
            renderer.error().c_str()
        );
        return 1;
    }

    std::string typed;
    std::string notes;
    int count = 0;

    auto add = [&] {
        if (typed.empty()) return;
        ++count;
        notes += std::to_string(count) + ". " + typed + "\n";
        typed.clear();
    };

    Ui ui(window, renderer);
    ui.add(
        column(
            label("Notes: ", count).style("title"),
            row(
                input("Write a note and press Enter", typed, add),
                button("Add", add)
            ),
            scroll(180, label(notes)).style("notes")
        )
    );

    if (!ui.loadStyle("assets/style.css"))
        std::printf("%s\n", ui.styleError().c_str());

    ui.run();
}
