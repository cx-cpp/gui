[English](usage.md) | [한국어](usage.ko.md)

[README](../README.ko.md)

# 사용 방법

## 폰트

라이브러리에는 폰트가 포함되어 있지 않습니다. `ui.fonts.addFontFromFile(path)`로 폰트를 불러옵니다.

- 한글을 표시하려면 한글 글리프가 있는 폰트를 사용합니다.
- 데모와 스크린샷 도구는 시스템 폰트를 검색합니다. 폰트를 직접 지정하려면 `CX_GUI_FONT=/path/to/font.ttf`를 설정합니다.

## 창

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});
ui.begin("Panel", {.resizable = false});
```

- `max_height`는 창의 최대 높이입니다. 내용이 더 길면 스크롤됩니다. 지정하지 않으면 높이가 내용을 따릅니다.
- `resizable = false`는 크기 조절을 끕니다.
- 오른쪽 아래 모서리, 오른쪽 가장자리, 아래 가장자리를 끌어 창 크기를 바꿉니다. 사용자가 바꾼 방향은 그 크기로 고정되고, 바꾸지 않은 방향은 계속 자동입니다.
- 최소 너비는 `min_width`(기본 160 px)입니다. 최소 높이는 제목줄 높이에 40 px을 더한 값입니다.
- 마우스 휠, 스크롤바 끌기, 스크롤바 트랙 클릭으로 스크롤합니다. 보이는 영역 밖의 위젯은 그려지지 않고 클릭도 되지 않습니다.
- `ui.cursor()`는 현재 프레임의 커서 모양을 돌려줍니다. SDL 백엔드가 이 값을 적용합니다.
- `ui.windowInfo(title, info)`는 창의 위치, 크기, 스크롤 오프셋을 돌려줍니다. 레이아웃을 저장하고 복원할 때 사용합니다.

## 하위 영역과 리스트 박스

```cpp
ui.beginChild("log", {0, 120});
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);
```

- `beginChild(id, size)`는 창 안에 스크롤 영역을 만듭니다. 너비가 0 이하이면 한 줄 전체를 차지합니다.
- 하위 영역에는 다른 하위 영역을 포함해 어떤 위젯이든 넣습니다.
- `listBox`는 선택이 바뀌면 `true`를 돌려줍니다. 리스트 박스를 클릭해 포커스를 준 뒤 `Up`, `Down`, `Home`, `End`로 선택을 옮깁니다.
- 창, 하위 영역, 여러 줄 입력은 내용이 보이는 영역보다 넓으면 가로 스크롤바를 표시합니다.
- 휠 한 칸은 48 px 스크롤합니다. 가로로 스크롤하려면 `Shift`+휠이나 가로 휠(`io.mouse_wheel_x`)을 사용합니다.
- 휠은 마우스 아래에서 해당 방향으로 더 스크롤할 수 있는 가장 안쪽 영역을 스크롤합니다. 그 영역이 끝에 닿으면 바깥 영역이 스크롤됩니다.

## 텍스트 입력

```cpp
ui.inputText("Name", name);
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});
```

- `inputText`는 한 줄 입력입니다.
- `inputMultiline`은 여러 줄 입력입니다. 긴 줄은 단어 경계에서 줄바꿈됩니다.
- `.wrap = false`를 지정하면 줄바꿈 없이 옆으로 스크롤됩니다. 코드 입력에 사용합니다.

| 동작 | 키 |
|---|---|
| 단어 선택 | 더블클릭 |
| 문단 선택 | 트리플클릭 (한 줄 입력에서는 전체) |
| 선택 영역 확장 | `Shift`+클릭, `Shift`+방향키 |
| 전체 선택, 복사, 잘라내기, 붙여넣기 | `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` |
| 실행 취소, 다시 실행 | `Ctrl+Z`, `Ctrl+Shift+Z` 또는 `Ctrl+Y` |
| 단어 단위 이동 | `Ctrl+Left`, `Ctrl+Right` |
| 단어 단위 삭제 | `Ctrl+Backspace`, `Ctrl+Delete` |
| 줄의 처음과 끝 | `Home`, `End` |
| 텍스트의 처음과 끝 | `Ctrl+Home`, `Ctrl+End` |

- 한 줄 입력에 붙여넣으면 줄바꿈과 탭이 공백으로 바뀝니다.
- 연속 타이핑이나 연속 Backspace, Delete는 한 단계로 묶입니다. 1.5초보다 오래 쉬거나 캐럿을 옮기면 새 단계가 시작됩니다.
- 실행 취소는 선택 영역도 복원합니다. 기록은 200단계까지 유지하고, 앱이 텍스트를 직접 바꾸면 버립니다.
- 필드보다 긴 단어는 글자 사이에서 나뉩니다. 줄바꿈된 줄에서 `End`를 누르면 그 줄의 끝으로 이동합니다. 복사한 텍스트에는 줄바꿈 때문에 생긴 개행이 들어가지 않습니다.
- 여러 줄 입력에서 `Up`, `Down`은 가로 위치를 유지하고, `Home`, `End`는 화면에 보이는 줄을 기준으로 동작합니다.
- IME로 조합 중인 글자는 캐럿 위치에 밑줄로 표시됩니다. 조합 중에는 편집 키를 IME에 넘깁니다.
- 선택 영역의 색은 `input` 규칙의 `selection` 속성으로 정합니다.

## 스타일

스타일 규칙이 위젯의 모양을 정합니다. 규칙은 CSS와 비슷한 텍스트나 C++로 작성합니다. 두 방식은 같은 규칙을 바꿉니다.

- `theme::dark()`와 `theme::light()`는 CSS로 작성된 내장 테마입니다.
- 테마가 없으면 위젯에 배경과 테두리가 없습니다.
- 내장 테마에 C++ 호출 몇 개를 더하면 충분합니다. CSS를 직접 쓰지 않아도 됩니다.

### 1. CSS

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

- `:root { --accent: ... }`는 변수를 정의합니다. 변수를 바꾸면 그 변수를 쓰는 모든 곳의 색이 바뀝니다.
- `button { ... }`는 모든 버튼에 적용됩니다.
- `background`에 색 두 개를 쓰면 위에서 아래로 가는 그라디언트가 됩니다.
- `button.neon`은 클래스가 `neon`인 버튼에 적용됩니다.
- `:hover`는 상태를 선택합니다. 상태는 `hover`, `active`, `focus`, `disabled`, `checked`입니다.

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

- `addCss(text)`는 문자열의 규칙을, `addFile(path)`는 파일의 규칙을 추가합니다. 나중에 추가한 규칙이 앞의 규칙을 덮어씁니다.
- `reloadIfChanged()`는 바뀐 파일을 다시 불러옵니다. 매 프레임 호출하면 파일을 저장할 때 다시 시작하지 않아도 바로 반영됩니다.
- `ui.style.errors()`는 파싱 중에 발견한 오류 목록을 돌려줍니다.

| 속성 | 의미 |
|---|---|
| `background` | 색 하나, 또는 그라디언트를 만드는 색 둘 |
| `border` | `두께 색` 형식입니다. 예: `1 #444` |
| `radius` | 모서리 반지름 |
| `shadow` | `x y 흐림 확산 색` 형식 |
| `color` | 글자 색 |
| `accent` | 슬라이더와 캐럿의 채움 색 |
| `mark` | 체크 표시와 화살표 색 |
| `selection` | 텍스트 선택 색 |
| `padding` | `가로 세로` |
| `font-size`, `height`, `size`, `spacing` | 글자 크기, 높이, 체크박스 크기, 간격 |
| `transition` | 상태가 바뀔 때의 애니메이션 시간. 예: `0.14`, `200ms` |

