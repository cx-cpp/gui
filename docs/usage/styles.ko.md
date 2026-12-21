[English](styles.md) | [한국어](styles.ko.md)

[문서](../index.ko.md) / 사용

# 스타일

스타일 규칙은 위젯의 모양을 정합니다.
gui로 UI를 만드는 개발자를 위한 문서입니다.

## 목차

- [개요](#개요)
- [1. CSS](#1-css)
- [2. C++](#2-c)

## 개요

스타일 규칙은 CSS와 비슷한 텍스트로 쓰거나 C++로 지정합니다.
두 방법은 같은 규칙을 바꿉니다.

- `cx::gui::theme::dark()`와 `cx::gui::theme::light()`는 내장 테마이며 CSS 문자열입니다.
- 테마가 없으면 위젯에는 배경과 테두리가 없습니다.
- 내장 테마는 버튼용 클래스 `primary`와 `danger`를 정의합니다.
- 내장 테마와 몇 번의 C++ 호출이면 충분합니다. CSS를 직접 쓰는 것은 선택 사항입니다.

## 1. CSS

### 규칙

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

| 규칙 | 설명 |
|---|---|
| `:root { --accent: ... }` | 변수를 정의합니다. 값을 바꾸면 변수를 쓰는 모든 곳의 색이 바뀝니다 |
| `button { ... }` | 모든 버튼에 적용됩니다 |
| `button.neon { ... }` | 클래스가 `neon`인 버튼에 적용됩니다 |
| `button.neon:hover { ... }` | 해당 상태에서 적용됩니다. 상태는 `hover`, `active`, `focus`, `disabled`, `checked`입니다 |

`background`에 색을 두 개 쓰면 위에서 아래로 향하는 그라디언트가 됩니다.

위젯에 클래스를 주려면 `.cls`를 전달합니다.

```cpp
ui.button("Delete", {.cls = "danger"});
```

### 파일과 다시 불러오기

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

| 함수 | 설명 |
|---|---|
| `addCss(text)` | 문자열에 담긴 규칙을 추가합니다 |
| `addFile(path)` | 파일에 담긴 규칙을 추가합니다 |
| `reloadIfChanged()` | 바뀐 파일을 다시 불러옵니다.<br>매 프레임 호출하면 다시 시작하지 않고도 저장한 변경을 볼 수 있습니다 |
| `errors()` | 파싱 중 발견한 오류 목록을 반환합니다 |

나중에 추가한 규칙이 앞의 규칙을 덮어씁니다.

### 속성

| 속성 | 설명 |
|---|---|
| `background` | 색 하나, 또는 그라디언트를 위한 색 두 개 |
| `border` | `너비 색`, 예: `1 #444` |
| `radius` | 모서리 반지름 |
| `shadow` | `x y blur spread color` |
| `color` | 텍스트 색 |
| `accent` | 슬라이더와 캐럿의 채움 색 |
| `mark` | 체크 표시, 화살표, `grip` 점의 색 |
| `selection` | 텍스트 선택 영역의 색 |
| `padding` | `가로 세로` |
| `font-size`, `height`, `size`, `spacing` | 폰트 크기, 높이, 체크박스 크기, 간격 |
| `transition` | 상태 변화 애니메이션 시간, 예: `0.14` 또는 `200ms` |

`scrollbar` 규칙에서 `background`는 트랙, `accent`는 손잡이, `size`는 너비입니다.
`grip` 규칙은 창의 크기 조절 손잡이입니다.
`size`는 잡을 수 있는 영역의 크기입니다.

### 색과 위젯

- 색: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(color, 0.5)`, `transparent`, `var(--name)`.
- 위젯 이름: `window`, `title`, `label`, `button`, `checkbox`, `slider`, `input`, `progress`, `separator`, `header`, `scrollbar`, `grip`, `child`, `list`, `item`.

## 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(cx::gui::Color::hex(0x4a90e2), cx::gui::Color::hex(0x2c5f9e));
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
```

| 함수 | 설명 |
|---|---|
| `rule(selector)` | CSS 선택자에 해당하는 규칙을 반환합니다. 속성을 직접 지정합니다 |
| `setGradient(top, bottom)` | 위에서 아래로 향하는 그라디언트를 지정합니다 |
| `setAccent(color)` | 테마의 강조색을 지정합니다 |
| `setVariable(name, value)` | CSS 변수를 지정합니다 |
