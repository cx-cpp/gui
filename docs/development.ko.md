[English](development.md) | [한국어](development.ko.md)

[README](../README.ko.md)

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
| `./build/cx_gui_test_core` | 코어 테스트를 실행합니다(283개 검사) |
| `./build/cx_gui_test_gl` | OpenGL 백엔드 테스트를 실행합니다(26개 검사).<br>EGL로 창 없는 GL 3.3 core, ES 3.0 컨텍스트를 만들고 소프트웨어 렌더러의 출력과 픽셀 단위로 비교합니다 |
| `./build/cx_gui_screenshot out` | 창 없이 PNG 스크린샷을 `out/`에 저장합니다 |
| `./build/cx_gui_demo` | 창 데모를 SDL3로 실행합니다. SDL3가 없으면 SDL2로 실행합니다.<br>`examples/theme_custom.css`를 저장하면 스타일을 다시 불러옵니다 |
| `./build/cx_gui_demo_sdl2` | 같은 데모를 SDL2로 실행합니다.<br>SDL3와 SDL2를 모두 찾았을 때만 빌드됩니다 |
| `./build/cx_gui_demo --gl` | OpenGL 백엔드로 데모를 실행합니다 |
| `SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp` | 디스플레이가 없는 환경에서 이벤트 경로를 확인합니다 |
| `SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp` | 같은 확인을 OpenGL 백엔드로 합니다.<br>Mesa 소프트웨어 GL 등이 필요합니다 |

## CMake 옵션

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | 최상위 프로젝트일 때 ON, 아니면 OFF | 데모와 `cx_gui_screenshot`을 빌드합니다 |
| `CX_GUI_BUILD_TESTS` | 최상위 프로젝트일 때 ON, 아니면 OFF | 테스트를 빌드합니다 |
| `CX_GUI_BUILD_SDL3` | ON | SDL3를 찾으면 SDL3 백엔드를 빌드합니다 |
| `CX_GUI_BUILD_SDL2` | ON | SDL2를 찾으면 SDL2 백엔드를 빌드합니다 |

코드는 네임스페이스 `cx::gui`에 있습니다. 매크로와 CMake 옵션은 `CX_GUI_`로 시작합니다.

## 소스 구조

- `include/cx/gui/*.h`, `src/`: 코어입니다. 플랫폼과 GPU에 의존하지 않고, 타입, 폰트(stb_truetype), 그리기 데이터, 스타일, 컨텍스트를 포함합니다.
- `include/cx/gui/backend/*.h`, `backends/`: `software`, `opengl`, `sdl3`, `sdl2` 백엔드입니다.
- `third_party/`: `stb_truetype.h`, `stb_image_write.h`.
- `examples/`: 데모, 스크린샷 도구, 예제 CSS 파일.
- `tests/`: 코어 테스트와 OpenGL 테스트.
- `docs/`: 문서와 스크린샷.
