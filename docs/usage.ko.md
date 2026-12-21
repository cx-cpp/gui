[English](usage.md) | [한국어](usage.ko.md)

[README](../README.ko.md) / 사용 방법

# 사용 방법

gui로 UI를 만드는 방법과 gui를 윈도우 시스템이나 렌더러에 연결하는 방법을 설명합니다.

## 목차

- [창과 스크롤](#창과-스크롤)
  - [창](#창)
  - [크기 조절](#크기-조절)
  - [창 정보](#창-정보)
  - [하위 영역](#하위-영역)
  - [리스트 박스](#리스트-박스)
  - [스크롤](#스크롤)
- [폰트와 텍스트 입력](#폰트와-텍스트-입력)
  - [폰트](#폰트)
  - [텍스트 입력](#텍스트-입력)
  - [키보드와 마우스](#키보드와-마우스)
  - [실행 취소와 다시 실행](#실행-취소와-다시-실행)
  - [IME 조합](#ime-조합)
- [스타일](#스타일)
  - [1. CSS](#1-css)
  - [2. C++](#2-c)
- [SDL 백엔드](#sdl-백엔드)
  - [운영체제 창](#운영체제-창)
  - [렌더러](#렌더러)
  - [프레임 순서](#프레임-순서)
  - [함수](#함수)
  - [다른 렌더러로 그리기](#다른-렌더러로-그리기)
- [OpenGL 백엔드](#opengl-백엔드)
  - [예제](#예제)
  - [참조](#참조)
- [사용자 정의 백엔드](#사용자-정의-백엔드)
  - [그리기 데이터](#그리기-데이터)
  - [입력과 IME](#입력과-ime)
  - [코어와 백엔드](#코어와-백엔드)

## 창과 스크롤

창, 하위 영역, 리스트 박스, 스크롤을 설명합니다.

### 창

```cpp
if (ui.begin("Log", {.width = 320, .max_height = 200})) {
    ui.label("Ready");
    ui.end();
}
```

`begin`은 창을 열고 `end`는 창을 닫습니다.
`begin`의 두 번째 인자로 옵션을 지정합니다.

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `pos` | `{40, 40}` | 처음 위치 |
| `width` | `340` | 너비(픽셀) |
| `cls` | 없음 | 창의 스타일 클래스 |
| `movable` | `true` | 제목줄을 끌면 창이 움직입니다 |
| `resizable` | `true` | `false`이면 크기 조절을 끕니다 |
| `max_height` | `0` | `0`이면 높이가 내용을 따릅니다.<br>더 큰 값이면 높이를 제한하고, 넘치는 내용은 스크롤됩니다 |
| `min_width` | `160` | 최소 너비(픽셀) |

### 크기 조절

- 오른쪽 아래 모서리를 끌면 너비와 높이가 바뀝니다.
- 오른쪽 가장자리를 끌면 너비가, 아래 가장자리를 끌면 높이가 바뀝니다.
- 사용자가 바꾼 방향은 그 크기로 고정됩니다. 바꾸지 않은 방향은 계속 자동입니다.
- 최소 높이는 제목줄 높이에 40 px를 더한 값입니다.

### 창 정보

```cpp
cx::gui::WindowInfo info;
if (ui.windowInfo("Log", info)) std::printf("%.0f x %.0f\n", info.size.x, info.size.y);
```

`windowInfo(title, info)`는 이전 프레임에 만든 창의 상태를 `info`에 채웁니다.
해당 창이 없으면 `false`를 반환합니다.
창 레이아웃을 저장할 때 사용합니다.

| 필드 | 설명 |
|---|---|
| `pos`, `size` | 위치와 크기 |
| `scroll`, `max_scroll` | 세로 스크롤 위치와 그 최댓값. 내용이 모두 보이면 `max_scroll`은 0입니다 |
| `scroll_x`, `max_scroll_x` | 가로 방향의 같은 값 |

### 하위 영역

```cpp
std::vector<std::string> lines = {"first", "second", "third"};
if (ui.beginChild("log", {0, 120})) {
    for (const std::string& line : lines) ui.selectable(line.c_str(), false);
    ui.endChild();
}
```

`beginChild(id, size)`는 창 안에 스크롤되는 영역을 만듭니다.

- 너비가 0 이하이면 한 줄을 채웁니다.
- 하위 영역에는 다른 하위 영역을 포함해 모든 위젯을 넣을 수 있습니다.
- `selectable(label, selected)`는 클릭되면 `true`를 반환하는 행입니다.

### 리스트 박스

```cpp
std::vector<std::string> names = {"a.txt", "b.txt", "c.txt"};
int selected = -1;
if (ui.listBox("files", selected, names, {.height = 126})) std::printf("%s\n", names[selected].c_str());
```

`listBox`는 선택이 바뀌면 `true`를 반환합니다.

- 리스트 박스를 클릭하면 포커스를 받습니다. 이후 `Up`, `Down`, `Home`, `End`로 선택을 옮깁니다.
- 선택한 항목은 화면 안으로 스크롤됩니다.
- `height`를 지정하지 않으면 여섯 행이 보입니다.

### 스크롤

창, 하위 영역, 여러 줄 입력은 내용이 보이는 영역보다 크면 스크롤됩니다.
내용이 보이는 영역보다 넓으면 가로 스크롤바가 나타납니다.

| 동작 | 결과 |
|---|---|
| 마우스 휠 | 휠 한 칸에 48 px씩 세로로 스크롤합니다 |
| `Shift`와 마우스 휠, 또는 가로 휠 | 가로로 스크롤합니다 |
| 가로로만 스크롤되는 영역 위의 휠 | 가로로 스크롤합니다 |
| 스크롤바 손잡이 끌기 | 손잡이 위치로 스크롤합니다 |
| 스크롤바 트랙 클릭 | 클릭한 위치로 이동합니다 |

- 휠은 마우스 아래에서 해당 방향으로 더 스크롤할 수 있는 가장 안쪽 영역이 받습니다. 그 영역이 끝에 닿으면 바깥 영역이 스크롤됩니다.
- 보이는 영역 밖의 위젯은 잘려서 보이지 않으며 마우스에 반응하지 않습니다.
- 스크롤바와 크기 조절 손잡이의 모양은 `scrollbar` 규칙과 `grip` 규칙으로 정합니다. [스타일](#속성)을 참고하세요.

## 폰트와 텍스트 입력

폰트 불러오기, 한 줄 입력과 여러 줄 입력, 키보드 단축키, 실행 취소를 설명합니다.

### 폰트

```cpp
cx::gui::Context ui;
ui.fonts.addFontFromFile("DejaVuSans.ttf");
ui.fonts.addFontFromFile("NanumGothic.ttf");
```

라이브러리에는 폰트가 포함되어 있지 않습니다.
`addFontFromFile(path)`는 `.ttf` 또는 `.otf` 파일을 불러오고, `addFontFromMemory(data, size)`는 메모리의 폰트를 불러옵니다.
폰트를 불러오지 못하면 둘 다 `false`를 반환합니다.

- 첫 프레임 전에 폰트를 하나 이상 불러옵니다. `ui.fonts.hasFonts()`로 폰트가 있는지 확인합니다.
- 폰트는 대체 순서로 연결됩니다. 글리프가 있는 첫 번째 폰트를 사용합니다.
- 한글을 표시하려면 한글 글리프가 있는 폰트를 추가합니다.
- 글리프는 처음 사용할 때 래스터라이즈하므로, 폰트에 있는 모든 크기와 코드 포인트를 표시할 수 있습니다.

### 텍스트 입력

```cpp
std::string name;
std::string notes;
std::string code;

ui.inputText("Name", name);
ui.inputMultiline("##notes", notes, {.width = -1, .height = 80});
ui.inputMultiline("##code", code, {.width = -1, .height = 150, .wrap = false});
```

| 위젯 | 설명 |
|---|---|
| `inputText` | 한 줄 입력 |
| `inputMultiline` | 여러 줄 입력. 긴 줄은 단어 경계에서 줄바꿈됩니다 |

둘 다 텍스트가 바뀌면 `true`를 반환합니다.

- `inputMultiline`에서 `.wrap = false`를 지정하면 줄바꿈을 끄고 옆으로 스크롤합니다. 코드 입력에 알맞습니다.
- 필드보다 넓은 단어는 글자 사이에서 끊어집니다.
- 라벨에서 `##` 뒤의 텍스트는 표시되지 않습니다. `"##notes"`처럼 라벨이 같은 위젯을 구분할 때만 쓰입니다.
- 선택 영역의 색은 `selection` 속성으로 정합니다. [스타일](#속성)을 참고하세요.

### 키보드와 마우스

| 동작 | 키 |
|---|---|
| 단어 선택 | 더블클릭 |
| 문단 선택 | 트리플클릭. 한 줄 입력에서는 전체를 선택합니다 |
| 선택 확장 | `Shift`+클릭, `Shift`+방향키 |
| 전체 선택, 복사, 잘라내기, 붙여넣기 | `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` |
| 실행 취소, 다시 실행 | `Ctrl+Z`, `Ctrl+Shift+Z` 또는 `Ctrl+Y` |
| 단어 단위 이동 | `Ctrl+Left`, `Ctrl+Right` |
| 단어 단위 삭제 | `Ctrl+Backspace`, `Ctrl+Delete` |
| 줄의 처음 또는 끝 | `Home`, `End` |
| 텍스트의 처음 또는 끝 | `Ctrl+Home`, `Ctrl+End` |

- macOS에서는 `Ctrl` 대신 `Cmd`를 사용합니다.
- 한 줄 입력에 붙여넣으면 줄바꿈과 탭이 공백으로 바뀝니다.
- 여러 줄 입력에서 `Up`과 `Down`은 가로 위치를 유지합니다.
- 줄바꿈된 줄에서 `Home`과 `End`는 화면에 보이는 줄을 기준으로 동작합니다.
- 복사한 텍스트에는 줄바꿈 때문에 생긴 개행 문자가 들어가지 않습니다.

### 실행 취소와 다시 실행

- 연속 입력, 또는 연속 Backspace와 Delete는 한 단계로 묶입니다.
- 1.5초보다 오래 쉬거나 캐럿을 옮기면 새 단계가 시작됩니다.
- 실행 취소는 선택 영역도 복원합니다.
- 기록은 200단계까지 유지됩니다.
- 애플리케이션이 텍스트를 직접 바꾸면 기록은 버려집니다.

### IME 조합

IME가 조합 중인 텍스트는 캐럿 위치에 밑줄로 표시됩니다.
조합 중에는 편집 키를 IME가 처리합니다.

백엔드는 플랫폼의 텍스트 입력을 시작하고 조합 중인 텍스트를 전달해야 합니다.
[사용자 정의 백엔드](#입력과-ime)를 참고하세요.

## 스타일

스타일 규칙은 위젯의 모양을 정합니다.

스타일 규칙은 CSS와 비슷한 텍스트로 쓰거나 C++로 지정합니다.
두 방법은 같은 규칙을 바꿉니다.

- `cx::gui::theme::dark()`와 `cx::gui::theme::light()`는 내장 테마이며 CSS 문자열입니다.
- 테마가 없으면 위젯에는 배경과 테두리가 없습니다.
- 내장 테마는 버튼용 클래스 `primary`와 `danger`를 정의합니다.
- 내장 테마와 몇 번의 C++ 호출이면 충분합니다. CSS를 직접 쓰는 것은 선택 사항입니다.

### 1. CSS

#### 규칙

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

#### 파일과 다시 불러오기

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

#### 속성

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

#### 색과 위젯

- 색: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(color, 0.5)`, `transparent`, `var(--name)`.
- 위젯 이름: `window`, `title`, `label`, `button`, `checkbox`, `slider`, `input`, `progress`, `separator`, `header`, `scrollbar`, `grip`, `child`, `list`, `item`.

### 2. C++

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

## SDL 백엔드

SDL3 또는 SDL2를 통한 창, 입력, IME, 클립보드, 커서를 설명합니다.

`cx::gui::sdl::Backend`와 `cx::gui::sdl2::Backend`는 함수가 같습니다.
SDL3와 SDL2 사이를 바꿀 때는 include와 네임스페이스만 바꿉니다.

| | SDL3 | SDL2 |
|---|---|---|
| 헤더 | `<cx/gui/backend/sdl3.h>` | `<cx/gui/backend/sdl2.h>` |
| 네임스페이스 | `cx::gui::sdl` | `cx::gui::sdl2` |
| CMake 타깃 | `cx::gui_sdl3` | `cx::gui_sdl2` |

백엔드는 다음을 처리합니다.

- SDL 이벤트를 `ui.io`로 변환합니다: 마우스, 휠, 텍스트, 키, Shift와 Ctrl 상태.
- macOS에서는 `Cmd`를 `Ctrl`로 취급합니다.
- 클립보드를 SDL 클립보드에 연결합니다.
- `ui.cursor()`의 커서 모양을 적용합니다.
- 텍스트 필드에 포커스가 있는 동안 SDL 텍스트 입력을 시작하고 멈추며, IME 후보 창을 캐럿 옆에 배치합니다.
- `SDL_Renderer`로 `DrawData`를 그립니다.

### 운영체제 창

```cpp
cx::gui::Window window("tool", 1280, 720, {.borderless = true, .maximized = true});
if (!window.ok()) return 1;
```

`cx::gui::Window`(`<cx/gui/window.h>`)는 운영체제 창을 만듭니다.
`cx::gui_sdl3`에 포함되어 있으므로 SDL3가 필요합니다. SDL2 백엔드에는 없습니다.
생성자는 제목과 픽셀 단위 크기를 받고, 옵션은 마지막 인자로 선택적으로 전달합니다.
기본값과 다른 옵션만 적습니다.

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `resizable` | `true` | `false`이면 크기 조절을 끕니다 |
| `high_dpi` | `true` | HiDPI 화면에서 실제 픽셀 크기를 사용합니다 |
| `fullscreen` | `false` | 화면 전체를 채웁니다 |
| `borderless` | `false` | 제목줄과 테두리가 없습니다 |
| `maximized` | `false` | 최대화된 상태로 시작합니다 |
| `always_on_top` | `false` | 다른 창 위에 고정됩니다 |
| `transparent` | `false` | 배경이 투명한 창 |

| 함수 | 설명 |
|---|---|
| `ok()` | SDL이나 창을 시작하지 못하면 `false`입니다 |
| `error()` | 실패했을 때 SDL의 메시지 |
| `setPosition(x, y)` | 창을 옮깁니다 |
| `setMinSize(width, height)` | 사용자가 줄일 수 있는 가장 작은 크기를 정합니다 |
| `handle()` | `SDL_Window*`를 `void*`로 반환합니다 |

- 생성자는 SDL의 비디오 서브시스템을 시작하고, 소멸자는 창을 닫고 서브시스템을 멈춥니다.
- `SDL_CreateRenderer` 같은 SDL 호출에는 `sdl::sdlWindow(window)`가 반환하는 `SDL_Window*`를 사용합니다.
- `sdl::Backend`는 `Window`를 바로 받습니다.
- `SDL_Renderer`와 `Backend`는 `Window`보다 먼저 해제합니다.

### 렌더러

```cpp
cx::gui::sdl::Renderer renderer(window);
if (!renderer.ok()) return 1;
```

`cx::gui::sdl::Renderer`(`<cx/gui/renderer.h>`)는 `sdl::Backend`가 그릴 때 쓰는 렌더러를 만듭니다.
`Window`에 속하며 `cx::gui_sdl3`에 포함되어 있습니다.
생성자는 창을 받고, 두 번째 인자로 `"software"` 같은 SDL 렌더 드라이버 이름을 선택적으로 받습니다.
이름을 주지 않으면 SDL이 드라이버를 고릅니다.

| 함수 | 설명 |
|---|---|
| `ok()` | 창이 유효하지 않거나 렌더러를 만들지 못하면 `false`입니다 |
| `error()` | 실패했을 때의 메시지 |
| `handle()` | `SDL_Renderer*`를 `void*`로 반환합니다 |
| `fill(r, g, b, a)` | 프레임 전체를 한 색으로 칠합니다. 각 값은 0에서 255이고, `a`가 255이면 불투명합니다 |
| `show()` | 완성된 프레임을 창에 내보냅니다 |

- `sdl::sdlRenderer(renderer)`는 SDL 호출에 쓸 `SDL_Renderer*`를 반환합니다. `sdl::Backend`는 `Renderer`를 바로 받습니다.
- 소멸자가 렌더러를 해제합니다. `Backend`는 렌더러보다 먼저, 렌더러는 `Window`보다 먼저 해제합니다.

### 프레임 순서

한 프레임에서 함수를 다음 순서로 호출합니다.

1. `pollEvents(ui)`가 입력 이벤트를 꺼냅니다. 이벤트를 직접 꺼낸다면 모든 SDL 이벤트에 `processEvent(ui, e)`를 호출합니다.
2. `sync(ui)`가 화면 크기, Shift와 Ctrl 상태, 클립보드, 프레임 시간을 읽습니다.
3. `ui.newFrame()`이 프레임을 시작합니다.
4. 위젯 호출.
5. `renderer.fill(r, g, b, a)`가 프레임을 배경색으로 칠합니다.
6. `backend.draw(ui)`가 UI를 그립니다.
7. `renderer.show()`가 완성된 프레임을 창에 내보냅니다.

매 프레임 `draw`보다 먼저 `fill`을 호출합니다. `show` 뒤에는 프레임 버퍼의 내용이 정해져 있지 않습니다.

전체 루프는 [README](../README.ko.md#예제)의 예제에 있습니다.

### 함수

| 함수 | 설명 |
|---|---|
| `Backend(window, renderer = nullptr)` | 백엔드를 만듭니다. `window`는 `cx::gui::Window` 또는 `SDL_Window*`입니다.<br>`renderer`는 `cx::gui::sdl::Renderer` 또는 `SDL_Renderer*`입니다. `draw`로 그리려면 하나를 전달합니다 |
| `pollEvents(ui)` | 쌓여 있는 SDL 이벤트를 모두 꺼내 `processEvent`처럼 처리합니다.<br>`Events` 객체를 반환합니다. 사용자가 창 닫기를 요청하면 `close()`가 `true`입니다 |
| `processEvent(ui, e)` | SDL 이벤트 하나를 처리합니다.<br>UI가 이벤트를 필요로 하면 `true`를 반환합니다. 마우스가 창 위에 있거나, 위젯을 끌고 있거나, 텍스트 필드에 포커스가 있는 경우입니다.<br>이때 애플리케이션은 자체 처리를 건너뛸 수 있습니다 |
| `sync(ui)` | 화면 크기와 프레임 시간을 설정합니다. Shift와 Ctrl 상태를 설정하고 클립보드를 연결합니다.<br>`ui.newFrame()` 바로 앞에서 호출합니다 |
| `draw(ui)` | `finishFrame`을 호출한 뒤 렌더러의 내용 위에 UI를 그립니다.<br>`SDL_Renderer`가 없으면 아무것도 그리지 않습니다 |
| `finishFrame(ui)` | 그리지 않고 프레임을 마칩니다.<br>`DrawData`를 반환하고, 커서를 적용하고, 텍스트 입력 상태를 갱신합니다 |
| `framebufferSize(w, h)` | 그릴 수 있는 영역의 크기(픽셀). HiDPI 화면에서는 창 크기와 다릅니다 |

- 다음 프레임이 시작되기 전에 뗀 빠른 `Ctrl+Z`도 인식됩니다. 백엔드는 키 이벤트 시점의 Shift와 Ctrl 상태를 그 프레임까지 유지합니다.
- SDL2 백엔드는 `SDL_RenderGeometryRaw`로 그리므로 SDL 2.0.18 이상이 필요합니다.

### 다른 렌더러로 그리기

렌더러 없이 백엔드를 만들고, `finishFrame`이 반환한 데이터를 직접 그립니다.
다음 코드는 OpenGL로 그립니다.
`gl`의 준비 방법은 [OpenGL 백엔드](#opengl-백엔드)를 참고하세요.

```cpp
cx::gui::sdl::Backend backend(win);
const cx::gui::DrawData& data = backend.finishFrame(ui);
int w, h;
backend.framebufferSize(w, h);
gl.render(data, ui.fonts, w, h);
```

## OpenGL 백엔드

OpenGL 3.3 core 또는 OpenGL ES 3.0으로 `DrawData`를 그립니다.

`cx::gui::gl::Renderer`(`<cx/gui/backend/opengl.h>`, CMake 타깃 `cx::gui_gl`)는 코어의 `DrawData`를 그립니다.

- 헤더에 OpenGL 헤더가 필요 없고, 타깃은 OpenGL 라이브러리에 링크하지 않습니다.
- 애플리케이션이 함수 로더를 `init`에 전달합니다.
- 렌더러는 바인딩된 프레임버퍼에 그리고, 변경한 OpenGL 상태를 복원합니다.
  엔진의 기존 프레임 중간에서 호출해도 됩니다.

### 예제

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* name) { return (void*)SDL_GL_GetProcAddress(name); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

SDL 창에서는 렌더러 없이 백엔드를 사용합니다.
[다른 렌더러로 그리기](#다른-렌더러로-그리기)를 참고하세요.

### 참조

| 함수 | 설명 |
|---|---|
| `init(get_proc, options)` | 셰이더와 버퍼를 만듭니다. GL 컨텍스트가 현재 상태여야 합니다.<br>함수가 없거나 셰이더가 실패하면 `false`를 반환하며, 이유는 `error()`에 있습니다 |
| `render(data, atlas, fb_width, fb_height)` | 바인딩된 프레임버퍼에 그립니다. 프레임버퍼 크기를 픽셀 단위로 전달합니다 |
| `shutdown()` | GL 객체를 해제합니다. 컨텍스트가 아직 유효해야 합니다.<br>소멸자도 호출하므로, 그때 컨텍스트가 없을 수 있다면 직접 호출합니다 |
| `ready()` | `init`이 성공한 뒤에는 `true`입니다 |

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `glsl_version` | `"#version 330 core"` | 셰이더 헤더. OpenGL ES에서는 `"#version 300 es"`를 사용합니다 |
| `linear_filter` | `false` | 폰트 아틀라스의 선형 샘플링.<br>최근접 샘플링은 1배율에서 글자가 선명하고 소프트웨어 렌더러와 일치합니다. 프레임버퍼가 UI보다 크면 선형 샘플링이 더 부드럽습니다 |

- UI는 창 좌표로 동작합니다. `render`는 `data.display_size`를 프레임버퍼 전체에 대응시키므로 HiDPI에서도 추가 스케일링이 필요 없습니다.
- `get_proc`에는 `SDL_GL_GetProcAddress`, `glfwGetProcAddress`, `eglGetProcAddress` 등 `void* (*)(const char*)` 형식의 함수를 사용합니다.
- 출력은 소프트웨어 렌더러와 일치합니다.

## 사용자 정의 백엔드

백엔드가 받는 데이터와 제공해야 하는 입력을 설명합니다.

백엔드는 두 가지 일을 합니다.

- `ui.newFrame()` 전에 매 프레임 `ui.io`를 채웁니다.
- `ui.render()`가 반환한 `DrawData`를 `ui.fonts`의 폰트 아틀라스로 그립니다.

코어는 윈도우 시스템이나 그래픽스 API에 의존하지 않습니다.
이 저장소의 백엔드가 기준 구현입니다: [SDL 백엔드](#sdl-백엔드), [OpenGL 백엔드](#opengl-백엔드).

### 그리기 데이터

`ui.render()`는 `DrawData`를 반환합니다. 데이터는 `render()`를 다시 호출할 때까지 유효합니다.
정점마다 색이 있는 삼각형 목록과 공유 텍스처 하나로 이루어져 있습니다.

| 멤버 | 설명 |
|---|---|
| `vtx` | `DrawVert`: `pos`(`Vec2`), `uv`(`Vec2`), `col`(RGBA8, 가장 낮은 바이트가 빨강) |
| `idx` | `vtx`를 가리키는 32비트 인덱스 |
| `cmds` | `DrawCmd`: `clip`(`Rect`), `idx_offset`, `idx_count`. 인덱스 범위마다 해당 클립 사각형을 적용해 그립니다 |
| `display_size` | 창 좌표 기준 UI 크기 |

텍스처는 `ui.fonts`의 폰트 아틀라스입니다.

| 함수 | 설명 |
|---|---|
| `pixels()` | A8 픽셀, `width() * height()` 바이트 |
| `width()`, `height()` | 텍스처 크기 |
| `version()` | 픽셀이 바뀔 때마다 증가합니다. 값이 바뀌면 텍스처를 다시 업로드합니다 |
| `whiteUV()` | 흰색 텍셀의 UV. 텍스처가 없는 도형이 사용합니다 |

소스 알파와 소스 알파의 보수를 색에 쓰는 알파 블렌딩으로 그립니다.
텍셀은 글자의 알파를, 정점 색은 색을 제공합니다.

`<cx/gui/backend/software.h>`의 `cx::gui::software::render(data, atlas, image, clear)`는 이 과정의 CPU 구현입니다.
GPU 백엔드는 이 출력을 재현해야 합니다.

### 입력과 IME

`ui.io`의 다음 멤버를 매 프레임 설정합니다.

| 멤버 | 설명 |
|---|---|
| `display_size` | 창 좌표 기준 창 크기 |
| `dt` | 프레임 시간(초) |
| `mouse_pos` | 마우스 위치 |
| `mouse_down[3]` | 왼쪽, 오른쪽, 가운데 버튼 |
| `mouse_wheel`, `mouse_wheel_x` | 해당 프레임의 휠 이동량. 세로 값이 양수이면 위로 스크롤합니다 |
| `shift`, `ctrl` | 보조 키. macOS에서 `ctrl`은 `Cmd`입니다 |
| `clipboard_get`, `clipboard_set` | 클립보드 함수. 없으면 복사와 붙여넣기가 라이브러리 안에서만 동작합니다 |

키보드 입력은 다음 함수로 전달합니다.

| 함수 | 설명 |
|---|---|
| `addUtf8(text)`, `addChar(cp)` | 확정된 텍스트 |
| `addKey(key)` | 키 입력. 키 반복도 입력으로 셉니다 |
| `setComposition(text, cursor)` | IME가 조합 중인 텍스트와 글자 단위 캐럿 위치 |

- 키는 `Backspace`, `Delete`, `Left`, `Right`, `Up`, `Down`, `Home`, `End`, `Enter`, `Escape`, `Tab`입니다.
- `A`, `C`, `V`, `X`, `Z`, `Y`는 `ctrl`이 눌린 동안에만 보냅니다.
- 키 이벤트 시점의 Shift와 Ctrl 상태를 그 이벤트를 처리하는 프레임까지 유지합니다. 그렇지 않으면 빠른 `Ctrl+Z`가 사라집니다.
- 텍스트가 확정되면 조합을 비웁니다: `io.composition.clear()`.
- `ui.wantTextInput()`이 `true`인 동안에만 플랫폼의 텍스트 입력을 시작하고, 후보 창을 `ui.imeRect()`에 배치합니다.
- `ui.wantCaptureMouse()`와 `ui.wantCaptureKeyboard()`는 UI가 입력을 사용하는지 알려 줍니다. `true`이면 입력을 애플리케이션에 전달하지 않습니다.

### 코어와 백엔드

| 작업 | 코어 | 백엔드 |
|---|---|---|
| 휠 | 방향을 정합니다. 예를 들어 `Shift`와 휠은 가로로 스크롤합니다 | 휠 값을 전달합니다 |
| 커서 모양 | `ui.cursor()`로 정합니다 | 창에 적용합니다 |
| IME 조합 | 조합 중인 텍스트를 텍스트 필드에 그립니다 | 플랫폼에서 받아 `setComposition`으로 보냅니다 |
| 텍스트 입력 상태와 후보 창 | `wantTextInput()`과 `imeRect()`를 알려 줍니다 | 텍스트 입력을 시작하고 멈추며 창을 배치합니다 |
| 클립보드 | `clipboard_get`과 `clipboard_set`을 호출합니다 | 시스템 클립보드에 연결합니다 |
| 실행 취소와 다시 실행 | 기록을 유지합니다 | `Ctrl+Z`와 `Ctrl+Y`를 키로 보냅니다 |
