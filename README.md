# cx::gui

런타임 없는 C++20 GUI 라이브러리 프로토타입. Dear ImGui처럼 코드 몇 줄로 UI를 만들 수 있고,
**위젯 디자인은 CSS 비슷한 문법이나 C++ API로 바꿀 수 있어요.**

```cpp
ui.newFrame();
ui.begin("Settings");
if (ui.button("Save", {.cls = "primary"})) save();
ui.checkbox("Anti-aliasing", aa);
ui.slider("Volume", volume, 0.f, 1.f);
ui.inputText("Name", name);
ui.end();
const cx::gui::DrawData& d = ui.render();   // 삼각형 목록. 어떤 렌더러로든 그릴 수 있어요
```

| 다크 | 라이트 |
|---|---|
| ![dark](docs/01_dark.png) | ![light](docs/04_light.png) |
| 텍스트 선택, 리스트 박스, 여러 줄 입력 | 줄바꿈과 실행 취소 |
| ![editor](docs/09_editor_select_all.png) | ![wrap](docs/12_notes_wrap_undo.png) |

## 빌드

```
cmake -S . -B build -G Ninja
cmake --build build
./build/cx_gui_test_core        # 코어 테스트 (283개)
./build/cx_gui_test_gl          # OpenGL 백엔드 테스트 (26개). 창 없이 EGL로 GL 3.3 core와 ES 3.0 컨텍스트를 만들어 CPU 렌더러와 픽셀을 비교해요
./build/cx_gui_screenshot out   # 창 없이 PNG 스크린샷 생성
./build/cx_gui_demo             # 창 데모 (SDL2 필요). examples/theme_custom.css를 저장하면 바로 반영돼요
./build/cx_gui_demo --gl        # 같은 데모를 OpenGL 백엔드로 그려요
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp            # 화면 없는 환경에서 이벤트 경로 검증
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp   # 같은 검증을 GL 경로로 (Mesa 소프트웨어 GL이면 돼요)
```

## 내 프로젝트에서 쓰기

```cmake
add_subdirectory(external/gui)                           # 또는 FetchContent로 가져와도 돼요
target_link_libraries(my_app PRIVATE cx::gui cx::gui_gl) # 필요한 백엔드만 고르면 돼요
```
```cpp
#include <cx/gui/gui.h>
using namespace cx::gui;       // 또는 cx::gui::Context 처럼 직접 써요
```
| CMake 타깃 | 내용 | 헤더 |
|---|---|---|
| `cx::gui` | 코어 (위젯, 스타일, 레이아웃, 글자). 플랫폼/GPU 의존 없음 | `<cx/gui/gui.h>` |
| `cx::gui_gl` | OpenGL 3.3 core / ES 3.0 렌더러 | `<cx/gui/backend/opengl.h>` |
| `cx::gui_sdl2` | SDL2 창, 입력, IME, 클립보드 (SDL2가 있을 때만) | `<cx/gui/backend/sdl2.h>` |
| `cx::gui_software` | CPU 래스터라이저 (테스트, 스크린샷) | `<cx/gui/backend/software.h>` |

- 다른 프로젝트에 하위 디렉터리로 넣으면 예제와 테스트는 빌드되지 않아요 (최상위 프로젝트일 때만 켜져요). 켜려면 `-DCX_GUI_BUILD_EXAMPLES=ON -DCX_GUI_BUILD_TESTS=ON`이에요.
- 매크로와 CMake 옵션은 모두 `CX_GUI_` 접두사를 써요 (`CX_GUI_BUILD_SDL2`, `CX_GUI_FONT` 등).

폰트는 라이브러리에 포함되어 있지 않아요. `examples/font_search.h`가 시스템 폰트를 찾고,
`CX_GUI_FONT=/path/font.ttf`로 직접 지정할 수 있어요. 한글은 한글 폰트를 추가로 `addFontFromFile`하면 돼요.

