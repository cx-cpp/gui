# Changes

English | [한국어](CHANGES.ko.md)

There is no numbered release yet. Changes are grouped by release, newest first. Within a group, entries are listed in the order they were added.

## Unreleased

### Added

| Item | Description |
|---|---|
| `button` text arguments and `pick` | Button text can include bound variables. `pick(flag, yes, no)` selects one of two texts. |
| `combo` | Drop-down list bound to an `int` |
| Keyboard focus | Tab and Shift+Tab move focus between widgets. CSS `outline` and `outline-*` properties. |
| `textarea` | Multi-line text input. `:placeholder` pseudo-class for `input` and `textarea`. |
| `radio` | Radio buttons bound to a shared `int` |
| Pseudo-elements | Selectors such as `checkbox::box`, `slider::thumb` and `menu::popup`. `all: unset`, `currentcolor`, `accentcolor`, `mark-shape`, `stroke-width`. |
| Built-in light style | Every widget has a default style written in CSS, which application CSS overrides |
| `tabs` | Pages with a row of tab buttons |
| `list` | Scrolling list with single selection |
| `dialog` | Modal dialog with a backdrop |
| `tooltip` | Text shown after the pointer rests on a widget. CSS `show-delay`. |
| `contextmenu` | Menu opened by a right click, Shift+F10 or the menu key. `Key::Menu`. |
| `spin` | Number input with step buttons |
| `toggle` | On/off switch bound to a `bool` |
| `collapse` | Section that opens and closes. `:expanded` pseudo-class. |
| `hsplit`, `vsplit` | Two panes with a draggable divider |
| `statusbar` | Bar fixed to the bottom of the window |
| Toast notifications | `ui.toast()`. Notifications stack in the corner and close automatically. |
| `table` | Rows and columns with sorting and resizable columns |
| `tree` | Rows that expand and collapse. `TreeNode`. |
| File dialogs | `openFile`, `openFiles`, `saveFile`, `openFolder`, `FileFilter` |
| `column` and `row` from a vector | `column(std::vector<NodePtr>)` and `row(std::vector<NodePtr>)` for widgets created in a loop |
| Split panes | `.minSize(first, second)` sets minimum pane sizes. `.collapsible(Pane, bool&)` selects the pane that a double click on the divider or Enter folds. `:collapsed` pseudo-class. |
| CSS `@import` | A CSS file can import other CSS files. Paths are relative to the importing file. `watchStyle` watches every imported file. `styleError()` reports missing files and import cycles. |
| Method chaining | `.icon()`, `.style()`, `.enabled()` and `.tooltip()` after any widget function, such as `button("Save", callback).icon("save").style("primary")`. The wrapping forms remain available. |
| `.enabled(bool)`, `.enabled(condition)` | `.enabled(false)` and `enabled(false, widget)` fix the state to a value. `.enabled([&] { return changed; })` calls a condition. `.enabled(bool&)` still binds a variable. |
| `.shortcut()` | `item(...).shortcut("F5")` and `check(...).shortcut(keys)` set the shortcut text and key, and replace a shortcut given as an argument. |
| `App` | Several windows in one program. `app.open()` returns the `Ui` of a new window and can be called from a callback. `app.run()` processes every window. `ui.onClose()`. `WindowOptions::parent` and `WindowOptions::modal`. |
| `pages` | `pages(int&, widget...)` and `pages(int&, std::vector<T>&, make)` show only the page at the index, without a row of tabs. Used with `tabbar` for tabs in the title bar. |
| Text files | `readText(path, out)` reads a UTF-8 text file without a byte order mark and with `\n` line ends. `writeText(path, text[, LineEnd])` saves through a temporary file. |
| `tabbar` | `tabbar(int&, std::vector<T>&, make)` creates only the row of tabs, for example in a title bar. `tab(text...)` creates a tab without content. |
| Widgets in the menu bar, `spacer()` | `menuBar()` takes buttons, combos, labels and other widgets besides menus. `spacer()` takes the remaining space in a row, column, title bar or menu bar. |
| Shortcut keys `Plus` and `Minus` | `Ctrl++`, `Ctrl+Plus` and `Ctrl+Minus` work with the main keyboard and the keypad. `ui.shortcutError()` lists shortcuts that cannot be read. New `Key::Plus` for the keypad `+`. |
| Callback methods | `.onClick()`, `.onChange()`, `.onSubmit()` and `.onOpen()` add callbacks. `button(text...)`, `item(text)` and `item(text, shortcut)` create widgets without a callback. `input` calls `.onChange()` callbacks after each edit. |
| `radio` with a widget | `radio(int&, value, widget)` makes a whole widget one selectable item. CSS `radioitem`. |
| Tabs from a vector | `tabs(int&, std::vector<T>&, make)` creates one tab for each element and follows changes of the vector. `tab(...).closable(callback)` adds a close button and closes on a middle click. The callback runs after the event is processed, so it can erase the element. `tab(...).dirty(bool&)` shows a dot for unsaved changes. The row of tabs scrolls horizontally when it does not fit. CSS `tabbutton::close` and `tabbutton::dirty`. |
| Icons | `icon(name or path)`, 44 built-in SVG icons, icons as the first argument of `button`, `item`, `tab`, `toggle` and `collapse`, CSS type `icon`, `icon-size`, status colors, `ui.iconError()`. `mark-shape` uses the same SVG shapes. Adds nanosvg to `third_party/`. |
| Widgets that hold their value | `input(hint)`, `textarea(hint)`, `checkbox(text)`, `toggle(text)`, `check(text, true)`, `combo({...})`, `list({...})`, `slider(min, max, value)` and `spin(min, max, value)` hold their value and return the handles `Input`, `TextArea`, `Check`, `Combo`, `List`, `Slider` and `Spin`. The forms with a variable are unchanged. |
| Ids | `.id(name)`, CSS `#name`, `ui.find<T>(name)`, `ui.on(name, callback)`, `ui.on(name, event, callback)`, `ui.idError()` |
| `App::open` with a build function | `app.open(title, width, height[, options], build)` calls `build(ui)`. `ui.app()` returns the `App` of the window. `ui.openNew()` opens another window the same way. |
| Components | `Component(make, behave)` groups a part of a window with its behavior. `app.add(component)` attaches it to every window. `App::run()` opens a default window when none is open, with the title and size given to `App(title, width, height)`. `app.loadStyle()` and `app.watchStyle()` apply one style to every window. |
| `tabbar({...})` | Row of tabs that holds its own list. Returns a `TabBar` handle. `ui.on(name, "close", callback)` receives the index of a tab closed with its close button. |
| `pages(make)` | Pages created for each tab of a linked `tabbar({...}).pages(id)`. Each page keeps its own state. Returns a `Pages` handle. |
| Closing a window | `ui.onCloseRequest(callback)` keeps the window open when the callback returns `false` |
| Message box | `ui.ask(text, buttons, callback)`. CSS `dialog.ask`. |
| Posting from threads | `ui.post(callback)` and `ui.poster()` run a callback on the main thread |
| Drag and drop | `.onDrop(callback)` and `ui.onDrop(callback)` receive dropped files. `EventType::Drop`, `Event::files`. |
| Clipboard | `ui.clipboard()`, `ui.setClipboard(text)` |
| Window state | `ui.windowState()`, `ui.restoreWindowState(state)` |
| `@media (prefers-color-scheme)` | CSS rules for the light or dark mode of the system, applied again when the mode changes |
| Menu access keys | `&` in the text of `menu`, `item` and `check`. Alt+key, left Alt alone and keys in open menus. `Key::Alt`. |
| Inspector | `ui.inspect(true)` and F12 show the selector path, size and matching CSS rules of the widget under the pointer |
| Notepad example | `examples/notepad` builds windows from functions with ids |

