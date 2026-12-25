# Widgets

English | [한국어](widgets.ko.md)

Reference for every widget and `Ui` function. All names are in the `cx::gui` namespace and come from `<cx/gui/ui.hpp>`.

- [Common rules](#common-rules), [chaining](#chaining)
- [Text](#text): [label](#label), [pick](#pick)
- [Buttons and choices](#buttons-and-choices): [button](#button), [checkbox](#checkbox), [radio](#radio), [toggle](#toggle)
- [Text input](#text-input): [input](#input), [textarea](#textarea)
- [Numbers](#numbers): [spin](#spin), [slider](#slider), [progress](#progress)
- [Lists](#lists): [combo](#combo), [list](#list), [table](#table), [tree](#tree)
- [Containers](#containers): [column and row](#column-and-row), [scroll](#scroll), [hsplit and vsplit](#hsplit-and-vsplit), [collapse](#collapse), [tabs](#tabs)
- [Overlays](#overlays): [dialog](#dialog), [tooltip](#tooltip), [contextmenu](#contextmenu)
- [Modifiers](#modifiers): [enabled](#enabled), [style](#style)
- [Other widgets](#other-widgets): [icon](#icon), [image](#image)
- [Window parts](#window-parts): [title bar](#title-bar), [menu bar](#menu-bar), [status bar](#status-bar)
- [Ui functions](#ui-functions): [toast](#toast), [file dialogs](#file-dialogs)

## Common rules

| Item | Rule |
|---|---|
| Return value | Every widget function returns `NodePtr`, a `std::unique_ptr` to the widget. The widget type itself is internal. |
| Ownership | `add`, a container or `setMenuBar` takes the widget. Do not keep or reuse a `NodePtr` after passing it. |
| Connected variables | A variable passed by reference is read on every frame. It must live longer than the `Ui`. |
| Chaining | `.icon()`, `.style()`, `.enabled()` and `.tooltip()` can follow any widget function. See [Chaining](#chaining). `.minSize()` and `.collapsible()` are for [hsplit and vsplit](#hsplit-and-vsplit). |
| Copied values | String literals, temporary values and lists passed as `const&` or `&&` are copied once |
| Functions | Run on the main thread, inside `run()`, after the user acted. Changing a variable from code does not run them. |
| Errors | Widget functions do not throw and do not report errors. A wrong type stops compilation with a `static_assert` message. |
| Threads | Create widgets and change connected variables on the main thread only. Nothing is locked. |

### Text parts

`label`, `button`, `tab`, `dialog`, `tooltip`, `collapse`, `statusbar` and `toast` take text made of parts.

| Part | Result |
|---|---|
| String literal, `const char*`, `std::string` value | Copied once |
| `std::string&`, number variable, `bool` variable | Read again on every frame |
| Number | Integers as they are, floating-point values without trailing zeros |
| `bool` | `true` or `false` |
| `pick(flag, yes, no)` | `yes` while the flag is `true`, otherwise `no` |

### Chaining

```cpp
bool never = false;
ui.add(row(button("Save", [] {}).icon("save"),
           button("Delete", [] {}).icon("trash").style("danger"),
           button("Print", [] {})
               .icon("file")
               .enabled(never)
               .tooltip("Not available")));
```

| Call | Result |
|---|---|
| `.icon(name or path)` | Adds an [icon](#icon) before the text of `button`, `item`, `tab`, `toggle`, `checkbox`, `radio` and `collapse`. Other widgets ignore it. |
| `.style(names)` | Same as `style(names, widget)`. Each call adds more names. |
| `.enabled(bool&)` | Same as `enabled(flag, widget)` |
| `.tooltip(parts...)` | Same as `tooltip(parts..., widget)` |

| Item | Rule |
|---|---|
| Where | After any widget function, `icon()` included. The calls return the widget, so they can follow each other. |
| Result | Goes straight into `row`, `column`, `tabs`, `ui.add` and the other functions, with no `std::move` |
| Order | `.style()` after `.tooltip()` names the tooltip box, as `style()` around `tooltip()` does. `.icon()` after `.tooltip()` still goes to the widget. |
| Wrapping | The wrapping forms `style(...)`, `enabled(...)`, `tooltip(...)` and `button(icon(...), ...)` keep working and give the same result |

### Keyboard focus

Tab moves to the next widget in the order of declaration and Shift+Tab to the previous one.

| Rule | Detail |
|---|---|
| Widgets that take focus | `button` `checkbox` `radio` `toggle` `input` `textarea` `spin` `slider` `combo` `list` `table` `tree` `collapse` `hsplit` `vsplit`, the selected tab |
| Skipped | Disabled widgets, closed `collapse` contents, pages of tabs that are not selected |
| Order | Title bar, window content, then status bar. The menu bar and the window buttons are not visited. |
| Dialog | While a dialog is open, Tab stays inside it |
| Mouse | Clicking a widget that takes focus also focuses it |

The focused widget gets the `:focus` state. The default style draws a blue outline.

## Text

### label

```cpp
int count = 3;
std::string name = "Kim";
ui.add(label("Hello, ", name, ". Files: ", count));
```

| Signature | Result |
|---|---|
| `label(parts...)` | Text from [text parts](#text-parts) |

Long text wraps at the width of its parent. CSS type: `label`.

### pick

```cpp
bool playing = false;
ui.add(column(label(pick(playing, "Playing", "Stopped")),
              button(pick(playing, "Pause", "Play"), [&] { playing = !playing; })));
```

| Signature | Result |
|---|---|
| `pick(bool&, yes, no)` | A text part that follows the variable |

`yes` and `no` are text parts. A temporary `bool` does not compile.

## Buttons and choices

### button

```cpp
int count = 0;
ui.add(row(button("Clicked ", count, " times", [&] { ++count; }),
           button("Save", [] {}).icon("save"),
           button(icon("settings"), [] {})));
```

| Signature | Result |
|---|---|
| `button(parts..., function)` | Runs the function when clicked. The last argument is the function. |
| `button(parts..., function).icon(...)`, `button(icon(...), parts..., function)` | Shows the [icon](#icon) before the text |
| `button(icon(...), function)` | Shows only the icon |

The space between the icon and the text is the `gap` of the button, 6 px by default.

| Key | Action |
|---|---|
| Space, Enter | Click |

CSS type: `button`. States: `:hover` `:active` `:focus` `:disabled`.

### checkbox

```cpp
bool agree = false;
ui.add(checkbox("I agree", agree));
```

| Signature | Result |
|---|---|
| `checkbox(text, bool&)` | Shows and switches the variable |

| Key | Action |
|---|---|
| Space | Switch |

| CSS part | Target |
|---|---|
| `checkbox::box` | Square |
| `checkbox::mark` | Check mark, drawn with `mark-shape` |
| `checkbox::label` | Text |

`:checked` is on while the variable is `true`.

### radio

```cpp
int size = 1;
ui.add(column(radio("Small", size, 0),
              radio("Medium", size, 1),
              radio("Large", size, 2, [&] { size = 2; })));
```

| Signature | Result |
|---|---|
| `radio(text, int&, number)` | Selected while the variable equals the number. Clicking sets the variable to the number. |
| `radio(text, int&, number, function)` | Also runs the function when a click changes the variable |

Radios that share a variable form a group. Each radio is a separate Tab stop. Arrow keys do not move inside a group.

| Key | Action |
|---|---|
| Space | Select |

| CSS part | Target |
|---|---|
| `radio::box` | Circle |
| `radio::dot` | Center dot |
| `radio::label` | Text |

### toggle

```cpp
bool wifi = true;
ui.add(toggle("Wi-Fi", wifi, [&] { ui.toast(wifi ? "On" : "Off"); }));
```

| Signature | Result |
|---|---|
| `toggle(text, bool&)` | Switch that shows and changes the variable |
| `toggle(text, bool&, function)` | Also runs the function after a click |
| `toggle(...).icon(...)`, `toggle(icon(...), text, bool&[, function])` | Shows the [icon](#icon) between the switch and the text |

| Key | Action |
|---|---|
| Space | Switch |

| CSS part | Target |
|---|---|
| `toggle::track` | Background bar |
| `toggle::thumb` | Circle. Placed on the left when off and on the right when on. |
| `toggle::label` | Text |

The thumb moves without animation.

## Text input

### input

```cpp
std::string name;
ui.add(input("Name", name, [&] { ui.toast("Hello, ", name); }));
```

| Signature | Result |
|---|---|
| `input(hint, std::string&)` | Single-line text input. The hint is shown while the text is empty. |
| `input(hint, std::string&, function)` | Also runs the function when Enter is pressed |

Pressing Enter while a Hangul letter is being composed adds the letter first, then runs the function once.

| Key | Action |
|---|---|
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | Select all, copy, cut, paste |
| Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z | Undo, redo |
| Left, Right, Ctrl+Left, Ctrl+Right | Move by letter or word |
| Home, End | Move to the start or end |
| Shift with a movement key | Select |

| CSS | Target |
|---|---|
| `input` | Box |
| `input:placeholder` | Hint text |
| `input::caret` | Text cursor. `width` and `background`. |
| `input::selection` | Selected text. `background` and `color`. |

### textarea

```cpp
std::string memo;
ui.add(textarea("Memo", memo, 6, [&] { std::printf("%zu\n", memo.size()); }));
```

| Signature | Result |
|---|---|
| `textarea(hint, std::string&)` | Multi-line input with 4 visible lines |
| `textarea(hint, std::string&, lines)` | Number of visible lines |
| `textarea(hint, std::string&, lines, function)` | Also runs the function after each change of the text |

Long lines wrap. When the text is taller than the box, it scrolls inside the box.

| Key | Action |
|---|---|
| Enter | New line |
| Up, Down | Move by line |
| PageUp, PageDown | Move by the visible height |
| Home, End | Move to the start or end of the line |
| Tab | Moves focus to the next widget. It does not insert a tab. |

The other keys are the same as `input`. CSS: `textarea`, `textarea:placeholder`, `textarea::caret`, `textarea::selection`, `textarea > scrollbar`.

## Numbers

### spin

```cpp
int count = 5;
float scale = 1.5f;
ui.add(column(spin(count, 0, 10, [&] { std::printf("%d\n", count); }),
              spin(scale, 0.5, 2.0, 0.1)));
```

| Signature | Result |
|---|---|
| `spin(number&, min, max)` | Number box with up and down buttons. Step 1. |
| `spin(number&, min, max, step)` | Step of the buttons and arrow keys |
| `spin(number&, min, max, function)` | Runs the function when the user changes the value |
| `spin(number&, min, max, step, function)` | Both |

| Item | Rule |
|---|---|
| Value type | Any integer or floating-point type |
| `min`, `max` | Numbers or variables. Variables stay connected. When `min` is larger than `max`, they are swapped. |
| Typing | Digits, `.`, `,`, `-` and `+`. A comma is read as a decimal point. |
| Applying typed text | Enter, leaving the box, or pressing a button. Invalid text goes back to the current value. |
| Range | Values are clamped to the range. Integer variables are rounded. |
| Buttons | The up button is disabled at the maximum and the down button at the minimum |

| Key | Action |
|---|---|
| Up, Down | One step |
| PageUp, PageDown | Ten steps |
| Enter | Applies the typed text and selects it |

| CSS part | Target |
|---|---|
| `spin::up`, `spin::down` | Buttons. The arrow is drawn with `mark-shape` inside the padding. |
| `spin::caret`, `spin::selection` | Same as `input` |

Holding a button down changes the value only once.

### slider

```cpp
int position = 0;
float volume = 0.7f;
ui.add(column(slider(position, 0, 222),
              slider(volume, 0, 1, [&] { std::printf("%.2f\n", volume); })));
```

| Signature | Result |
|---|---|
| `slider(number&, min, max)` | Changes the variable by dragging |
| `slider(number&, min, max, function)` | Also runs the function on each change |

| Key | Action |
|---|---|
| Left, Down | Decrease by 5% of the range |
| Right, Up | Increase by 5% of the range |
| Home, End | Minimum or maximum |

| CSS part | Target |
|---|---|
| `slider::track` | Bar |
| `slider::fill` | Filled part of the bar |
| `slider::thumb` | Handle |

### progress

```cpp
int done = 40;
ui.add(progress(done, 0, 100));
```

| Signature | Result |
|---|---|
| `progress(number&, min, max)` | Shows the variable as a bar |

CSS parts: `progress::track`, `progress::fill`.

## Lists

### combo

```cpp
int fruit = 0;
std::vector<std::string> fruits{"Apple", "Banana", "Grape"};
ui.add(combo(fruit, fruits, [&] {
    std::printf("%s\n", fruits[static_cast<std::size_t>(fruit)].c_str());
}));
```

| Signature | Result |
|---|---|
| `combo(int&, std::vector<std::string>&)` | Drop-down list. The variable is the index of the chosen item. |
| `combo(int&, const std::vector<std::string>&)`, `combo(int&, {...})` | The list is copied once |
| `combo(int&, list, function)` | Runs the function when the user chooses another item |

An index outside the list shows nothing as chosen.

| Key | Action |
|---|---|
| Space, Enter, Up, Down | Opens the list |
| Up, Down | Moves in the open list |
| Enter | Chooses |
| Esc | Closes |

| CSS | Target |
|---|---|
| `combo` | Closed box |
| `combo::arrow` | Arrow on the right |
| `combo::popup` | Open list |
| `option` | Item of the list. `:checked` for the chosen item. |
| `option::mark` | Check mark of the chosen item |

### list

```cpp
int file = 0;
std::vector<std::string> files{"main.cpp", "ui.cpp", "style.css"};
ui.add(list(file, files, 8,
            [&] { std::printf("%d\n", file); },
            [&] { std::printf("open\n"); }));
```

| Signature | Result |
|---|---|
| `list(int&, items)` | List with 6 visible rows. The variable is the index of the selected row. |
| `list(int&, items, rows)` | Number of visible rows. CSS `height` takes priority. |
| `list(int&, items, rows, on_change)` | Runs when the user selects another row |
| `list(int&, items, rows, on_change, on_open)` | Runs on a double click or Enter |

`items` is `std::vector<std::string>&` to stay connected, or `const&` / `{...}` to be copied. One row can be selected. Changing the variable from code selects the row and scrolls to it. An index outside the list selects nothing.

| Key | Action |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | Move the selection |
| Letter or digit | Next row that starts with it. Only `a`–`z` and `0`–`9`. |
| Enter | `on_open` |

CSS: `list`, `listitem` (`:hover` `:checked` `:disabled`), `list > scrollbar`, `scrollbar::thumb`.

### table

```cpp
int row = 0;
std::vector<std::vector<std::string>> rows{
    {"main.cpp", "12"},
    {"ui.cpp", "430"},
    {"style.css", "8"},
};
ui.add(table(row, {"Name", "Size"}, rows, 6,
             [&] { std::printf("%d\n", row); },
             [&] { std::printf("open\n"); }));
```

| Signature | Result |
|---|---|
| `table(int&, columns, rows)` | Table with 8 visible rows |
| `table(int&, columns, rows, visible)` | Number of visible rows |
| `table(int&, columns, rows, visible, on_change)` | Runs when the user selects another row |
| `table(int&, columns, rows, visible, on_change, on_open)` | Runs on a double click or Enter |

| Item | Rule |
|---|---|
| `columns` | `std::vector<std::string>` of header titles |
| `rows` | `std::vector<std::vector<std::string>>&` to stay connected, or `const&` / `{...}` to be copied. A missing cell is empty. |
| Selection | The variable is the index in `rows`, not the position on screen. Sorting does not change it. |
| Sorting | Clicking a header sorts by that column. Clicking again reverses. Cells that are both numbers are compared as numbers, others as text. |
| Column width | Starts from the widest of the header and the first 200 rows. Dragging the line between headers changes it. The last column fills the rest. Minimum 40 px. |
| Header | Stays at the top while the rows scroll |

| Key | Action |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | Move the selection in screen order |
| Letter or digit | Next row whose sorted column, or first column, starts with it |
| Enter | `on_open` |

| CSS | Target |
|---|---|
| `table` | Box |
| `tablehead` | Header strip |
| `tablecolumn` | Header cell. `:checked` while sorted by it. |
| `tablecolumn::arrow` | Sort arrow. Up when ascending, down when descending, unless `mark-shape` is set. |
| `tablecolumn::handle` | Line between headers that resizes the column |
| `tablerow` | Row. `:hover` `:checked` `:disabled`. Cells use the horizontal padding of `tablecolumn`. |

Columns wider than the table are cut off. There is no horizontal scrolling.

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

| Signature | Result |
|---|---|
| `tree(int&, items)` | Tree with 8 visible rows |
| `tree(int&, items, rows)` | Number of visible rows |
| `tree(int&, items, rows, on_change)` | Runs when the user selects another item |
| `tree(int&, items, rows, on_change, on_open)` | Runs on a double click or Enter |

| Item | Rule |
|---|---|
| `items` | `std::vector<TreeNode>&` to stay connected, or `const&` / `{...}` to be copied |
| Selection | The variable holds the `id` of the selected item. An item with a negative `id` uses its position in the whole tree, counted in order and including closed folders. |
| Opening | Changes `open` of the item. Closing a folder that contains the selected item selects the folder. |
| Changes | The tree is read again when `items` changes. Give items an `id` to keep the selection when items are added or removed. |

| Key | Action |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | Move the selection |
| Right | Open the folder, or move to its first child |
| Left | Close the folder, or move to the parent |
| Letter or digit | Next item that starts with it |
| Enter | `on_open`, or open and close the folder when there is no `on_open` |

| CSS | Target |
|---|---|
| `tree` | Box |
| `treeitem` | Row. `:hover` `:checked` `:disabled`, and `:expanded` for an open folder. |
| `treeitem::indent` | Width of one level |
| `treeitem::arrow` | Folder arrow. Right when closed, down when open, unless `mark-shape` is set. |

## Containers

### column and row

```cpp
ui.add(row(
    column(
        label("Left"),
        button("A", [] {})),
    column(
        label("Right"),
        button("B", [] {}))));
```

| Signature | Direction |
|---|---|
| `column(widgets...)` | Top to bottom |
| `row(widgets...)` | Left to right |
| `column(std::vector<NodePtr>)`, `row(std::vector<NodePtr>)` | Same, with widgets made in a loop. Pass the vector with `std::move`. |

```cpp
std::vector<std::string> files = {"main.cpp", "ui.cpp", "style.css"};
std::vector<NodePtr> lines;
for (const std::string& name : files) lines.push_back(label(name));
ui.add(column(std::move(lines)));
```

Sizes, gaps and alignment are set with [CSS](style.md#layout-properties).

### scroll

```cpp
std::string text = "Long text";
ui.add(scroll(120, label(text)));
```

| Signature | Result |
|---|---|
| `scroll(height, widget)` | Area of a fixed height that scrolls vertically |

CSS: `scroll`, `scroll > scrollbar`, `scrollbar::thumb`.

### hsplit and vsplit

```cpp
float side = 0.3f;
std::string memo;
ui.add(hsplit(label("Files"),
              vsplit(textarea("Memo", memo), label("Output")),
              side));
```

```cpp
float side = 0.25f;
float bottom = 0.7f;
bool panel_closed = false;
std::string code;
NodePtr editor_area = vsplit(textarea("Code", code), label("Output"), bottom)
                          .minSize(120, 80)
                          .collapsible(Pane::Second, panel_closed);
ui.add(column(button("Panel", [&] { panel_closed = !panel_closed; }),
              hsplit(label("Files"), std::move(editor_area), side).minSize(160, 240)));
```

| Signature | Result |
|---|---|
| `hsplit(first, second)` | Two panes side by side, half each |
| `hsplit(first, second, float&)` | The variable is the share of the first pane, from 0 to 1 |
| `vsplit(first, second)`, `vsplit(first, second, float&)` | Two panes stacked |
| `.minSize(first, second)` | Smallest size of each pane in px: the width for `hsplit`, the height for `vsplit` |
| `.collapsible(Pane)` | Which pane a double click on the line folds: `Pane::First` (default), `Pane::Second` or `Pane::None` |
| `.collapsible(Pane, bool&)` | Same, and the variable is `true` while the pane is folded. Setting it from code folds or opens the pane. |

| Item | Rule |
|---|---|
| Resizing | Drag the line between the panes. The grab area is 7 px wide. |
| Minimum | `.minSize()` when given, otherwise `min-width` (`hsplit`) or `min-height` (`vsplit`) of each pane, otherwise 24 px |
| Too little room | The first pane keeps its minimum and the second pane shrinks below its own. When there is less room than the first minimum, the first pane takes all of it. |
| Folding | Double-click the line, press Enter while it has focus, or set the variable. The folded pane is hidden and the other pane takes the room. The line stays, so it can be double-clicked again. |
| Opening | Double-click again, press Enter, set the variable to `false`, or drag the line. The pane comes back at the share it had before. Folding does not change the `float&`. |
| Nesting | A split can be a pane of another split |
| Size | Takes the full width of a `column`. Give it `flex: 1` in CSS to take the rest of the height too, or set `width` and `height` for a fixed size. |
| Other widgets | `.minSize()` and `.collapsible()` do nothing on widgets that are not splits |

| Key, while focused | Action |
|---|---|
| Left, Right (`hsplit`), Up, Down (`vsplit`) | Move the line by 10 px, 50 px with Shift |
| Home, End | Move the line to the start or end |
| Enter | Fold or open the pane chosen with `.collapsible()` |

CSS types: `hsplit`, `vsplit`, or `splitter` for both. Part: `::handle`, with `:hover` and `:active`. Its `width` (`hsplit`) or `height` (`vsplit`) is the thickness. A split with a folded pane has the `:collapsed` state, so `vsplit:collapsed::handle` styles its line.

### collapse

```cpp
bool open = true;
bool autosave = false;
int count = 3;
ui.add(column(collapse("General", checkbox("Auto save", autosave), open),
              collapse("Advanced (", count, ")", label("Hidden"))));
```

| Signature | Result |
|---|---|
| `collapse(parts..., widget)` | Section with a clickable title. Starts closed. |
| `collapse(...).icon(...)`, `collapse(icon(...), parts..., widget)` | Shows the [icon](#icon) between the arrow and the title |
| `collapse(parts..., widget, bool&)` | The variable is `true` while open |

The title is made of [text parts](#text-parts). Closed contents take no space and Tab skips them.

| Key | Action |
|---|---|
| Space, Enter | Open or close |
| Right, Left | Open, close |

| CSS | Target |
|---|---|
| `collapse` | Whole section. `:checked` and `:expanded` while open. |
| `collapse::header` | Title row. The outline of `:focus` is drawn here. |
| `collapse::arrow` | Arrow drawn with `mark-shape` |
| `collapse::body` | Area around the contents |

### tabs

```cpp
int page = 0;
std::string name;
ui.add(tabs(page,
            tab("General", input("Name", name)),
            tab("About", label("gui")),
            [&] { std::printf("%d\n", page); }));
```

| Signature | Result |
|---|---|
| `tab(parts..., widget)` | One page. The title is made of [text parts](#text-parts). |
| `tab(...).icon(...)`, `tab(icon(...), parts..., widget)` | Shows the [icon](#icon) before the title |
| `tabs(int&, tab(...)...)` | The variable is the index of the shown page |
| `tabs(int&, tab(...)..., function)` | Runs when the user switches pages |

| Item | Rule |
|---|---|
| Hidden pages | Kept with their state, not drawn, skipped by Tab |
| Height | Height of the tallest page |
| Index outside the pages | The first page is shown |
| Disabled tab | `tab(...).enabled(flag)` or `enabled(flag, tab(...))` |

| Key | Action |
|---|---|
| Space, Enter on a tab | Select it |
| Left, Right on a tab | Previous or next tab |
| Ctrl+Tab, Ctrl+Shift+Tab | Next or previous tab from anywhere |
| Tab | Visits only the selected tab, then its page |

CSS: `tabs`, `tabbar`, `tabbutton` (`:hover` `:checked` `:focus` `:disabled`), `tabpage`.

## Overlays

### dialog

```cpp
bool ask = false;
int removed = 0;
ui.add(column(button("Delete", [&] { ask = true; }),
              dialog(ask, "Delete file",
                     column(label("Delete it?"),
                            row(button("Cancel", [&] { ask = false; }),
                                button("Delete", [&] { ++removed; ask = false; }))),
                     [&] { std::printf("closed\n"); })));
```

| Signature | Result |
|---|---|
| `dialog(bool&, parts..., widget)` | Modal window in the middle of the window while the variable is `true` |
| `dialog(bool&, parts..., widget, function)` | Runs the function each time the dialog closes |

| Item | Rule |
|---|---|
| Opening and closing | Set the variable. Esc and the close button set it to `false`. Clicking outside does nothing. |
| Behind | Clicks, wheel and keys behind the dialog are blocked. Open menus and combo lists close. |
| Focus | Moves to the first widget inside. Tab stays inside. When it closes, focus returns to the widget that had it. |
| Several | A dialog opened inside a dialog is drawn on top. Only the top one takes input. |
| Place in code | Anywhere. The dialog takes no space where it is declared. |
| Size | Fits the contents, or CSS `width` and `height`. Stays centered when the window is resized. |

| CSS | Target |
|---|---|
| `dialog` | Box |
| `dialog::backdrop` | Dark layer behind the box. It covers everything below the title bar. |
| `dialog::title` | Title text |
| `dialog::close` | Close button. `mark-shape`, `:hover`, `:active`, `:focus`. `display: none` hides it. |
| `dialog::body` | Area around the contents |

### tooltip

```cpp
int count = 3;
ui.add(row(button("Save", [] {}).tooltip("Save (Ctrl+S)"),
           button("Clean", [&] { --count; }).tooltip("Files: ", count)));
```

| Signature | Result |
|---|---|
| `widget.tooltip(parts...)`, `tooltip(parts..., widget)` | Shows the text in a box below the widget |

| Item | Rule |
|---|---|
| Showing | After `show-delay` (500 ms) of hovering or keyboard focus |
| Hiding | When the mouse leaves, or on a click, a key or the wheel |
| Moving | While a tooltip is shown, moving to another widget with a tooltip shows the new one at once |
| Position | Below the widget, centered, 4 px away. Above it when there is no room below. Kept inside the window. |
| Text | `\n` starts a new line. Lines longer than `max-width` wrap. |
| Disabled widgets | The tooltip still shows |
| Not shown | While a menu or a combo list is open |

The tooltip itself takes no space and does not appear in CSS selectors, so `row > button` still matches a wrapped button.

| CSS | Target |
|---|---|
| `tooltip` | The box. `show-delay` sets the delay. |
| `.name tooltip` | A box whose widget has the name `name` |

### contextmenu

```cpp
std::string last;
bool never = false;
ui.add(contextmenu(button("Right-click here", [] {}),
                   item("Copy", "Ctrl+C", [&] { last = "copy"; }),
                   separator(),
                   menu("More", item("Rename", [&] { last = "rename"; })),
                   item("Unavailable", [] {}).enabled(never)));
```

| Signature | Result |
|---|---|
| `contextmenu(widget, entries...)` | Opens a menu over the widget on a right click |

Entries are the same as in [menus](#menu-bar): `item`, `check`, `items`, `separator`, `menu` for submenus.

| Item | Rule |
|---|---|
| Opening | Right click releases on the widget. The menu opens at the mouse. |
| Keyboard | Shift+F10 or the menu key while the widget is focused. The menu opens below the widget. |
| Position | Kept inside the window. Opens upward when there is no room below. |
| Closing | Choosing an entry, Esc, or clicking outside. The click outside is not passed to the widget below. |
| Shortcuts | Shown in the menu, but they do not run the entry while the menu is closed |

CSS: `contextmenu` for the wrapper, `menu::popup`, `item`, `item::shortcut`, `item::arrow`, `separator`. The wrapper is skipped by selectors for the widget, so `.box > button` still matches. Its name applies to the menu: `.name menu::popup`.

## Modifiers

### enabled

```cpp
bool agree = false;
ui.add(column(checkbox("Agree", agree), button("Send", [] {}).enabled(agree)));
```

| Signature | Result |
|---|---|
| `widget.enabled(bool&)`, `enabled(bool&, widget)` | Disables the widget and everything inside it while the variable is `false` |

A disabled widget gets `:disabled`, takes no input and is skipped by Tab.

### style

```cpp
ui.add(column(label("Title"), button("OK", [] {})).style("card #main"));
```

| Signature | Result |
|---|---|
| `widget.style(names)`, `style(names, widget)` | Gives the widget names separated by spaces. `#name` is matched by `#name`, other names by `.name`. |

## Other widgets

### icon

```cpp
ui.add(row(icon("save"),
           icon("warning").style("big"),
           icon("assets/logo.svg"),
           icon("assets/logo.png")));
```

| Signature | Result |
|---|---|
| `icon(name)` | Built-in icon |
| `icon(path)` | SVG, PNG or JPEG file. A text that contains `.`, `/` or `\` is a path. |

The icon can stand alone, or come first in `button`, `item`, `tab`, `toggle` and `collapse`.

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
| Built-in files | `assets/icons/*.svg` in this repository: a 24 by 24 grid, lines of 1.5, round ends. The build copies them into the library, so no icon files are needed next to the program. |
| Size | CSS `icon-size`, by default the font size. The icon is square. |
| Color | SVG icons are drawn in the text color (`color`). Colors written in the SVG file are not used. PNG and JPEG keep their own colors. |
| Status colors | The built-in style colors `info` `#3b6cf6`, `warning` `#d97706`, `error` `#e5484d`, `success` `#16a34a` and `help` `#6b7280` |
| Color of the holder | When your CSS gives the widget that holds the icon a `color`, the icon uses that color instead of its status color, unless a rule of yours sets the color of the icon |
| Line width | CSS `stroke-width` replaces the line width of every shape, in px at the drawn size. Without it, the widths in the file are scaled with the icon. |
| SVG support | Paths, lines, rectangles, circles, ellipses, polygons and polylines, with stroke and fill. Text and pictures inside an SVG are not drawn. Gradients are drawn as plain shapes in the text color. |
| Errors | An unknown name or a file that cannot be read keeps an empty space of the icon size. `ui.iconError()` lists them, one per line. |
| Drawing | Each icon is drawn once for each size and color and then reused |
| Relative paths | Searched like images: the current folder, then the folder of the program |

| CSS | Target |
|---|---|
| `icon` | Every icon. `:disabled` while its widget is disabled. |
| `icon.save` | Built-in icon by its name |
| `button icon`, `.danger icon` | Icons inside other widgets |

### image

```cpp
std::string path = "assets/logo.png";
ui.add(column(image("assets/logo.png"), image(path)));
```

| Signature | Result |
|---|---|
| `image(path)` | Shows a PNG or JPEG file |
| `image(std::string&)` | Loads the file again when the variable changes |

A file that cannot be read shows nothing. Set `width`, `height` and `object-fit` in CSS.

## Window parts

### title bar

```cpp
std::string search;
ui.setTitleBar(titleBar(label("My app"), input("Search", search)));
```

| Code | Title bar |
|---|---|
| No `setTitleBar` | Title bar of the system |
| `setTitleBar(titleBar())` | Built-in title bar with the window title |
| `setTitleBar(titleBar(widgets...))` | Title bar with your widgets |
| `setTitleBar(nullptr)` | Back to the title bar of the system |

The minimize, maximize and close buttons are added on the right. Without `resizable`, there is no maximize button. Dragging an empty part or a label moves the window. Dragging an edge resizes it.

CSS: `titlebar`, `titlebutton`, `titlebar::minimize`, `titlebar::maximize`, `titlebar::close`. See [Usage](usage.md#title-bar) for corners and shadow.

### menu bar

```cpp
bool dark = false;
std::vector<std::string> recent{"a.txt", "b.txt"};
std::string opened;

ui.setMenuBar(menuBar(
    menu("File",
         item("New", "Ctrl+N", [&] { opened.clear(); }),
         menu("Recent",
              items(recent, [&](const std::string& path) { opened = path; })),
         separator(),
         item("Quit", [&] { ui.close(); })),
    menu("View", check("Dark", "Ctrl+D", dark))));
```

| Function | Result |
|---|---|
| `menuBar(menus...)` | Menu bar for `setMenuBar` |
| `menu(title, entries...)` | Menu, or a submenu when placed inside a menu |
| `item(text, function)` | Entry that runs a function |
| `item(text, shortcut, function)` | Entry with a shortcut |
| `item(...).icon(...)`, `item(icon(...), text[, shortcut], function)` | Entry with an [icon](#icon) before the text. When some entries of a menu have icons, the texts of all entries line up. |
| `check(text, bool&)`, `check(text, shortcut, bool&)` | Entry that switches a variable |
| `items(std::vector<std::string>&, function)` | One entry for each string. The function gets the string. |
| `separator()` | Dividing line |

A shortcut is `Ctrl`, `Shift` or `Alt` joined with a key by `+`. On macOS, the Command key works as `Ctrl`. Shortcuts do not run while a dialog is open.

CSS: `menubar`, `menu`, `menu::popup`, `item` (`:hover` `:checked` `:disabled`), `item::shortcut`, `item::arrow`, `item::mark`, `separator`.

### status bar

```cpp
int line = 1;
ui.setStatusBar(statusbar("Line ", line, label("UTF-8"), button("Bell", [] {})));
```

| Signature | Result |
|---|---|
| `statusbar(parts and widgets...)` | Row fixed to the bottom of the window. Text parts next to each other become one label. |
| `ui.setStatusBar(bar)` | Sets the bar. A widget that is not a `statusbar` is wrapped in one. |
| `ui.setStatusBar(nullptr)` | Removes the bar |

The window content takes the rest of the height. Widgets inside take input and Tab focus after the content. Do not call `setStatusBar` from a function of a widget inside the status bar.

CSS type: `statusbar`.

## Ui functions

| Function | Effect |
|---|---|
| `add(widget)` | Adds a widget to the window |
| `setTitleBar(bar)`, `setMenuBar(bar)`, `setStatusBar(bar)` | See [Window parts](#window-parts) |
| `setFont(font, size)`, `setBoldFont(font)` | See [Usage](usage.md#fonts-and-images) |
| `setStyle(css)`, `loadStyle(path)`, `watchStyle(path)`, `styleError()` | See [Usage](usage.md#style) |
| `every(milliseconds, function)` | Runs the function at an interval during `run()` |
| `toast(parts...)`, `toast(parts..., duration)` | See [toast](#toast) |
| `openFile`, `openFiles`, `saveFile`, `openFolder` | See [file dialogs](#file-dialogs) |
| `iconError()` | Returns the icons that could not be found or read, one per line |
| `run()` | Runs until the window closes |
| `close()` | Ends `run()` |

`handle`, `paint`, `needsRedraw`, `drawList`, `cursor` and `setClock` are used by the tests to drive the `Ui` without `run()`. `drawList` and `cursor` return types from `cx::gui::detail`, which may change between versions.

### toast

```cpp
using namespace std::chrono_literals;
int count = 3;
ui.add(button("Save", [&] {
    ui.toast("Saved");
    ui.toast("Cleaned ", count, " files", 6s);
}));
```

| Signature | Result |
|---|---|
| `ui.toast(parts...)` | Shows a message in the bottom-right corner for 3 seconds |
| `ui.toast(parts..., duration)` | A `std::chrono::duration` as the last argument sets the time |
| `ui.showToast(text, milliseconds)` | Same, with a string and a number |

| Item | Rule |
|---|---|
| Text | Read once when the toast is created |
| Stacking | New toasts appear at the bottom. At most 5 are shown; older ones are removed. |
| Hover | A hovered toast stays. It closes 1 second after the mouse leaves. |
| Click | Closes the toast. The click is not passed to the widget below. |
| Position | Above the status bar, inside the `padding` of `toasts` |

CSS: `toasts` (`padding`, `gap`) and `toast` (`:hover`, `max-width` wraps long text).

### file dialogs

```cpp
std::string chosen;
ui.add(column(
    button("Open", [&] {
        ui.openFile({{"Images", "png;jpg"}, {"All files", "*"}},
                    [&](const std::string& path) { chosen = path; });
    }),
    button("Open several", [&] {
        ui.openFiles([&](const std::vector<std::string>& paths) {
            chosen = std::to_string(paths.size());
        });
    }),
    button("Save", [&] {
        ui.saveFile({{"Text", "txt"}}, "memo.txt",
                    [&](const std::string& path) { chosen = path; });
    }),
    button("Folder", [&] {
        ui.openFolder([&](const std::string& path) { chosen = path; });
    }),
    label("Chosen: ", chosen)));
```

| Function | Result |
|---|---|
| `openFile(function)`, `openFile(filters, function)` | One file. The function gets the path. |
| `openFiles(function)`, `openFiles(filters, function)` | Several files. The function gets the paths. |
| `saveFile(function)`, `saveFile(name, function)`, `saveFile(filters, name, function)` | Place to save. `name` is the suggested file name. |
| `openFolder(function)` | One folder |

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
| Timing | The functions return at once. The dialog stays open while the window keeps running. |
| Thread | The result function runs on the main thread during `run()`, while events are processed |
| Lifetime | Variables used in the result function must live until it runs |

| Platform | Dialog |
|---|---|
| Windows | Dialog of the system |
| Linux | XDG desktop portal, or `zenity`. With neither, the result is empty. |
| macOS | Dialog of the system. Not tested. |
