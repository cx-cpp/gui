#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>
#include <vector>

using namespace cx::gui;

int main() {
    Window window("Showcase", 960, 640);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) {
        std::printf("%s\n%s\n", window.error().c_str(), renderer.error().c_str());
        return 1;
    }

    std::string page = "Trips";
    std::string status = "Ready";
    std::string search;
    std::string task;
    std::string log = "Book the early train.\nAsk about a late check-in.\nBring a light jacket.\nTry the coffee street.\n";
    std::vector<std::string> recent{"Jeju.trip", "Busan.trip", "Gangneung.trip"};
    bool tickets = true;
    bool hotel = true;
    bool camera = false;
    bool offline = false;
    bool share = true;
    bool locked = false;
    int saved = 3;

    Ui ui(window, renderer);
    auto theme = [&](const std::string& name) {
        if (!ui.loadStyle("assets/" + name + ".css")) std::printf("%s\n", ui.styleError().c_str());
    };
    auto go = [&](const std::string& name) {
        return [&page, name] { page = name; };
    };
    auto add = [&] {
        if (task.empty()) return;
        log += task + "\n";
        task.clear();
    };

    ui.setMenuBar(menuBar(
        menu("File",
             item("New trip", "Ctrl+N", [&] { status = "New trip"; }),
             menu("Open recent", items(recent, [&](const std::string& name) { status = "Opened " + name; })),
             item("Save", "Ctrl+S", [&] { ++saved; }),
             separator(),
             check("Work offline", offline),
             enabled(locked, item("Unlock", [&] { locked = false; })),
             separator(),
             item("Quit", "Ctrl+Q", [&] { ui.close(); })),
        menu("View",
             item("Dark", "Ctrl+1", [&] { theme("dark"); }),
             item("Light", "Ctrl+2", [&] { theme("light"); }))));

    ui.add(row(
        style("sidebar", column(
            style("brand", label("Voyage")),
            style("nav", button("Trips", go("Trips"))),
            style("nav", button("Places", go("Places"))),
            style("nav", button("Photos", go("Photos"))),
            style("spacer", column()),
            style("hint", label("Saved ", saved, " times")))),
        style("main", column(
            style("top", row(
                style("heading", label(page)),
                input("Search", search),
                style("primary", button("Share", [&] { status = "Link copied"; })))),
            style("cards", row(
                style("card hero", column(
                    image("assets/coast.jpg"),
                    style("subtitle", label("East coast")),
                    label("Three days along the sea, with a sunrise walk and a night market."),
                    style("tags", row(style("tag blue", label("Sea")), style("tag green", label("Walk")), style("tag pink", label("Food")))))),
                style("card", column(
                    style("subtitle", label("Checklist")),
                    checkbox("Train tickets", tickets),
                    checkbox("Hotel", hotel),
                    checkbox("Camera", camera),
                    checkbox("Share with friends", share),
                    style("actions", row(
                        style("primary", button("Save", [&] { ++saved; })),
                        button("Reset", [&] { tickets = hotel = camera = share = false; }),
                        enabled(locked, button("Locked", nullptr)))))))),
            style("cards", row(
                style("card", column(
                    style("subtitle", label("Notes")),
                    row(input("Write a note and press Enter", task, add), button("Add", add)),
                    scroll(84, label(log)))),
                style("card banner", column(
                    style("subtitle", label("Next stop")),
                    style("big", label("Gangneung")),
                    label("Status: ", status)))))))));

    theme("dark");
    ui.run();
}
