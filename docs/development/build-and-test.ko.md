[English](build-and-test.md) | [한국어](build-and-test.ko.md)

[문서](../index.ko.md) / 개발

# 빌드와 테스트

이 저장소의 빌드, 테스트와 데모 실행, CMake 옵션을 설명합니다.
gui를 수정하는 개발자를 위한 문서입니다.

## 목차

- [빌드](#빌드)
- [테스트](#테스트)
- [데모](#데모)
- [스크린샷과 헤드리스 확인](#스크린샷과-헤드리스-확인)
- [CMake 옵션](#cmake-옵션)

## 빌드

```
cmake -S . -B build -G Ninja
cmake --build build
```

| 명령어 | 설명 |
|---|---|
| `cmake -S . -B build -G Ninja` | `build/`에 빌드를 설정합니다 |
| `cmake --build build` | 라이브러리, 테스트, 데모를 빌드합니다 |

테스트와 데모는 gui가 최상위 프로젝트일 때만 빌드됩니다.
[CMake 옵션](#cmake-옵션)을 참고하세요.

## 테스트

```
./build/cx_gui_test_core
./build/cx_gui_test_gl
ctest --test-dir build
```

| 명령어 | 설명 |
|---|---|
| `./build/cx_gui_test_core` | 코어 테스트를 실행합니다(283개 검사) |
| `./build/cx_gui_test_gl` | OpenGL 백엔드 테스트를 실행합니다(26개 검사) |
| `ctest --test-dir build` | 두 테스트를 모두 실행합니다 |

- `cx_gui_test_gl`은 EGL로 헤드리스 OpenGL 3.3 core와 ES 3.0 컨텍스트를 만들고, 출력을 소프트웨어 렌더러와 픽셀 단위로 비교합니다.
- `cx_gui_test_gl`은 EGL과 OpenGL의 헤더와 라이브러리를 찾았을 때만 빌드됩니다.

## 데모

```
./build/cx_gui_demo
./build/cx_gui_demo --gl
./build/cx_gui_demo_sdl2
```

| 명령어 | 설명 |
|---|---|
| `./build/cx_gui_demo` | SDL3로 데모를 실행합니다. SDL3가 없으면 SDL2를 사용합니다 |
| `./build/cx_gui_demo --gl` | OpenGL 백엔드로 그립니다 |
| `./build/cx_gui_demo_sdl2` | 같은 데모를 SDL2로 실행합니다. SDL3와 SDL2를 모두 찾았을 때만 빌드됩니다 |

- 데모와 스크린샷 도구는 시스템 폰트를 검색합니다. 폰트를 직접 고르려면 `CX_GUI_FONT=/path/to/font.ttf`를 설정합니다. 라이브러리 자체는 이 변수를 읽지 않습니다.
- 데모를 실행하는 동안 `examples/theme_custom.css`를 저장하면 스타일이 다시 로드됩니다.

## 스크린샷과 헤드리스 확인

```
mkdir out
./build/cx_gui_screenshot out
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp
```

| 명령어 | 설명 |
|---|---|
| `mkdir out` | 출력 폴더를 만듭니다. 도구는 폴더를 만들지 않습니다 |
| `./build/cx_gui_screenshot out` | 창을 열지 않고 `out/`에 PNG 스크린샷을 저장합니다 |
| `SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp` | 헤드리스 자체 테스트를 실행합니다 |
| `SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp` | OpenGL 백엔드로 자체 테스트를 실행합니다. Mesa 소프트웨어 OpenGL 같은 구현이 필요합니다 |

`--script`는 데모에 스크립트 입력을 주고, 지정한 파일에 스크린샷을 저장하고, 입력 검사 결과를 출력한 뒤 종료합니다.

## CMake 옵션

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | 최상위 프로젝트이면 ON, 아니면 OFF | 데모와 `cx_gui_screenshot`을 빌드합니다 |
| `CX_GUI_BUILD_TESTS` | 최상위 프로젝트이면 ON, 아니면 OFF | 테스트를 빌드합니다 |
| `CX_GUI_BUILD_SDL3` | ON | SDL3를 찾으면 SDL3 백엔드를 빌드합니다 |
| `CX_GUI_BUILD_SDL2` | ON | SDL2를 찾으면 SDL2 백엔드를 빌드합니다 |