### Changed

| Change | Migration |
|---|---|
| An `&` followed by a character in the text of `menu`, `item` or `check` marks an access key and is not shown | Write `&&` for a literal `&`. An `&` followed by a space is shown as it is. |
| Internal types such as `Node`, `Layout`, `Look`, `DrawList`, `Rect`, `TextStyle` and `Cursor` moved into `cx::gui::detail` | Programs that use only widget functions, `Ui`, `Window`, `Renderer`, `Font`, `NodePtr` and the other public types need no changes. Code that names an internal type must prefix it with `detail::`. |
| Internal functions such as `makeButton`, `makeColumn`, `addChild` and `labelPart` moved into `cx::gui::detail`, so editors no longer suggest them | Widget functions such as `button` and `column` are unchanged. Code that called `makeColumn()` or `makeRow()` with `addChild` uses `column(std::move(list))` or `row(std::move(list))` with a `std::vector<NodePtr>`. |
| The built-in style is light: white window, dark text, accent color `#3b6cf6`. It was dark before. | For a dark style, set `background` and `color` on `window` and on the widgets in use, as in [showcase/assets/dark.css](examples/showcase/assets/dark.css). Unwanted built-in rules can be removed with `all: unset`. |
| `slider` no longer uses `background` for the bar and `color` for the handle | Use `slider::track { background: ... }` and `slider::thumb { background: ... }`. The filled part is `slider::fill`. |
| `height` on `slider` is the height of the whole widget, not of the bar | Set the bar height with `slider::track { height: ... }` |
| `background`, `border` and `border-radius` on `checkbox` apply to the whole row, not to the square | Set them on `checkbox::box`, and the checked square on `checkbox:checked::box` |
| Buttons, checkboxes and the other widgets listed in [Keyboard focus](docs/widgets.md#keyboard-focus) receive focus with Tab and show an outline | To hide or change the outline, override the built-in focus rules, for example `button:focus { outline: none; }` and `checkbox:focus::box { outline: none; }`. The focus rule of each widget is listed in [Built-in style](docs/style.md#built-in-style). |
