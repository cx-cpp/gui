# Style

English | [한국어](style.ko.md)

The style uses CSS syntax for the widgets of this library. It is not a web page.

- [Built-in style](#built-in-style)
- [Selectors](#selectors)
- [Parts](#parts)
- [Values](#values)
- [Variables](#variables)
- [Splitting into files](#splitting-into-files)
- [Layout properties](#layout-properties)
- [Look properties](#look-properties)
- [Text properties](#text-properties)
- [Transitions](#transitions)
- [Differences from the web](#differences-from-the-web)
- [Unsupported CSS](#unsupported-css)

## Built-in style

Every widget already has a light look from a style built into the library. Your CSS is applied on top of it, so a rule only needs the properties you change.

Your rules always win over built-in rules, whatever their specificity. For example `checkbox::box { background: #222; }` also replaces the built-in color of the checked box, so write `checkbox:checked::box` as well when you change it. The full built-in style is the text `kBaseSheet` in `src/css.cpp`.

| Item | Built-in value |
|---|---|
| Background, text | `#ffffff`, `#1f2328` |
| Accent | `accent-color: #3b6cf6` on `window` |
| Borders | `#c9ced6` and `#d0d4db`, thin lines `#e3e6eb` |
| Corners | 6 px for boxes, 4 px for checkboxes and list rows, 8 px for pop-ups and dialogs |
| Status icons | `icon.info` `#3b6cf6`, `icon.warning` `#d97706`, `icon.error` `#e5484d`, `icon.success` `#16a34a`, `icon.help` `#6b7280` |

To draw a widget or a part from nothing, remove the built-in rules for it with `all: unset`.

```css
button {
    all: unset;
    padding: 6px 12px;
    background: #7c3aed;
    color: white;
    border-radius: 18px;
}
```

A dark look is made by your own CSS. There is no built-in dark style.

The built-in style shows keyboard focus with these rules. Override them to change or hide the focus mark.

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
| Close button of `dialog` | `dialog::close:focus` outline |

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
| `.card` | Name given with `style("card", ...)` |
| `#main` | Name given with `style("#main", ...)` |
| `*` | Every widget |
| `.card button` | Widget inside another widget |
| `.card > button` | Direct child |
| `button, input` | Several selectors |

| Kind | Names |
|---|---|
| Types | `window` `column` `row` `label` `button` `checkbox` `radio` `toggle` `input` `textarea` `spin` `slider` `progress` `combo` `option` `list` `listitem` `table` `tablehead` `tablecolumn` `tablerow` `tree` `treeitem` `image` `scroll` `scrollbar` `hsplit` `vsplit` `splitter` `collapse` `tabs` `tabbar` `tabbutton` `tabpage` `dialog` `tooltip` `contextmenu` `titlebar` `titlebutton` `menubar` `menu` `item` `separator` `statusbar` `toasts` `toast` `icon` |
| States | `:hover` `:active` `:focus` `:disabled` `:checked` `:expanded` `:collapsed` `:placeholder` `:first-child` `:last-child` `:root` |

More specific selectors and `!important` take priority, as in CSS.

`:hover` and `:active` apply to widgets that can be clicked.

| State | On while |
|---|---|
| `:checked` | A checkbox, radio, toggle or menu check is on, a list, table or tree row is selected, a tab or combo item is chosen, a table is sorted by the column, a collapse is open |
| `:expanded` | A tree folder or a collapse is open |
| `:collapsed` | An `hsplit` or `vsplit` has a folded pane |
| `:placeholder` | The hint of an empty `input` or `textarea` is shown. It styles the hint text. |

`hsplit` and `vsplit` also match `splitter`. A tooltip and the widget part of a context menu do not appear in selectors, so `row > button` still matches a wrapped button.

## Parts

A part is a piece inside a widget, written after `::`. A part takes the same properties as a widget, such as `width`, `height`, `background`, `border`, `border-radius`, `box-shadow`, `padding`, `margin` and `opacity`.

```css
checkbox::box { width: 18px; height: 18px; border-radius: 9px; }
checkbox:checked::box { background: #22c55e; border-color: #22c55e; }
slider:hover::thumb { background: #e8efff; }
dialog::close:hover { background: #fee2e2; }
```

| Form | Meaning |
|---|---|
| `type::part` | Part of the widget |
| `type:state::part` | Part while the widget has the state |
| `type::part:state` | Part while the part has the state. The parts `::up` `::down` `::handle` `::close` `::minimize` `::maximize` can be clicked and have their own state. Other parts share the state of the widget. |

| Widget | Parts |
|---|---|
| `checkbox` | `::box` `::mark` `::label` |
| `radio` | `::box` `::dot` `::label` |
| `toggle` | `::track` `::thumb` `::label` |
| `slider` | `::track` `::fill` `::thumb` |
| `progress` | `::track` `::fill` |
| `input` `textarea` | `::caret` `::selection` |
| `spin` | `::up` `::down` `::caret` `::selection` |
| `combo` | `::arrow` `::popup` |
| `option` | `::mark` |
| `scrollbar` | `::thumb` |
| `menu` | `::popup` `::arrow` `::shortcut` |
| `item` | `::shortcut` `::arrow` `::mark` |
| `titlebar` | `::minimize` `::maximize` `::close` |
| `dialog` | `::backdrop` `::title` `::close` `::body` |
| `collapse` | `::header` `::arrow` `::body` |
| `hsplit` `vsplit` `splitter` | `::handle` |
| `tablecolumn` | `::arrow` `::handle` |
| `treeitem` | `::indent` `::arrow` |

Marks and arrows are drawn with `mark-shape`, in the `color` of the part, inside the `padding` of the part. `check`, `dash`, `cross` and the chevrons use the lines of the built-in icons `check`, `minus`, `close` and `chevron-*`, stretched to the part.

The other widgets, such as `listitem`, `tabbutton`, `tablerow` and `toast`, are ordinary widgets and are styled by type. An icon given to `button`, `item`, `tab`, `toggle` or `collapse` is an `icon` widget inside it, so it is selected as `button icon`, not as a part.

## Values

| Kind | Forms |
|---|---|
| Length | `12px` `1.5em` `50%` `0` |
| Color | CSS color names, `#rgb` `#rgba` `#rrggbb` `#rrggbbaa`, `rgb()` `rgba()` `hsl()` `hsla()`, `transparent` |
| Gradient | `linear-gradient(to right, red, blue)` |
| Image | `url(photo.png)` |
| Color keywords | `currentcolor` is the text color, `accentcolor` is the `accent-color` |

`%` is not available for `padding`, `margin`, `gap` and `border-width`.

## Variables

```css
window { --main: #2563eb; }
button { background: var(--main); }
```

A variable applies to the widget and everything inside it.

## Splitting into files

`@import` reads another CSS file at that place.

```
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

| Rule | Detail |
|---|---|
| Forms | `@import "file.css";`, `@import 'file.css';`, `@import url(file.css);`. The `;` is required. |
| Path | Relative to the file that has the `@import`. A `url()` inside the imported file is relative to that file too. |
| Order | The rules of the imported file take the place of the `@import`, so a later rule with the same weight wins. `@import` can stand anywhere in a file, not only at the top. |
| Imports inside imports | Allowed |
| Variables | A variable defined in one file can be used in another |
| `watchStyle` | Also watches every imported file. Saving one of them reloads the whole style. A missing imported file is watched too, so creating it reloads the style. |
| `setStyle(css)` | An `@import` there is relative to the current folder, then the folder of the program |

| Problem | Message in `styleError()` | What happens |
|---|---|---|
| File not found | `line 1: cannot open the imported file: dialogs/none.css` | The rest of the style applies |
| Files that import each other | `b.css line 2: import cycle: assets/a.css -> b.css -> a.css` | The `@import` that closes the loop is skipped |
| Missing `;` | `line 1: missing ';' after @import` | The line is read as an import, the next line as a rule |
| Media or layer after the path | `line 1: @import conditions are not supported: 'screen'` | The `@import` is skipped |
| Error inside an imported file | `dialogs/settings.css line 3: unknown property 'colr'` | The line number counts in that file. The name is the path written in the `@import`. |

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

`flex-start` and `flex-end` can also be used for `start` and `end`.

## Look properties

| Property | Values |
|---|---|
| `background` | Color, gradient, or image with position, size and repeat |
| `background-color` `background-image` | Color / gradient or image |
| `background-size` `background-repeat` | As in CSS |
| `background-position` | One or two values, such as `center top` or `10px 50%` |
| `border` and each side | Width, `solid`, color |
| `border-width` `border-color` and each side | Length / color |
| `border-style` | `solid` `none` |
| `border-radius` and each corner | Length |
| `box-shadow` | Up to 4 outer shadows, each with a color |
| `opacity` | `0` to `1`, or `%` |
| `object-fit` | `fill` `cover` `contain` `none` `scale-down` |
| `object-position` | Same as `background-position` |
| `accent-color` | Accent used by `accentcolor` in the built-in style |
| `scrollbar-color` | Handle color, then track color. Used when no rule sets `scrollbar` or `scrollbar::thumb`. |
| `outline` and `outline-width` `outline-color` `outline-style` `outline-offset` | Line outside the border. Style `solid` or `none`. The offset can be negative. |
| `mark-shape` | `none` `check` `dash` `dot` `cross` `triangle` `chevron-up` `chevron-down` `chevron-left` `chevron-right` |
| `stroke-width` | Line width of `mark-shape` and of SVG icons |
| `icon-size` | Width and height of an `icon`, such as `24px` or `1.5em`. By default the font size. |
| `show-delay` | Time before a `tooltip` shows, such as `500ms` |
| `all` | `unset`, `initial` or `revert` removes every property set before, including the built-in style |
| `cursor` | `auto` `default` `none` `pointer` `text` `move` `crosshair` `wait` `progress` `not-allowed` `ew-resize` `ns-resize` `nwse-resize` `nesw-resize` |

The bar, the filled part and the handle of a `slider` are its parts. See [Parts](#parts).

## Text properties

| Property | Values |
|---|---|
| `color` | Color |
| `font-size` | Length |
| `font-weight` | `normal` `bold`, or `1` to `1000`. 600 and above is bold. |
| `line-height` | Number, length, `normal`. Applies to labels. |
| `text-align` | `left` `center` `right` |
| `white-space` | `normal` `nowrap` |
| `text-overflow` | `clip` `ellipsis`. Used with `nowrap`. |

All of these except `text-overflow` also apply to the widgets inside.

`accent-color` and `scrollbar-color` do the same.

## Transitions

```css
button { background: #2563eb; transition: background 0.2s ease; }
button:hover { background: #1d4ed8; }
```

| Part | Values |
|---|---|
| Property | `all`, `opacity`, `box-shadow`, `flex-grow`, or a color or length property |
| Time | `0.2s` `200ms`, optionally followed by a delay |
| Curve | `ease` `linear` `ease-in` `ease-out` `ease-in-out` `cubic-bezier()` |

The window is redrawn continuously only while a transition is running.

## Differences from the web

| Area | This library |
|---|---|
| Long words with `flex: 1` | The items keep their shares and the word breaks inside |
| Text wrapping | Only labels wrap |
| Font weight | Normal and bold only |

## Unsupported CSS

| Kind | Items |
|---|---|
| Layout | `grid`, `float`, `position: relative`, `position: fixed` |
| Rules | `@media`, `@keyframes`, `@import` with a media or layer condition, nested rules |
| Selectors | `::before`, `::after`, parts not listed in [Parts](#parts), `:nth-child()`, `+`, `~`, `[attribute]` |
| Effects | `transform`, `filter`, inset shadows, `radial-gradient`, `border-style` other than `solid` |
| Text | `font-family`, `font-style`, `text-decoration`, `letter-spacing` |
| Values | `calc()`, `rem`, `vw`, `vh` |

An unsupported item is reported by `styleError()` with its line number.
