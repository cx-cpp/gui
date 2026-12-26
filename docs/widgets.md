# Widgets

English | [한국어](widgets.ko.md)

API reference for every widget and `Ui` function. All names are in the `cx::gui` namespace and are declared in `<cx/gui/ui.hpp>`. Selectors and pseudo-elements of each widget are listed in [Style](style.md#widget-reference).

- [Common rules](#common-rules): [text arguments](#text-arguments), [method chaining](#method-chaining), [widgets that hold their value](#widgets-that-hold-their-value), [ids](#ids), [keyboard focus](#keyboard-focus)
- [Text](#text): [label](#label), [pick](#pick)
- [Buttons and choices](#buttons-and-choices): [button](#button), [checkbox](#checkbox), [radio](#radio), [toggle](#toggle)
- [Text input](#text-input): [input](#input), [textarea](#textarea)
- [Numbers](#numbers): [spin](#spin), [slider](#slider), [progress](#progress)
- [Lists](#lists): [combo](#combo), [list](#list), [table](#table), [tree](#tree)
- [Containers](#containers): [column and row](#column-and-row), [scroll](#scroll), [hsplit and vsplit](#hsplit-and-vsplit), [collapse](#collapse), [tabs](#tabs), [pages](#pages)
- [Overlays](#overlays): [dialog](#dialog), [tooltip](#tooltip), [contextmenu](#contextmenu)
- [Modifiers](#modifiers): [enabled](#enabled), [style](#style)
- [Icons and images](#icons-and-images): [icon](#icon), [image](#image)
- [Window parts](#window-parts): [title bar](#title-bar), [menu bar](#menu-bar), [status bar](#status-bar)
- [Ui functions](#ui-functions): [toast](#toast), [file dialogs](#file-dialogs), [ask](#ask), [drag and drop](#drag-and-drop), [clipboard](#clipboard), [window state](#window-state), [inspector](#inspector)

## Common rules

| Item | Rule |
|---|---|
| Return value | Every widget function returns `NodePtr`, a `std::unique_ptr` to the widget. A value widget created without a variable returns a [handle](#widgets-that-hold-their-value) instead. |
| Ownership | `ui.add`, a container, `setTitleBar`, `setMenuBar` and `setStatusBar` take ownership of the widget. Do not use a `NodePtr` after passing it. |
| Bound variables | A variable passed by non-const reference is bound to the widget. The widget shows its current value, and user input writes to it. The variable must outlive the `Ui`. |
| Copied values | String literals, temporaries and lists passed by `const&` or `&&` are copied once |
| Callbacks | `std::function<void()>` unless stated otherwise. They run on the main thread inside `run()` after user input. Changing a bound variable from code does not call them. |
| Errors | Widget functions do not throw and do not report errors. An argument of the wrong type fails to compile with a `static_assert` message. |
| Threads | Create widgets and change bound variables on the main thread only. Bound variables are not locked. |

### Text arguments

`label`, `button`, `tab`, `dialog`, `tooltip`, `collapse`, `statusbar` and `toast` take a text made of one or more arguments, written `text...` below.

| Argument | Result |
|---|---|
| String literal, `const char*`, `std::string` value | Copied once |
| `std::string&`, number variable, `bool` variable | Bound. The text follows the variable. |
| Number | Integers as they are, floating-point values without trailing zeros |
| `bool` | `true` or `false` |
| `pick(flag, yes, no)` | `yes` while the flag is `true`, otherwise `no` |

### Method chaining

```cpp
bool changed = true;
ui.add(
    row(
        button("Save")
            .icon("save")
            .enabled([&] { return changed; })
            .onClick([&] { changed = false; }),
        button("Delete").icon("trash").style("danger"),
        button("Print")
            .icon("file")
            .enabled(false)
            .tooltip("Not available")
    )
);
```

| Method | Result |
|---|---|
| `.icon(name or path)` | Adds an [icon](#icon) before the text of `button`, `item`, `tab`, `toggle`, `checkbox`, `radio` and `collapse`. Other widgets ignore it. |
| `.style(names)` | Same as `style(names, widget)`. Each call adds names. |
| `.enabled(bool&)`, `.enabled(bool)`, `.enabled(condition)` | Same as the [enabled](#enabled) forms |
| `.onClick(callback)` | `button`, `item`: called on a click or a shortcut |
| `.onChange(callback)` | Called after the user changes the value: `checkbox`, `check`, `radio`, `toggle`, `slider`, `spin`, `input`, `textarea`, `combo`, `list`, `table`, `tree`, `tabs` |
| `.onSubmit(callback)` | `input`: called when Enter is pressed |
| `.onOpen(callback)` | `list`, `table`, `tree`: called on a double click or Enter |
| `.shortcut(keys)` | Menu `item` and `check`: sets the [shortcut](#menu-bar) |
| `.id(name)` | Sets the [id](#ids). A later call replaces it. |
| `.onDrop(callback)` | Called when files are [dropped](#drag-and-drop) on the widget |
| `.tooltip(text...)` | Same as `tooltip(text..., widget)` |
| `.minSize(first, second)`, `.collapsible(...)` | Only for [hsplit and vsplit](#hsplit-and-vsplit) |

| Item | Rule |
|---|---|
| Position | After any widget function, including `icon()`. Each method returns the widget, so methods can be chained. |
| Result | Can be passed directly to `row`, `column`, `tabs`, `ui.add` and other functions without `std::move` |
| Order | `.style()` after `.tooltip()` names the tooltip box, like `style()` around `tooltip()`. `.icon()` after `.tooltip()` still applies to the widget. |
| Wrapping forms | `style(...)`, `enabled(...)`, `tooltip(...)` and `button(icon(...), ...)` give the same result |
| Callbacks | A callback passed as the last argument runs first, then each chained callback in the order of the calls. A widget without the event ignores the method. |

### Widgets that hold their value

```cpp
auto name = input("Name");
auto agree = checkbox("I agree");
auto size = combo({"Small", "Medium", "Large"}, 1);
ui.add(
    column(
        name,
        agree,
        size,
        button("Send", [name, agree, size] {
            if (agree.checked()) std::printf("%s %d\n", name.text().c_str(), size.index());
        })
    )
);
```

A value widget created without a variable holds its value itself and returns a handle. The handle reads and changes the value.

| Function | Handle | Value functions |
|---|---|---|
| `input(hint)` | `Input` | `std::string text() const`, `void setText(std::string) const` |
| `textarea(hint)`, `textarea(hint, lines)` | `TextArea` | `std::string text() const`, `void setText(std::string) const` |
| `checkbox(text)`, `checkbox(text, true)` | `Check` | `bool checked() const`, `void setChecked(bool) const` |
| `toggle(text)`, `toggle(text, true[, callback])` | `Check` | Same as `checkbox` |
| `check(text, true)`, `check(text, shortcut, true)` | `Check` | Same as `checkbox` |
| `combo({...}[, index][, callback])` | `Combo` | `int index() const`, `void setIndex(int) const` |
| `list({...}[, rows][, on_change][, on_open])` | `List` | `int index() const`, `void setIndex(int) const`. No row is selected at first (`-1`). |
| `slider(min, max, value[, callback])` | `Slider` | `double value() const`, `void setValue(double) const` |
| `spin(min, max, value[, step][, callback])` | `Spin` | `double value() const`, `void setValue(double) const` |
| `tabbar({...})` | `TabBar` | See [tabbar with its own tabs](#tabbar-with-its-own-tabs) |
| `pages(make)` | `Pages` | See [pages linked to a tab row](#pages-linked-to-a-tab-row) |

| Item | Rule |
|---|---|
| Copying | A handle is a shared reference. Copies refer to the same widget, so a handle can be captured by value in a lambda. |
| Passing | A handle can be passed wherever a `NodePtr` is accepted. The first pass moves the widget. Later passes give an empty `NodePtr`. |
| Method chaining | The [chaining methods](#method-chaining) return the same handle type |
| Lifetime | The widget keeps its value until it is destroyed. After the window closes, `if (handle)` is `false`, reading gives `""`, `false`, `-1` or `0`, and changing does nothing. |
| Number type | `slider` and `spin` round the value when `min`, `max` and `value` are all integers |
| Callbacks | `setText`, `setChecked`, `setIndex` and `setValue` do not call `onChange` |
| Variables | The forms with a variable are unchanged. `radio`, `table` and `tree` exist only with a variable. |
| Threads | Use handles on the main thread only. From another thread, use [`ui.post`](usage.md#lifetime-and-threads). |

### Ids

```cpp
NodePtr notepadMenu() {
    return menuBar(
        menu(
            "File",
            item("Save").id("save").shortcut("Ctrl+S")
        )
    );
}

NodePtr notepadBody() {
    return textarea("Text").id("editor");
}

void notepadWindow(Ui& ui) {
    ui.setMenuBar(notepadMenu());
    ui.add(notepadBody());
    auto editor = ui.find<TextArea>("editor");
    ui.on("save", [editor] { writeText("memo.txt", editor.text()); });
}
```

```css
#editor { flex: 1; }
```

| Function | Description |
|---|---|
| `.id(name)` | Names a widget. CSS selects it with `#name`. `.style("#name")` gives the same id. |
| `T Ui::find<T>(const std::string& name)` | Returns the handle of the widget with the id. `T` is `Input`, `TextArea`, `Check`, `Combo`, `List`, `Slider`, `Spin`, `TabBar`, `Pages` or `Widget`. Without `T`, returns a `Widget`. |
| `void Ui::on(const std::string& name, std::function<void()> callback)` | Adds the callback to the default event: `onChange` for a value widget, `onClick` for others |
| `void Ui::on(const std::string& name, const std::string& event, std::function<void()> callback)` | Adds the callback to `"click"`, `"change"`, `"submit"`, `"open"` or `"close"` |
| `void Ui::on(const std::string& name, const std::string& event, std::function<void(int)> callback)` | Only for `"close"` on a tab row: the callback receives the index the closed tab had. Other events add a line to `idError()`. |
| `void Ui::on(const std::string& name, std::function<void(const std::string&)> callback)` | For `items()`: the callback receives the string of the clicked entry. Other widgets add a line to `idError()`. |
| `const std::string& Ui::idError() const` | Problems with ids, one per line |

| Item | Rule |
|---|---|
| Scope | One `Ui`. The window content, the title bar, the menu bar and the status bar are searched. |
| Not found | `find` returns an empty handle and `on` does nothing. `idError()` lists the id. |
| Duplicate id | `find` returns an empty handle. `idError()` lists the id and the number of widgets. |
| Wrong type | `find` returns an empty handle. `idError()` lists the widget type and the requested type. |
| `Widget` | The base of every handle. `if (widget)` checks that the widget exists. It has no value functions. |
| Timing | Call `find` and `on` after the widget is added with `ui.add`, `setMenuBar`, `setTitleBar` or `setStatusBar` |

### Keyboard focus

Tab moves focus to the next widget in declaration order, and Shift+Tab to the previous one. The focused widget has the `:focus` pseudo-class.

| Item | Rule |
|---|---|
| Focusable widgets | `button` `checkbox` `radio` `toggle` `input` `textarea` `spin` `slider` `combo` `list` `table` `tree` `collapse` `hsplit` `vsplit`, the selected tab |
| Skipped | Disabled widgets, contents of a closed `collapse`, pages of tabs that are not selected |
| Order | Title bar, window content, then status bar. The menu bar and the window buttons are not focused. |
| Dialog | While a dialog is open, focus stays inside it |
| Mouse | Clicking a focusable widget also focuses it |

## Text

### label

```cpp
int count = 3;
std::string name = "Kim";
ui.add(label("Hello, ", name, ". Files: ", count));
```

| Signature | Description |
|---|---|
| `label(text...)` | Text from [text arguments](#text-arguments) |

Long text wraps at the width of the parent.

### pick

```cpp
bool playing = false;
ui.add(
    column(
        label(pick(playing, "Playing", "Stopped")),
        button(pick(playing, "Pause", "Play"), [&] { playing = !playing; })
    )
);
```

| Signature | Description |
|---|---|
| `pick(bool&, yes, no)` | Text argument that shows `yes` or `no` depending on the variable |

`yes` and `no` are text arguments. A temporary `bool` does not compile.

## Buttons and choices

### button

```cpp
int count = 0;
ui.add(
    row(
        button("Clicked ", count, " times", [&] { ++count; }),
        button("Reset").onClick([&] { count = 0; }),
        button("Save", [] {}).icon("save"),
        button(icon("settings"), [] {})
    )
);
```

| Signature | Description |
|---|---|
| `button(text...)` | Button without a callback. `.onClick()` adds one. |
| `button(text..., callback)` | Calls the callback when clicked. The last argument is the callback. |
| `button(text..., callback).icon(...)`, `button(icon(...), text..., callback)` | Shows an [icon](#icon) before the text |
| `button(icon(...), callback)` | Shows only the icon |

| Key | Action |
|---|---|
| Space, Enter | Click |

### checkbox

```cpp
bool agree = false;
ui.add(checkbox("I agree", agree));
```

| Signature | Description |
|---|---|
| `checkbox(text, bool&)` | Shows the variable and toggles it on click |
| `checkbox(text)`, `checkbox(text, true)` | Holds its value. Returns a [`Check`](#widgets-that-hold-their-value). |

| Key | Action |
|---|---|
| Space | Toggle |

### radio

```cpp
int size = 1;
ui.add(
    column(
        radio("Small", size, 0),
        radio("Medium", size, 1),
        radio("Large", size, 2, [&] { size = 2; })
    )
);
```

| Signature | Description |
|---|---|
| `radio(text, int&, value)` | Selected while the variable equals `value`. A click sets the variable to `value`. |
| `radio(text, int&, value, callback)` | Also calls the callback when a click changes the variable |
| `radio(int&, value, widget)` | Shows a widget in place of the circle and the text. The whole widget is one item, and a click anywhere in it selects the item. |
| `radio(int&, value, widget, callback)` | Also calls the callback when a click changes the variable |

```cpp
int session = 2;
ui.add(
    column(
        radio(
            session,
            1,
            row(
                icon("file"),
                column(
                    label("Editor tabs"),
                    label("Running").style("status")
                )
            )
        ),
        radio(
            session,
            2,
            row(
                icon("file"),
                column(
                    label("GUI library"),
                    label("Stopped 13 hours ago").style("status")
                )
            )
        )
    )
);
```

Radios bound to the same variable form a group. Each radio is a separate Tab stop. Arrow keys do not move within a group.

Widgets inside `radio(int&, value, widget)` receive no mouse input and no Tab focus. The item fills the width of a `column`.

| Key | Action |
|---|---|
| Space | Select |

### toggle

```cpp
bool wifi = true;
ui.add(toggle("Wi-Fi", wifi, [&] { ui.toast(wifi ? "On" : "Off"); }));
```

| Signature | Description |
|---|---|
| `toggle(text, bool&)` | Switch bound to the variable |
| `toggle(text, bool&, callback)` | Also calls the callback after a click |
| `toggle(text)`, `toggle(text, true[, callback])` | Holds its value. Returns a [`Check`](#widgets-that-hold-their-value). |
| `toggle(...).icon(...)`, `toggle(icon(...), text, bool&[, callback])` | Shows an [icon](#icon) between the switch and the text |

| Key | Action |
|---|---|
| Space | Toggle |

## Text input

### input

```cpp
std::string name;
ui.add(input("Name", name).onSubmit([&] { ui.toast("Hello, ", name); }));
```

| Signature | Description |
|---|---|
| `input(hint, std::string&)` | Single-line text input. The hint is shown while the text is empty. |
| `input(hint, std::string&, callback)` | Also calls the callback when Enter is pressed. Same as `.onSubmit(callback)`. |
| `input(...).onChange(callback)` | Calls the callback after each edit |
| `input(hint)` | Holds its text. Returns an [`Input`](#widgets-that-hold-their-value). |

When Enter is pressed during Hangul IME composition, the composed character is inserted first and the callback is called once.

| Key | Action |
|---|---|
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | Select all, copy, cut, paste |
| Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z | Undo, redo |
| Left, Right, Ctrl+Left, Ctrl+Right | Move by character or word |
| Home, End | Move to the start or end |
| Shift with a movement key | Extend the selection |

### textarea

```cpp
std::string memo;
ui.add(textarea("Memo", memo, 6, [&] { std::printf("%zu\n", memo.size()); }));
```

| Signature | Description |
|---|---|
| `textarea(hint, std::string&)` | Multi-line text input with 4 visible lines |
| `textarea(hint, std::string&, lines)` | Sets the number of visible lines |
| `textarea(hint, std::string&, lines, callback)` | Also calls the callback after each change of the text |
| `textarea(hint)`, `textarea(hint, lines)` | Holds its text. Returns a [`TextArea`](#widgets-that-hold-their-value). |

Long lines wrap. Text taller than the box scrolls inside the box.

| Key | Action |
|---|---|
| Enter | New line |
| Up, Down | Move by line |
| PageUp, PageDown | Move by the visible height |
| Home, End | Move to the start or end of the line |
| Tab | Moves focus to the next widget. No tab character is inserted. |

The other keys are the same as for `input`.

## Numbers

### spin

```cpp
int count = 5;
float scale = 1.5f;
ui.add(
    column(
        spin(count, 0, 10, [&] { std::printf("%d\n", count); }),
        spin(scale, 0.5, 2.0, 0.1)
    )
);
```

| Signature | Description |
|---|---|
| `spin(number&, min, max)` | Number input with step buttons. The step is 1. |
| `spin(number&, min, max, step)` | Sets the step of the buttons and arrow keys |
| `spin(number&, min, max, callback)` | Calls the callback when the user changes the value |
| `spin(number&, min, max, step, callback)` | Both |
| `spin(min, max, value[, step][, callback])` | Holds its value. Returns a [`Spin`](#widgets-that-hold-their-value). |

| Item | Rule |
|---|---|
| Value type | Any integer or floating-point type |
| `min`, `max` | Numbers or variables. Variables are bound. When `min` is greater than `max`, they are swapped. |
| Input | Digits, `.`, `,`, `-` and `+`. A comma is read as a decimal point. |
| Applying input | Enter, leaving the box or clicking a step button. Invalid input reverts to the current value. |
| Range | The value is clamped to the range. Integer variables are rounded. |
| Step buttons | The up button is disabled at the maximum, the down button at the minimum |

| Key | Action |
|---|---|
| Up, Down | One step |
| PageUp, PageDown | Ten steps |
| Enter | Applies the input and selects it |

### slider

```cpp
int position = 0;
float volume = 0.7f;
ui.add(
    column(
        slider(position, 0, 222),
        slider(volume, 0, 1, [&] { std::printf("%.2f\n", volume); })
    )
);
```

| Signature | Description |
|---|---|
| `slider(number&, min, max)` | Changes the variable by dragging |
| `slider(number&, min, max, callback)` | Also calls the callback on each change |
| `slider(min, max, value[, callback])` | Holds its value. Returns a [`Slider`](#widgets-that-hold-their-value). |

| Key | Action |
|---|---|
| Left, Down | Decrease by 5% of the range |
| Right, Up | Increase by 5% of the range |
| Home, End | Minimum or maximum |

### progress

```cpp
int done = 40;
ui.add(progress(done, 0, 100));
```

| Signature | Description |
|---|---|
| `progress(number&, min, max)` | Shows the variable as a bar |

## Lists

### combo

```cpp
int fruit = 0;
std::vector<std::string> fruits{"Apple", "Banana", "Grape"};
ui.add(
    combo(fruit, fruits, [&] {
        std::printf("%s\n", fruits[static_cast<std::size_t>(fruit)].c_str());
    })
);
```

| Signature | Description |
|---|---|
| `combo(int&, std::vector<std::string>&)` | Drop-down list. The variable is the index of the selected option. The list is bound. |
| `combo(int&, const std::vector<std::string>&)`, `combo(int&, {...})` | The list is copied once |
| `combo(int&, list, callback)` | Calls the callback when the user selects another option |
| `combo({...}[, index][, callback])` | Holds the index. Returns a [`Combo`](#widgets-that-hold-their-value). The list is copied. |

An index outside the list selects no option.

| Key | Action |
|---|---|
| Space, Enter, Up, Down | Open the list |
| Up, Down | Move in the open list |
| Enter | Select |
| Esc | Close |

### list

```cpp
int file = 0;
std::vector<std::string> files{"main.cpp", "ui.cpp", "style.css"};
ui.add(
    list(
        file,
        files,
        8,
        [&] { std::printf("%d\n", file); },
        [&] { std::printf("open\n"); }
    )
);
```

| Signature | Description |
|---|---|
| `list(int&, items)` | List with 6 visible rows. The variable is the index of the selected row. |
| `list(int&, items, rows)` | Sets the number of visible rows |
| `list(int&, items, rows, on_change)` | Calls `on_change` when the user selects another row |
| `list(int&, items, rows, on_change, on_open)` | Calls `on_open` on a double click or Enter |
| `list({...}[, rows][, on_change][, on_open])` | Holds the index. Returns a [`List`](#widgets-that-hold-their-value). The items are copied. |

| Item | Rule |
|---|---|
| `items` | `std::vector<std::string>&` is bound. `const&` and `{...}` are copied. |
| Selection | One row. Changing the variable from code selects the row and scrolls to it. An index outside the list selects no row. |

| Key | Action |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | Move the selection |
| Letter or digit | Next row that starts with it. Only `a`–`z` and `0`–`9`. |
| Enter | `on_open` |

### table

```cpp
int row = 0;
std::vector<std::vector<std::string>> rows{
    {"main.cpp", "12"},
    {"ui.cpp", "430"},
    {"style.css", "8"},
};
ui.add(
    table(
        row,
        {"Name", "Size"},
        rows,
        6,
        [&] { std::printf("%d\n", row); },
        [&] { std::printf("open\n"); }
    )
);
```

| Signature | Description |
|---|---|
| `table(int&, columns, rows)` | Table with 8 visible rows |
| `table(int&, columns, rows, visible)` | Sets the number of visible rows |
| `table(int&, columns, rows, visible, on_change)` | Calls `on_change` when the user selects another row |
| `table(int&, columns, rows, visible, on_change, on_open)` | Calls `on_open` on a double click or Enter |

| Item | Rule |
|---|---|
| `columns` | `std::vector<std::string>` of header titles |
| `rows` | `std::vector<std::vector<std::string>>&` is bound. `const&` and `{...}` are copied. A missing cell is empty. |
| Selection | The variable is the index in `rows`, not the position on screen. Sorting does not change it. |
| Sorting | Clicking a header sorts by that column. Clicking it again reverses the order. Two numeric cells are compared as numbers, other cells as text. |
| Column width | Starts at the widest of the header and the first 200 rows. Dragging the line between header cells resizes the column. The last column fills the remaining width. The minimum is 40 px. |
| Header | Stays at the top while the rows scroll |
| Width | Columns wider than the table are clipped. There is no horizontal scrolling. |

| Key | Action |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | Move the selection in screen order |
| Letter or digit | Next row whose sorted column, or first column, starts with it |
| Enter | `on_open` |

### tree

```cpp
int node = 0;
std::vector<TreeNode> folders{
    {"src", {{"main.cpp"}, {"ui.cpp"}}, true},
    {"README.md"},
};
ui.add(tree(node, folders, 8, [&] { std::printf("%d\n", node); }));
```

```cpp
struct TreeNode {
    std::string text;
    std::vector<TreeNode> children;
    bool open = false;
    int id = -1;
};
```

| Signature | Description |
|---|---|
| `tree(int&, items)` | Tree with 8 visible rows |
| `tree(int&, items, rows)` | Sets the number of visible rows |
| `tree(int&, items, rows, on_change)` | Calls `on_change` when the user selects another item |
| `tree(int&, items, rows, on_change, on_open)` | Calls `on_open` on a double click or Enter |

| Item | Rule |
|---|---|
| `items` | `std::vector<TreeNode>&` is bound. `const&` and `{...}` are copied. |
| Selection | The variable is the `id` of the selected item. An item with a negative `id` uses its position in the whole tree, counted in order and including closed folders. |
| Opening | Writes `open` of the item. Closing a folder that contains the selected item selects the folder. |
| Changes | Changing `items` updates the tree. Give items an `id` to keep the selection when items are added or removed. |

| Key | Action |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | Move the selection |
| Right | Open the folder, or move to its first child |
| Left | Close the folder, or move to the parent |
| Letter or digit | Next item that starts with it |
| Enter | `on_open`, or open or close the folder when there is no `on_open` |

## Containers

### column and row

```cpp
ui.add(
    row(
        column(
            label("Left"),
            button("A", [] {})
        ),
        column(
            label("Right"),
            button("B", [] {})
        )
    )
);
```

| Signature | Direction |
|---|---|
| `column(widgets...)` | Top to bottom |
| `row(widgets...)` | Left to right |
| `column(std::vector<NodePtr>)`, `row(std::vector<NodePtr>)` | Same, for widgets created in a loop. Pass the vector with `std::move`. |
| `spacer()` | Empty widget that takes the remaining space in a `row`, `column`, title bar or menu bar |

```cpp
ui.add(
    row(
        label("Left"),
        spacer(),
        button("Right")
    )
);
```

```cpp
std::vector<std::string> files = {"main.cpp", "ui.cpp", "style.css"};
std::vector<NodePtr> lines;
for (const std::string& name : files) lines.push_back(label(name));
ui.add(column(std::move(lines)));
```

Size, gap and alignment are set with the [layout properties](style.md#layout-properties).

### scroll

```cpp
std::string text = "Long text";
ui.add(scroll(120, label(text)));
```

| Signature | Description |
|---|---|
| `scroll(height, widget)` | Area of a fixed height that scrolls vertically |

### hsplit and vsplit

```cpp
float side = 0.3f;
std::string memo;
ui.add(
    hsplit(
        label("Files"),
        vsplit(
            textarea("Memo", memo),
            label("Output")
        ),
        side
    )
);
```

```cpp
float side = 0.25f;
float bottom = 0.7f;
bool panel_closed = false;
std::string code;
NodePtr editor_area = vsplit(textarea("Code", code), label("Output"), bottom)
    .minSize(120, 80)
    .collapsible(Pane::Second, panel_closed);
ui.add(
    column(
        button("Panel", [&] { panel_closed = !panel_closed; }),
        hsplit(
            label("Files"),
            std::move(editor_area),
            side
        )
            .minSize(160, 240)
    )
);
```

| Signature | Description |
|---|---|
| `hsplit(first, second)` | Two panes side by side, half each |
| `hsplit(first, second, float&)` | The variable is the share of the first pane, from 0 to 1 |
| `vsplit(first, second)`, `vsplit(first, second, float&)` | Two panes stacked vertically |
| `.minSize(first, second)` | Minimum size of each pane in px: the width for `hsplit`, the height for `vsplit` |
| `.collapsible(Pane)` | Pane that a double click on the divider folds: `Pane::First` (default), `Pane::Second` or `Pane::None` |
| `.collapsible(Pane, bool&)` | Same, and the variable is `true` while the pane is folded. Setting it from code folds or opens the pane. |

| Item | Rule |
|---|---|
| Resizing | Drag the divider. The grab area is 7 px wide. |
| Minimum size | `.minSize()` when called, otherwise `min-width` (`hsplit`) or `min-height` (`vsplit`) of each pane, otherwise 24 px |
| Insufficient space | The first pane keeps its minimum and the second pane shrinks below its own. With less space than the first minimum, the first pane takes all of it. |
| Folding | Double-click the divider, press Enter while it has focus, or set the variable. The folded pane is hidden and the other pane takes its space. The divider stays visible. |
| Opening | Double-click again, press Enter, set the variable to `false`, or drag the divider. The pane returns to its previous share. Folding does not change the `float&`. |
| Nesting | A split can be a pane of another split |
| Other widgets | `.minSize()` and `.collapsible()` have no effect on widgets that are not splits |

| Key, while focused | Action |
|---|---|
| Left, Right (`hsplit`), Up, Down (`vsplit`) | Move the divider by 10 px, or 50 px with Shift |
| Home, End | Move the divider to the start or end |
| Enter | Fold or open the pane chosen with `.collapsible()` |

### collapse

```cpp
bool open = true;
bool autosave = false;
int count = 3;
ui.add(
    column(
        collapse("General", checkbox("Auto save", autosave), open),
        collapse("Advanced (", count, ")", label("Hidden"))
    )
);
```

| Signature | Description |
|---|---|
| `collapse(text..., widget)` | Section with a clickable title. Starts closed. |
| `collapse(...).icon(...)`, `collapse(icon(...), text..., widget)` | Shows an [icon](#icon) between the arrow and the title |
| `collapse(text..., widget, bool&)` | The variable is `true` while open |

The title is made of [text arguments](#text-arguments). Closed contents take no space and are skipped by Tab.

| Key | Action |
|---|---|
| Space, Enter | Open or close |
| Right, Left | Open, close |

### tabs

```cpp
int page = 0;
std::string name;
ui.add(
    tabs(
        page,
        tab("General", input("Name", name)),
        tab("About", label("gui")),
        [&] { std::printf("%d\n", page); }
    )
);
```

| Signature | Description |
|---|---|
| `tab(text..., widget)` | One page. The title is made of [text arguments](#text-arguments). |
| `tab(...).icon(...)`, `tab(icon(...), text..., widget)` | Shows an [icon](#icon) before the title |
| `tabs(int&, tab(...)...)` | The variable is the index of the shown page |
| `tabs(int&, tab(...)..., callback)` | Calls the callback when the user switches pages |

```cpp
struct File {
    std::string name;
    std::string text;
    bool changed = false;
};

std::vector<File> files{{"main.cpp", ""}, {"ui.cpp", ""}};
int page = 0;
ui.add(
    tabs(page, files, [&](File& file) {
        return tab(
            file.name,
            textarea("Code", file.text, 20, [&file] { file.changed = true; })
        )
            .closable([&files, &file] {
                files.erase(files.begin() + (&file - files.data()));
            })
            .dirty(file.changed);
    })
);
```

| Signature | Description |
|---|---|
| `tabs(int&, std::vector<T>&, make)` | One tab for each element of the vector. `make` receives `T&` and returns a `tab(...)`. The vector is bound. |
| `tabs(int&, std::vector<T>&, make, callback)` | Also calls the callback when the user switches pages |
| `tab(...).closable(callback)` | Adds a close button to the tab. Clicking the button, or clicking the tab with the middle button, calls the callback. |
| `tab(...).dirty(bool&)` | Shows a dot while the variable is `true`. On a closable tab, the dot replaces the close button until the pointer is over the tab. |
| `tabbar(int&, std::vector<T>&, make[, callback])` | Only the row of tabs, without pages. `make` returns `tab(text...)` without content. [pages](#pages) bound to the same variable shows the content. |
| `tab(text...)` | Tab without content, for `tabbar` |

```cpp
std::vector<std::string> files{"a.txt", "b.txt"};
std::vector<std::string> texts{"first", "second"};
int page = 0;
ui.setTitleBar(
    titleBar(
        tabbar(page, files, [](std::string& name) { return tab(name); }),
        button(icon("plus")).onClick([&] {
            files.push_back("new.txt");
            texts.push_back("");
        })
    )
);
ui.add(pages(page, texts, [](std::string& text) { return label(text); }));
```

`tabbar` follows the vector tab rules below for vector changes, closing, the page after closing and overflow. In a title bar, dragging a tab selects it. Dragging the empty area beside the tabs moves the window.

#### tabbar with its own tabs

```cpp
auto files = tabbar({"Untitled"}).id("tabs");
ui.setTitleBar(
    titleBar(
        files,
        button(icon("plus")).onClick([files] { files.add("Untitled"); })
    )
);
ui.on("tabs", [files] { std::printf("%d\n", files.index()); });
ui.on("tabs", "close", [](int index) { std::printf("%d\n", index); });
```

| Function | Description |
|---|---|
| `TabBar tabbar(std::vector<std::string> tabs)` | Row of tabs that holds its own list of texts. Every tab has a close button. The first tab is selected. |
| `void TabBar::add(std::string text) const` | Adds a tab at the end and selects it |
| `void TabBar::remove(int index) const` | Removes the tab |
| `int TabBar::index() const`, `void TabBar::setIndex(int) const` | Selected tab. `index()` is `-1` when there is no tab. |
| `int TabBar::size() const` | Number of tabs |
| `std::string TabBar::text(int) const`, `void TabBar::setText(int, std::string) const` | Text of a tab |
| `void TabBar::setDirty(int, bool) const` | Shows or hides the dot of a tab |
| `TabBar TabBar::pages(const std::string& name) const` | Links the tab row to the [pages](#pages-linked-to-a-tab-row) with the id |

| Item | Rule |
|---|---|
| Close button | Removes the tab after the current event. Then the `"close"` callbacks are called with the index the tab had. When the closed tab was selected, the change callbacks are called after them. |
| Selection after removing | Same as the page after closing for vector tabs. This applies to the close button and to `remove`. |
| Callbacks | `ui.on(name, callback)` is called when the user selects another tab. `add`, `remove` and `setIndex` call no callback. |
| Windows | Each call to `tabbar({...})` creates its own list. A [component](usage.md#components) attached to several windows gives each window its own tabs. |
| Index outside the tabs | `remove`, `setIndex`, `text`, `setText` and `setDirty` do nothing, and `text` returns `""` |
| Title bar | Same as `tabbar` with a variable |

| Item | Rule |
|---|---|
| Hidden pages | Keep their state, are not drawn and are skipped by Tab |
| Height | Height of the tallest page |
| Index outside the pages | The first page is shown |
| Disabled tab | `tab(...).enabled(flag)`, `tab(...).enabled(false)` or `enabled(flag, tab(...))` |
| Vector changes | When the size of the vector changes or its storage is reallocated, the tabs are created again by calling `make` for each element. State that exists only inside the widgets of a page, such as the scroll position of a `textarea`, is reset. Elements changed in place update the bound texts without recreating the tabs. |
| Close callback | Called after the current event has been processed, so the callback can erase the element from the vector. If the callback does not erase it, the tab stays. |
| Page after closing | Closing a tab before the shown page decrements the variable, so the same page stays shown. Closing the shown tab shows the tab that takes its position, or the new last tab, and calls the `tabs` callback. |
| Overflow | When the tabs are wider than the widget, the mouse wheel scrolls the row of tabs horizontally. The selected tab is scrolled into view. |
| Empty vector | No tab and no page are shown |
| Reordering | Tabs cannot be reordered by dragging |
| Lifetime | The vector and every variable that `make` binds must outlive the `Ui` |

| Key | Action |
|---|---|
| Space, Enter on a tab | Select the tab |
| Left, Right on a tab | Previous or next tab |
| Ctrl+Tab, Ctrl+Shift+Tab | Next or previous tab from anywhere |
| Tab | Focuses only the selected tab, then its page |

### pages

```cpp
int step = 0;
ui.add(
    column(
        pages(
            step,
            label("Step 1"),
            label("Step 2")
        ),
        button("Next").onClick([&] { step = 1; })
    )
);
```

| Signature | Description |
|---|---|
| `pages(int&, widget...)` | Shows only the widget at the index in the variable. There is no row of tabs. |
| `pages(int&, std::vector<T>&, make)` | One page for each element of the vector. `make` receives `T&` and returns a widget. The vector is bound. |

```cpp
struct Note {
    std::string name;
    std::string text;
};

std::vector<Note> notes{{"a.txt", "first"}, {"b.txt", "second"}};
int page = 0;
ui.setTitleBar(
    titleBar(
        tabbar(page, notes, [](Note& note) { return tab(note.name); })
    )
);
ui.add(
    pages(page, notes, [](Note& note) {
        return textarea("Text", note.text, 12);
    })
);
```

`pages` follows the [tabs](#tabs) rules for hidden pages, height, disabled pages, vector changes and lifetime. It differs in these points.

| Item | Rule |
|---|---|
| Index outside the pages | No page is shown |
| Callback | None. `pages` never changes the variable except through Ctrl+Tab. |
| Empty vector | Nothing is shown |

| Key | Action |
|---|---|
| Ctrl+Tab, Ctrl+Shift+Tab | Next or previous page when the window has no `tabs` before it. If the focus was inside the page, the focus is cleared. |
| Tab | Moves only through the widgets of the shown page |

#### pages linked to a tab row

```cpp
ui.setTitleBar(
    titleBar(
        tabbar({"Untitled"}).pages("documents").id("tabs")
    )
);
ui.add(pages([] { return textarea("Text"); }).id("documents"));
auto tabs = ui.find<TabBar>("tabs");
auto documents = ui.find<Pages>("documents");
std::string text;
if (readText("notes.txt", text)) {
    tabs.add("notes.txt");
    documents.current<TextArea>().setText(text);
}
```

| Function | Description |
|---|---|
| `Pages pages(std::function<NodePtr()> make)` | One page for each tab of the linked `tabbar`. `make` creates the widget of each page. Without a linked `tabbar` there is no page. |
| `TabBar TabBar::pages(const std::string& name) const` | Links a `tabbar({...})` to the `pages` with the id in the same `Ui` |
| `T Pages::current<T>() const` | Handle of the widget that `make` returned for the selected tab. Without `T`, returns a `Widget`. |
| `T Pages::at<T>(int index) const` | Same, for the tab at the index |
| `int Pages::size() const` | Number of pages, equal to the number of tabs |

| Item | Rule |
|---|---|
| Adding a tab | `add` and the initial tabs create a page with `make`. `current` and `at` return it right away. |
| Removing a tab | The close button and `remove` destroy the page of the tab after the current event. Handles to its widgets then become empty. In a `"close"` callback, `current` and `at` already follow the remaining tabs. |
| Selecting a tab | The page of the selected tab is shown. The other pages keep their state, including text, undo history, caret and scroll position. |
| Windows | Each window has its own pages |
| Order | `tabbar` and `pages` can be added in any order. They are linked once both are in the `Ui`. |
| Id problems | `idError()` lists an id that is not found, an id that is not a `pages`, and a `T` that does not match the widget of the page. `current` and `at` then return an empty handle. |

## Overlays

### dialog

```cpp
bool ask = false;
int removed = 0;
ui.add(
    column(
        button("Delete", [&] { ask = true; }),
        dialog(
            ask,
            "Delete file",
            column(
                label("Delete it?"),
                row(
                    button("Cancel", [&] { ask = false; }),
                    button("Delete", [&] { ++removed; ask = false; })
                )
            ),
            [&] { std::printf("closed\n"); }
        )
    )
);
```

| Signature | Description |
|---|---|
| `dialog(bool&, text..., widget)` | Modal dialog centered in the window while the variable is `true` |
| `dialog(bool&, text..., widget, callback)` | Calls the callback each time the dialog closes |

| Item | Rule |
|---|---|
| Opening and closing | Set the variable. Esc and the close button set it to `false`. Clicking outside the dialog has no effect. |
| Input behind | Clicks, wheel and keys behind the dialog are blocked. Open menus and combo lists close. |
| Focus | Moves to the first focusable widget inside and stays inside. When the dialog closes, focus returns to the widget that had it. |
| Nested dialogs | A dialog opened from a dialog is shown on top. Only the top dialog receives input. |
| Position in code | Anywhere. The dialog takes no space where it is declared. |
| Size | Fits the contents. It stays centered when the window is resized. |

### tooltip

```cpp
int count = 3;
ui.add(
    row(
        button("Save", [] {}).tooltip("Save (Ctrl+S)"),
        button("Clean", [&] { --count; }).tooltip("Files: ", count)
    )
);
```

| Signature | Description |
|---|---|
| `widget.tooltip(text...)`, `tooltip(text..., widget)` | Shows the text in a box below the widget |

| Item | Rule |
|---|---|
| Showing | After the pointer rests on the widget, or the widget has keyboard focus, for the CSS `show-delay` (500 ms by default) |
| Hiding | When the pointer leaves, or on a click, a key or the wheel |
| Switching | While a tooltip is shown, moving to another widget with a tooltip shows the new one at once |
| Position | Centered below the widget, 4 px away. Above the widget when there is no space below. Kept inside the window. |
| Text | `\n` starts a new line |
| Disabled widgets | The tooltip is still shown |
| Not shown | While a menu or a combo list is open |

The tooltip takes no space.

### contextmenu

```cpp
std::string last;
ui.add(
    contextmenu(
        button("Right-click here", [] {}),
        item("Copy")
            .shortcut("Ctrl+C")
            .onClick([&] { last = "copy"; }),
        separator(),
        menu("More", item("Rename", [&] { last = "rename"; })),
        item("Unavailable", [] {}).enabled(false)
    )
);
```

| Signature | Description |
|---|---|
| `contextmenu(widget, entries...)` | Opens a menu over the widget on a right click |

The entries are the same as in the [menu bar](#menu-bar): `item`, `check`, `items`, `separator` and `menu` for submenus.

| Item | Rule |
|---|---|
| Opening | Releasing the right button on the widget. The menu opens at the pointer. |
| Keyboard | Shift+F10 or the menu key while the widget has focus. The menu opens below the widget. |
| Position | Kept inside the window. Opens upward when there is no space below. |
| Closing | Selecting an entry, Esc, or clicking outside. The click outside is not passed to the widget below. |
| Shortcuts | Shown in the menu, but not active while the menu is closed |

## Modifiers

### enabled

```cpp
bool agree = false;
std::string notes;
ui.add(
    column(
        checkbox("Agree", agree),
        textarea("Notes", notes),
        button("Send").enabled(agree),
        button("Clear")
            .enabled([&] { return !notes.empty(); })
            .onClick([&] { notes.clear(); }),
        button("Print").enabled(false)
    )
);
```

| Signature | Description |
|---|---|
| `widget.enabled(bool&)`, `enabled(bool&, widget)` | Disables the widget and its descendants while the variable is `false` |
| `widget.enabled(bool)`, `enabled(bool, widget)` | Fixes the state to the value. `false` disables the widget and its descendants. |
| `widget.enabled(condition)`, `enabled(condition, widget)` | Disables the widget and its descendants while the condition returns `false`. The condition is a function that takes no arguments and returns `bool`. |

A variable binds the state. A value such as `false`, `true` or `a && b` is read once when the widget is created, and later changes to `a` or `b` have no effect. A condition is called each time the window is drawn and each time input or a shortcut is handled, so it reflects later changes. Keep a condition short and free of side effects.

Each `.enabled()` call replaces the previous one on the same widget.

A disabled widget has the `:disabled` pseudo-class, receives no input and is skipped by Tab. A disabled menu `item` or `menu` also ignores its shortcut.

### style

```cpp
ui.add(column(label("Title"), button("OK", [] {})).style("card #main"));
```

| Signature | Description |
|---|---|
| `widget.style(names)`, `style(names, widget)` | Assigns space-separated names to the widget. A name that starts with `#` is an ID and matches the `#name` selector. Other names are classes and match the `.name` selector. |

## Icons and images

### icon

```cpp
ui.add(
    row(
        icon("save"),
        icon("warning").style("big"),
        icon("assets/logo.svg"),
        icon("assets/logo.png")
    )
);
```

| Signature | Description |
|---|---|
| `icon(name)` | Built-in icon |
| `icon(path)` | SVG, PNG or JPEG file. A string that contains `.`, `/` or `\` is a path. |

An icon can be a widget of its own, or the first argument of `button`, `item`, `tab`, `toggle` and `collapse`.

| Group | Built-in names |
|---|---|
| Files | `file` `file-new` `folder` `folder-open` `save` `download` `upload` |
| Editing | `copy` `cut` `paste` `undo` `redo` `edit` `trash` |
| Actions | `plus` `minus` `close` `check` `search` `refresh` `settings` `filter` `sort` |
| Directions | `arrow-up` `arrow-down` `arrow-left` `arrow-right` `chevron-up` `chevron-down` `chevron-left` `chevron-right` |
| Status | `info` `warning` `error` `success` `help` |
| Other | `menu` `more` `home` `user` `lock` `unlock` `eye` `eye-off` |

| Item | Rule |
|---|---|
| Built-in files | `assets/icons/*.svg` in this repository, on a 24 by 24 grid with 1.5 wide lines and round ends. They are compiled into the library, so no icon files are needed at run time. |
| Color | SVG icons use the text color. PNG and JPEG keep their own colors. |
| SVG support | Paths, lines, rectangles, circles, ellipses, polygons and polylines, with stroke and fill. Text and images inside an SVG are not drawn. Gradients are drawn in the text color. |
| Errors | An unknown name or a file that cannot be read leaves an empty space of the icon size. `ui.iconError()` lists them, one per line. |
| Relative paths | Searched in the current folder, then in the folder of the program |

### image

```cpp
std::string path = "assets/logo.png";
ui.add(column(image("assets/logo.png"), image(path)));
```

| Signature | Description |
|---|---|
| `image(path)` | Shows a PNG or JPEG file |
| `image(std::string&)` | Loads the file again when the variable changes |

A file that cannot be read shows nothing.

## Window parts

### title bar

```cpp
std::string search;
ui.setTitleBar(titleBar(label("My app"), input("Search", search)));
```

| Code | Title bar |
|---|---|
| No `setTitleBar` call | System title bar |
| `setTitleBar(titleBar())` | Built-in title bar with the window title |
| `setTitleBar(titleBar(widgets...))` | Title bar with the given widgets |
| `setTitleBar(nullptr)` | System title bar again |

The minimize, maximize and close buttons are added on the right. A window created with `resizable = false` has no maximize button. Dragging an empty area or a label moves the window. Dragging an edge resizes it. Corners and shadow are set with [CSS](style.md#window).

### menu bar

```cpp
bool dark = false;
std::vector<std::string> recent{"a.txt", "b.txt"};
std::string opened;

ui.setMenuBar(
    menuBar(
        menu(
            "File",
            item("New")
                .shortcut("Ctrl+N")
                .onClick([&] { opened.clear(); }),
            menu(
                "Recent",
                items(recent, [&](const std::string& path) { opened = path; })
            ),
            separator(),
            item("Quit").onClick([&] { ui.close(); })
        ),
        menu("View", check("Dark", dark).shortcut("Ctrl+D"))
    )
);
```

| Function | Description |
|---|---|
| `menuBar(widgets...)` | Menu bar for `setMenuBar`. Besides `menu`, it takes other widgets such as `button`, `combo`, `label` and `spacer()`. |
| `menu(title, entries...)` | Menu, or a submenu inside a menu |
| `item(text)`, `item(text, shortcut)` | Entry without a callback. `.onClick()` adds one. |
| `item(text, callback)` | Entry that calls the callback |
| `item(text, shortcut, callback)` | Entry with a shortcut |
| `item(...).icon(...)`, `item(icon(...), text[, shortcut], callback)` | Entry with an [icon](#icon) before the text. When some entries of a menu have icons, the texts of all entries are aligned. |
| `check(text, bool&)`, `check(text, shortcut, bool&)` | Entry that toggles a variable |
| `check(text, true)`, `check(text, shortcut, true)` | Entry that holds its value. Returns a [`Check`](#widgets-that-hold-their-value). |
| `item(...).shortcut(keys)`, `check(...).shortcut(keys)` | Sets the shortcut text and the key. Replaces a shortcut given as an argument. An empty string removes the shortcut. |
| `items(std::vector<std::string>&, callback)` | One entry for each string. The callback is `std::function<void(const std::string&)>` and receives the string. |
| `items(std::vector<std::string>&)` | Same, without a callback. Add one with `ui.on(name, callback)`. An `&` in a string is shown as it is. |
| `separator()` | Separator line |

```cpp
int heading = 0;
std::vector<std::string> headings{"Body", "Title"};
ui.setMenuBar(
    menuBar(
        menu("File", item("Quit").onClick([&] { ui.close(); })),
        combo(heading, headings),
        button("B"),
        spacer(),
        button(icon("settings"))
    )
);
```

Widgets other than `menu` are placed in order from the left, centered vertically. Moving the pointer over them while a menu is open does not open another menu. They are not Tab stops.

A shortcut is zero or more modifiers (`Ctrl`, `Shift`, `Alt`) and one key, joined by `+`, such as `Ctrl+Shift+S`. Names are case-insensitive, and spaces are ignored. On macOS, Command works as `Ctrl`. Shortcuts are inactive while a dialog is open.

| Key | Names |
|---|---|
| Letters and digits | `A` to `Z`, `0` to `9` |
| Function keys | `F1` to `F12` |
| Plus | `Plus`, `+`. `Ctrl++` is the same as `Ctrl+Plus`. Matches the `=` key with or without Shift, and the keypad `+`. |
| Minus | `Minus`, `-`. Matches the `-` key and the keypad `-`. |
| Other keys | `Esc`, `Escape`, `Enter`, `Tab`, `Backspace`, `Del`, `Delete`, `Insert`, `Space`, `Left`, `Right`, `Up`, `Down`, `Home`, `End`, `PageUp`, `PageDown`, `=`, `,`, `.`, `/` |

When a menu bar has both `Ctrl+Plus` and `Ctrl+Shift+Plus`, Ctrl+Shift+= runs the entry with Shift.

The menu shows the shortcut text as written. A shortcut that cannot be read does nothing, and `ui.shortcutError()` lists it with the entry text, one per line.

```cpp
bool saved = false;
bool wrap = true;
ui.setMenuBar(
    menuBar(
        menu(
            "&File",
            item("&Save", [&] { saved = true; }),
            item("Save && E&xit", [&] { ui.close(); })
        ),
        menu("&View", check("&Wrap", wrap))
    )
);
```

An `&` in the text of a `menu`, `item` or `check` marks the next character as the access key. The `&` is not shown.

| Item | Rule |
|---|---|
| Text | `&&` shows one `&`. An `&` followed by a space or at the end is shown as it is. Only the first `&` marks a key. |
| Key | Letters `A` to `Z` and digits `0` to `9`. For another character, the underline is drawn but no key is assigned. |
| Alt+key | Opens the menu of the menu bar with that key |
| Left Alt alone | Shows the underlines while it is held. Pressing and releasing it keeps them; a key then opens the menu without Alt. Esc, a click or Alt again hides them. |
| Open menu | A key runs the entry with that key, or opens its submenu. Context menus work the same way. |
| Priority | A shortcut with the same keys runs instead of the access key |
| Right Alt | Not used, because it is the Hangul/English key on Korean keyboards |
| Dialog | Access keys are inactive while a dialog is open |

### status bar

```cpp
int line = 1;
ui.setStatusBar(
    statusbar("Line ", line, label("UTF-8"), button("Bell", [] {}))
);
```

| Signature | Description |
|---|---|
| `statusbar(text and widgets...)` | Row fixed to the bottom of the window. Adjacent text arguments become one label. |
| `ui.setStatusBar(bar)` | Sets the status bar. A widget that is not a `statusbar` is wrapped in one. |
| `ui.setStatusBar(nullptr)` | Removes the status bar |

The window content takes the remaining height. Widgets in the status bar receive focus after the window content. Do not call `setStatusBar` from a callback of a widget inside the status bar.

## Ui functions

| Function | Description |
|---|---|
| `void add(NodePtr widget)` | Adds a widget to the window content |
| `void setTitleBar(NodePtr bar)` | Sets the [title bar](#title-bar) |
| `void setMenuBar(NodePtr bar)` | Sets the [menu bar](#menu-bar) |
| `void setStatusBar(NodePtr bar)` | Sets the [status bar](#status-bar) |
| `void setFont(const Font& font, int size = 16)`, `void setBoldFont(const Font& font)` | Sets the [fonts](usage.md#fonts-and-images) |
| `setStyle`, `loadStyle`, `watchStyle`, `styleError` | [Load a style](style.md#loading-a-style) |
| `void every(int milliseconds, std::function<void()> callback)` | Starts a [timer](usage.md#timer) |
| `toast(text...)`, `toast(text..., duration)` | Shows a [toast](#toast) |
| `openFile`, `openFiles`, `saveFile`, `openFolder` | Open a [file dialog](#file-dialogs) |
| `const std::string& iconError() const` | Icons that could not be found or read, one per line |
| `const std::string& shortcutError() const` | Menu shortcuts that could not be read, one per line |
| `void run()` | Processes events until the window closes or `close()` is called. On a `Ui` returned by `App::open`, calls [`App::run()`](usage.md#multiple-windows). |
| `void close()` | Ends `run()`. With `App`, closes this window only. |
| `void onClose(std::function<void()> callback)` | Called once when the window closes |
| `void onCloseRequest(std::function<bool()> callback)` | Decides whether the window [closes](usage.md#closing-a-window) |
| `void post(std::function<void()> callback)`, `Poster poster() const` | Run a callback on the main thread from [another thread](usage.md#lifetime-and-threads) |
| `ask(text, buttons, callback)` | Shows a [message box](#ask) |
| `void onDrop(std::function<void(const std::vector<std::string>&)> callback)` | Receives [dropped files](#drag-and-drop) |
| `clipboard`, `setClipboard` | [Clipboard](#clipboard) text |
| `windowState`, `restoreWindowState` | [Window position and size](#window-state) |
| `find`, `on`, `idError` | [Ids](#ids) |
| `App& app() const` | The `App` that opened the window. Throws `std::logic_error` for a `Ui` that `App::open` did not create. |
| `bool openNew()` | Opens [another window of the same kind](usage.md#multiple-windows) |
| `void inspect(bool on)` | Shows the [inspector](#inspector) |

The tests of this library use `handle`, `paint`, `needsRedraw`, `drawList`, `cursor` and `setClock`. These functions may change between versions.

### toast

```cpp
using namespace std::chrono_literals;
int count = 3;
ui.add(
    button("Save", [&] {
        ui.toast("Saved");
        ui.toast("Cleaned ", count, " files", 6s);
    })
);
```

| Signature | Description |
|---|---|
| `ui.toast(text...)` | Shows a message in the bottom-right corner for 3 seconds |
| `ui.toast(text..., duration)` | A `std::chrono::duration` as the last argument sets the display time |
| `ui.showToast(std::string text, double milliseconds = 3000)` | Same, with a string and a number |

| Item | Rule |
|---|---|
| Text | Evaluated once when the toast is created |
| Stacking | New toasts appear at the bottom. At most 5 are shown, and older ones are removed. |
| Hover | A hovered toast stays. It closes 1 second after the pointer leaves. |
| Click | Closes the toast. The click is not passed to the widget below. |
| Position | Above the status bar |

### file dialogs

```cpp
std::string chosen;
ui.add(
    column(
        button("Open", [&] {
            ui.openFile(
                {{"Images", "png;jpg"}, {"All files", "*"}},
                [&](const std::string& path) { chosen = path; }
            );
        }),
        button("Open several", [&] {
            ui.openFiles([&](const std::vector<std::string>& paths) {
                chosen = std::to_string(paths.size());
            });
        }),
        button("Save", [&] {
            ui.saveFile(
                {{"Text", "txt"}},
                "memo.txt",
                [&](const std::string& path) { chosen = path; }
            );
        }),
        button("Folder", [&] {
            ui.openFolder([&](const std::string& path) { chosen = path; });
        }),
        label("Chosen: ", chosen)
    )
);
```

| Function | Description |
|---|---|
| `openFile(callback)`, `openFile(filters, callback)` | Selects one file. The callback receives the path. |
| `openFiles(callback)`, `openFiles(filters, callback)` | Selects several files. The callback receives the paths. |
| `saveFile(callback)`, `saveFile(name, callback)`, `saveFile(filters, name, callback)` | Selects a location to save. `name` is the suggested file name. |
| `openFolder(callback)` | Selects one folder |

| Parameter | Type |
|---|---|
| `filters` | `std::vector<FileFilter>` |
| `name` | `std::string` |
| `callback` | `std::function<void(const std::string&)>`, or `std::function<void(const std::vector<std::string>&)>` for `openFiles` |

```cpp
struct FileFilter {
    std::string name;
    std::string pattern;
};
```

| Item | Rule |
|---|---|
| Pattern | Extensions separated by `;` or `,`. `png;jpg`, `*.png` and `*` are accepted. |
| Result | Paths are UTF-8. Cancel, or a dialog that cannot open, gives an empty string or an empty list. |
| Timing | The functions return immediately. The window keeps running while the dialog is open. |
| Thread | The callback runs on the main thread inside `run()` |
| Lifetime | Variables used in the callback must stay alive until it runs |

| Platform | Dialog |
|---|---|
| Windows | System dialog |
| Linux | XDG desktop portal, or `zenity`. With neither, the result is empty. |
| macOS | System dialog. Not tested. |

### ask

```cpp
std::string text;
ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int picked) {
    if (picked == 0) writeText("memo.txt", text);
    if (picked != 2) ui.close();
});
```

| Signature | Description |
|---|---|
| `void ask(std::string text, std::vector<std::string> buttons, std::function<void(int picked)> callback = nullptr)` | Shows a message box with one button for each string. The callback receives the index of the chosen button. |

| Item | Rule |
|---|---|
| Keys | Focus starts on the first button, so Enter chooses it. Esc chooses the last button. |
| Close button | Same as Esc |
| No buttons | One `OK` button |
| Timing | Returns immediately. The callback runs after the box has closed, so it can call `ask` or `close` again. |
| Several | A box opened while another is open appears on top |
| Window close | While a box is open, the close button and Alt+F4 do nothing. `ui.close()` still works. |
| Style | `dialog.ask`, `dialog.ask .message`, `dialog.ask .buttons`, `dialog.ask button.default` (the first button) |

### drag and drop

```cpp
std::string dropped;
ui.add(
    label("Drop an image here")
        .style("drop-zone")
        .onDrop([&](const std::vector<std::string>& paths) { dropped = paths.front(); })
);
ui.onDrop([&](const std::vector<std::string>& paths) { ui.toast(paths.size(), " files"); });
```

| Function | Description |
|---|---|
| `.onDrop(callback)` | Called with the paths of the files dropped on the widget |
| `void Ui::onDrop(callback)` | Called for files dropped where no widget has `onDrop` |

| Item | Rule |
|---|---|
| Callback | `std::function<void(const std::vector<std::string>&)>`. Paths are UTF-8, one entry for each file or folder, never empty. |
| Target | The innermost widget under the pointer that has `onDrop`. A disabled widget is skipped. |
| Dialog | While a dialog is open, only widgets inside it receive files, and `Ui::onDrop` is not called |
| Text | Dropped text is ignored |

### clipboard

| Function | Description |
|---|---|
| `std::string clipboard() const` | Text on the system clipboard, UTF-8. Empty when the clipboard has no text. |
| `void setClipboard(const std::string& text)` | Puts the text on the system clipboard |

### window state

```cpp
std::string state;
if (readText("window.txt", state)) ui.restoreWindowState(state);
ui.onClose([&] { writeText("window.txt", ui.windowState()); });
```

| Function | Description |
|---|---|
| `std::string windowState() const` | Position, size and maximized state of the window as text, such as `120 80 900 600 0` |
| `bool restoreWindowState(const std::string& state)` | Applies a text from `windowState()`. Returns `false` and changes nothing for a text that cannot be read. |

| Item | Rule |
|---|---|
| Format | `x y width height maximized`, integers separated by spaces. `maximized` is `0` or `1`. |
| Maximized | The position and size are those of the window before it was maximized |
| Missing monitor | When the top of the window would not be visible on any monitor, the window is centered on the main monitor |
| Size | A size larger than the usable area of the monitor is reduced to it |

### inspector

```cpp
ui.inspect(true);
```

| Item | Rule |
|---|---|
| Display | Outlines the widget under the pointer and shows a panel with its selector path, position and size, padding, border, font size, colors, and the CSS rules that match it, most specific first |
| Rules | Each rule shows its file and line. Rules of the built-in style are marked `built-in`. |
| F12 | After `inspect(true)`, F12 hides and shows the panel. Without `inspect(true)`, F12 goes to the program. |
| `inspect(false)` | Hides the panel and releases F12 |
| Input | Clicks and keys other than F12 still go to the widgets |
