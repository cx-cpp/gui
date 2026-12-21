[English](styles.md) | [한국어](styles.ko.md)

[Documentation](../index.md) / Usage

# Styles

Style rules define how widgets look.
For developers who build a UI with gui.

## Contents

- [Overview](#overview)
- [1. CSS](#1-css)
- [2. C++](#2-c)

## Overview

Style rules are written as CSS-like text or set from C++.
Both change the same rules.

- `cx::gui::theme::dark()` and `cx::gui::theme::light()` are built-in themes. They are strings of CSS.
- Without a theme, widgets have no background or border.
- The built-in themes define the classes `primary` and `danger` for buttons.
- A built-in theme and a few C++ calls are enough. Writing CSS is optional.

## 1. CSS

### Rules

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

| Rule | Description |
|---|---|
| `:root { --accent: ... }` | Defines a variable. Changing it recolors everything that uses it |
| `button { ... }` | Applies to every button |
| `button.neon { ... }` | Applies to buttons with the class `neon` |
| `button.neon:hover { ... }` | Applies in a state. The states are `hover`, `active`, `focus`, `disabled` and `checked` |

`background` with two colors is a top-to-bottom gradient.

To give a widget a class, pass `.cls`:

```cpp
ui.button("Delete", {.cls = "danger"});
```

### Files and reloading

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

| Function | Description |
|---|---|
| `addCss(text)` | Adds the rules in a string |
| `addFile(path)` | Adds the rules in a file |
| `reloadIfChanged()` | Reloads the files that changed.<br>Call it every frame to see saved changes without restarting |
| `errors()` | Lists the errors found while parsing |

Rules that are added later override earlier ones.

### Properties

| Property | Description |
|---|---|
| `background` | One color, or two colors for a gradient |
| `border` | `width color`, for example `1 #444` |
| `radius` | Corner radius |
| `shadow` | `x y blur spread color` |
| `color` | Text color |
| `accent` | Fill color of sliders and the caret |
| `mark` | Color of check marks, arrows and the dots of `grip` |
| `selection` | Text selection color |
| `padding` | `horizontal vertical` |
| `font-size`, `height`, `size`, `spacing` | Font size, height, checkbox size and spacing |
| `transition` | Duration of the state-change animation, for example `0.14` or `200ms` |

The `scrollbar` rule uses `background` for the track, `accent` for the thumb and `size` for the width.
The `grip` rule is the resize handle of a window.
Its `size` is the size of the grab area.

### Colors and widgets

- Colors: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(color, 0.5)`, `transparent` and `var(--name)`.
- Widget names: `window`, `title`, `label`, `button`, `checkbox`, `slider`, `input`, `progress`, `separator`, `header`, `scrollbar`, `grip`, `child`, `list` and `item`.

## 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(cx::gui::Color::hex(0x4a90e2), cx::gui::Color::hex(0x2c5f9e));
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
```

| Function | Description |
|---|---|
| `rule(selector)` | Returns the rule for a CSS selector. Set its properties directly |
| `setGradient(top, bottom)` | Sets a top-to-bottom gradient |
| `setAccent(color)` | Sets the accent color of the theme |
| `setVariable(name, value)` | Sets a CSS variable |
