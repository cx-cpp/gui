[English](README.md) | 한국어

# gui

런타임이 필요 없는 C++20 GUI 라이브러리(프로토타입)입니다. 몇 줄의 코드로 UI를 만들 수 있고,
**모든 위젯의 디자인을 CSS 같은 규칙이나 C++ API로 바꿀 수 있습니다.**

```cpp
ui.newFrame();
ui.begin("Settings");
if (ui.button("Save", {.cls = "primary"})) save();
ui.checkbox("Anti-aliasing", aa);
ui.slider("Volume", volume, 0.f, 1.f);
ui.inputText("Name", name);
ui.end();
const cx::gui::DrawData& d = ui.render();   // 삼각형 목록입니다. 어떤 렌더러로든 그릴 수 있습니다
```

| 다크 | 라이트 |
|---|---|
| ![dark](docs/01_dark.png) | ![light](docs/04_light.png) |
| 텍스트 선택, 리스트 박스, 여러 줄 입력 | 자동 줄바꿈과 실행 취소 |
| ![editor](docs/09_editor_select_all.png) | ![wrap](docs/12_notes_wrap_undo.png) |

## 빌드

```
cmake -S . -B build -G Ninja
cmake --build build
./build/cx_gui_test_core        # 코어 테스트 (283개 검사)
./build/cx_gui_test_gl          # OpenGL 백엔드 테스트 (26개 검사): EGL로 화면 없는 GL 3.3 core와 ES 3.0 컨텍스트를 만들고
                                # CPU 래스터라이저의 출력과 픽셀 단위로 비교합니다
./build/cx_gui_screenshot out   # 창 없이 PNG 스크린샷을 저장합니다
./build/cx_gui_demo             # 창 데모 (SDL3, SDL3가 없으면 SDL2). examples/theme_custom.css를 저장하면 스타일이 바로 다시 적용됩니다
./build/cx_gui_demo_sdl2        # 같은 데모의 SDL2 버전 (SDL3와 SDL2가 모두 있을 때만 빌드됩니다)
./build/cx_gui_demo --gl        # 같은 데모를 OpenGL 백엔드로 그립니다
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp            # 디스플레이가 없는 머신에서 이벤트 경로를 검증합니다
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp   # 같은 검증을 GL 경로로 합니다 (Mesa 소프트웨어 GL 등이 필요합니다)
```

### Windows

창 데모를 빌드하려면 Visual Studio 2022("C++를 사용한 데스크톱 개발" 워크로드), CMake 3.21 이상, SDL3(또는 SDL2)가 필요합니다.
코어, CPU 래스터라이저, 테스트, `cx_gui_screenshot`은 다른 것이 필요 없습니다.

```
:: vcpkg로 SDL3 설치 (SDL2를 쓰려면 sdl2:x64-windows)
vcpkg install sdl3:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
build\Release\cx_gui_demo.exe            :: SDL_Renderer 경로
build\Release\cx_gui_demo.exe --gl       :: OpenGL 경로
ctest --test-dir build -C Release         :: 코어 테스트 (EGL을 쓰는 GL 테스트는 Windows에서 건너뜁니다)
```

SDL 공식 개발용 zip(VC)을 쓰는 경우에는 툴체인 파일 대신 `-DSDL3_DIR=C:/SDL3-3.x.y/cmake`
(또는 `-DSDL2_DIR=C:/SDL2-2.x.y/cmake`)를 지정합니다. `SDL3.dll`(또는 `SDL2.dll`)은 빌드할 때 데모 실행 파일 옆으로 복사됩니다.
cx::gui 라이브러리는 정적 라이브러리이므로, 데모에 필요한 DLL은 Visual C++ 런타임을 제외하면 이것 하나뿐입니다.
데모는 `C:/Windows/Fonts`에서 Segoe UI와 맑은 고딕을 찾습니다. 다른 폰트를 쓰려면 `CX_GUI_FONT`에 폰트 파일 경로를 지정합니다.
소스는 UTF-8이므로 빌드가 MSVC에 `/utf-8`을 전달합니다. 64비트 Windows만 고려했습니다. OpenGL 함수 포인터가 `APIENTRY` 없이 선언되어 있기 때문입니다.