- 색: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(color, 0.5)`, `transparent`, `var(--name)`.
- 위젯: `window`, `title`, `label`, `button`, `checkbox`, `slider`, `input`, `progress`, `separator`, `header`, `scrollbar`, `grip`, `child`, `list`, `item`.
- `scrollbar`에서 `background`는 트랙, `accent`는 손잡이, `size`는 너비입니다. `grip`에서 `mark`는 점의 색입니다.

### 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
ui.button("Delete", {.cls = "danger"});
```

- `rule(selector)`는 CSS 선택자에 해당하는 규칙을 돌려줍니다. 속성을 직접 지정합니다.
- `setGradient(top, bottom)`은 위에서 아래로 가는 그라디언트를 정합니다.
- `setAccent(color)`는 테마의 강조 색을 정합니다.
- `setVariable(name, value)`는 CSS 변수를 정합니다.
- `{.cls = "danger"}`는 위젯 하나에 클래스를 지정합니다. CSS에서는 `button.danger`에 해당합니다.

## OpenGL 백엔드

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

- `init`에는 함수 로더를 넘깁니다. 렌더러는 OpenGL에 링크하지 않습니다. GL 컨텍스트가 현재 상태일 때 한 번 호출합니다. OpenGL ES에서는 두 번째 인자로 `{.glsl_version = "#version 300 es"}`를 넘깁니다.
- `render`는 현재 바인딩된 프레임버퍼에 그립니다. 프레임버퍼 크기는 픽셀 단위로 넘깁니다. 렌더러가 바꾼 GL 상태는 복원됩니다.
- SDL 창에서는 렌더러 없이 백엔드를 만들고(`sdl3::Backend backend(win)`) `backend.finishFrame(ui)`의 결과를 `gl.render()`에 넘깁니다. `examples/sdl_demo.cpp`를 참고합니다.

