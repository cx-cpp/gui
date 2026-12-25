# 스타일

[English](style.md) | 한국어

스타일은 이 라이브러리의 위젯에 CSS 문법을 사용합니다. 웹 페이지가 아닙니다.

- [기본 스타일](#기본-스타일)
- [선택자](#선택자)
- [부분](#부분)
- [값](#값)
- [변수](#변수)
- [파일 나누기](#파일-나누기)
- [배치 속성](#배치-속성)
- [모양 속성](#모양-속성)
- [글자 속성](#글자-속성)
- [전환 효과](#전환-효과)
- [웹과 다른 점](#웹과-다른-점)
- [지원하지 않는 CSS](#지원하지-않는-css)

## 기본 스타일

모든 위젯은 라이브러리에 들어 있는 스타일로 이미 밝은 모양을 가지고 있습니다. 직접 쓴 CSS는 그 위에 적용되므로, 규칙에는 바꿀 속성만 쓰면 됩니다.

직접 쓴 규칙은 구체성과 관계없이 항상 기본 규칙보다 우선합니다. 예를 들어 `checkbox::box { background: #222; }`는 체크된 상자의 기본 색도 바꾸므로, 이 속성을 바꿀 때는 `checkbox:checked::box`도 함께 씁니다. 기본 스타일 전체는 `src/css.cpp`의 `kBaseSheet` 문자열에 있습니다.

| 항목 | 기본값 |
|---|---|
| 배경, 글자 | `#ffffff`, `#1f2328` |
| 강조색 | `window`의 `accent-color: #3b6cf6` |
| 테두리 | `#c9ced6`, `#d0d4db`, 얇은 선 `#e3e6eb` |
| 모서리 | 상자 6 px, 체크박스와 목록 줄 4 px, 팝업과 대화상자 8 px |
| 상태 아이콘 | `icon.info` `#3b6cf6`, `icon.warning` `#d97706`, `icon.error` `#e5484d`, `icon.success` `#16a34a`, `icon.help` `#6b7280` |

위젯이나 부분을 처음부터 그리려면 `all: unset`으로 그 기본 규칙을 지웁니다.

```css
button {
    all: unset;
    padding: 6px 12px;
    background: #7c3aed;
    color: white;
    border-radius: 18px;
}
```

어두운 모양은 직접 쓴 CSS로 만듭니다. 기본 어두운 스타일은 없습니다.

기본 스타일은 키보드 포커스를 아래 규칙으로 표시합니다. 포커스 표시를 바꾸거나 없애려면 이 규칙을 덮어씁니다.

| 위젯 | 기본 포커스 규칙 |
|---|---|
| `button` | `button:focus` 외곽선 |
| `checkbox`, `radio` | `checkbox:focus::box`, `radio:focus::box` 외곽선 |
| `toggle` | `toggle:focus::track` 외곽선 |
| `input`, `textarea`, `spin`, `combo` | 강조색 테두리 |
| `slider` | `slider:focus::thumb` 그림자 |
| `list`, `table`, `tree` | 위젯 둘레의 외곽선 |
| `tabbutton` | 탭 안쪽의 외곽선 |
| `collapse` | `collapse:focus::header` 외곽선 |
| `hsplit`, `vsplit` | 강조색 `splitter:focus::handle` |
| `dialog`의 닫기 버튼 | `dialog::close:focus` 외곽선 |

## 선택자

```cpp
ui.add(column(label("Title"), button("OK", [] {})).style("card #main"));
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
| 종류 | `window` `column` `row` `label` `button` `checkbox` `radio` `toggle` `input` `textarea` `spin` `slider` `progress` `combo` `option` `list` `listitem` `table` `tablehead` `tablecolumn` `tablerow` `tree` `treeitem` `image` `scroll` `scrollbar` `hsplit` `vsplit` `splitter` `collapse` `tabs` `tabbar` `tabbutton` `tabpage` `dialog` `tooltip` `contextmenu` `titlebar` `titlebutton` `menubar` `menu` `item` `separator` `statusbar` `toasts` `toast` `icon` |
| 상태 | `:hover` `:active` `:focus` `:disabled` `:checked` `:expanded` `:collapsed` `:placeholder` `:first-child` `:last-child` `:root` |

CSS와 같이 더 구체적인 선택자와 `!important`가 우선합니다.

`:hover`와 `:active`는 누를 수 있는 위젯에 적용됩니다.

| 상태 | 켜지는 때 |
|---|---|
| `:checked` | 체크박스, 라디오, 토글, 메뉴 체크가 켜짐, 목록·표·트리 줄이 선택됨, 탭이나 콤보 항목이 선택됨, 표가 그 열로 정렬됨, collapse가 열림 |
| `:expanded` | 트리 폴더나 collapse가 열림 |
| `:collapsed` | `hsplit`이나 `vsplit`의 칸 하나가 접혀 있음 |
| `:placeholder` | 빈 `input`이나 `textarea`에 안내 글자가 보임. 안내 글자를 꾸밈 |

`hsplit`과 `vsplit`은 `splitter`에도 해당합니다. 툴팁과 우클릭 메뉴의 위젯 부분은 선택자에 나타나지 않으므로, 감싼 버튼에도 `row > button`이 그대로 적용됩니다.

## 부분

부분은 위젯 안의 조각이며 `::` 뒤에 씁니다. 부분에는 `width`, `height`, `background`, `border`, `border-radius`, `box-shadow`, `padding`, `margin`, `opacity` 같은 위젯과 같은 속성을 사용합니다.

```css
checkbox::box { width: 18px; height: 18px; border-radius: 9px; }
checkbox:checked::box { background: #22c55e; border-color: #22c55e; }
slider:hover::thumb { background: #e8efff; }
dialog::close:hover { background: #fee2e2; }
```

| 형식 | 뜻 |
|---|---|
| `type::part` | 위젯의 부분 |
| `type:state::part` | 위젯이 그 상태일 때의 부분 |
| `type::part:state` | 부분이 그 상태일 때의 부분. `::up` `::down` `::handle` `::close` `::minimize` `::maximize`는 누를 수 있어서 자기 상태를 가짐. 다른 부분은 위젯의 상태를 따름 |

| 위젯 | 부분 |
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

표시와 화살표는 `mark-shape`로, 부분의 `color`로, 부분의 `padding` 안쪽에 그립니다. `check`, `dash`, `cross`와 chevron은 기본 아이콘 `check`, `minus`, `close`, `chevron-*`의 선을 부분 크기에 맞게 늘려서 씁니다.

`listitem`, `tabbutton`, `tablerow`, `toast` 같은 다른 위젯은 일반 위젯이며 종류 이름으로 꾸밉니다. `button`, `item`, `tab`, `toggle`, `collapse`에 넣은 아이콘은 그 안의 `icon` 위젯이므로, 부분이 아니라 `button icon`으로 선택합니다.

## 값

| 구분 | 형식 |
|---|---|
| 길이 | `12px` `1.5em` `50%` `0` |
| 색 | CSS 색 이름, `#rgb` `#rgba` `#rrggbb` `#rrggbbaa`, `rgb()` `rgba()` `hsl()` `hsla()`, `transparent` |
| 그라데이션 | `linear-gradient(to right, red, blue)` |
| 이미지 | `url(photo.png)` |
| 색 키워드 | `currentcolor`는 글자 색, `accentcolor`는 `accent-color` |

`padding`, `margin`, `gap`, `border-width`에는 `%`를 사용할 수 없습니다.

## 변수

```css
window { --main: #2563eb; }
button { background: var(--main); }
```

변수는 해당 위젯과 그 안의 모든 위젯에 적용됩니다.

## 파일 나누기

`@import`는 그 자리에서 다른 CSS 파일을 읽습니다.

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

| 규칙 | 내용 |
|---|---|
| 쓰는 법 | `@import "file.css";`, `@import 'file.css';`, `@import url(file.css);`. `;`가 꼭 있어야 함 |
| 경로 | `@import`를 쓴 파일 기준. 읽어 온 파일 안의 `url()`도 그 파일 기준 |
| 순서 | 읽어 온 파일의 규칙이 `@import` 자리에 들어간 것처럼 적용되어, 같은 무게면 뒤에 있는 규칙이 이김. `@import`는 파일 맨 위가 아니어도 됨 |
| 안쪽 import | 됨 |
| 변수 | 한 파일에서 만든 변수를 다른 파일에서 쓸 수 있음 |
| `watchStyle` | 읽어 온 파일도 전부 지켜봄. 그중 하나만 저장해도 스타일 전체를 다시 읽음. 없는 파일도 지켜봐서, 그 파일을 만들면 다시 읽음 |
| `setStyle(css)` | 그 안의 `@import`는 현재 폴더, 그다음 프로그램 폴더 기준 |

| 문제 | `styleError()` 메시지 | 결과 |
|---|---|---|
| 파일이 없음 | `line 1: cannot open the imported file: dialogs/none.css` | 나머지 스타일은 적용됨 |
| 서로 import함 | `b.css line 2: import cycle: assets/a.css -> b.css -> a.css` | 고리를 닫는 `@import`는 건너뜀 |
| `;`가 없음 | `line 1: missing ';' after @import` | 그 줄은 import로, 다음 줄은 규칙으로 읽음 |
| 경로 뒤 media·layer | `line 1: @import conditions are not supported: 'screen'` | 그 `@import`는 건너뜀 |
| 읽어 온 파일 안 오류 | `dialogs/settings.css line 3: unknown property 'colr'` | 줄 번호는 그 파일 기준. 이름은 `@import`에 쓴 경로 |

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
| `accent-color` | 기본 스타일에서 `accentcolor`로 쓰는 강조색 |
| `scrollbar-color` | 손잡이 색, 바탕 색 순서. `scrollbar`나 `scrollbar::thumb` 규칙이 없을 때 사용 |
| `outline`과 `outline-width` `outline-color` `outline-style` `outline-offset` | 테두리 바깥의 선. 모양은 `solid` 또는 `none`. 간격은 음수도 됨 |
| `mark-shape` | `none` `check` `dash` `dot` `cross` `triangle` `chevron-up` `chevron-down` `chevron-left` `chevron-right` |
| `stroke-width` | `mark-shape`와 SVG 아이콘 선의 두께 |
| `icon-size` | `icon`의 너비와 높이. 예: `24px`, `1.5em`. 기본은 글자 크기 |
| `show-delay` | `tooltip`이 뜨기까지의 시간. 예: `500ms` |
| `all` | `unset`, `initial`, `revert`는 앞에서 정한 모든 속성을 지움. 기본 스타일도 포함 |
| `cursor` | `auto` `default` `none` `pointer` `text` `move` `crosshair` `wait` `progress` `not-allowed` `ew-resize` `ns-resize` `nwse-resize` `nesw-resize` |

`slider`의 막대, 채워진 부분, 손잡이는 부분입니다. [부분](#부분)을 보세요.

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
| 규칙 | `@media`, `@keyframes`, media·layer 조건이 붙은 `@import`, 중첩 규칙 |
| 선택자 | `::before`, `::after`, [부분](#부분)에 없는 부분, `:nth-child()`, `+`, `~`, `[attribute]` |
| 효과 | `transform`, `filter`, 안쪽 그림자, `radial-gradient`, `solid`가 아닌 `border-style` |
| 글자 | `font-family`, `font-style`, `text-decoration`, `letter-spacing` |
| 값 | `calc()`, `rem`, `vw`, `vh` |

지원하지 않는 항목은 `styleError()`가 줄 번호와 함께 알립니다.