## 빠른 시작: 새 프로젝트

내 프로그램을 담을 빈 폴더에서 시작합니다.

```
hello_gui/
  CMakeLists.txt
  main.cpp
  external/gui/        <- 이 라이브러리 (1단계의 방법 A 또는 B)
```

### 1. 라이브러리 가져오기 (하나를 고릅니다)

**A. 프로젝트 안으로 clone합니다.** 이 라이브러리는 선택 사항인 SDL 외에 다른 의존성이 없습니다.

```
cd hello_gui
git clone https://github.com/cx-cpp/gui external/gui
```

**B. git 서브모듈로 추가합니다.** 내 저장소에 사용하는 버전이 기록됩니다.

```
cd hello_gui
git submodule add https://github.com/cx-cpp/gui external/gui
```

내 프로젝트를 새로 clone할 때는 `git clone --recurse-submodules <url>`로 서브모듈까지 받습니다
(이미 clone했다면 `git submodule update --init`).

**C. CMake가 내려받게 합니다.** clone도 `external/` 폴더도 필요 없습니다. 아래 `CMakeLists.txt`를 참고하세요.

### 2. `CMakeLists.txt`

방법 A나 B를 쓸 때:

```cmake
cmake_minimum_required(VERSION 3.21)
project(hello_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)               # 내 코드도 C++20이 필요합니다 (라이브러리 헤더가 C++20을 씁니다)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/gui)           # cx::gui, cx::gui_sdl3 등을 정의합니다

add_executable(hello_gui main.cpp)
target_link_libraries(hello_gui PRIVATE cx::gui cx::gui_sdl3)
```

방법 C를 쓸 때는 `add_subdirectory` 줄을 아래로 바꿉니다.

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui.git
  GIT_TAG main                           # 같은 결과를 재현하려면 여기에 커밋 해시를 고정합니다
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(gui)
```

링크할 타깃은 다음과 같습니다(전체 목록은 아래 표에 있습니다). `cx::gui`는 항상 필요합니다. 창, 입력, IME가 필요하면 `cx::gui_sdl3`
(또는 `cx::gui_sdl2`)를, OpenGL로 그리려면 `cx::gui_gl`을 추가합니다. 자체 엔진에 쓸 `DrawData`만 만들 때는 `cx::gui`만 링크합니다.

Windows에서는 SDL DLL도 실행 파일 옆으로 복사합니다 (이 라이브러리는 자체 데모에서 이 작업을 해 줍니다).

```cmake
if(WIN32)
  add_custom_command(TARGET hello_gui POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:hello_gui> $<TARGET_FILE_DIR:hello_gui>
    COMMAND_EXPAND_LISTS)
endif()
```

### 3. `main.cpp`

버튼 하나가 있는 창입니다. SDL_Renderer로 그립니다.

```cpp
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

