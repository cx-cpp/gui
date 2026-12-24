#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>
#include <vector>

using namespace cx::gui;

struct Track {
    std::string title;
    std::string artist;
    std::string cover;
    int length = 0;
};

std::string clock(int seconds) {
    std::string rest = std::to_string(seconds % 60);
    return std::to_string(seconds / 60) + (rest.size() < 2 ? ":0" : ":") + rest;
}

int main() {
    Window window("Tideline", 1080, 650);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) {
        std::printf("%s\n%s\n", window.error().c_str(), renderer.error().c_str());
        return 1;
    }

    const std::vector<Track> tracks{
        {"Low Tide", "Mara Ellis", "assets/tide.jpg", 222},
        {"Amber Room", "The Quiet Hour", "assets/amber.jpg", 245},
        {"Last Train Home", "Noon Parade", "assets/night.jpg", 178},
        {"Fern", "Olive & Pine", "assets/fern.jpg", 196},
        {"Terracotta", "Casa Lenta", "assets/arches.jpg", 230},
        {"Pulse", "Night Signal", "assets/pulse.jpg", 261},
    };
    std::size_t current = 0;
    std::string title;
    std::string artist;
    std::string cover;
    std::string elapsed;
    std::string total;
    std::string search;
    int position = 0;
    int length = 0;
    int volume = 70;
    bool playing = false;
    std::string page = "Good evening";
    bool shuffle = true;
    bool repeat = false;

    auto seek = [&] { elapsed = clock(position); };
    auto play = [&](std::size_t index) {
        current = index;
        title = tracks[index].title;
        artist = tracks[index].artist;
        cover = tracks[index].cover;
        length = tracks[index].length;
        total = clock(length);
        position = 0;
        playing = true;
        seek();
    };
    play(0);

    auto open = [&](const std::string& name) {
        return [&page, name] { page = name; };
    };
    auto step = [&](std::size_t amount) {
        return [&, amount] { play((current + amount) % tracks.size()); };
    };
    auto card = [&](std::size_t index) {
        return style("card", column(
            image(tracks[index].cover),
            style("name", label(tracks[index].title)),
            row(style("dim", label(tracks[index].artist)), style("round small", button("▶", [&, index] { play(index); })))));
    };
    auto line = [&](std::size_t index) {
        return style("line", row(
            image(tracks[index].cover),
            style("track", button(tracks[index].title, [&, index] { play(index); })),
            style("dim", label(clock(tracks[index].length)))));
    };

    Ui ui(window, renderer);
    ui.setTitleBar(titleBar(
        image("assets/logo.png"),
        style("brand", label("Tideline")),
        style("search", input("Search songs and artists", search))));

    ui.add(column(
        style("body", row(
            style("sidebar", column(
                style("section", label("LIBRARY")),
                style("nav", button("Home", open("Good evening"))),
                style("nav", button("Albums", open("Albums"))),
                style("nav", button("Artists", open("Artists"))),
                style("section", label("PLAYLISTS")),
                style("nav", button("Sunday morning", open("Sunday morning"))),
                style("nav", button("Long drive", open("Long drive"))),
                style("nav", button("Focus", open("Focus"))))),
            style("main", column(
                style("hero", row(
                    style("words", column(
                        style("section", label("ALBUM OF THE WEEK")),
                        style("huge", label("Low Tide")),
                        label("Slow guitars and field recordings from a winter by the sea."),
                        row(style("primary", button("▶  Play", [&] { play(0); })), style("ghost", button("Add to library", nullptr))))),
                    image("assets/tide.jpg"))),
                style("heading", label(page)),
                style("cards", row(card(1), card(2), card(3), card(4))))),
            style("queue", column(
                style("heading", label("Up next")),
                line(1), line(2), line(3), line(4), line(5),
                style("options", column(checkbox("Shuffle", shuffle), checkbox("Repeat", repeat))))))),
        style("player", row(
            image(cover),
            style("now", column(style("name", label(title)), style("dim", label(artist)))),
            style("center", column(
                style("controls", row(
                    style("round", button("◀", step(tracks.size() - 1))),
                    style("round primary", button(pick(playing, "■", "▶"), [&] { playing = !playing; })),
                    style("round", button("▶", step(1))))),
                style("seek", row(
                    style("dim", label(elapsed)),
                    slider(position, 0, length, seek),
                    style("dim", label(total)))))),
            style("volume", row(
                style("dim", label("Volume")),
                slider(volume, 0, 100),
                style("dim number", label(volume))))))));

    ui.every(1000, [&] {
        if (!playing) return;
        if (++position > length) play((current + 1) % tracks.size());
        seek();
    });

    if (!ui.loadStyle("assets/style.css"))
        std::printf("%s\n", ui.styleError().c_str());

    ui.run();
}
