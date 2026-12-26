# 스타일

[English](style.md) | 한국어

CSS로 위젯 스타일을 지정하는 방법을 설명하는 레퍼런스입니다. 문법은 CSS를 따르지만, 이 문서에 나열된 선택자, 속성, 값만 지원합니다.

- [스타일 불러오기](#스타일-불러오기)
- [기본 스타일](#기본-스타일)
- [선택자](#선택자)
- [의사 클래스](#의사-클래스)
- [의사 요소](#의사-요소)
- [값](#값)
- [변수](#변수)
- [@import](#import)
- [@media](#media)
- [레이아웃 속성](#레이아웃-속성)
- [박스 속성](#박스-속성)
- [텍스트 속성](#텍스트-속성)
- [전환 효과](#전환-효과)
- [위젯별 레퍼런스](#위젯별-레퍼런스)
- [웹 CSS와 다른 점](#웹-css와-다른-점)
- [지원하지 않는 CSS](#지원하지-않는-css)

## 스타일 불러오기

```cpp
if (!ui.watchStyle("assets/style.css")) {
    std::printf("%s\n", ui.styleError().c_str());
}
```

| 함수 | 설명 |
|---|---|
| `bool setStyle(const std::string& css)` | CSS 문자열을 적용합니다 |
| `bool loadStyle(const std::string& path)` | CSS 파일을 한 번 읽습니다 |
| `bool watchStyle(const std::string& path)` | 파일을 읽고, 그 파일이나 가져온 파일이 저장될 때마다 다시 읽습니다. 파일은 약 500 ms마다 확인합니다. |
| `const std::string& styleError() const` | 마지막 호출에서 발생한 오류를 줄 번호와 함께 한 줄에 하나씩 반환합니다 |

세 불러오기 함수는 CSS에 오류가 있으면 `false`를 반환합니다. 오류가 없는 규칙은 그대로 적용됩니다. 호출할 때마다 이전 스타일을 대체합니다.

`url()`의 상대 경로는 CSS 파일이 있는 폴더, 현재 폴더, 실행 파일이 있는 폴더 순서로 검색합니다.

`ui.inspect(true)`를 호출하면 포인터 아래 위젯에 맞는 규칙을 볼 수 있습니다. [inspector](widgets.ko.md#inspector)를 참고합니다.

## 기본 스타일

라이브러리는 기본 밝은 스타일을 먼저 적용하고, 그 위에 애플리케이션의 규칙을 적용합니다. 따라서 규칙에는 바꿀 속성만 작성하면 됩니다.

애플리케이션의 규칙은 명시도와 관계없이 기본 규칙보다 우선합니다. 예를 들어 `checkbox::box { background: #222; }`는 체크된 상자의 기본 색상도 대체하므로 `checkbox:checked::box` 규칙도 함께 작성해야 합니다. 전체 기본 스타일은 `src/css.cpp`의 문자열 `kBaseSheet`에 있습니다.

| 항목 | 기본값 |
|---|---|
| 배경, 텍스트 | `#ffffff`, `#1f2328` |
| 강조색 | `window`의 `accent-color: #3b6cf6` |
| 테두리 | `#c9ced6`, `#d0d4db`, 구분선 `#e3e6eb` |
| 모서리 | 상자 6 px, 체크박스와 목록 행 4 px, 팝업과 대화 상자 8 px |
| 상태 아이콘 | `icon.info` `#3b6cf6`, `icon.warning` `#d97706`, `icon.error` `#e5484d`, `icon.success` `#16a34a`, `icon.help` `#6b7280` |

`all: unset`은 선택한 위젯이나 의사 요소의 기본 속성을 모두 제거합니다.

```css
button {
    all: unset;
    padding: 6px 12px;
    background: #7c3aed;
    color: white;
    border-radius: 18px;
}
```

기본 어두운 스타일은 제공하지 않습니다. 어두운 스타일은 애플리케이션 CSS로 작성합니다.

기본 스타일은 다음 규칙으로 키보드 포커스를 표시합니다. 포커스 표시를 바꾸거나 숨기려면 이 규칙을 덮어씁니다.

| 위젯 | 기본 포커스 규칙 |
|---|---|
| `button` | `button:focus` 외곽선 |
| `checkbox`, `radio` | `checkbox:focus::box`, `radio:focus::box` 외곽선 |
| `toggle` | `toggle:focus::track` 외곽선 |
| `input`, `textarea`, `spin`, `combo` | 강조색 테두리 |
| `slider` | `slider:focus::thumb` 그림자 |
| `list`, `table`, `tree` | 위젯 둘레의 외곽선 |
| `tabbutton` | 탭 안쪽 외곽선 |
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
| `button` | 위젯 타입 |
| `.card` | `.style("card")`로 지정한 클래스 |
| `#main` | `.id("main")` 또는 `.style("#main")`으로 지정한 id |
| `*` | 모든 위젯 |
| `.card button` | 하위 위젯 |
| `.card > button` | 직계 자식 |
| `button, input` | 선택자 목록 |

명시도와 `!important`는 CSS와 같게 동작합니다.

타입 선택자는 `window` `column` `row` `label` `button` `checkbox` `radio` `radioitem` `toggle` `input` `textarea` `spin` `slider` `progress` `combo` `option` `list` `listitem` `table` `tablehead` `tablecolumn` `tablerow` `tree` `treeitem` `spacer` `image` `scroll` `scrollbar` `hsplit` `vsplit` `splitter` `collapse` `tabs` `tabbar` `tabbutton` `tabpage` `pages` `dialog` `tooltip` `contextmenu` `titlebar` `titlebutton` `menubar` `menu` `item` `separator` `statusbar` `toasts` `toast` `icon`입니다. 위젯별 내용은 [위젯별 레퍼런스](#위젯별-레퍼런스)에 있습니다.

## 의사 클래스

| 의사 클래스 | 적용 조건 |
|---|---|
| `:hover` | 클릭할 수 있는 위젯 위에 포인터가 있을 때 |
| `:active` | 클릭할 수 있는 위젯을 누르고 있을 때 |
| `:focus` | 위젯에 키보드 포커스가 있을 때 |
| `:disabled` | 위젯 또는 상위 위젯이 `.enabled()`로 비활성화되었을 때 |
| `:checked` | 체크박스, 라디오, 토글, 메뉴 체크 항목이 켜져 있을 때, 목록·표·트리의 행이 선택되었을 때, 탭이나 콤보 옵션이 선택되었을 때, 표가 해당 열로 정렬되었을 때, 접기 섹션이 열려 있을 때 |
| `:expanded` | 트리 폴더나 접기 섹션이 열려 있을 때 |
| `:collapsed` | `hsplit` 또는 `vsplit`의 패널이 접혀 있을 때 |
| `:placeholder` | 비어 있는 `input` 또는 `textarea`가 안내 문구를 표시할 때. 안내 문구의 스타일을 지정합니다. |
| `:first-child`, `:last-child`, `:root` | CSS와 같습니다 |

## 의사 요소

의사 요소는 위젯 내부의 일부분을 선택합니다. `width`, `height`, `background`, `border`, `border-radius`, `box-shadow`, `padding`, `margin`, `opacity` 등 위젯과 같은 속성을 사용합니다.

```css
checkbox::box { width: 18px; height: 18px; border-radius: 9px; }
checkbox:checked::box { background: #22c55e; border-color: #22c55e; }
slider:hover::thumb { background: #e8efff; }
dialog::close:hover { background: #fee2e2; }
```

| 형식 | 의미 |
|---|---|
| `type::name` | 위젯의 의사 요소 |
| `type:state::name` | 위젯이 해당 상태일 때의 의사 요소 |
| `type::name:state` | 의사 요소 자체가 해당 상태일 때. 클릭할 수 있는 `::up`, `::down`, `::handle`, `::close`, `::minimize`, `::maximize`만 자체 상태를 가집니다. 다른 의사 요소는 위젯의 상태를 따릅니다. |

표시와 화살표는 `mark-shape`로 그리며, 의사 요소의 `color`로 `padding` 안쪽에 그립니다.

위젯별 의사 요소는 [위젯별 레퍼런스](#위젯별-레퍼런스)에 있습니다.

## 값

| 종류 | 형식 |
|---|---|
| 길이 | `12px` `1.5em` `50%` `0` |
| 색상 | 색상 이름, `#rgb` `#rgba` `#rrggbb` `#rrggbbaa`, `rgb()` `rgba()` `hsl()` `hsla()`, `transparent` |
| 그라데이션 | `linear-gradient(to right, red, blue)` |
| 이미지 | `url(photo.png)` |
| 색상 키워드 | 텍스트 색상을 나타내는 `currentcolor`, `accent-color`를 나타내는 `accentcolor` |

`padding`, `margin`, `gap`, `border-width`에는 `%`를 사용할 수 없습니다.

## 변수

```css
window { --main: #2563eb; }
button { background: var(--main); }
```

변수는 지정한 위젯과 그 하위 위젯에 적용됩니다.

## @import

`@import`는 다른 CSS 파일의 규칙을 그 위치에 삽입합니다.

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

| 항목 | 규칙 |
|---|---|
| 형식 | `@import "file.css";`, `@import 'file.css';`, `@import url(file.css);`. `;`는 필수입니다. |
| 경로 | `@import`가 있는 파일을 기준으로 합니다. 가져온 파일 안의 `url()`은 그 파일을 기준으로 합니다. |
| 순서 | 가져온 규칙은 `@import`의 위치에 들어가므로, 명시도가 같으면 뒤에 오는 규칙이 우선합니다. `@import`는 파일의 어느 위치에나 둘 수 있습니다. |
| 중첩 | 가져온 파일에서 다른 파일을 다시 가져올 수 있습니다 |
| 변수 | 한 파일에서 정의한 변수를 다른 파일에서 사용할 수 있습니다 |
| `watchStyle` | 가져온 파일을 모두 감시하며, 아직 없는 파일도 감시합니다. 그중 하나를 저장하거나 새로 만들면 전체 스타일을 다시 읽습니다. |
| `setStyle` | 상대 경로를 현재 폴더, 실행 파일이 있는 폴더 순서로 검색합니다 |

| 오류 | `styleError()` 메시지 | 결과 |
|---|---|---|
| 파일 없음 | `line 1: cannot open the imported file: dialogs/none.css` | 나머지 스타일은 적용됩니다 |
| 순환 참조 | `b.css line 2: import cycle: assets/a.css -> b.css -> a.css` | 순환을 만드는 `@import`를 건너뜁니다 |
| `;` 누락 | `line 1: missing ';' after @import` | 다음 줄을 `@import`의 일부로 읽습니다 |
| 미디어 또는 레이어 조건 | `line 1: @import conditions are not supported: 'screen'` | 해당 `@import`를 건너뜁니다 |
| 가져온 파일의 오류 | `dialogs/settings.css line 3: unknown property 'colr'` | 줄 번호는 해당 파일 기준이며, 이름은 `@import`에 작성한 경로입니다 |

## @media

```css
window { background: #ffffff; color: #1f2328; }

@media (prefers-color-scheme: dark) {
    window { background: #1e1f22; color: #e6e8ec; }
    button { background: #2b2d31; border-color: #4a4d55; }
}
```

| 항목 | 규칙 |
|---|---|
| 조건 | `(prefers-color-scheme: dark)`와 `(prefers-color-scheme: light)`만 지원합니다 |
| 테마 | 운영체제의 밝은 모드와 어두운 모드를 따릅니다. 실행 중에 바뀌면 바로 적용합니다. 시스템이 모드를 알려 주지 않으면 `light`를 적용합니다. |
| 순서 | `@media` 안의 규칙은 다른 규칙처럼 `@media` 블록의 위치를 따릅니다 |
| 변수 | `@media` 안에서 변수를 다시 정의할 수 있습니다 |
| 기본값 | [기본 스타일](#기본-스타일)은 밝은 화면 그대로입니다. 어두운 색은 프로그램의 CSS에서만 지정합니다. |

| 오류 | `styleError()` 메시지 | 결과 |
|---|---|---|
| 다른 조건 | `line 1: @media supports only (prefers-color-scheme: dark) and (prefers-color-scheme: light)` | 블록을 건너뜁니다 |
| 중첩된 `@media` | `line 2: @media cannot be nested` | 안쪽 블록을 건너뜁니다 |
| 블록 안의 오류 | `line 3: unknown property 'colr'` | 줄 번호는 파일 기준입니다 |

## 레이아웃 속성

| 속성 | 값 |
|---|---|
| `width` `height` `min-width` `min-height` | 길이, `auto` |
| `max-width` `max-height` | 길이, `none` |
| `margin`과 각 방향 | 길이, `auto` |
| `padding`과 각 방향 | 길이 |
| `gap` `row-gap` `column-gap` | 길이 |
| `flex` `flex-grow` `flex-shrink` `flex-basis` | CSS와 같음 |
| `flex-direction` | `row` `column` `row-reverse` `column-reverse` |
| `flex-wrap` | `nowrap` `wrap` |
| `justify-content` | `start` `center` `end` `space-between` `space-around` `space-evenly` |
| `align-items` `align-self` | `start` `center` `end` `stretch` |
| `position` | `static` `absolute` |
| `top` `right` `bottom` `left` `inset` | 길이, `auto` |
| `display` | `flex` `none` |

`flex-start`, `flex-end`는 `start`, `end`와 같게 처리합니다.

## 박스 속성

| 속성 | 값 |
|---|---|
| `background` | 색상, 그라데이션, 또는 위치·크기·반복을 지정한 이미지 |
| `background-color` `background-image` | 색상, 그라데이션 또는 이미지 |
| `background-size` `background-repeat` | CSS와 같음 |
| `background-position` | 값 한 개 또는 두 개. 예: `center top`, `10px 50%` |
| `border`와 각 방향 | 두께, `solid`, 색상 |
| `border-width` `border-color`와 각 방향 | 길이, 색상 |
| `border-style` | `solid` `none` |
| `border-radius`와 각 모서리 | 길이 |
| `box-shadow` | 색상을 지정한 바깥 그림자 최대 4개 |
| `opacity` | `0`~`1` 또는 `%` |
| `object-fit` | `fill` `cover` `contain` `none` `scale-down` |
| `object-position` | `background-position`과 같은 형식 |
| `accent-color` | `accentcolor`가 나타내는 색상 |
| `scrollbar-color` | 손잡이 색상, 트랙 색상 순서. `scrollbar`나 `scrollbar::thumb`를 지정한 규칙이 없을 때 사용합니다. |
| `outline` `outline-width` `outline-color` `outline-style` `outline-offset` | 테두리 바깥의 선. 스타일은 `solid` 또는 `none`이며, 간격은 음수도 가능합니다. |
| `mark-shape` | `none` `check` `dash` `dot` `cross` `triangle` `chevron-up` `chevron-down` `chevron-left` `chevron-right` |
| `stroke-width` | `mark-shape`와 SVG 아이콘의 선 두께 |
| `icon-size` | `icon`의 너비와 높이. 예: `24px`, `1.5em`. 기본값은 글꼴 크기입니다. |
| `show-delay` | `tooltip`이 나타나기까지의 지연 시간. 예: `500ms` |
| `all` | `unset`, `initial`, `revert`. 기본 스타일을 포함해 앞서 지정한 속성을 모두 제거합니다. |
| `cursor` | `auto` `default` `none` `pointer` `text` `move` `crosshair` `wait` `progress` `not-allowed` `ew-resize` `ns-resize` `nwse-resize` `nesw-resize` |

## 텍스트 속성

| 속성 | 값 |
|---|---|
| `color` | 색상 |
| `font-size` | 길이 |
| `font-weight` | `normal` `bold`, 또는 `1`~`1000`. 600 이상은 굵게 표시합니다. |
| `line-height` | 숫자, 길이, `normal`. `label`에 적용됩니다. |
| `text-align` | `left` `center` `right` |
| `white-space` | `normal` `nowrap` |
| `text-overflow` | `clip` `ellipsis`. `nowrap`과 함께 사용합니다. |

`text-overflow`를 제외한 텍스트 속성은 하위 위젯에 상속됩니다. `accent-color`와 `scrollbar-color`도 상속됩니다.

## 전환 효과

```css
button { background: #2563eb; transition: background 0.2s ease; }
button:hover { background: #1d4ed8; }
```

| 항목 | 값 |
|---|---|
| 속성 | `all`, `opacity`, `box-shadow`, `flex-grow`, 또는 색상이나 길이를 값으로 받는 속성 |
| 지속 시간 | `0.2s` `200ms`. 뒤에 지연 시간을 추가할 수 있습니다. |
| 타이밍 함수 | `ease` `linear` `ease-in` `ease-out` `ease-in-out` `cubic-bezier()` |

## 위젯별 레퍼런스

위젯별 선택자, 의사 클래스, 의사 요소입니다. 함수는 [위젯](widgets.ko.md) 문서에서 설명합니다.

### window

| 선택자 | 대상 |
|---|---|
| `window` | 창의 내용 영역. 여기에 지정한 변수, `accent-color`, 텍스트 속성은 모든 위젯에 적용됩니다. |

Windows에서는 창의 모서리와 그림자를 `window`에 지정합니다.

| 규칙 | 결과 |
|---|---|
| `border-radius` 미지정 | 둥근 모서리 |
| `border-radius: 0` | 각진 모서리 |
| `border-radius: 4px` 이하 | 약간 둥근 모서리 |
| `border-radius`가 `4px` 초과 | 둥근 모서리 |
| `box-shadow` 미지정 | 그림자 |
| `box-shadow: none` | 그림자 없음 |

모서리와 그림자는 시스템이 그리므로 다른 반지름 값과 그림자 색상은 반영되지 않습니다. 둥근 모서리는 Windows 11이 필요합니다. Linux와 macOS에서는 이 규칙을 무시합니다.

### label

| 선택자 | 대상 |
|---|---|
| `label` | 텍스트. `line-height`, `white-space`, `text-overflow`가 적용됩니다. |

### button

| 선택자 | 대상 |
|---|---|
| `button` | 버튼. `:hover` `:active` `:focus` `:disabled` |
| `button icon` | 버튼의 아이콘 |

`gap`은 아이콘과 텍스트 사이의 간격이며 기본값은 6 px입니다.

### checkbox

| 선택자 | 대상 |
|---|---|
| `checkbox` | 행 전체. 바인딩된 변수가 `true`이면 `:checked` |
| `checkbox::box` | 사각형 |
| `checkbox::mark` | `mark-shape`로 그리는 체크 표시 |
| `checkbox::label` | 텍스트 |

### radio

| 선택자 | 대상 |
|---|---|
| `radio` | 행 전체. 선택되면 `:checked` |
| `radio::box` | 원 |
| `radio::dot` | 가운데 점 |
| `radio::label` | 텍스트 |
| `radioitem` | `radio(int&, value, widget)`의 항목 전체. `:hover` `:checked` `:focus` `:disabled` |

`radio` 선택자도 `radioitem`에 적용됩니다. 선택된 항목 안의 위젯은 하위 선택자로 꾸밉니다.

```css
radioitem:checked {
    background: #333333;
}

radioitem:checked .status {
    color: #f59e0b;
}
```

### toggle

| 선택자 | 대상 |
|---|---|
| `toggle` | 행 전체. 켜져 있으면 `:checked` |
| `toggle::track` | 배경 막대 |
| `toggle::thumb` | 원. 꺼져 있으면 왼쪽, 켜져 있으면 오른쪽에 있습니다. |
| `toggle::label` | 텍스트 |

### input and textarea

| 선택자 | 대상 |
|---|---|
| `input`, `textarea` | 입력 상자 |
| `input:placeholder`, `textarea:placeholder` | 안내 문구 |
| `input::caret`, `textarea::caret` | 텍스트 커서. `width`와 `background`가 적용됩니다. |
| `input::selection`, `textarea::selection` | 선택한 텍스트. `background`와 `color`가 적용됩니다. |
| `textarea > scrollbar` | `textarea`의 스크롤 막대 |

### spin

| 선택자 | 대상 |
|---|---|
| `spin` | 입력 상자 |
| `spin::up`, `spin::down` | 증감 버튼. `:hover` `:active`. 화살표는 `padding` 안쪽에 `mark-shape`로 그립니다. |
| `spin::caret`, `spin::selection` | `input`과 같습니다 |

### slider and progress

| 선택자 | 대상 |
|---|---|
| `slider` | 위젯 전체. `height`는 막대가 아니라 위젯 전체의 높이입니다. |
| `slider::track` | 막대 |
| `slider::fill` | 막대에서 채워진 부분 |
| `slider::thumb` | 손잡이 |
| `progress` | 위젯 전체 |
| `progress::track`, `progress::fill` | 막대와 채워진 부분 |

### combo

| 선택자 | 대상 |
|---|---|
| `combo` | 닫힌 상자 |
| `combo::arrow` | 오른쪽 화살표 |
| `combo::popup` | 열린 목록 |
| `option` | 열린 목록의 옵션. `:hover`, 선택된 옵션은 `:checked` |
| `option::mark` | 선택된 옵션의 체크 표시 |

### list

| 선택자 | 대상 |
|---|---|
| `list` | 목록 상자. `height`가 표시할 행 수보다 우선합니다. |
| `listitem` | 행. `:hover` `:checked` `:disabled` |
| `list > scrollbar`, `scrollbar::thumb` | 스크롤 막대 |

### table

| 선택자 | 대상 |
|---|---|
| `table` | 표 상자 |
| `tablehead` | 머리글 행 |
| `tablecolumn` | 머리글 셀. 표가 해당 열로 정렬되면 `:checked` |
| `tablecolumn::arrow` | 정렬 화살표. `mark-shape`를 지정하지 않으면 오름차순은 위쪽, 내림차순은 아래쪽입니다. |
| `tablecolumn::handle` | 열 너비를 조절하는 머리글 셀 사이의 선 |
| `tablerow` | 행. `:hover` `:checked` `:disabled`. 셀은 `tablecolumn`의 가로 `padding`을 사용합니다. |

### tree

| 선택자 | 대상 |
|---|---|
| `tree` | 트리 상자 |
| `treeitem` | 행. `:hover` `:checked` `:disabled`, 열린 폴더는 `:expanded` |
| `treeitem::indent` | 한 단계의 들여쓰기 너비 |
| `treeitem::arrow` | 폴더 화살표. `mark-shape`를 지정하지 않으면 닫힌 폴더는 오른쪽, 열린 폴더는 아래쪽입니다. |

### scroll

| 선택자 | 대상 |
|---|---|
| `scroll` | 스크롤 영역 |
| `scroll > scrollbar` | 스크롤 막대 |
| `scrollbar::thumb` | 모든 스크롤 막대의 손잡이 |

`scrollbar`나 `scrollbar::thumb`를 지정한 규칙이 없으면 `scrollbar-color`로 손잡이와 트랙 색상을 지정합니다.

### spacer

| 선택자 | 대상 |
|---|---|
| `spacer` | 빈 위젯. 기본 스타일은 `flex: 1`입니다. `flex: 0`과 함께 `width`나 `height`를 지정하면 고정 크기가 됩니다. |

### hsplit and vsplit

| 선택자 | 대상 |
|---|---|
| `hsplit`, `vsplit`, `splitter` | 분할 위젯. `splitter`는 두 위젯 모두에 일치합니다. 패널이 접히면 `:collapsed` |
| `splitter::handle` | 분할선. `:hover` `:active`. `hsplit`은 `width`, `vsplit`은 `height`로 두께를 지정합니다. |
| `vsplit:collapsed::handle` | 패널이 접혔을 때의 분할선 |

분할 위젯은 `column` 안에서 전체 너비를 차지합니다. `flex: 1`을 지정하면 남은 높이도 차지하고, `width`와 `height`를 지정하면 크기가 고정됩니다. `.minSize()`를 호출하지 않으면 각 패널의 `min-width`(`hsplit`) 또는 `min-height`(`vsplit`)를 최소 크기로 사용합니다.

### collapse

| 선택자 | 대상 |
|---|---|
| `collapse` | 섹션 전체. 열려 있으면 `:checked`와 `:expanded` |
| `collapse::header` | 제목 행. `:focus` 외곽선이 이 영역에 표시됩니다. |
| `collapse::arrow` | `mark-shape`로 그리는 화살표 |
| `collapse::body` | 내용을 감싸는 영역 |

### tabs

| 선택자 | 대상 |
|---|---|
| `tabs` | 위젯 전체. `tabbar()`도 `tabpage` 없이 `tabbar`만 있는 `tabs`를 만듭니다. |
| `tabbar` | 탭 버튼이 놓이는 행. 들어가지 않는 탭은 잘리고 가로로 스크롤됩니다. |
| `tabbutton` | 탭 버튼. `:hover` `:checked` `:focus` `:disabled` |
| `tabbutton::close` | 닫을 수 있는 탭의 닫기 버튼. `mark-shape`, `:hover` `:active` |
| `tabbutton::dirty` | `.dirty()` 변수가 `true`인 탭의 점 |
| `tabpage` | 선택된 페이지 영역 |

### pages

| 선택자 | 대상 |
|---|---|
| `pages` | 위젯 전체. 각 페이지는 전달하거나 `make`가 반환한 위젯 그대로이며 `tabpage`로 감싸지 않습니다. |

### dialog

| 선택자 | 대상 |
|---|---|
| `dialog` | 대화 상자. `width`와 `height`를 지정하지 않으면 내용에 맞춰집니다. |
| `dialog::backdrop` | 대화 상자 뒤의 어두운 레이어. 제목 표시줄 아래 영역을 모두 덮습니다. |
| `dialog::title` | 제목 텍스트 |
| `dialog::close` | 닫기 버튼. `mark-shape`, `:hover` `:active` `:focus`. `display: none`으로 숨길 수 있습니다. |
| `dialog::body` | 내용을 감싸는 영역 |
| `dialog.ask` | [`ui.ask`](widgets.ko.md#ask)의 상자 |
| `dialog.ask .message` | 상자의 텍스트 |
| `dialog.ask .buttons` | 버튼 줄. 오른쪽으로 정렬됩니다. |
| `dialog.ask button.default` | 첫 번째 버튼. 강조 색으로 그립니다. |

### tooltip

| 선택자 | 대상 |
|---|---|
| `tooltip` | 툴팁 상자. `show-delay`로 지연 시간을 지정하며 기본값은 500 ms입니다. `max-width`보다 긴 줄은 줄 바꿈됩니다. |
| `.name tooltip` | 클래스 `name`을 가진 위젯의 툴팁 상자 |

툴팁은 선택자 경로에 포함되지 않으므로, 툴팁을 붙인 버튼에도 `row > button`이 일치합니다.

### contextmenu

| 선택자 | 대상 |
|---|---|
| `contextmenu` | 위젯을 감싸는 래퍼 |
| `menu::popup`, `item`, `item::shortcut`, `item::arrow`, `separator` | [메뉴 표시줄](#menu-bar)과 같은 메뉴 요소 |
| `.name menu::popup` | 클래스 `name`을 가진 `contextmenu`의 메뉴 |

래퍼는 선택자 경로에 포함되지 않으므로, 감싼 버튼에도 `.box > button`이 일치합니다.

### icon

| 선택자 | 대상 |
|---|---|
| `icon` | 모든 아이콘. 아이콘이 속한 위젯이 비활성화되면 `:disabled` |
| `icon.save` | 이름으로 지정한 기본 아이콘 |
| `button icon`, `.danger icon` | 다른 위젯 안의 아이콘 |

| 속성 | 효과 |
|---|---|
| `icon-size` | 너비와 높이. 기본값은 글꼴 크기입니다. |
| `color` | SVG 아이콘의 색상. SVG 파일에 지정된 색상은 사용하지 않습니다. PNG와 JPEG는 원래 색상을 유지합니다. |
| `stroke-width` | 모든 도형의 선 두께(그려지는 크기 기준 px). 지정하지 않으면 파일의 선 두께를 아이콘 크기에 맞게 조정합니다. |

상태 아이콘의 색상은 기본 스타일이 지정합니다. 애플리케이션 규칙에서 상태 아이콘을 포함한 위젯에 `color`를 지정하면 아이콘도 그 색상을 사용합니다. 단, 다른 애플리케이션 규칙에서 아이콘의 색상을 직접 지정한 경우에는 그 규칙을 따릅니다.

### image

| 선택자 | 대상 |
|---|---|
| `image` | 이미지. `width`, `height`, `object-fit`, `object-position`이 적용됩니다. `width`와 `height`를 지정하지 않으면 이미지 원래 크기를 사용합니다. |

### title bar

| 선택자 | 대상 |
|---|---|
| `titlebar` | 위젯으로 만든 제목 표시줄 |
| `titlebutton` | 창 버튼 |
| `titlebar::minimize`, `titlebar::maximize`, `titlebar::close` | 각 창 버튼. `:hover` `:active` |

### menu bar

| 선택자 | 대상 |
|---|---|
| `menubar` | 메뉴 표시줄. `gap`으로 위젯 사이 간격을 지정합니다. |
| `menu` | 메뉴 제목 |
| `menu::popup` | 열린 메뉴 |
| `item` | 메뉴 항목. `:hover` `:checked` `:disabled` |
| `item::shortcut` | 단축키 텍스트 |
| `item::arrow` | 하위 메뉴 화살표 |
| `item::mark` | `check` 항목의 체크 표시 |
| `separator` | 구분선 |

### status bar

| 선택자 | 대상 |
|---|---|
| `statusbar` | 상태 표시줄 |

### toast

| 선택자 | 대상 |
|---|---|
| `toasts` | 토스트 알림을 담는 영역. `padding`과 `gap`이 적용됩니다. |
| `toast` | 토스트 알림 하나. `:hover`. `max-width`보다 긴 줄은 줄 바꿈됩니다. |

## 웹 CSS와 다른 점

| 항목 | 이 라이브러리의 동작 |
|---|---|
| `flex: 1`과 긴 단어 | 항목의 비율을 유지하고 단어를 나눕니다 |
| 텍스트 줄 바꿈 | `label`만 줄 바꿈됩니다 |
| 글꼴 굵기 | 보통과 굵게만 지원합니다 |

## 지원하지 않는 CSS

| 종류 | 항목 |
|---|---|
| 레이아웃 | `grid`, `float`, `position: relative`, `position: fixed` |
| 규칙 | `prefers-color-scheme` 이외 조건의 `@media`, `@keyframes`, 미디어나 레이어 조건이 있는 `@import`, `@media` 이외의 중첩 규칙 |
| 선택자 | `::before`, `::after`, [위젯별 레퍼런스](#위젯별-레퍼런스)에 없는 의사 요소, `:nth-child()`, `+`, `~`, `[attribute]` |
| 효과 | `transform`, `filter`, 안쪽 그림자, `radial-gradient`, `solid` 이외의 `border-style` |
| 텍스트 | `font-family`, `font-style`, `text-decoration`, `letter-spacing` |
| 값 | `calc()`, `rem`, `vw`, `vh` |

지원하지 않는 항목은 `styleError()`가 줄 번호와 함께 보고합니다.