int main(int argc, char** argv) {
    const char* font = argc > 1 ? argv[1] : std::getenv("CX_GUI_FONT");  // .ttf / .otf 파일 경로
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    SDL_Window* win = SDL_CreateWindow("hello", 480, 300, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    SDL_Renderer* ren = SDL_CreateRenderer(win, nullptr);

    cx::gui::Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: hello_gui <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(cx::gui::theme::dark());
    cx::gui::sdl3::Backend backend(win, ren);

    int clicks = 0;
    for (bool running = true; running;) {
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            backend.processEvent(ui, e);
        }
        backend.newFrame(ui);
        ui.newFrame();
        if (ui.begin("Hello")) {
            if (ui.button("Click me")) ++clicks;
            ui.label("Clicked " + std::to_string(clicks) + " times");
            ui.end();
        }
        SDL_SetRenderDrawColor(ren, 11, 12, 15, 255);
        SDL_RenderClear(ren);
        backend.render(ui);
        SDL_RenderPresent(ren);
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
```

### 4. 빌드와 실행

```
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/SDL3    # SDL3가 시스템 전체에 설치되어 있지 않을 때만 prefix가 필요합니다
cmake --build build
./build/hello_gui /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf    # .ttf 또는 .otf 파일이면 됩니다
```

vcpkg로 SDL3를 설치한 Windows(`vcpkg install sdl3:x64-windows`)에서는 Visual Studio 명령 프롬프트에서 실행합니다.

```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
build\Release\hello_gui.exe C:\Windows\Fonts\malgun.ttf
```

### 동작하지 않을 때

| 메시지 | 원인과 해결 |
|---|---|
| `Target "hello_gui" links to: cx::gui_sdl3 ... but the target was not found` (CMake는 여러 줄로 출력합니다) | SDL3를 찾지 못해 SDL3 백엔드를 건너뛴 경우입니다. CMake 출력에서 `SDL3 not found: skipping cx_gui_sdl3`를 찾은 뒤 `-DCMAKE_PREFIX_PATH=<SDL3 설치 폴더>`(또는 `-DSDL3_DIR=<SDL3Config.cmake가 있는 폴더>`)를 지정합니다. SDL2를 대신 쓰려면 `cx::gui_sdl2`를 링크하고 `<cx/gui/backend/sdl2.h>`를 include합니다. |
| `usage: hello_gui <font.ttf>` | 라이브러리에는 폰트가 포함되어 있지 않습니다. 첫 번째 인자로 폰트 파일을 주거나 `CX_GUI_FONT`를 설정합니다. 한글을 표시하려면 한글이 있는 폰트(Windows는 `malgun.ttf`, Linux는 NanumGothic 등)를 씁니다. |
| 라이브러리 헤더에서 컴파일 오류, 예: `defaulted 'operator==' ... only available with '-std=c++20'` | 내 프로젝트가 C++20보다 낮은 표준으로 컴파일되고 있습니다. `CMAKE_CXX_STANDARD`를 20 이상으로 설정합니다. |
| MSVC에서 내 소스의 한글 문자열이 깨짐 | `CMakeLists.txt`에 `if(MSVC) add_compile_options(/utf-8) endif()`를 추가합니다. 라이브러리는 자기 파일에만 이 옵션을 줍니다. |

## 프로젝트에서 사용하기

```cmake
add_subdirectory(external/gui)                           # 또는 FetchContent로 가져옵니다
target_link_libraries(my_app PRIVATE cx::gui cx::gui_gl) # 필요한 백엔드만 링크합니다
```
```cpp
#include <cx/gui/gui.h>
using namespace cx::gui;       // 또는 cx::gui::Context처럼 풀어서 씁니다
```

코드에서 네임스페이스는 `cx::gui`입니다. `cx` 접두사는 다른 라이브러리와 이름이 겹치지 않게 해 줍니다.

| CMake 타깃 | 내용 | 헤더 |
|---|---|---|
| `cx::gui` | 코어: 위젯, 스타일, 레이아웃, 텍스트. 플랫폼이나 GPU에 의존하지 않습니다 | `<cx/gui/gui.h>` |
| `cx::gui_gl` | OpenGL 3.3 core / ES 3.0 렌더러 | `<cx/gui/backend/opengl.h>` |
| `cx::gui_sdl3` | SDL3 창, 입력, IME, 클립보드 (SDL3를 찾았을 때만 빌드됩니다) | `<cx/gui/backend/sdl3.h>` |
| `cx::gui_sdl2` | SDL2용으로 같은 기능 (SDL2를 찾았을 때만 빌드됩니다) | `<cx/gui/backend/sdl2.h>` |
| `cx::gui_software` | CPU 래스터라이저 (테스트, 스크린샷) | `<cx/gui/backend/software.h>` |

- 이 라이브러리를 다른 프로젝트의 하위 디렉터리로 추가하면 예제와 테스트는 빌드되지 않습니다. 최상위 프로젝트일 때만 켜지며, 명시적으로 켜려면 `-DCX_GUI_BUILD_EXAMPLES=ON -DCX_GUI_BUILD_TESTS=ON`을 지정합니다.
- 모든 매크로와 CMake 옵션은 `CX_GUI_` 접두사를 씁니다 (`CX_GUI_BUILD_SDL3`, `CX_GUI_BUILD_SDL2`, `CX_GUI_FONT` 등).

라이브러리에는 폰트가 포함되어 있지 않습니다. `examples/font_search.h`가 시스템 폰트를 찾고,
`CX_GUI_FONT=/path/font.ttf`로 직접 지정할 수 있습니다. 한글을 표시하려면 `addFontFromFile`로 한글 폰트를 추가합니다.

## 스크롤과 창 크기 조절

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});   // 200 px를 넘으면 스크롤됩니다
ui.begin("Panel", {.resizable = false});               // 크기 조절을 끕니다
```
- 창의 높이는 기본적으로 내용을 따라갑니다. `max_height`를 주면 그 높이까지만 커지고, 넘치는 내용은 스크롤됩니다.
- 창은 **오른쪽 아래 모서리**(양방향), **오른쪽 가장자리**(너비), **아래 가장자리**(높이)를 드래그해서 크기를 조절합니다.
  사용자가 조절한 방향은 그 값으로 고정되고, 조절하지 않은 방향은 계속 자동입니다. 최소 크기는 너비 160 px(`min_width`), 높이는 제목줄 + 40 px입니다.
- 스크롤은 마우스 휠(부드럽게), 스크롤바 드래그, 스크롤바 트랙 클릭(그 위치로 점프)으로 할 수 있습니다.
  화면 밖으로 스크롤된 위젯은 그려지지도 않고 클릭되지도 않습니다.
- 마우스 커서 모양은 `ui.cursor()`로 얻을 수 있습니다 (`Arrow, IBeam, ResizeEW, ResizeNS, ResizeNWSE`). SDL 백엔드는 이를 자동으로 적용합니다.
- `ui.windowInfo("Title", info)`는 창의 위치, 크기, 스크롤 오프셋을 돌려줍니다 (레이아웃을 저장하고 복원할 때 씁니다).
- 스타일: `scrollbar`(`background` = 트랙, `accent` = 손잡이, `size` = 너비, `padding` = 여백), `grip`(`mark` = 점 색, `size` = 잡는 영역).

## 하위 영역, 리스트 박스, 가로 스크롤

```cpp
ui.beginChild("log", {0, 120});            // 너비 0 = 한 줄 전체, 높이 120. 내용이 넘치면 스크롤바가 나타납니다
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();                              // 어떤 위젯이든 넣을 수 있고, 영역을 중첩할 수도 있습니다

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);   // 선택이 바뀌면 true를 돌려줍니다
```
- **가로 스크롤**은 내용이 보이는 영역보다 넓을 때 창, 하위 영역, 여러 줄 입력창에 자동으로 나타납니다.
  휠 한 칸은 48 px 스크롤됩니다. 옆으로 스크롤하려면 `Shift+휠`이나 가로 휠(`io.mouse_wheel_x`)을 씁니다. 세로로 스크롤할 수 없는 영역에서는 일반 휠도 옆으로 스크롤됩니다.
- 휠 입력은 **마우스 아래에서 그 방향으로 더 움직일 수 있는 가장 안쪽 영역**이 받습니다. 끝에 닿으면 입력이 바깥 영역(창)으로 넘어갑니다.
- 리스트 박스는 클릭하면 포커스를 받고, 그 뒤로는 `Up`, `Down`, `Home`, `End`로 선택을 옮기며 선택 항목이 화면 안으로 스크롤됩니다.
- 스타일: `child`, `list`, `item`(`item:checked`가 선택된 행), `scrollbar`.

## 텍스트 입력

```cpp
ui.inputText("Name", name);                        // 한 줄
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});                 // 여러 줄: 긴 줄은 단어 경계에서 줄바꿈됩니다
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});  // 코드용: 줄바꿈 없이 옆으로 스크롤됩니다
```
| 기능 | 동작 |
|---|---|
| 선택 | 마우스 드래그. 더블클릭은 단어, 트리플클릭은 문단(한 줄 입력에서는 전체) 선택. `Shift+클릭`, `Shift+방향키` |
| 복사 / 붙여넣기 | `Ctrl+A / C / X / V`. 한 줄 입력에 붙여넣으면 줄바꿈과 탭이 공백으로 바뀝니다 |
| 실행 취소 / 다시 실행 | 취소는 `Ctrl+Z`, 다시 실행은 `Ctrl+Shift+Z` 또는 `Ctrl+Y`. 연속 타이핑이나 연속 Backspace/Delete는 한 단계로 묶입니다(1.5초 넘게 쉬거나 캐럿을 옮기면 끊깁니다). 되돌리면 선택 영역도 복원됩니다. 기록은 최대 200단계이고, 앱이 `value`를 직접 바꾸면 버려집니다 |
| 자동 줄바꿈 | 단어 경계에서 줄바꿈하고, 필드보다 넓은 단어는 글자 사이에서 끊습니다. 줄바꿈된 줄에서 `End`를 누르면 그 줄 끝에 머물고, 복사할 때 줄바꿈 문자가 끼어들지 않습니다 |
| 단어 단위 편집 | `Ctrl+Left/Right`, `Ctrl+Backspace/Delete` |
| 여러 줄 | `Up`/`Down`은 가로 위치(픽셀)를 기억합니다. `Home`/`End`는 보이는 줄 기준이고, `Ctrl+Home`/`Ctrl+End`는 문서 전체 기준입니다 |
| 한글 조합 | 조합 중인 글자(preedit)가 캐럿 위치에 밑줄로 표시됩니다. 조합 중에는 편집 키를 IME에 맡깁니다 |
| 스타일 | `input`의 `selection` 색 (`selection: alpha(var(--accent), 0.40)`) |

백엔드가 해야 하는 일은 다음과 같습니다 (SDL3와 SDL2 백엔드는 이미 모두 합니다).
- `io.shift`와 `io.ctrl`(macOS는 Cmd)을 채우고, `Ctrl+A/C/V/X/Z/Y`와 방향키를 `io.addKey`로 전달합니다. 키 이벤트 시점의 Shift/Ctrl 상태는 그 키를 처리하는 프레임에서도 보여야 합니다. SDL 백엔드는 이벤트 시점의 상태를 유지하므로, 빠르게 눌렀다 뗀 `Ctrl+Z`도 사라지지 않습니다.
- 조합 중인 텍스트는 `io.setComposition(text, cursor)`로, 확정된 텍스트는 `io.addUtf8`로 전달하고, 텍스트가 확정되면 조합을 지웁니다.
- 플랫폼의 텍스트 입력(IME)은 `ui.wantTextInput()`이 true일 때만 시작하고, 후보창은 `ui.imeRect()` 위치에 둡니다.
- 클립보드를 `io.clipboard_get` / `io.clipboard_set`에 연결합니다. 연결하지 않으면 복사와 붙여넣기가 라이브러리 안에서만 동작합니다.

## OpenGL 백엔드

`cx::gui::gl::Renderer`(`include/cx/gui/backend/opengl.h`)는 OpenGL 3.3 core 또는 OpenGL ES 3.0으로 그립니다.
**링크할 때 GL 헤더도 GL 라이브러리도 필요 없습니다.** 함수 로더만 넘기면 되므로 SDL, GLFW, EGL, 게임 엔진 등 어디에서든 쓸 수 있습니다.

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });   // GL 컨텍스트가 current여야 합니다
// ES의 경우: gl.init(loader, {.glsl_version = "#version 300 es"});

