[English](development.md) | [한국어](development.ko.md)

[README](../README.ko.md)

# 개발

## 빌드

```
cmake -S . -B build -G Ninja
cmake --build build
```

- 라이브러리, 테스트, 데모를 빌드합니다.
- 테스트와 데모는 gui가 최상위 프로젝트일 때만 빌드됩니다. 아래 CMake 옵션을 참고합니다.

## 테스트

```
./build/cx_gui_test_core
./build/cx_gui_test_gl
```

- `cx_gui_test_core`는 코어 테스트를 실행합니다(283개 검사).
- `cx_gui_test_gl`은 OpenGL 백엔드 테스트를 실행합니다(26개 검사). EGL로 창 없는 OpenGL 3.3 core와 ES 3.0 컨텍스트를 만들고, 출력을 소프트웨어 렌더러와 픽셀 단위로 비교합니다.
- `cx_gui_test_gl`은 EGL과 OpenGL의 헤더와 라이브러리를 찾았을 때만 빌드됩니다.
- `ctest --test-dir build`는 두 테스트를 모두 실행합니다.

## 데모

```
./build/cx_gui_demo
./build/cx_gui_demo --gl
./build/cx_gui_demo_sdl2
```

- `cx_gui_demo`는 SDL3로 실행합니다. SDL3가 없으면 SDL2로 실행합니다.
- `--gl`은 OpenGL 백엔드로 그립니다.
- `cx_gui_demo_sdl2`는 같은 데모를 SDL2로 실행합니다. SDL3와 SDL2를 모두 찾았을 때만 빌드됩니다.
- 데모를 실행한 채로 `examples/theme_custom.css`를 저장하면 스타일을 다시 불러옵니다.

## 스크린샷과 헤드리스 확인

```
mkdir out
./build/cx_gui_screenshot out
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp
```

- 출력 폴더를 먼저 만듭니다. 도구가 폴더를 만들어 주지 않습니다.
- `cx_gui_screenshot out`은 창을 열지 않고 PNG 스크린샷을 `out/`에 저장합니다.
- `--script`는 헤드리스 자체 테스트를 실행합니다. 스크립트로 입력을 보내고, 지정한 파일에 스크린샷을 저장하고, 입력 검사 결과를 출력한 뒤 종료합니다.
- `offscreen` 명령은 같은 자체 테스트를 OpenGL 백엔드로 실행합니다. Mesa 소프트웨어 GL 같은 구현이 필요합니다.

## CMake 옵션

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | 최상위 프로젝트일 때 ON, 아니면 OFF | 데모와 `cx_gui_screenshot`을 빌드합니다 |
| `CX_GUI_BUILD_TESTS` | 최상위 프로젝트일 때 ON, 아니면 OFF | 테스트를 빌드합니다 |
| `CX_GUI_BUILD_SDL3` | ON | SDL3를 찾으면 SDL3 백엔드를 빌드합니다 |
| `CX_GUI_BUILD_SDL2` | ON | SDL2를 찾으면 SDL2 백엔드를 빌드합니다 |

## 소스 구조

- `include/cx/gui/*.h`, `src/`: 코어입니다. 플랫폼과 GPU에 의존하지 않습니다.
- `include/cx/gui/backend/*.h`, `backends/`: `software`, `opengl`, `sdl3`, `sdl2` 백엔드입니다.
- `third_party/`: `stb_truetype.h`, `stb_image_write.h`.
- `examples/`: 데모, 스크린샷 도구, 예제 CSS 파일.
- `tests/`: 코어 테스트와 OpenGL 테스트.
- `docs/`: 문서와 스크린샷.

코드는 네임스페이스 `cx::gui`에 있습니다. 매크로와 CMake 옵션은 `CX_GUI_`로 시작합니다.
