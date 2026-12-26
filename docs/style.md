# Style

English | [한국어](style.ko.md)

Reference for styling widgets with CSS. The syntax follows CSS, but only the selectors, properties and values listed here are supported.

- [Loading a style](#loading-a-style)
- [Built-in style](#built-in-style)
- [Selectors](#selectors)
- [Pseudo-classes](#pseudo-classes)
- [Pseudo-elements](#pseudo-elements)
- [Values](#values)
- [Variables](#variables)
- [@import](#import)
- [@media](#media)
- [Layout properties](#layout-properties)
- [Box properties](#box-properties)
- [Text properties](#text-properties)
- [Transitions](#transitions)
- [Widget reference](#widget-reference)
- [Differences from web CSS](#differences-from-web-css)
- [Unsupported CSS](#unsupported-css)

## Loading a style

```cpp
if (!ui.watchStyle("assets/style.css")) {
    std::printf("%s\n", ui.styleError().c_str());
}
```

| Function | Description |
|---|---|
| `bool setStyle(const std::string& css)` | Applies CSS text |
| `bool loadStyle(const std::string& path)` | Reads a CSS file once |
| `bool watchStyle(const std::string& path)` | Reads the file and reloads it whenever the file or a file it imports is saved. The files are checked about every 500 ms. |
| `const std::string& styleError() const` | Errors of the last call, one per line, with line numbers |

The three loading functions return `false` when the CSS has an error. Rules without errors are still applied. Each call replaces the previous style.

A relative path in `url()` is searched in the folder of the CSS file, then in the current folder, then in the folder of the program.

`ui.inspect(true)` shows the rules that match the widget under the pointer. See [inspector](widgets.md#inspector).

## Built-in style

The library applies a built-in light style first. Application rules are applied on top of it, so a rule only needs the properties it changes.

Application rules take priority over built-in rules regardless of specificity. For example, `checkbox::box { background: #222; }` also replaces the built-in color of the checked box, so a rule for `checkbox:checked::box` is needed as well. The full built-in style is the string `kBaseSheet` in `src/css.cpp`.

| Item | Built-in value |
|---|---|
| Background, text | `#ffffff`, `#1f2328` |
| Accent | `accent-color: #3b6cf6` on `window` |
| Borders | `#c9ced6` and `#d0d4db`, separators `#e3e6eb` |
| Corners | 6 px for boxes, 4 px for checkboxes and list rows, 8 px for pop-ups and dialogs |
| Status icons | `icon.info` `#3b6cf6`, `icon.warning` `#d97706`, `icon.error` `#e5484d`, `icon.success` `#16a34a`, `icon.help` `#6b7280` |

`all: unset` removes every built-in property of the selected widget or pseudo-element.

```css
button {
    all: unset;
    padding: 6px 12px;
    background: #7c3aed;
    color: white;
    border-radius: 18px;
}
```

There is no built-in dark style. A dark style is written in application CSS.

The built-in style marks keyboard focus with the following rules. Override them to change or hide the focus mark.

| Widget | Built-in focus rule |
|---|---|
| `button` | `button:focus` outline |
| `checkbox`, `radio` | `checkbox:focus::box`, `radio:focus::box` outline |
| `toggle` | `toggle:focus::track` outline |
| `input`, `textarea`, `spin`, `combo` | Border in the accent color |
| `slider` | `slider:focus::thumb` shadow |
| `list`, `table`, `tree` | Outline around the widget |
| `tabbutton` | Outline inside the tab |
| `collapse` | `collapse:focus::header` outline |
| `hsplit`, `vsplit` | `splitter:focus::handle` in the accent color |
| `dialog` close button | `dialog::close:focus` outline |

## Selectors

```cpp
ui.add(column(label("Title"), button("OK", [] {})).style("card #main"));
```

```css
button { background: #2563eb; }
.card { padding: 16px; }
#main > label { font-weight: bold; }
.card button:hover { background: #1d4ed8; }
```

| Selector | Matches |
|---|---|
| `button` | Widget type |
| `.card` | Class given with `.style("card")` |
| `#main` | Id given with `.id("main")` or `.style("#main")` |
| `*` | Every widget |
| `.card button` | Descendant |
| `.card > button` | Direct child |
| `button, input` | Selector list |

Specificity and `!important` work as in CSS.

The type selectors are `window` `column` `row` `label` `button` `checkbox` `radio` `radioitem` `toggle` `input` `textarea` `spin` `slider` `progress` `combo` `option` `list` `listitem` `table` `tablehead` `tablecolumn` `tablerow` `tree` `treeitem` `spacer` `image` `scroll` `scrollbar` `hsplit` `vsplit` `splitter` `collapse` `tabs` `tabbar` `tabbutton` `tabpage` `pages` `dialog` `tooltip` `contextmenu` `titlebar` `titlebutton` `menubar` `menu` `item` `separator` `statusbar` `toasts` `toast` `icon`. Each widget is listed in [Widget reference](#widget-reference).

## Pseudo-classes

| Pseudo-class | Applies while |
|---|---|
| `:hover` | The pointer is over a widget that can be clicked |
| `:active` | A widget that can be clicked is pressed |
| `:focus` | The widget has keyboard focus |
| `:disabled` | The widget or one of its parents is disabled with `.enabled()` |
| `:checked` | A checkbox, radio, toggle or menu check is on, a list, table or tree row is selected, a tab or combo option is selected, a table is sorted by the column, or a collapse is open |
| `:expanded` | A tree folder or a collapse is open |
| `:collapsed` | An `hsplit` or `vsplit` has a folded pane |
| `:placeholder` | An empty `input` or `textarea` shows its hint. The rule styles the hint text. |
| `:first-child`, `:last-child`, `:root` | As in CSS |

## Pseudo-elements

A pseudo-element selects a piece inside a widget. It accepts the same properties as a widget, such as `width`, `height`, `background`, `border`, `border-radius`, `box-shadow`, `padding`, `margin` and `opacity`.

```css
checkbox::box { width: 18px; height: 18px; border-radius: 9px; }
checkbox:checked::box { background: #22c55e; border-color: #22c55e; }
slider:hover::thumb { background: #e8efff; }
dialog::close:hover { background: #fee2e2; }
```

| Form | Meaning |
|---|---|
| `type::name` | Pseudo-element of the widget |
| `type:state::name` | Pseudo-element while the widget has the state |
| `type::name:state` | Pseudo-element while the pseudo-element itself has the state. Only `::up`, `::down`, `::handle`, `::close`, `::minimize` and `::maximize` can be clicked and have their own state. Other pseudo-elements use the state of the widget. |

Marks and arrows are drawn with `mark-shape`, in the `color` of the pseudo-element, inside its `padding`.

The pseudo-elements of each widget are listed in [Widget reference](#widget-reference).

## Values

| Kind | Forms |
|---|---|
| Length | `12px` `1.5em` `50%` `0` |
| Color | Color names, `#rgb` `#rgba` `#rrggbb` `#rrggbbaa`, `rgb()` `rgba()` `hsl()` `hsla()`, `transparent` |
| Gradient | `linear-gradient(to right, red, blue)` |
| Image | `url(photo.png)` |
| Color keywords | `currentcolor` for the text color, `accentcolor` for `accent-color` |

`%` is not accepted by `padding`, `margin`, `gap` and `border-width`.

## Variables

```css
window { --main: #2563eb; }
button { background: var(--main); }
```

A variable applies to the widget and its descendants.

## @import

`@import` inserts the rules of another CSS file at its position.

```text
assets/
  style.css
  dialogs/
    settings.css
```

```css
@import "dialogs/settings.css";
window { padding: 20px; }
```

```css
dialog { padding: 24px; }
dialog::title { font-weight: bold; }
```

| Item | Rule |
|---|---|
| Forms | `@import "file.css";`, `@import 'file.css';`, `@import url(file.css);`. The `;` is required. |
| Path | Relative to the file that contains the `@import`. A `url()` inside the imported file is relative to that file. |
| Order | The imported rules take the position of the `@import`, so a later rule with the same specificity takes priority. `@import` can appear anywhere in a file. |
| Nesting | An imported file can import other files |
| Variables | A variable defined in one file can be used in another |
| `watchStyle` | Watches every imported file, including missing ones. Saving or creating one of them reloads the whole style. |
| `setStyle` | A relative path is searched in the current folder, then in the folder of the program |

| Error | Message in `styleError()` | Result |
|---|---|---|
| File not found | `line 1: cannot open the imported file: dialogs/none.css` | The rest of the style is applied |
| Import cycle | `b.css line 2: import cycle: assets/a.css -> b.css -> a.css` | The `@import` that closes the cycle is skipped |
| Missing `;` | `line 1: missing ';' after @import` | The next line is read as part of the `@import` |
| Media or layer condition | `line 1: @import conditions are not supported: 'screen'` | The `@import` is skipped |
| Error in an imported file | `dialogs/settings.css line 3: unknown property 'colr'` | The line number is counted in that file. The name is the path written in the `@import`. |

## @media

```css
window { background: #ffffff; color: #1f2328; }

@media (prefers-color-scheme: dark) {
    window { background: #1e1f22; color: #e6e8ec; }
    button { background: #2b2d31; border-color: #4a4d55; }
}
```

| Item | Rule |
|---|---|
| Conditions | `(prefers-color-scheme: dark)` and `(prefers-color-scheme: light)` only |
| Theme | Follows the light or dark mode of the operating system. A change while the program runs is applied at once. When the system reports no mode, `light` applies. |
| Order | Rules inside `@media` take the position of the `@media` block, like other rules |
| Variables | Variables can be redefined inside `@media` |
| Default | The [built-in style](#built-in-style) stays light. Dark colors come only from the program's CSS. |

| Error | Message in `styleError()` | Result |
|---|---|---|
| Other condition | `line 1: @media supports only (prefers-color-scheme: dark) and (prefers-color-scheme: light)` | The block is skipped |
| Nested `@media` | `line 2: @media cannot be nested` | The inner block is skipped |
| Error inside the block | `line 3: unknown property 'colr'` | The line number is counted in the file |

## Layout properties

| Property | Values |
|---|---|
| `width` `height` `min-width` `min-height` | Length, `auto` |
| `max-width` `max-height` | Length, `none` |
| `margin` and each side | Length, `auto` |
| `padding` and each side | Length |
| `gap` `row-gap` `column-gap` | Length |
| `flex` `flex-grow` `flex-shrink` `flex-basis` | As in CSS |
| `flex-direction` | `row` `column` `row-reverse` `column-reverse` |
| `flex-wrap` | `nowrap` `wrap` |
| `justify-content` | `start` `center` `end` `space-between` `space-around` `space-evenly` |
| `align-items` `align-self` | `start` `center` `end` `stretch` |
| `position` | `static` `absolute` |
| `top` `right` `bottom` `left` `inset` | Length, `auto` |
| `display` | `flex` `none` |

`flex-start` and `flex-end` are accepted as `start` and `end`.

## Box properties

| Property | Values |
|---|---|
| `background` | Color, gradient, or image with position, size and repeat |
| `background-color` `background-image` | Color, or gradient or image |
| `background-size` `background-repeat` | As in CSS |
| `background-position` | One or two values, such as `center top` or `10px 50%` |
| `border` and each side | Width, `solid`, color |
| `border-width` `border-color` and each side | Length, color |
| `border-style` | `solid` `none` |
| `border-radius` and each corner | Length |
| `box-shadow` | Up to 4 outer shadows, each with a color |
| `opacity` | `0` to `1`, or `%` |
| `object-fit` | `fill` `cover` `contain` `none` `scale-down` |
| `object-position` | Same forms as `background-position` |
| `accent-color` | Color that `accentcolor` refers to |
| `scrollbar-color` | Thumb color, then track color. Used when no rule sets `scrollbar` or `scrollbar::thumb`. |
| `outline` `outline-width` `outline-color` `outline-style` `outline-offset` | Line outside the border. Style `solid` or `none`. The offset can be negative. |
| `mark-shape` | `none` `check` `dash` `dot` `cross` `triangle` `chevron-up` `chevron-down` `chevron-left` `chevron-right` |
| `stroke-width` | Line width of `mark-shape` and of SVG icons |
| `icon-size` | Width and height of an `icon`, such as `24px` or `1.5em`. The default is the font size. |
| `show-delay` | Delay before a `tooltip` appears, such as `500ms` |
| `all` | `unset`, `initial` or `revert` removes every property set before, including the built-in style |
| `cursor` | `auto` `default` `none` `pointer` `text` `move` `crosshair` `wait` `progress` `not-allowed` `ew-resize` `ns-resize` `nwse-resize` `nesw-resize` |

## Text properties

| Property | Values |
|---|---|
| `color` | Color |
| `font-size` | Length |
| `font-weight` | `normal` `bold`, or `1` to `1000`. 600 and above is bold. |
| `line-height` | Number, length, `normal`. Applies to `label`. |
| `text-align` | `left` `center` `right` |
| `white-space` | `normal` `nowrap` |
| `text-overflow` | `clip` `ellipsis`. Used with `nowrap`. |

All text properties except `text-overflow` are inherited by descendants. `accent-color` and `scrollbar-color` are inherited as well.

## Transitions

```css
button { background: #2563eb; transition: background 0.2s ease; }
button:hover { background: #1d4ed8; }
```

| Item | Values |
|---|---|
| Property | `all`, `opacity`, `box-shadow`, `flex-grow`, or a color or length property |
| Duration | `0.2s` `200ms`, optionally followed by a delay |
| Timing function | `ease` `linear` `ease-in` `ease-out` `ease-in-out` `cubic-bezier()` |

## Widget reference

Selectors, pseudo-classes and pseudo-elements of each widget. The functions are described in [Widgets](widgets.md).

### window

| Selector | Target |
|---|---|
| `window` | Window content. Variables, `accent-color` and text properties set here apply to every widget. |

On Windows, the corners and the shadow of the window are set on `window`.

| Rule | Result |
|---|---|
| `border-radius` not set | Round corners |
| `border-radius: 0` | Square corners |
| `border-radius: 4px` or less | Slightly round corners |
| `border-radius` above `4px` | Round corners |
| `box-shadow` not set | Shadow |
| `box-shadow: none` | No shadow |

The system draws the corners and the shadow, so other radii and shadow colors are not used. Round corners require Windows 11. Linux and macOS ignore these rules.

### label

| Selector | Target |
|---|---|
| `label` | Text. `line-height`, `white-space` and `text-overflow` apply. |

### button

| Selector | Target |
|---|---|
| `button` | Button. `:hover` `:active` `:focus` `:disabled`. |
| `button icon` | Icon of the button |

`gap` is the space between the icon and the text. The default is 6 px.

### checkbox

| Selector | Target |
|---|---|
| `checkbox` | Whole row. `:checked` while the bound variable is `true`. |
| `checkbox::box` | Square |
| `checkbox::mark` | Check mark, drawn with `mark-shape` |
| `checkbox::label` | Text |

### radio

| Selector | Target |
|---|---|
| `radio` | Whole row. `:checked` while selected. |
| `radio::box` | Circle |
| `radio::dot` | Center dot |
| `radio::label` | Text |
| `radioitem` | Whole item of `radio(int&, value, widget)`. `:hover` `:checked` `:focus` `:disabled`. The `radio` selector also matches it. |

A descendant selector styles the widgets inside a selected item.

```css
radioitem:checked {
    background: #333333;
}

radioitem:checked .status {
    color: #f59e0b;
}
```

### toggle

| Selector | Target |
|---|---|
| `toggle` | Whole row. `:checked` while on. |
| `toggle::track` | Background bar |
| `toggle::thumb` | Circle. On the left when off and on the right when on. |
| `toggle::label` | Text |

### input and textarea

| Selector | Target |
|---|---|
| `input`, `textarea` | Box |
| `input:placeholder`, `textarea:placeholder` | Hint text |
| `input::caret`, `textarea::caret` | Text cursor. `width` and `background` apply. |
| `input::selection`, `textarea::selection` | Selected text. `background` and `color` apply. |
| `textarea > scrollbar` | Scroll bar of a `textarea` |

### spin

| Selector | Target |
|---|---|
| `spin` | Box |
| `spin::up`, `spin::down` | Step buttons. `:hover` `:active`. The arrow is drawn with `mark-shape` inside the `padding`. |
| `spin::caret`, `spin::selection` | Same as `input` |

### slider and progress

| Selector | Target |
|---|---|
| `slider` | Whole widget. `height` is the height of the widget, not of the bar. |
| `slider::track` | Bar |
| `slider::fill` | Filled part of the bar |
| `slider::thumb` | Handle |
| `progress` | Whole widget |
| `progress::track`, `progress::fill` | Bar and filled part |

### combo

| Selector | Target |
|---|---|
| `combo` | Closed box |
| `combo::arrow` | Arrow on the right |
| `combo::popup` | Open list |
| `option` | Option in the open list. `:hover`, and `:checked` for the selected option. |
| `option::mark` | Check mark of the selected option |

### list

| Selector | Target |
|---|---|
| `list` | Box. `height` takes priority over the number of visible rows. |
| `listitem` | Row. `:hover` `:checked` `:disabled`. |
| `list > scrollbar`, `scrollbar::thumb` | Scroll bar |

### table

| Selector | Target |
|---|---|
| `table` | Box |
| `tablehead` | Header row |
| `tablecolumn` | Header cell. `:checked` while the table is sorted by the column. |
| `tablecolumn::arrow` | Sort arrow. Up when ascending, down when descending, unless `mark-shape` is set. |
| `tablecolumn::handle` | Line between header cells that resizes the column |
| `tablerow` | Row. `:hover` `:checked` `:disabled`. Cells use the horizontal `padding` of `tablecolumn`. |

### tree

| Selector | Target |
|---|---|
| `tree` | Box |
| `treeitem` | Row. `:hover` `:checked` `:disabled`, and `:expanded` for an open folder. |
| `treeitem::indent` | Width of one level |
| `treeitem::arrow` | Folder arrow. Right when closed, down when open, unless `mark-shape` is set. |

### scroll

| Selector | Target |
|---|---|
| `scroll` | Scroll area |
| `scroll > scrollbar` | Scroll bar |
| `scrollbar::thumb` | Thumb of any scroll bar |

`scrollbar-color` sets the thumb and track colors when no rule sets `scrollbar` or `scrollbar::thumb`.

### spacer

| Selector | Target |
|---|---|
| `spacer` | Empty widget. The built-in style is `flex: 1`. `width` or `height` sets a fixed size with `flex: 0`. |

### hsplit and vsplit

| Selector | Target |
|---|---|
| `hsplit`, `vsplit`, `splitter` | Split. `splitter` matches both. `:collapsed` while a pane is folded. |
| `splitter::handle` | Divider. `:hover` `:active`. `width` for `hsplit` and `height` for `vsplit` set its thickness. |
| `vsplit:collapsed::handle` | Divider while a pane is folded |

A split takes the full width of a `column`. `flex: 1` makes it take the remaining height as well. `width` and `height` give it a fixed size. `min-width` (`hsplit`) and `min-height` (`vsplit`) of each pane are used as minimum sizes when `.minSize()` is not called.

### collapse

| Selector | Target |
|---|---|
| `collapse` | Whole section. `:checked` and `:expanded` while open. |
| `collapse::header` | Title row. The `:focus` outline is drawn here. |
| `collapse::arrow` | Arrow, drawn with `mark-shape` |
| `collapse::body` | Area around the contents |

### tabs

| Selector | Target |
|---|---|
| `tabs` | Whole widget. `tabbar()` also creates a `tabs` with only a `tabbar` and no `tabpage`. |
| `tabbar` | Row of tab buttons. Tabs that do not fit are clipped and scroll horizontally. |
| `tabbutton` | Tab button. `:hover` `:checked` `:focus` `:disabled`. |
| `tabbutton::close` | Close button of a closable tab. `mark-shape`, `:hover` `:active`. |
| `tabbutton::dirty` | Dot of a tab whose `.dirty()` variable is `true` |
| `tabpage` | Area of the selected page |

### pages

| Selector | Target |
|---|---|
| `pages` | Whole widget. Each page is the widget that was passed or returned by `make`, without a `tabpage` around it. |

### dialog

| Selector | Target |
|---|---|
| `dialog` | Box. Without `width` and `height`, the box fits its contents. |
| `dialog::backdrop` | Dark layer behind the box. It covers everything below the title bar. |
| `dialog::title` | Title text |
| `dialog::close` | Close button. `mark-shape`, `:hover` `:active` `:focus`. `display: none` hides it. |
| `dialog::body` | Area around the contents |
| `dialog.ask` | Box of [`ui.ask`](widgets.md#ask) |
| `dialog.ask .message` | Text of the box |
| `dialog.ask .buttons` | Row of the buttons, aligned to the right |
| `dialog.ask button.default` | First button, drawn in the accent color |

### tooltip

| Selector | Target |
|---|---|
| `tooltip` | Box. `show-delay` sets the delay, 500 ms by default. Lines longer than `max-width` wrap. |
| `.name tooltip` | Box of the tooltip on a widget with the class `name` |

A tooltip is not part of the selector path, so `row > button` still matches a button with a tooltip.

### contextmenu

| Selector | Target |
|---|---|
| `contextmenu` | Wrapper around the widget |
| `menu::popup`, `item`, `item::shortcut`, `item::arrow`, `separator` | Menu, as in [menu bar](#menu-bar) |
| `.name menu::popup` | Menu of a `contextmenu` with the class `name` |

The wrapper is not part of the selector path, so `.box > button` still matches the wrapped button.

### icon

| Selector | Target |
|---|---|
| `icon` | Every icon. `:disabled` while its widget is disabled. |
| `icon.save` | Built-in icon by its name |
| `button icon`, `.danger icon` | Icons inside other widgets |

| Property | Effect |
|---|---|
| `icon-size` | Width and height. The default is the font size. |
| `color` | Color of SVG icons. Colors in the SVG file are not used. PNG and JPEG keep their own colors. |
| `stroke-width` | Line width of every shape, in px at the drawn size. Without it, the widths in the file are scaled with the icon. |

The built-in style gives the status icons their colors. When an application rule sets `color` on the widget that contains a status icon, the icon uses that color, unless another application rule sets the color of the icon itself.

### image

| Selector | Target |
|---|---|
| `image` | Picture. `width`, `height`, `object-fit` and `object-position` apply. Without `width` and `height`, the size of the picture is used. |

### title bar

| Selector | Target |
|---|---|
| `titlebar` | Title bar made of widgets |
| `titlebutton` | Window buttons |
| `titlebar::minimize`, `titlebar::maximize`, `titlebar::close` | Each window button. `:hover` `:active`. |

### menu bar

| Selector | Target |
|---|---|
| `menubar` | Menu bar. `gap` sets the space between its widgets. |
| `menu` | Menu title |
| `menu::popup` | Open menu |
| `item` | Entry. `:hover` `:checked` `:disabled`. |
| `item::shortcut` | Shortcut text |
| `item::arrow` | Submenu arrow |
| `item::mark` | Check mark of a `check` entry |
| `separator` | Dividing line |

### status bar

| Selector | Target |
|---|---|
| `statusbar` | Status bar |

### toast

| Selector | Target |
|---|---|
| `toasts` | Area that holds the toasts. `padding` and `gap` apply. |
| `toast` | One toast. `:hover`. Lines longer than `max-width` wrap. |

## Differences from web CSS

| Area | Behavior in this library |
|---|---|
| Long words with `flex: 1` | The items keep their shares and the word breaks |
| Text wrapping | Only `label` wraps |
| Font weight | Normal and bold only |

## Unsupported CSS

| Kind | Items |
|---|---|
| Layout | `grid`, `float`, `position: relative`, `position: fixed` |
| Rules | `@media` conditions other than `prefers-color-scheme`, `@keyframes`, `@import` with a media or layer condition, nested rules other than `@media` |
| Selectors | `::before`, `::after`, pseudo-elements not listed in [Widget reference](#widget-reference), `:nth-child()`, `+`, `~`, `[attribute]` |
| Effects | `transform`, `filter`, inset shadows, `radial-gradient`, `border-style` other than `solid` |
| Text | `font-family`, `font-style`, `text-decoration`, `letter-spacing` |
| Values | `calc()`, `rem`, `vw`, `vh` |

`styleError()` reports an unsupported item with its line number.
