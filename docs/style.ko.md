# 스타일

[English](style.md) | 한국어

스타일은 이 라이브러리의 위젯에 CSS 문법을 사용합니다. 웹 페이지가 아닙니다.

- [선택자](#선택자)
- [값](#값)
- [변수](#변수)
- [배치 속성](#배치-속성)
- [모양 속성](#모양-속성)
- [글자 속성](#글자-속성)
- [전환 효과](#전환-효과)
- [웹과 다른 점](#웹과-다른-점)
- [지원하지 않는 CSS](#지원하지-않는-css)

## 선택자

```cpp
style("card #main", column(label("Title"), button("OK", [] {})))
```

```css
button { background: #2563eb; }
.card { padding: 16px; }
#main > label { font-weight: bold; }
.card button:hover { background: #1d4ed8; }
```

| 선택자 | 대상 |
|---|---|
| `button` | 위젯 종류 |
| `.card` | `style("card", ...)`로 지정한 이름 |
| `#main` | `style("#main", ...)`로 지정한 이름 |
| `*` | 모든 위젯 |
| `.card button` | 다른 위젯 안에 있는 위젯 |
| `.card > button` | 바로 아래 위젯 |
| `button, input` | 여러 선택자 |

| 구분 | 이름 |
|---|---|
| 종류 | `window` `column` `row` `label` `button` `checkbox` `input` `slider` `progress` `image` `scroll` `titlebar` `titlebutton` `menubar` `menu` `item` |
| 상태 | `:hover` `:active` `:focus` `:disabled` `:checked` `:first-child` `:last-child` `:root` |

CSS와 같이 더 구체적인 선택자와 `!important`가 우선합니다.

`:hover`와 `:active`는 누를 수 있는 위젯에 적용됩니다.

## 값

| 구분 | 형식 |
|---|---|
| 길이 | `12px` `1.5em` `50%` `0` |
| 색 | CSS 색 이름, `#rgb` `#rgba` `#rrggbb` `#rrggbbaa`, `rgb()` `rgba()` `hsl()` `hsla()`, `transparent` |
| 그라데이션 | `linear-gradient(to right, red, blue)` |
| 이미지 | `url(photo.png)` |

`padding`, `margin`, `gap`, `border-width`에는 `%`를 사용할 수 없습니다.

## 변수

```css
window { --main: #2563eb; }
button { background: var(--main); }
```

변수는 해당 위젯과 그 안의 모든 위젯에 적용됩니다.

## 배치 속성

| 속성 | 값 |
|---|---|
| `width` `height` `min-width` `min-height` | 길이, `auto` |
| `max-width` `max-height` | 길이, `none` |
| `margin`과 방향별 속성 | 길이, `auto` |
| `padding`과 방향별 속성 | 길이 |
| `gap` `row-gap` `column-gap` | 길이 |
| `flex` `flex-grow` `flex-shrink` `flex-basis` | CSS와 같음 |
| `flex-direction` | `row` `column` `row-reverse` `column-reverse` |
| `flex-wrap` | `nowrap` `wrap` |
| `justify-content` | `start` `center` `end` `space-between` `space-around` `space-evenly` |
| `align-items` `align-self` | `start` `center` `end` `stretch` |
| `position` | `static` `absolute` |
| `top` `right` `bottom` `left` `inset` | 길이, `auto` |
| `display` | `flex` `none` |

`start`와 `end` 대신 `flex-start`와 `flex-end`도 사용할 수 있습니다.

## 모양 속성

| 속성 | 값 |
|---|---|
| `background` | 색, 그라데이션, 또는 위치와 크기와 반복을 지정한 이미지 |
| `background-color` `background-image` | 색 / 그라데이션 또는 이미지 |
| `background-size` `background-repeat` | CSS와 같음 |
| `background-position` | `center top`, `10px 50%`처럼 값 한 개 또는 두 개 |
| `border`와 방향별 속성 | 두께, `solid`, 색 |
| `border-width` `border-color`와 방향별 속성 | 길이 / 색 |
| `border-style` | `solid` `none` |
| `border-radius`와 모서리별 속성 | 길이 |
| `box-shadow` | 색을 지정한 바깥 그림자 4개까지 |
| `opacity` | `0`부터 `1`, 또는 `%` |
| `object-fit` | `fill` `cover` `contain` `none` `scale-down` |
| `object-position` | `background-position`과 같음 |
| `accent-color` | 체크 표시, `slider`와 `progress`의 채워진 부분의 색 |
| `scrollbar-color` | 손잡이 색, 바탕 색 순서 |
| `cursor` | `auto` `default` `none` `pointer` `text` `move` `crosshair` `wait` `progress` `not-allowed` `ew-resize` `ns-resize` `nwse-resize` `nesw-resize` |

`slider`에서 `background`는 막대, `color`는 손잡이의 색입니다. 손잡이는 `height`보다 8px 큽니다.

## 글자 속성

| 속성 | 값 |
|---|---|
| `color` | 색 |
| `font-size` | 길이 |
| `font-weight` | `normal` `bold`, 또는 `1`부터 `1000`. 600 이상은 굵은 글씨 |
| `line-height` | 숫자, 길이, `normal`. `label`에 적용 |
| `text-align` | `left` `center` `right` |
| `white-space` | `normal` `nowrap` |
| `text-overflow` | `clip` `ellipsis`. `nowrap`과 함께 사용 |

`text-overflow`를 제외한 속성은 안에 있는 위젯에도 적용됩니다.
`accent-color`와 `scrollbar-color`도 같습니다.

## 전환 효과

```css
button { background: #2563eb; transition: background 0.2s ease; }
button:hover { background: #1d4ed8; }
```

| 부분 | 값 |
|---|---|
| 속성 | `all`, `opacity`, `box-shadow`, `flex-grow`, 또는 색이나 길이 속성 |
| 시간 | `0.2s` `200ms`. 뒤에 지연 시간을 추가할 수 있음 |
| 곡선 | `ease` `linear` `ease-in` `ease-out` `ease-in-out` `cubic-bezier()` |

전환 효과가 진행되는 동안에만 창을 연속해서 다시 그립니다.

## 웹과 다른 점

| 분야 | 이 라이브러리 |
|---|---|
| `flex: 1`과 긴 단어 | 칸의 비율을 유지하고 단어를 칸 안에서 나눔 |
| 줄바꿈 | `label`만 줄이 바뀜 |
| 글자 두께 | 보통과 굵게만 있음 |

## 지원하지 않는 CSS

| 구분 | 항목 |
|---|---|
| 배치 | `grid`, `float`, `position: relative`, `position: fixed` |
| 규칙 | `@media`, `@import`, `@keyframes`, 중첩 규칙 |
| 선택자 | `::before`, `::after`, `:nth-child()`, `+`, `~`, `[attribute]` |
| 효과 | `transform`, `filter`, 안쪽 그림자, `radial-gradient` |
| 글자 | `font-family`, `font-style`, `text-decoration`, `letter-spacing` |
| 값 | `calc()`, `rem`, `vw`, `vh` |

지원하지 않는 항목은 `styleError()`가 줄 번호와 함께 알립니다.