// 매 프레임
ui.newFrame();  /* ...위젯... */
const cx::gui::DrawData& d = ui.render();
gl.render(d, ui.fonts, framebuffer_width, framebuffer_height);   // 현재 바인딩된 프레임버퍼에 그립니다
```
- **HiDPI**: UI는 계속 창 좌표로 동작합니다. 프레임버퍼 크기(픽셀)를 넘기면 출력이 자동으로 확대됩니다. 확대된 프레임버퍼에서 글자를 더 부드럽게 하려면 `{.linear_filter = true}`를 씁니다.
- **엔진에 넣기**: 렌더러가 바꾸는 모든 GL 상태(프로그램, VAO, 버퍼, 텍스처 유닛, 블렌딩, 시저, 뷰포트, 깊이/컬/스텐실, 색 마스크, 픽셀 저장 상태)를 저장했다가 복원하므로 엔진 프레임 중간에 호출해도 안전합니다.
- SDL 창과 함께 쓰려면 렌더러 없이 백엔드를 만들고(`sdl3::Backend backend(win)`, 또는 `sdl2::Backend`. 인터페이스는 같습니다) `backend.finishFrame(ui)`가 돌려주는 `DrawData`를 `gl.render()`에 넘깁니다 (`examples/sdl_demo.cpp`의 `--gl` 경로 참고).
- 색은 straight alpha로 블렌딩하고 대상 알파를 누적하므로, 투명 프레임버퍼에 그려도 올바르게 합성됩니다.

## 디자인 바꾸기

방법은 세 가지이고, 모두 같은 규칙 시스템을 씁니다.

CSS는 선택 사항입니다. 모든 위젯은 규칙 시스템에서 모양을 얻고, CSS 텍스트는 그 규칙을 쓰는 방법의 하나일 뿐입니다.
내장 `theme::dark()`와 `theme::light()`도 CSS로 쓰여 있습니다. 직접 CSS를 쓸 필요는 없습니다.
내장 테마를 추가하고, 바꾸고 싶은 것만 C++로 바꾸면 됩니다(아래 2번 방법). 테마를 하나도 주지 않으면 위젯에
배경과 테두리가 없고 글자와 표시만 그려집니다.

**1. CSS 파일** (다시 컴파일하지 않고 바로 반영됩니다)

```css
:root { --accent: #ff5fa2; }                       /* 변수 하나로 전체 색이 바뀝니다 */
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26;         /* 위에서 아래로 그라디언트 */
              border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }       /* 상태: hover active focus disabled checked */
