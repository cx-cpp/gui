[English](README.md) | 한국어

# gui

런타임 의존성이 없는 C++20 GUI 라이브러리입니다.

모든 위젯의 디자인을 CSS 같은 규칙이나 C++ 코드로 바꿀 수 있습니다.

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

`ui.render()`는 삼각형 목록인 `DrawData`를 돌려줍니다.

어떤 렌더러로든 그릴 수 있습니다.

| 다크 | 라이트 |
|---|---|
| ![dark](docs/01_dark.png) | ![light](docs/04_light.png) |
| 텍스트 선택, 리스트 박스, 여러 줄 입력 | 자동 줄바꿈과 실행 취소 |
| ![editor](docs/09_editor_select_all.png) | ![wrap](docs/12_notes_wrap_undo.png) |

## 빠른 시작

새 프로젝트에는 세 가지가 필요합니다.

| 경로 | 설명 |
|---|---|
| `CMakeLists.txt` | 빌드 스크립트 |
| `main.cpp` | 직접 작성하는 프로그램 |
| `external/gui/` | 이 라이브러리 (클론, 서브모듈일 때) |

### 라이브러리 가져오기

| 방법 | 명령어 | 설명 |
|---|---|---|
| 클론 | `git clone https://github.com/cx-cpp/gui external/gui` | 라이브러리를 프로젝트 폴더에 복사합니다 |
| 서브모듈 | `git submodule add https://github.com/cx-cpp/gui external/gui` | 사용하는 라이브러리 버전이 내 저장소에 기록됩니다 |
| FetchContent | 없음 | CMake가 설정 단계에서 라이브러리를 내려받습니다.<br>`external/` 폴더가 필요 없습니다 |

- 서브모듈을 쓰면 내 프로젝트를 새로 클론할 때 `git clone --recurse-submodules <url>` 또는 `git submodule update --init`이 필요합니다.
- FetchContent를 쓰면 이 단계를 건너뛰고 아래 두 번째 `CMakeLists.txt`를 사용합니다.

### CMakeLists.txt

클론 또는 서브모듈:

```cmake
cmake_minimum_required(VERSION 3.21)
project(hello_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/gui)

add_executable(hello_gui main.cpp)
target_link_libraries(hello_gui PRIVATE cx::gui cx::gui_sdl3)
```

FetchContent는 `add_subdirectory(external/gui)` 줄을 아래 내용으로 바꿉니다.

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui.git
  GIT_TAG main
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(gui)
```

| 줄 | 설명 |
|---|---|
| `set(CMAKE_CXX_STANDARD 20)` | 라이브러리 헤더가 C++20을 쓰므로 내 코드도 C++20이어야 합니다 |
| `add_subdirectory(external/gui)` | `cx::gui`, `cx::gui_sdl3` 등의 타깃을 정의합니다 |
| `GIT_TAG main` | 항상 최신 버전을 따라갑니다.<br>같은 결과로 빌드하려면 커밋 해시를 지정합니다 |

CMake 타깃:

| 타깃 | 설명 | 헤더 |
|---|---|---|
| `cx::gui` | 코어: 위젯, 스타일, 레이아웃, 텍스트. 항상 필요합니다.<br>플랫폼과 GPU에 의존하지 않습니다 | `<cx/gui/gui.h>` |
| `cx::gui_sdl3` | SDL3 창, 입력, IME, 클립보드. SDL3를 찾았을 때만 빌드됩니다 | `<cx/gui/backend/sdl3.h>` |
| `cx::gui_sdl2` | SDL2용 같은 백엔드. SDL2를 찾았을 때만 빌드됩니다 | `<cx/gui/backend/sdl2.h>` |
| `cx::gui_gl` | OpenGL 3.3 core / ES 3.0 렌더러 | `<cx/gui/backend/opengl.h>` |
| `cx::gui_software` | 테스트와 스크린샷용 CPU 래스터라이저 | `<cx/gui/backend/software.h>` |

자체 엔진에 `DrawData`만 만들어 주려면 `cx::gui`만 링크합니다.

### main.cpp

버튼 하나가 있는 창입니다.

SDL_Renderer로 그립니다.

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

| 코드 | 설명 |
|---|---|
| `argv[1]`, `CX_GUI_FONT` | `.ttf` 또는 `.otf` 폰트 파일 경로입니다.<br>라이브러리에는 폰트가 들어 있지 않습니다 |
| `ui.style.addCss(cx::gui::theme::dark())` | 내장 다크 테마를 적용합니다.<br>테마가 없으면 위젯에 배경과 테두리가 없습니다 |
| `backend.processEvent(ui, e)` | SDL 이벤트를 UI에 전달합니다 |
| `backend.newFrame(ui)` | 화면 크기, Shift/Ctrl 상태, 클립보드, 프레임 시간을 채웁니다.<br>`ui.newFrame()`보다 먼저 호출합니다 |
| `backend.render(ui)` | SDL_Renderer로 UI를 그립니다 |

### 빌드와 실행

```
cmake -S . -B build -G Ninja
cmake --build build
./build/hello_gui /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
```

| 명령어 | 설명 |
|---|---|
| `cmake -S . -B build -G Ninja` | 프로젝트를 설정합니다.<br>SDL3가 시스템에 설치되어 있지 않으면 `-DCMAKE_PREFIX_PATH=<SDL3 설치 폴더>`를 추가합니다 |
| `cmake --build build` | 프로그램을 빌드합니다 |
| `./build/hello_gui <폰트>` | 실행합니다.<br>`.ttf`나 `.otf` 파일이면 됩니다 |

### 동작하지 않을 때

| 메시지 | 원인과 해결 |
|---|---|
| `Target "hello_gui" links to: cx::gui_sdl3 ... but the target was not found` | SDL3를 찾지 못해 SDL3 백엔드를 건너뛰었습니다.<br>CMake 출력에서 `SDL3 not found: skipping cx_gui_sdl3`를 확인한 뒤 `-DCMAKE_PREFIX_PATH=<SDL3 설치 폴더>` 또는 `-DSDL3_DIR=<SDL3Config.cmake가 있는 폴더>`를 지정합니다.<br>SDL2를 쓰려면 `cx::gui_sdl2`를 링크하고 `<cx/gui/backend/sdl2.h>`를 include합니다 |
| `usage: hello_gui <font.ttf>` | 폰트를 지정하지 않았습니다.<br>첫 번째 인자로 폰트 파일을 주거나 `CX_GUI_FONT`를 설정합니다.<br>한글을 표시하려면 한글이 들어 있는 폰트를 사용합니다 |
| `defaulted 'operator==' ... only available with '-std=c++20'` | 프로젝트가 C++20보다 낮은 표준으로 컴파일되고 있습니다.<br>`CMAKE_CXX_STANDARD`를 20 이상으로 설정합니다 |

## 문서

| 문서 | 내용 |
|---|---|
| [사용 방법](docs/usage.ko.md) | 폰트, 창, 하위 영역, 텍스트 입력, 스타일(CSS와 C++), OpenGL 백엔드 |
| [개발](docs/development.ko.md) | 이 저장소의 빌드와 테스트, CMake 옵션, 소스 구조 |