## 스크롤과 창 크기 조절

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});   // 200px을 넘으면 스크롤
ui.begin("Panel", {.resizable = false});               // 크기 조절 끄기
```
- 창은 기본적으로 내용에 맞춰 높이가 자동으로 정해져요. `max_height`를 주면 그 높이까지만 커지고, 넘치면 스크롤돼요.
- **우하단 모서리**(가로+세로), **오른쪽 가장자리**(가로), **아래 가장자리**(세로)를 잡고 크기를 바꿀 수 있어요.
  크기를 직접 바꾼 방향은 그 값으로 고정되고, 바꾸지 않은 방향은 계속 자동이에요. 최소 크기는 폭 160(`min_width`), 높이 제목줄+40이에요.
- 스크롤은 마우스 휠(부드럽게 이동), 스크롤바 드래그, 스크롤바 트랙 클릭(점프)을 지원해요.
  화면 밖으로 밀려난 위젯은 보이지도, 클릭되지도 않아요.
- 마우스 커서 모양은 `ui.cursor()`로 읽어요 (`Arrow, IBeam, ResizeEW, ResizeNS, ResizeNWSE`). SDL 백엔드는 자동으로 적용해요.
- `ui.windowInfo("제목", info)`로 창의 위치, 크기, 스크롤 값을 읽을 수 있어요 (레이아웃 저장/복원용).
- 스타일: `scrollbar`(`background`=트랙, `accent`=손잡이, `size`=폭, `padding`=여백), `grip`(`mark`=점 색, `size`=잡는 영역).

## 하위 스크롤 영역, 리스트 박스, 가로 스크롤

```cpp
ui.beginChild("log", {0, 120});            // 폭 0 = 한 줄 가득, 높이 120. 넘치면 스크롤바가 생겨요
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();                              // 안에 어떤 위젯이든 넣을 수 있고, 중첩도 돼요

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);   // 선택이 바뀌면 true
```
- **가로 스크롤**은 창, 하위 영역, 여러 줄 입력창 모두 내용이 넓으면 자동으로 생겨요.
  휠 한 칸은 48px이고, `Shift+휠`이나 가로 휠(`io.mouse_wheel_x`)로 옆으로 움직여요. 세로로 못 움직이는 영역은 일반 휠도 옆으로 가요.
- 휠은 마우스 아래에서 **더 움직일 수 있는 가장 안쪽 영역**이 받아요. 끝에 닿으면 바깥 영역(창)으로 넘어가요.
- 리스트 박스는 클릭하면 포커스를 받고, 그다음부터 `↑ ↓ Home End`로 선택을 옮겨요 (선택 항목은 자동으로 화면 안으로 스크롤돼요).
- 스타일: `child`, `list`, `item`(`item:checked`가 선택된 행), `scrollbar`.

## 텍스트 입력

```cpp
ui.inputText("Name", name);                        // 한 줄
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});                 // 여러 줄: 긴 줄은 단어 단위로 줄바꿈돼요
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});  // 코드처럼 줄바꿈 없이 옆으로 스크롤
```
| 기능 | 동작 |
|---|---|
| 선택 | 마우스 드래그, 더블클릭=단어, 트리플클릭=줄(한 줄 입력은 전체), `Shift+클릭`, `Shift+방향키` |
| 복사/붙여넣기 | `Ctrl+A / C / X / V`. 한 줄 입력에 붙이면 줄바꿈과 탭은 공백이 돼요 |
| 실행 취소 | `Ctrl+Z`, 다시 실행은 `Ctrl+Shift+Z` 또는 `Ctrl+Y`. 연속 타이핑과 연속 Backspace/Delete는 한 단계로 묶이고(1.5초 넘게 쉬거나 캐럿을 옮기면 끊겨요), 되돌리면 선택 영역도 복원돼요. 최대 200단계. 앱이 `value`를 직접 바꾸면 기록을 버려요 |
| 줄바꿈 | 단어 경계에서 끊고, 필드보다 긴 단어는 글자 사이에서 끊어요. 줄바꿈된 줄에서 `End`는 그 줄 끝에 머물고, 트리플클릭은 줄 하나가 아니라 문단 전체를 선택해요. 복사하면 줄바꿈이 끼어들지 않아요 |
| 단어 단위 | `Ctrl+←/→`, `Ctrl+Backspace/Delete` |
| 여러 줄 | `↑ ↓`는 가로 위치(픽셀)를 기억해요. `Home/End`=줄, `Ctrl+Home/End`=문서 |
| 한글 조합 | 조합 중인 글자(preedit)가 캐럿 위치에 밑줄로 표시돼요. 조합 중에는 편집 키를 IME에 맡겨요 |
| 스타일 | `input`의 `selection` 색 (`selection: alpha(var(--accent), 0.40)`) |

백엔드가 해야 할 일 (SDL2 백엔드는 이미 해요):
- `io.shift`, `io.ctrl`(macOS는 Cmd) 채우기, `Ctrl+A/C/V/X/Z/Y`와 방향키를 `io.addKey`로 전달하기. 키 이벤트가 온 프레임에는 그때의 Shift/Ctrl이 유지돼야 해요 (빠르게 누르고 뗀 `Ctrl+Z`가 사라지지 않게 SDL 백엔드는 이벤트 시점의 값을 붙잡아 둬요)
- 조합 중인 글자를 `io.setComposition(text, 커서)`로, 확정된 글자를 `io.addUtf8`로 전달하고 확정 때 조합을 비우기
- `ui.wantTextInput()`이 true일 때만 플랫폼 텍스트 입력(IME)을 켜고, 후보창 위치는 `ui.imeRect()`에 맞추기
- 클립보드는 `io.clipboard_get / clipboard_set`에 연결하기 (안 하면 라이브러리 안에서만 복사돼요)

## OpenGL 백엔드

`include/cx/gui/backend/opengl.h`의 `cx::gui::gl::Renderer` 하나로 OpenGL 3.3 core와 OpenGL ES 3.0에서 그려요.
**GL 헤더도, GL 라이브러리 링크도 필요 없고** 함수 로더만 넘기면 돼요. 그래서 SDL, GLFW, EGL, 게임 엔진 어디에든 붙어요.

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });   // GL 컨텍스트가 현재 상태여야 해요
// ES라면: gl.init(loader, {.glsl_version = "#version 300 es"});

// 매 프레임
ui.newFrame();  /* ...위젯... */
const cx::gui::DrawData& d = ui.render();
gl.render(d, ui.fonts, framebuffer_width, framebuffer_height);   // 지금 바인딩된 프레임버퍼에 그려요
```
- **HiDPI**: UI는 창 좌표로 계속 동작하고, 프레임버퍼 크기(픽셀)만 넘기면 알아서 확대해요. 글자를 더 부드럽게 보이려면 `{.linear_filter = true}`예요.
- **엔진에 넣을 때**: 건드리는 GL 상태(프로그램, VAO, 버퍼, 텍스처 유닛, 블렌드, 시저, 뷰포트, 깊이/컬/스텐실, 색 마스크, 픽셀 저장 상태)를 전부 저장했다가 복원해요. 엔진 프레임 중간에 호출해도 돼요.
- SDL2 창에 쓸 때는 `sdl2::Backend backend(win)`처럼 렌더러 없이 만들고, `backend.finishFrame(ui)`가 돌려주는 `DrawData`를 `gl.render()`에 넘겨요 (`examples/sdl_demo.cpp`의 `--gl` 경로).
- 알파는 일반(straight) 알파로 섞고 대상 알파도 누적해서, 투명 프레임버퍼에 그려도 맞게 합성돼요.

