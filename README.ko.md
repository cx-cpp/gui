[English](README.md) | [한국어](README.ko.md)

# gui

C++ 코드나 CSS와 비슷한 규칙으로 UI 구성 요소를 만들고 스타일을 바꿉니다.

gui는 C++20 즉시 모드(immediate mode) GUI 라이브러리입니다.

코어는 그리기 데이터를 만들 뿐, 창 시스템이나 그래픽 API에 의존하지 않습니다. SDL과 OpenGL 백엔드를 함께 제공합니다.

## 주요 기능

- 즉시 모드 API: 위젯을 매 프레임 선언하고, 위젯 상태는 라이브러리가 유지합니다.
- 위젯: 창, 버튼, 체크박스, 슬라이더, 진행 바, 헤더, 리스트 박스, 스크롤 가능한 하위 영역, 한 줄·여러 줄 텍스트 입력.
- 스타일: CSS와 비슷한 텍스트나 C++로 작성합니다. 색, 그라디언트, 그림자, 둥근 모서리, 상태 전환을 지원하고, CSS 파일은 저장하면 바로 반영됩니다.
- 텍스트 입력: 선택, 클립보드, 실행 취소와 다시 실행, 자동 줄바꿈, IME 조합 중인 글자 표시.
- 코어는 삼각형 목록인 `DrawData`를 출력합니다. 렌더러는 이 목록을 그리기만 하면 됩니다.
- 백엔드: 창과 입력은 SDL3, SDL2, 그리기는 OpenGL 3.3 core / ES 3.0과 소프트웨어 렌더러.

## 사용 예제

다음 예제에서는 창 하나에 위젯 몇 개를 만듭니다.

```cpp
ui.newFrame();
ui.begin("Settings");
if (ui.button("Save", {.cls = "primary"})) save();
ui.checkbox("Anti-aliasing", aa);
ui.slider("Volume", volume, 0.f, 1.f);
ui.inputText("Name", name);
ui.end();
const cx::gui::DrawData& d = ui.render();
```

| 다크 | 라이트 |
|---|---|
| ![dark](docs/01_dark.png) | ![light](docs/04_light.png) |
| 텍스트 선택, 리스트 박스, 여러 줄 입력 | 자동 줄바꿈과 실행 취소 |
| ![editor](docs/09_editor_select_all.png) | ![wrap](docs/12_notes_wrap_undo.png) |

## 설치

요구 사항:

- C++20 컴파일러와 CMake 3.21 이상.
- SDL3 또는 SDL2. SDL 백엔드를 쓸 때만 필요합니다.
- Linux에서 GCC 13, 14와 Clang 18, 19로 테스트했습니다.

### Git clone

```
git clone https://github.com/cx-cpp/gui external/gui
```

### Git submodule

```
git submodule add https://github.com/cx-cpp/gui external/gui
```

서브모듈을 쓰는 프로젝트를 새로 클론했다면 `git submodule update --init`을 실행합니다.

### CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui.git
  GIT_TAG main
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(gui)
```

버전을 고정하려면 `main`을 커밋 해시로 바꿉니다.

## 시작하기

### 프로젝트 구조

```
hello_gui/
  CMakeLists.txt
  main.cpp
  external/gui/
```

`external/gui/`는 Git clone이나 Git submodule로 만들어집니다. FetchContent는 이 폴더가 필요 없습니다.

### CMake 설정

```cmake
cmake_minimum_required(VERSION 3.21)
project(hello_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/gui)

add_executable(hello_gui main.cpp)
target_link_libraries(hello_gui PRIVATE cx::gui cx::gui_sdl3)
```

- 라이브러리 헤더가 C++20을 쓰므로 `CMAKE_CXX_STANDARD 20`이 필요합니다.
- `add_subdirectory(external/gui)`는 `cx::gui` 타깃을 정의합니다. FetchContent를 쓴다면 이 줄 대신 설치 섹션의 FetchContent 코드를 사용합니다.
- SDL2를 쓰려면 `cx::gui_sdl3` 대신 `cx::gui_sdl2`를 링크합니다.

### 최소 예제

다음 예제에서는 버튼 하나가 있는 창을 엽니다.

```cpp
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