```
```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");   // 나중에 추가한 규칙이 먼저 추가한 규칙을 덮어씁니다
ui.style.reloadIfChanged();         // 매 프레임 호출하면 저장된 변경을 자동으로 반영합니다
```

**2. C++ 코드**

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
```

**3. 위젯별 클래스**: `ui.button("Delete", {.cls = "danger"})`는 CSS의 `button.danger`에 해당합니다.

| 속성 | 의미 |
|---|---|
| `background` | 색 하나(단색) 또는 색 둘(위에서 아래로 그라디언트) |
| `border` | `너비 색` (예: `1 #444`). `border-width`와 `border-color`도 쓸 수 있습니다 |
| `radius` | 모서리 반지름 |
| `shadow` | `x y 블러 확산 색` (블러 0에 확산을 주면 포커스 링으로 쓸 수 있습니다) |
| `color` / `accent` / `mark` / `selection` | 글자색 / 채움색(슬라이더, 캐럿) / 체크 표시와 화살표 색 / 텍스트 선택 색 |
| `padding` | `가로 세로` |
| `font-size`, `height`, `size`, `spacing` | 글자 크기, 높이, 체크박스 크기, 간격 |
| `transition` | 상태가 바뀔 때 애니메이션 시간 (`0.14`, `200ms`) |

