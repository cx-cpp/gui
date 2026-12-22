#pragma once
#include <string>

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
    A,
    C,
    V,
    X,
    Y,
    Z,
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
    Key key = Key::None;
    std::string text;
    bool shift = false;
    bool ctrl = false;
    bool alt = false;
};

}  // namespace cx::gui