## 디자인 바꾸기

세 가지 방법이 있고 같은 규칙 체계를 써요.

**1. CSS 파일** (재컴파일 없이 라이브 리로드)

```css
:root { --accent: #ff5fa2; }                       /* 변수 하나로 전체 색 변경 */
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26;         /* 위→아래 그라디언트 */
              border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }       /* 상태: hover active focus disabled checked */
```
```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");   // 뒤에 추가한 것이 앞의 것을 덮어써요
ui.style.reloadIfChanged();         // 매 프레임 호출하면 파일 저장 시 자동 반영
```

**2. C++ 코드**

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
```

**3. 위젯마다 클래스 지정**: `ui.button("Delete", {.cls = "danger"})` → CSS의 `button.danger`

| 속성 | 의미 |
|---|---|
| `background` | 색 1개(단색) 또는 2개(위→아래 그라디언트) |
| `border` | `폭 색` (예: `1 #444`), `border-width`, `border-color`도 가능 |
| `radius` | 모서리 반경 |
| `shadow` | `x y blur spread 색` (blur 0 + spread는 포커스 링으로 쓸 수 있어요) |
| `color` / `accent` / `mark` / `selection` | 글자색 / 채움색(슬라이더, 캐럿) / 체크·화살표 색 / 텍스트 선택 영역 색 |
| `padding` | `가로 세로` |
| `font-size`, `height`, `size`, `spacing` | 글자 크기, 높이, 체크박스 크기, 간격 |
| `transition` | 상태 전환 애니메이션 시간 (`0.14`, `200ms`) |