색 표기: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(색, 0.5)`, `transparent`, `var(--이름)`.
위젯 이름: `window title label button checkbox slider input progress separator header scrollbar grip child list item`

## 구조

```
include/cx/gui/*.h, src/               include/cx/gui/backend/*.h, backends/
 코어 (플랫폼/GPU 의존 없음)            software  CPU 래스터라이저 -> PNG (테스트, 스크린샷, 기준 출력)
 types, font (stb_truetype),           opengl    GL 3.3 core / ES 3.0 렌더러 (로더는 직접 넘깁니다)
 draw (삼각형 목록), style, context    sdl3/sdl2 창, 입력, IME, 클립보드, 커서 (+ SDL_Renderer로 그리기)
```
코어의 출력은 `DrawData`뿐입니다. 정점 색이 있는 삼각형과 아틀라스 텍스처 하나입니다. 게임 엔진에 통합하려면
`DrawData`를 엔진의 렌더러로 그리고 `io`를 채웁니다. `wantCaptureMouse()`는 UI가 마우스를 쓰고 있는지 알려 줍니다.

## 디버그 코드를 넣을 위치

| 증상 | 넣을 위치 |
|---|---|
| 클릭이나 hover가 안 됩니다 | `src/context.cpp`의 `Context::behavior()` 맨 위에서 `hovered_window_`, `r`, `io.mouse_pos`, `active_id_`를 출력합니다 |
| 스크롤 위치나 범위가 틀립니다 (창, 하위 영역, 입력창) | `src/scroll.cpp`의 `Context::scrollEnd()` 맨 위에서 `view`와 `content`를 출력하고, 계산 직후에 `s.max_x`와 `s.max_y`를 출력합니다. 창의 `content` 값은 `Context::end()`(`src/context.cpp`)에서 `content_h`와 `content_w`가 계산된 직후에 출력합니다 |
| 휠이 엉뚱한 영역을 스크롤합니다 | `src/context.cpp`의 `Context::newFrame()`에서 `wheel_target_`을 고르는 루프의 `if (can)` 줄 바로 앞에서 `r.id`, `r.visible`, `can`을 출력합니다. 영역은 `registerWheelRegion()`(`src/scroll.cpp`)에서 등록됩니다 |
| 스크롤바 드래그가 안 됩니다 | `Context::scrollBegin()`(`src/scroll.cpp`)의 `in.pressed` 줄에서 `s.hit_v`, `s.hit_h`, `io.mouse_pos`를 출력합니다 (영역은 이전 프레임에 저장된 값입니다) |
| 하위 영역이나 리스트의 행을 클릭할 수 없습니다 | `Context::behavior()` 맨 위에서 `r`와 `w.content_clip`을 함께 출력합니다. `content_clip` 밖의 행은 클릭할 수 없습니다 (행 사이 2 px 틈도 클릭되지 않습니다) |
| 텍스트 선택이나 캐럿 위치가 어긋납니다 | `src/textedit.cpp`의 `caretFromMouse` 람다에서 `m.x - originX()`와 반환되는 바이트 오프셋을 출력합니다. 키보드 입력은 `// ---- keyboard` 블록 맨 위에서 `frame_keys_[]`, `io.ctrl`, `io.shift`를 출력합니다 |
| 줄바꿈이 틀리거나 캐럿이 엉뚱한 줄에 그려집니다 | `src/textedit.cpp`의 `wrapLogical()` 끝(`out.push_back` 바로 앞)에서 `pos`, `cut`, `cur`, `width`를 출력합니다. 캐럿이 그려지는 줄은 `caretLineOf` 람다에서 `caret`, `ws.eol_pos`, `k`를 출력합니다 (핵심은 캐럿이 움직일 때마다 `eol_pos`가 지워지는지입니다) |
| Ctrl+Z가 아무 일도 안 합니다 | `textEdit()`의 `if (ctrl) {` 줄 바로 앞에서 `ctrl`, `shift`, `key(Key::Z)`, `ws.undo.size()`를 출력합니다. `ctrl`이 0이면 백엔드가 Shift/Ctrl 상태를 채우지 않은 것이고, `ws.undo.size()`가 0이면 `apply()`가 편집을 기록하지 않은 것입니다 |
| 한글 조합이 안 보이거나 겹칩니다 | 백엔드에서 `io.setComposition()`을 호출하기 바로 앞(SDL은 `backends/sdl3.cpp`의 `SDL_EVENT_TEXT_EDITING` case, `backends/sdl2.cpp`는 `SDL_TEXTEDITING`)에서 `e.edit.text`를 출력합니다. 코어에서는 `textEdit()`의 `const bool composing` 줄에서 `io.composition`을 출력합니다 |
| 크기 조절을 잡을 수 없습니다 | `Context::begin()`의 `zones[]` 루프 안에서 `z.r`와 `in.hovered`를 출력합니다 (영역은 이전 프레임의 창 크기를 기준으로 합니다) |
| 창이 겹쳤을 때 엉뚱한 창이 반응합니다 | `Context::newFrame()`의 "마우스 아래 가장 위 창" 루프 바로 뒤에서 `hovered_window_`를 출력합니다 |
| 위젯 위치나 크기가 틀립니다 | `Context::allocate()` 끝에서 `r`, `w.line_top`, `w.line_h`를 출력합니다 |
| 스타일이 적용되지 않습니다 | `StyleSheet::resolve()` 끝에서 `hits.size()`와 `s.background`를 출력하고, `ui.style.errors()`를 확인합니다 |
| 렌더링이 깨져 보입니다 | 소프트웨어 렌더러로 PNG를 저장해서 비교합니다 (`build/cx_gui_screenshot`). GPU 백엔드 문제인지 코어 문제인지 바로 알 수 있습니다. GL은 `./build/cx_gui_test_gl out`이 CPU와 GL 이미지를 `out/gl_parity_*.png`로 저장합니다 |
| GL에서 아무것도 안 보입니다 | `backends/opengl.cpp`의 `Renderer::render()` 맨 위에서 `m.ready`, `fb_w`, `fb_h`, `d.vtx.size()`, `d.display_size`를 출력하고, `glDrawElements` 바로 앞에서 `glGetError()`와 시저 값(`x0, fb_h - y1, x1 - x0, y1 - y0`)을 출력합니다. 첫 프레임만 보이고 이후가 안 보이면 텍스처 바인딩(`uploadAtlas`)을 확인합니다 |
| GL 셰이더가 컴파일되지 않습니다 | `gl.init()`이 false를 돌려주면 `gl.error()`에 셰이더 로그가 들어 있습니다. ES에서는 `glsl_version`이 `"#version 300 es"`여야 합니다 |
| 글자가 없거나 네모로 보입니다 | `FontAtlas::glyph()`에서 `gi`(글리프 인덱스)가 0이면 폰트에 그 문자가 없는 것입니다 |

## 아직 지원하지 않는 것 (프로토타입 범위 밖)

- IME 후보창을 UI 안에 그리기 (지금은 OS 창을 써야 합니다)
- 아주 긴 텍스트의 줄바꿈 계산 캐시 (매 프레임 다시 계산합니다)
- 양방향(RTL) 텍스트
- 콤보박스, 탭, 트리, 테이블
- 접근성
- HiDPI 폰트 스케일링 (지금은 글자가 확대되어 흐리게 보입니다)
- Vulkan, D3D, Metal 백엔드 (OpenGL만 지원합니다)
- 폰트 아틀라스 확장 (1024²로 고정)
- 내장 기본 폰트
- C ABI
