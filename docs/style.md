# Style

English | [한국어](style.ko.md)

The style uses CSS syntax for the widgets of this library. It is not a web page.

- [Selectors](#selectors)
- [Values](#values)
- [Variables](#variables)
- [Layout properties](#layout-properties)
- [Look properties](#look-properties)
- [Text properties](#text-properties)
- [Transitions](#transitions)
- [Differences from the web](#differences-from-the-web)
- [Unsupported CSS](#unsupported-css)

## Selectors

```cpp
style("card #main", column(label("Title"), button("OK", [] {})))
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
| Types | `window` `column` `row` `label` `button` `checkbox` `input` `slider` `progress` `image` `scroll` `titlebar` `titlebutton` `menubar` `menu` `item` |
| States | `:hover` `:active` `:focus` `:disabled` `:checked` `:first-child` `:last-child` `:root` |

More specific selectors and `!important` take priority, as in CSS.

`:hover` and `:active` apply to widgets that can be clicked.

## Values

| Kind | Forms |
|---|---|
| Length | `12px` `1.5em` `50%` `0` |
| Color | CSS color names, `#rgb` `#rgba` `#rrggbb` `#rrggbbaa`, `rgb()` `rgba()` `hsl()` `hsla()`, `transparent` |
| Gradient | `linear-gradient(to right, red, blue)` |
| Image | `url(photo.png)` |

`%` is not available for `padding`, `margin`, `gap` and `border-width`.

## Variables

```css
window { --main: #2563eb; }
button { background: var(--main); }
```

A variable applies to the widget and everything inside it.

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
| `accent-color` | Color of check marks and the filled part of `slider` and `progress` |
| `scrollbar-color` | Handle color, then track color |
| `cursor` | `auto` `default` `none` `pointer` `text` `move` `crosshair` `wait` `progress` `not-allowed` `ew-resize` `ns-resize` `nwse-resize` `nesw-resize` |

In a `slider`, `background` is the bar and `color` is the handle. The handle is 8 px larger than `height`.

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
| Rules | `@media`, `@import`, `@keyframes`, nested rules |
| Selectors | `::before`, `::after`, `:nth-child()`, `+`, `~`, `[attribute]` |
| Effects | `transform`, `filter`, inset shadows, `radial-gradient` |
| Text | `font-family`, `font-style`, `text-decoration`, `letter-spacing` |
| Values | `calc()`, `rem`, `vw`, `vh` |

An unsupported item is reported by `styleError()` with its line number.
