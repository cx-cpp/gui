# Changes

English | [한국어](CHANGES.ko.md)

There is no numbered release yet. Changes are grouped by release, newest first. Inside a group, items are listed in the order they were added.

## Not released yet

### Added

| Item | Detail |
|---|---|
| `button` text parts and `pick` | Button text can show variables. `pick(flag, yes, no)` picks one of two texts. |
| `combo` | Drop-down list bound to an `int` |
| Keyboard focus | Tab and Shift+Tab move between widgets. CSS `outline` and `outline-*` properties. |
| `textarea` | Text input with several lines. `:placeholder` state for `input` and `textarea`. |
| `radio` | Radio buttons that share an `int` |
| Widget parts | Selectors such as `checkbox::box`, `slider::thumb`, `menu::popup`. `all: unset`, `currentcolor`, `accentcolor`, `mark-shape`, `stroke-width`. |
| Built-in light style | Every widget has a default look written in CSS, which your CSS overrides |
| `tabs` | Pages with a row of tab buttons |
| `list` | Scrolling list with one selected row |
| `dialog` | Modal dialog with a backdrop |
| `tooltip` | Text shown after the pointer rests on a widget. CSS `show-delay`. |
| `contextmenu` | Menu opened by right click, Shift+F10 or the menu key. `Key::Menu`. |
| `spin` | Number input with step buttons |
| `toggle` | On and off switch bound to a `bool` |
| `collapse` | Section that opens and closes. `:expanded` state. |
| `hsplit`, `vsplit` | Two panes with a draggable handle |
| `statusbar` | Bar fixed to the bottom of the window |
| `toast` | Notifications that stack in the corner and close by themselves |
| `table` | Rows and columns with sorting and resizable columns |
| `tree` | Rows that expand and collapse. `TreeNode`. |
| File dialogs | `openFile`, `openFiles`, `saveFile`, `openFolder`, `FileFilter` |
| `column` and `row` from a vector | `column(std::vector<NodePtr>)` and `row(std::vector<NodePtr>)` for widgets made in a loop |
| Split panes | `.minSize(first, second)` for the smallest pane sizes. Double-click the line or press Enter to fold a pane, chosen with `.collapsible(Pane, bool&)`. `:collapsed` state. |
| CSS `@import` | A CSS file reads other CSS files. Paths are relative to the importing file. `watchStyle` watches every imported file. Missing files and import cycles are reported by `styleError()`. |
| Chaining | `.icon()`, `.style()`, `.enabled()` and `.tooltip()` after any widget function, such as `button("Save", fn).icon("save").style("primary")`. The wrapping forms keep working. |
| Icons | `icon(name or path)`, 44 built-in SVG icons, icons first in `button`, `item`, `tab`, `toggle` and `collapse`, CSS type `icon`, `icon-size`, status colors, `ui.iconError()`. `mark-shape` uses the same SVG lines. Adds nanosvg to `third_party/`. |

### Breaking changes

| Change | How to move your code |
|---|---|
| Internal types such as `Node`, `Layout`, `Look`, `DrawList`, `Rect`, `TextStyle` and `Cursor` moved into `cx::gui::detail` too | Programs that only use widget functions, `Ui`, `Window`, `Renderer`, `Font`, `NodePtr` and the other public types need no change. Code that named an internal type writes `detail::` in front of it. |
| Internal functions such as `makeButton`, `makeColumn`, `addChild` and `labelPart` moved into `cx::gui::detail`, so editors no longer suggest them | Widget functions such as `button` and `column` are unchanged. Code that called `makeColumn()` or `makeRow()` with `addChild` uses `column(std::move(list))` or `row(std::move(list))` with a `std::vector<NodePtr>`. |
| The built-in look is now light: white window, dark text, accent `#3b6cf6`. It was dark before. | For a dark look, set `background` and `color` on `window` and on the widgets you use, as in [showcase/assets/dark.css](examples/showcase/assets/dark.css). Rules of the built-in style that you do not want can be removed with `all: unset`. |
| `slider` no longer uses `background` for the bar and `color` for the handle | Write `slider::track { background: ... }` and `slider::thumb { background: ... }`. The filled part is `slider::fill`. |
| `height` on `slider` is the height of the whole widget, not of the bar | Set the bar height with `slider::track { height: ... }` |
| `background`, `border` and `border-radius` on `checkbox` style the whole row, not the square | Write them on `checkbox::box`, and the checked square on `checkbox:checked::box` |
| Buttons, checkboxes and the other widgets in [Keyboard focus](docs/widgets.md#keyboard-focus) now take focus with Tab and draw an outline | To hide or change the outline, override the built-in focus rules, for example `button:focus { outline: none; }` and `checkbox:focus::box { outline: none; }`. Each widget's focus rule is listed in [Built-in style](docs/style.md#built-in-style). |
