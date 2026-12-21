[English](development.md) | 한국어

[← README](../README.ko.md)

# 개발

## 빌드와 테스트

```
cmake -S . -B build -G Ninja
cmake --build build
./build/cx_gui_test_core
./build/cx_gui_test_gl
./build/cx_gui_screenshot out
./build/cx_gui_demo
./build/cx_gui_demo_sdl2
./build/cx_gui_demo --gl
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp
```

| 명령어 | 설명 |
|---|---|
| `cmake -S . -B build -G Ninja` | 프로젝트를 설정합니다 |
| `cmake --build build` | 라이브러리, 테스트, 데모를 빌드합니다 |
| `./build/cx_gui_test_core` | 코어 테스트 (283개 검사) |
| `./build/cx_gui_test_gl` | OpenGL 백엔드 테스트 (26개 검사).<br>EGL로 창 없는 GL 3.3 core와 ES 3.0 컨텍스트를 만들어 CPU 래스터라이저 출력과 픽셀 단위로 비교합니다 |
| `./build/cx_gui_screenshot out` | 창 없이 PNG 스크린샷을 `out/`에 씁니다 |
| `./build/cx_gui_demo` | 창 데모입니다.<br>SDL3를 쓰고, 없으면 SDL2를 씁니다.<br>`examples/theme_custom.css`를 저장하면 스타일이 바로 다시 로드됩니다 |
| `./build/cx_gui_demo_sdl2` | SDL2로 만든 같은 데모입니다.<br>SDL3와 SDL2를 모두 찾았을 때만 빌드됩니다 |
| `./build/cx_gui_demo --gl` | OpenGL 백엔드로 그리는 같은 데모입니다 |
| `SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp` | 디스플레이가 없는 환경에서 이벤트 경로를 확인합니다 |
| `SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp` | 같은 확인을 GL 경로로 합니다.<br>Mesa 소프트웨어 GL 등이 필요합니다 |

## CMake 옵션

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | 최상위 프로젝트일 때 ON, 아니면 OFF | 데모와 `cx_gui_screenshot`을 빌드합니다 |
| `CX_GUI_BUILD_TESTS` | 최상위 프로젝트일 때 ON, 아니면 OFF | 테스트를 빌드합니다 |
| `CX_GUI_BUILD_SDL3` | ON | SDL3를 찾으면 SDL3 백엔드를 빌드합니다 |
| `CX_GUI_BUILD_SDL2` | ON | SDL2를 찾으면 SDL2 백엔드를 빌드합니다 |

모든 매크로와 CMake 옵션은 `CX_GUI_` 접두사를 쓰고, 코드는 네임스페이스 `cx::gui`에 있습니다.

## 소스 구조

| 경로 | 설명 |
|---|---|
| `include/cx/gui/*.h`, `src/` | 플랫폼과 GPU에 의존하지 않는 코어: types, font(stb_truetype), draw(삼각형 목록), style, context |
| `include/cx/gui/backend/*.h`, `backends/` | `software`(CPU 래스터라이저, PNG 출력), `opengl`(GL 3.3 core / ES 3.0), `sdl3`와 `sdl2`(창, 입력, IME, 클립보드, 커서) |
| `third_party/` | `stb_truetype.h`, `stb_image_write.h` |
| `examples/` | 데모, 스크린샷 도구, 예제 CSS |
| `tests/` | 코어 테스트와 OpenGL 테스트 |
| `docs/` | 문서와 스크린샷 |

- 코어의 출력은 `DrawData`뿐입니다: 정점 색이 있는 삼각형과 아틀라스 텍스처 하나입니다.
- 게임 엔진에 붙일 때는 엔진의 렌더러로 `DrawData`를 그리고 `io`를 채워 주면 됩니다.
- `ui.wantCaptureMouse()`는 UI가 마우스를 쓰고 있는지 알려 줍니다.
