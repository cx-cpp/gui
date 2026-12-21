[English](usage.md) | 한국어

[← README](../README.ko.md)

# 사용 방법

| 섹션 | 내용 |
|---|---|
| [폰트](#폰트) | 폰트 불러오기 |
| [창](#창) | 스크롤과 크기 조절 |
| [하위 영역과 리스트 박스](#하위-영역과-리스트-박스) | 중첩 스크롤 영역, 가로 스크롤 |
| [텍스트 입력](#텍스트-입력) | 한 줄·여러 줄 입력, 선택, 실행 취소, IME |
| [스타일](#스타일) | 1.<br>CSS, 2.<br>C++ |
| [OpenGL 백엔드](#opengl-백엔드) | OpenGL로 그리기 |
| [제한 사항](#제한-사항) | 아직 지원하지 않는 것 |

## 폰트

라이브러리에는 폰트가 들어 있지 않습니다.

`ui.fonts.addFontFromFile(경로)`로 불러옵니다.

한글을 표시하려면 한글이 들어 있는 폰트를 추가합니다.
데모는 `examples/font_search.h`에서 시스템 폰트를 찾고, `CX_GUI_FONT=/경로/폰트.ttf`로 직접 지정할 수 있습니다.

## 창

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});
ui.begin("Panel", {.resizable = false});
```

| 코드 | 설명 |
|---|---|
| `{.width = 320, .max_height = 200}` | 창 너비는 320 px입니다.<br>높이는 내용에 맞춰 200 px까지 커지고, 그보다 길면 내용이 스크롤됩니다 |
| `{.resizable = false}` | 크기 조절을 끕니다 |

- 창 크기는 **우하단 모서리**(가로와 세로), **오른쪽 가장자리**(가로), **아래 가장자리**(세로)를 끌어서 바꿉니다.
  - 사용자가 바꾼 방향은 그 값으로 고정되고, 바꾸지 않은 방향은 계속 자동입니다.
  - 최소 크기는 너비 160 px(`min_width`), 높이는 제목줄 + 40 px입니다.
- 스크롤은 마우스 휠(부드럽게 이동), 스크롤바 끌기, 스크롤바 트랙 클릭(그 위치로 이동)으로 합니다.
  - 화면 밖으로 밀려난 위젯은 그려지지도, 클릭되지도 않습니다.
- `ui.cursor()`는 커서 모양(`Arrow, IBeam, ResizeEW, ResizeNS, ResizeNWSE`)을 돌려줍니다.
  - SDL 백엔드는 자동으로 적용합니다.
- `ui.windowInfo("Title", info)`는 창의 위치, 크기, 스크롤 오프셋을 돌려줍니다.
  - 레이아웃을 저장하고 복원할 때 씁니다.
- 스타일: `scrollbar`(`background` = 트랙, `accent` = 손잡이, `size` = 너비, `padding` = 여백), `grip`(`mark` = 점 색, `size` = 잡는 영역).

## 하위 영역과 리스트 박스

```cpp
ui.beginChild("log", {0, 120});
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);
```

| 코드 | 설명 |
|---|---|
| `ui.beginChild("log", {0, 120})` | 창 안의 스크롤 영역입니다.<br>너비 0은 한 줄 전체, 높이는 120입니다.<br>내용이 넘치면 스크롤바가 생깁니다.<br>안에 어떤 위젯이든 넣을 수 있고 중첩도 됩니다 |
| `ui.selectable(text, selected)` | 선택할 수 있는 행 하나입니다 |
| `ui.listBox("files", sel, names, {.height = 126})` | 리스트 박스입니다.<br>선택이 바뀌면 true를 돌려줍니다 |

- **가로 스크롤**은 내용이 보이는 영역보다 넓으면 창, 하위 영역, 여러 줄 입력에 자동으로 생깁니다.
  - 휠 한 칸은 48 px입니다.
  - `Shift+휠`이나 가로 휠(`io.mouse_wheel_x`)로 옆으로 움직이고, 세로로 움직일 수 없는 영역에서는 일반 휠도 옆으로 움직입니다.
- 휠 입력은 마우스 아래에서 그 방향으로 **더 움직일 수 있는 가장 안쪽 영역**이 받습니다.
  - 끝에 닿으면 바깥 영역으로 넘어갑니다.
- 리스트 박스는 클릭하면 포커스를 받습니다.
  - 그 뒤 `Up`, `Down`, `Home`, `End`로 선택을 옮기고, 선택한 항목은 화면 안으로 스크롤됩니다.
- 스타일: `child`, `list`, `item`(`item:checked`가 선택된 행), `scrollbar`.

## 텍스트 입력

```cpp
ui.inputText("Name", name);
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});
```

| 코드 | 설명 |
|---|---|
| `ui.inputText("Name", name)` | 한 줄 입력입니다 |
| `ui.inputMultiline("##notes", text, {...})` | 여러 줄 입력입니다.<br>긴 줄은 단어 경계에서 줄바꿈됩니다 |
| `{.wrap = false}` | 줄바꿈 없이 옆으로 스크롤됩니다.<br>코드용입니다 |

| 기능 | 동작 |
|---|---|
| 선택 | 마우스 드래그, 더블클릭은 단어, 트리플클릭은 문단(한 줄 입력에서는 전체), `Shift+클릭`, `Shift+방향키` |
| 복사 / 붙여넣기 | `Ctrl+A / C / X / V`.<br>한 줄 입력에 붙여넣으면 줄바꿈과 탭이 공백으로 바뀝니다 |
| 실행 취소 / 다시 실행 | `Ctrl+Z`로 취소, `Ctrl+Shift+Z` 또는 `Ctrl+Y`로 다시 실행합니다.<br>연속 타이핑이나 연속 Backspace/Delete는 한 단계로 묶이고(1.5초 넘게 쉬거나 캐럿을 옮기면 끊깁니다), 취소하면 선택 영역도 복원됩니다.<br>기록은 최대 200단계이며, 앱이 `value`를 직접 바꾸면 버려집니다 |
| 자동 줄바꿈 | 단어 경계에서 줄바꿈하고, 필드보다 긴 단어는 글자 사이에서 끊습니다.<br>줄바꿈된 줄에서 `End`를 누르면 그 줄 끝에 머물고, 복사할 때 줄바꿈 문자가 끼어들지 않습니다 |
| 단어 단위 편집 | `Ctrl+←/→`, `Ctrl+Backspace/Delete` |
| 여러 줄 | `Up`/`Down`은 가로 위치(픽셀)를 기억합니다.<br>`Home`/`End`는 보이는 줄, `Ctrl+Home`/`Ctrl+End`는 문서 전체 기준입니다 |
| 한글 조합 | 조합 중인 글자(preedit)를 캐럿 위치에 밑줄로 그립니다.<br>조합 중에는 편집 키를 IME에 맡깁니다 |
| 스타일 | `input`의 `selection` 색 |

아래는 SDL3, SDL2 백엔드가 이미 모두 하고 있습니다.

직접 만든 백엔드는 다음을 해야 합니다.

- `io.shift`와 `io.ctrl`(macOS는 Cmd)을 채우고, `Ctrl+A/C/V/X/Z/Y`와 방향키를 `io.addKey`로 전달합니다.
  - 키 이벤트 시점의 Shift/Ctrl 상태가 그 키를 처리하는 프레임에서도 보여야 합니다.
  - 그렇지 않으면 빠르게 눌렀다 뗀 `Ctrl+Z`가 사라집니다.
- 조합 중인 글자는 `io.setComposition(text, cursor)`로, 확정된 글자는 `io.addUtf8`로 전달하고, 글자가 확정되면 조합을 비웁니다.
- `ui.wantTextInput()`이 true일 때만 플랫폼의 텍스트 입력(IME)을 시작하고, 후보창은 `ui.imeRect()` 위치에 놓습니다.
- 클립보드를 `io.clipboard_get` / `io.clipboard_set`에 연결합니다.
  - 연결하지 않으면 복사와 붙여넣기가 라이브러리 안에서만 동작합니다.

## 스타일

모든 위젯의 모양은 하나의 규칙 체계로 정해집니다.

규칙을 쓰는 방법은 두 가지이고, 둘 다 같은 규칙을 바꿉니다. 1.

CSS, 2.

C++.
내장 `theme::dark()`와 `theme::light()`는 CSS로 쓰여 있으므로, CSS를 직접 쓸 필요는 없습니다.

내장 테마를 추가하고 바꾸고 싶은 것만 C++로 바꾸면 됩니다.
테마가 없으면 위젯에 배경과 테두리가 없고, 글자와 표시만 그려집니다.

### 1. CSS

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

| 규칙 | 설명 |
|---|---|
| `:root { --accent: ... }` | 변수입니다.<br>변수 하나를 바꾸면 그 변수를 쓰는 모든 곳의 색이 바뀝니다 |
| `button { radius: 12; padding: 18 8; }` | 모든 버튼의 모서리를 둥글게 하고 안쪽 여백을 정합니다 |
| `background: #1d1136 #140b26` | 색 두 개는 위에서 아래로 가는 그라디언트입니다 |
| `button.neon` | 클래스 `neon`이 있는 버튼에 적용됩니다 |
| `button.neon:hover` | 상태입니다.<br>상태는 `hover`, `active`, `focus`, `disabled`, `checked`가 있습니다 |

C++에서 CSS 불러오기:

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

| 코드 | 설명 |
|---|---|
| `ui.style.addCss(text)` | 문자열의 규칙을 추가합니다.<br>내장 테마도 이렇게 추가합니다.<br>나중에 추가한 규칙이 앞의 규칙을 덮어씁니다 |
| `ui.style.addFile(path)` | 파일의 규칙을 추가합니다 |
| `ui.style.reloadIfChanged()` | 매 프레임 호출하면 파일을 저장할 때마다 다시 시작하지 않고 바로 반영됩니다 |

| 속성 | 의미 |
|---|---|
| `background` | 색 하나(단색) 또는 색 둘(위에서 아래로 그라디언트) |
| `border` | `두께 색`(예: `1 #444`).<br>`border-width`, `border-color`도 됩니다 |
| `radius` | 모서리 반지름 |
| `shadow` | `x y 흐림 확산 색` (흐림 0에 확산을 주면 포커스 링으로 쓸 수 있습니다) |
| `color` / `accent` / `mark` / `selection` | 글자 색 / 채움 색(슬라이더, 캐럿) / 체크 표시와 화살표 색 / 텍스트 선택 색 |
| `padding` | `가로 세로` |
| `font-size`, `height`, `size`, `spacing` | 글자 크기, 높이, 체크박스 크기, 간격 |
| `transition` | 상태가 바뀔 때 애니메이션 시간 (`0.14`, `200ms`) |

- 색: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(색, 0.5)`, `transparent`, `var(--이름)`.
- 위젯 이름: `window title label button checkbox slider input progress separator header scrollbar grip child list item`.

### 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
ui.button("Delete", {.cls = "danger"});
```

| 코드 | 설명 |
|---|---|
| `ui.style.rule("button:hover").background = ...` | 규칙의 속성 하나를 정합니다.<br>선택자는 CSS와 같습니다 |
| `ui.style.rule("slider").setGradient(top, bottom)` | 위에서 아래로 가는 그라디언트를 정합니다 |
| `ui.style.setAccent(색)` | 테마의 강조 색을 정합니다 |
| `ui.style.setVariable("--radius", "12")` | CSS 변수를 정합니다 |
| `ui.button("Delete", {.cls = "danger"})` | 위젯 하나에 클래스를 줍니다.<br>CSS에서는 `button.danger`입니다 |

속성, 색, 위젯 이름은 CSS와 같습니다.

## OpenGL 백엔드

`cx::gui::gl::Renderer`는 OpenGL 3.3 core 또는 OpenGL ES 3.0으로 그립니다.

링크할 때 GL 헤더도 GL 라이브러리도 필요 없고, 함수 로더만 넘기면 됩니다.

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

| 코드 | 설명 |
|---|---|
| `gl.init(loader)` | GL 컨텍스트가 현재 상태일 때 한 번 호출합니다.<br>ES는 두 번째 인자로 `{.glsl_version = "#version 300 es"}`를 넘깁니다 |
| `gl.render(draw_data, fonts, width, height)` | 현재 바인딩된 프레임버퍼에 그립니다.<br>HiDPI에서는 픽셀 단위 크기를 넘깁니다.<br>바꾸는 GL 상태는 저장했다가 복원하므로 엔진 프레임 중간에 호출해도 안전합니다 |
| `sdl3::Backend backend(win)` | SDL 창에서는 렌더러 없이 백엔드를 만들고 `backend.finishFrame(ui)`가 돌려주는 값을 `gl.render()`에 넘깁니다.<br>`examples/sdl_demo.cpp`를 참고하세요 |

## 제한 사항

- UI 안에 IME 후보창 그리기 (지금은 OS 창을 사용합니다)
- 아주 긴 텍스트의 줄바꿈 계산 캐시 (매 프레임 다시 계산합니다)
- 양방향(RTL) 텍스트
- 콤보박스, 탭, 트리, 테이블
- 접근성
- HiDPI 폰트 스케일 (글자가 확대되어 흐리게 보입니다)
- Vulkan, D3D, Metal 백엔드 (OpenGL만 지원합니다)
- 폰트 아틀라스 확장 (1024²로 고정)
- 내장 기본 폰트
- C ABI