색: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(색, 0.5)`, `transparent`, `var(--이름)`.
위젯 이름: `window title label button checkbox slider input progress separator header scrollbar grip child list item`

## 구조

```
include/cx/gui/*.h, src/               include/cx/gui/backend/*.h, backends/
 core (플랫폼/GPU 의존 없음)           software  CPU 래스터라이저 → PNG (테스트, 스크린샷, 기준 출력)
 types, font(stb_truetype),            opengl    GL 3.3 core / ES 3.0 렌더러 (로더만 넘기면 돼요)
 draw(삼각형 목록), style, context     sdl2      창, 입력, IME, 클립보드, 커서 (+ SDL_Renderer로 그리기)
```
코어의 출력은 `DrawData`(정점 색상 삼각형 + 아틀라스 텍스처 1장)뿐이라서, 게임 엔진에 넣을 때는
`DrawData`를 엔진의 렌더러로 그리고 `io`만 채워주면 돼요. `wantCaptureMouse()`로 입력을 UI가 쓰는지 알 수 있어요.

## 디버깅할 때 코드를 넣을 위치

| 증상 | 넣을 위치 |
|---|---|
| 클릭/호버가 안 먹어요 | `src/context.cpp` `Context::behavior()` 맨 위. `hovered_window_`, `r`, `io.mouse_pos`, `active_id_`를 출력해요 |
| 스크롤 위치/범위가 이상해요 (창, 하위 영역, 입력창 공통) | `src/scroll.cpp` `Context::scrollEnd()` 맨 위에서 `view`, `content`를 출력하고, 계산 직후 `s.max_x`, `s.max_y`를 출력해요. 창의 `content` 값은 `Context::end()`(`src/context.cpp`)의 `content_h`, `content_w` 계산 직후에 찍어요 |
| 휠이 엉뚱한 영역을 움직여요 | `Context::newFrame()`(`src/context.cpp`)에서 `wheel_target_`을 정하는 루프(`if (can)` 줄) 바로 앞에서 `r.id`, `r.visible`, `can`을 출력해요. 영역 등록은 `registerWheelRegion()`(`src/scroll.cpp`)이에요 |
| 스크롤바 드래그가 안 돼요 | `Context::scrollBegin()`(`src/scroll.cpp`)의 `in.pressed` 줄에서 `s.hit_v`/`s.hit_h`와 `io.mouse_pos`를 출력해요 (영역은 지난 프레임에 저장한 값이에요) |
| 하위 영역/리스트의 행이 클릭 안 돼요 | `Context::behavior()` 맨 위에서 `r`와 `w.content_clip`을 같이 출력해요. 행이 `content_clip` 밖이면 클릭이 막혀요 (행 사이 2px 간격도 클릭이 안 되는 자리예요) |
| 텍스트 선택/캐럿 위치가 어긋나요 | `src/textedit.cpp` `caretFromMouse` 람다에서 `m.x - originX()`와 반환 바이트 위치를 출력하고, 키보드 입력은 `// ---- keyboard` 블록 맨 위에서 `frame_keys_[]`와 `io.ctrl`, `io.shift`를 출력해요 |
| 줄바꿈 위치가 이상하거나 캐럿이 엉뚱한 줄에 그려져요 | `src/textedit.cpp`의 `wrapLogical()` 끝(`out.push_back` 직전)에서 `pos`, `cut`, `cur`, `width`를 출력해요. 캐럿 줄은 `caretLineOf` 람다에서 `caret`, `ws.eol_pos`, `k`를 출력해요 (줄 끝 표시 `eol_pos`가 캐럿이 움직일 때마다 지워지는지가 핵심이에요) |
| Ctrl+Z가 안 먹어요 | `textEdit()`의 `if (ctrl) {` 줄 바로 앞에서 `ctrl`, `shift`, `key(Key::Z)`, `ws.undo.size()`를 출력해요. `ctrl`이 0이면 백엔드가 Shift/Ctrl을 못 채운 거고, `ws.undo.size()`가 0이면 `apply()`가 기록을 못 쌓은 거예요 |
| 한글 조합이 안 보여요/겹쳐요 | 백엔드에서 `io.setComposition()` 호출 직전(SDL은 `backends/sdl2.cpp`의 `SDL_TEXTEDITING` 케이스)에 `e.edit.text`를 출력하고, 코어에서는 `textEdit()`의 `const bool composing` 줄에서 `io.composition`을 출력해요 |
| 크기 조절이 안 잡혀요 | `Context::begin()`의 `zones[]` 루프 안에서 `z.r`와 `in.hovered`를 출력 (영역은 지난 프레임의 창 크기 기준이에요) |
| 겹친 창에서 엉뚱한 창이 반응해요 | `Context::newFrame()`의 "topmost window under the mouse" 루프 직후 `hovered_window_` 출력 |
| 위젯 위치/크기가 이상해요 | `Context::allocate()` 끝에서 `r`, `w.line_top`, `w.line_h` 출력 |
| 스타일이 안 바뀌어요 | `StyleSheet::resolve()` 끝에서 `hits.size()`와 `s.background` 출력, `ui.style.errors()` 확인 |
| 모양이 깨져요 | 소프트웨어 렌더러로 PNG를 저장해 비교해요 (`build/cx_gui_screenshot`). GPU 백엔드 문제인지 코어 문제인지 바로 갈려요. GL 쪽은 `./build/cx_gui_test_gl out`이 CPU/GL 이미지를 `out/gl_parity_*.png`로 저장해요 |
| GL로 그리면 아무것도 안 보여요 | `backends/opengl.cpp`의 `Renderer::render()` 맨 위에서 `m.ready`, `fb_w`, `fb_h`, `d.vtx.size()`, `d.display_size`를 출력하고, `glDrawElements` 바로 앞에서 `glGetError()`와 시저(scissor) 값(`x0, fb_h - y1, x1 - x0, y1 - y0`)을 출력해요. 첫 프레임만 보이고 그다음부터 안 보이면 텍스처 바인딩(`uploadAtlas`)을 의심하세요 |
| GL 셰이더가 컴파일 안 돼요 | `gl.init()`이 false면 `gl.error()`에 셰이더 로그가 들어 있어요. ES는 `glsl_version`을 `"#version 300 es"`로 줘야 해요 |
| 글자가 안 보여요/네모로 나와요 | `FontAtlas::glyph()`에서 `gi`(글리프 번호)가 0이면 폰트에 그 글자가 없는 거예요 |

## 아직 없는 것 (프로토타입 범위 밖)

IME 후보창을 UI가 직접 그리기(OS 창을 써야 해요), 아주 긴 텍스트의 줄바꿈 계산 캐시(지금은 매 프레임 다시 계산해요),
양방향(RTL) 텍스트, 콤보박스/탭/트리/테이블, 접근성, HiDPI 폰트 스케일(지금은 흐리게 확대돼요), Vulkan/D3D/Metal 백엔드
(OpenGL은 있어요; 나머지는 ImGui 백엔드를 어댑터로 붙이는 방안이 있어요), 폰트 아틀라스 확장(1024² 고정), 기본 내장 폰트, C ABI.
