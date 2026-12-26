#pragma once
#include <string>
#include <vector>

namespace cx::gui {

enum class EventType {
    Close,
    Resize,
    Expose,
    MouseLeave,
    MouseMove,
    MouseDown,
    MouseUp,
    MouseWheel,
    KeyDown,
    KeyUp,
    Text,
    Compose,
    Drop,
};

enum class MouseButton { None, Left, Middle, Right };

enum class Key {
    None,
    Escape,
    Enter,
    Tab,
    Backspace,
    Delete,
    Left,
    Right,
    Up,
    Down,
    Home,
    End,
    PageUp,
    PageDown,
    Insert,
    Space,
    Minus,
    Equal,
    Comma,
    Period,
    Slash,
    // clang-format off
    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    Menu,
    Plus,
    Alt,
    // clang-format on
};

struct Event {
    EventType type = EventType::Close;
    float x = 0;
    float y = 0;
    float dx = 0;
    float dy = 0;
    int width = 0;
    int height = 0;
    MouseButton button = MouseButton::None;
    int clicks = 1;
    Key key = Key::None;
    std::string text;
    std::vector<std::string> files;
    bool shift = false;
    bool ctrl = false;
    bool alt = false;
    bool repeat = false;
};

}  // namespace cx::gui