int main(int argc, char** argv) {
    const char* font = argc > 1 ? argv[1] : std::getenv("CX_GUI_FONT");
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

- 폰트 경로는 첫 번째 인자나 `CX_GUI_FONT`에서 읽습니다. 라이브러리에는 폰트가 포함되어 있지 않습니다.
- `ui.style.addCss(cx::gui::theme::dark())`는 내장 다크 테마를 적용합니다. 테마가 없으면 위젯에 배경과 테두리가 없습니다.
- `backend.newFrame(ui)`는 화면 크기, Shift와 Ctrl 상태, 클립보드, 프레임 시간을 설정합니다. `ui.newFrame()`보다 먼저 호출합니다.
- `backend.render(ui)`는 SDL_Renderer로 UI를 그립니다.

### 빌드와 실행

```
cmake -S . -B build -G Ninja
cmake --build build
./build/hello_gui /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
```

| 명령어 | 설명 |
|---|---|
| `cmake -S . -B build -G Ninja` | 프로젝트를 설정합니다.<br>SDL3가 시스템에 설치되어 있지 않다면 `-DCMAKE_PREFIX_PATH=<SDL3 설치 폴더>`를 추가합니다 |
| `cmake --build build` | 프로그램을 빌드합니다 |
| `./build/hello_gui <폰트>` | `.ttf` 또는 `.otf` 폰트 파일을 지정해 실행합니다 |

## 라이브러리 구성

### 코어

`cx::gui`(`<cx/gui/gui.h>`)에는 위젯, 스타일, 레이아웃, 텍스트 입력, 폰트 처리가 들어 있습니다.

출력은 `DrawData`이고, 외부 의존성이 없습니다. 함께 포함된 stb 헤더는 `third_party/`에 있습니다.

### 플랫폼 백엔드

- `cx::gui_sdl3`(`<cx/gui/backend/sdl3.h>`): SDL3로 창, 입력, IME, 클립보드, 커서를 처리합니다. SDL3를 찾았을 때만 빌드됩니다.
- `cx::gui_sdl2`(`<cx/gui/backend/sdl2.h>`): SDL2용 백엔드입니다. SDL2를 찾았을 때만 빌드됩니다.

두 백엔드 모두 SDL_Renderer로 직접 그릴 수도 있습니다.

### 렌더링 백엔드

- `cx::gui_gl`(`<cx/gui/backend/opengl.h>`): OpenGL 3.3 core와 OpenGL ES 3.0 렌더러입니다. OpenGL에 링크하지 않고, 함수 로더를 직접 넘깁니다.
- `cx::gui_software`(`<cx/gui/backend/software.h>`): CPU에서 그리는 소프트웨어 렌더러입니다. 테스트와 스크린샷에 사용합니다.

## 문제 해결

| 메시지 | 해결 방법 |
|---|---|
| `Target "hello_gui" links to: cx::gui_sdl3 ... but the target was not found` | SDL3를 찾지 못해 `cx_gui_sdl3`를 건너뛰었습니다.<br>CMake 출력에서 `SDL3 not found: skipping cx_gui_sdl3`를 확인합니다.<br>`-DCMAKE_PREFIX_PATH=<SDL3 설치 폴더>`를 지정합니다.<br>SDL2를 쓰려면 `cx::gui_sdl2`를 링크합니다 |
| `usage: hello_gui <font.ttf>` | 폰트를 지정하지 않았습니다.<br>`.ttf` 또는 `.otf` 파일을 첫 번째 인자로 주거나 `CX_GUI_FONT`를 설정합니다 |
| `defaulted 'operator==' ... only available with '-std=c++20'` | 프로젝트가 C++20보다 낮은 표준으로 컴파일되고 있습니다.<br>`CMAKE_CXX_STANDARD`를 20 이상으로 설정합니다 |

## 문서

- [사용 방법](docs/usage.ko.md): 폰트, 창, 하위 영역, 텍스트 입력, 스타일, OpenGL 백엔드.
- [개발](docs/development.ko.md): 이 저장소의 빌드와 테스트, CMake 옵션, 소스 구조.