## 백엔드 직접 만들기

백엔드는 삼각형 목록인 `DrawData`를 `ui.fonts`의 폰트 아틀라스와 함께 그리고, 매 프레임 `ui.io`를 채웁니다. `ui.wantCaptureMouse()`는 UI가 마우스를 사용 중인지 알려 줍니다.

SDL3, SDL2 백엔드는 다음을 모두 구현합니다.

- `io.shift`와 `io.ctrl`(macOS에서는 Cmd)을 설정하고, `Ctrl+A/C/V/X/Z/Y`와 방향키를 `io.addKey`로 전달합니다.
- 키 이벤트의 Shift, Ctrl 상태를 그 키를 처리하는 프레임까지 유지합니다. 그렇지 않으면 빠르게 누른 `Ctrl+Z`가 사라집니다.
- 조합 중인 글자는 `io.setComposition(text, cursor)`로, 확정된 글자는 `io.addUtf8`로 전달합니다. 글자가 확정되면 조합을 비웁니다.
- `ui.wantTextInput()`이 `true`인 동안에만 플랫폼의 텍스트 입력(IME)을 시작합니다. 후보 창은 `ui.imeRect()` 위치에 둡니다.
- 클립보드를 `io.clipboard_get`, `io.clipboard_set`에 연결합니다. 연결하지 않으면 복사와 붙여넣기가 라이브러리 안에서만 동작합니다.

## 제한 사항

- UI가 IME 후보 창을 그리지 않습니다.
- 자동 줄바꿈을 매 프레임 다시 계산하므로 아주 긴 텍스트는 느려질 수 있습니다.
- 오른쪽에서 왼쪽으로 쓰는 텍스트는 지원하지 않습니다.
- 콤보박스, 탭, 트리, 테이블은 아직 없습니다.
- 접근성을 지원하지 않습니다.
- HiDPI 화면에서 글자를 확대해 그리므로 흐리게 보입니다.
- GPU 렌더러는 OpenGL만 있습니다.
- 폰트 아틀라스 크기는 1024 x 1024로 고정입니다.
- 내장 기본 폰트와 C API가 없습니다.
