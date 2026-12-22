#include <cstdio>
#include <cx/gui/window.hpp>

int main() {
    cx::gui::Window window("hello", 480, 300);
    if (!window.ok()) {
        std::fprintf(stderr, "%s\n", window.error().c_str());
        return 1;
    }
    window.waitClose();
}
