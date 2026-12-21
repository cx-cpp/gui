[English](sdl.md) | [한국어](sdl.ko.md)

[문서](../index.ko.md) / 백엔드

# SDL 백엔드

SDL3 또는 SDL2를 통한 창, 입력, IME, 클립보드, 커서를 설명합니다.
gui를 SDL 창에 연결하는 개발자를 위한 문서입니다.

## 목차

- [개요](#개요)
- [프레임 순서](#프레임-순서)
- [함수](#함수)
- [다른 렌더러로 그리기](#다른-렌더러로-그리기)

## 개요

`cx::gui::sdl3::Backend`와 `cx::gui::sdl2::Backend`는 함수가 같습니다.
SDL3와 SDL2 사이를 바꿀 때는 include와 네임스페이스만 바꿉니다.

| | SDL3 | SDL2 |
|---|---|---|
| 헤더 | `<cx/gui/backend/sdl3.h>` | `<cx/gui/backend/sdl2.h>` |
| 네임스페이스 | `cx::gui::sdl3` | `cx::gui::sdl2` |
| CMake 타깃 | `cx::gui_sdl3` | `cx::gui_sdl2` |

백엔드는 다음을 처리합니다.

- SDL 이벤트를 `ui.io`로 변환합니다: 마우스, 휠, 텍스트, 키, Shift와 Ctrl 상태.
- macOS에서는 `Cmd`를 `Ctrl`로 취급합니다.
- 클립보드를 SDL 클립보드에 연결합니다.
- `ui.cursor()`의 커서 모양을 적용합니다.
- 텍스트 필드에 포커스가 있는 동안 SDL 텍스트 입력을 시작하고 멈추며, IME 후보 창을 캐럿 옆에 배치합니다.
- `SDL_Renderer`로 `DrawData`를 그립니다.

## 프레임 순서

한 프레임에서 함수를 다음 순서로 호출합니다.

1. 모든 SDL 이벤트에 `processEvent(ui, e)`.
2. `newFrame(ui)`, 그다음 `ui.newFrame()`.
3. 위젯 호출.
4. `render(ui)`.

전체 루프는 [README](../../README.ko.md#예제)의 예제에 있습니다.

## 함수

| 함수 | 설명 |
|---|---|
| `Backend(window, renderer = nullptr)` | 백엔드를 만듭니다. `render`로 그리려면 렌더러를 전달합니다 |
| `processEvent(ui, e)` | SDL 이벤트 하나를 처리합니다.<br>UI가 이벤트를 필요로 하면 `true`를 반환합니다. 마우스가 창 위에 있거나, 위젯을 끌고 있거나, 텍스트 필드에 포커스가 있는 경우입니다.<br>이때 애플리케이션은 자체 처리를 건너뛸 수 있습니다 |
| `newFrame(ui)` | 화면 크기와 프레임 시간을 설정합니다. Shift와 Ctrl 상태를 설정하고 클립보드를 연결합니다.<br>`ui.newFrame()` 바로 앞에서 호출합니다 |
| `render(ui)` | `finishFrame`을 호출한 뒤 렌더러의 내용 위에 UI를 그립니다.<br>`SDL_Renderer`가 없으면 아무것도 그리지 않습니다 |
| `finishFrame(ui)` | 그리지 않고 프레임을 마칩니다.<br>`DrawData`를 반환하고, 커서를 적용하고, 텍스트 입력 상태를 갱신합니다 |
| `framebufferSize(w, h)` | 그릴 수 있는 영역의 크기(픽셀). HiDPI 화면에서는 창 크기와 다릅니다 |

- 다음 프레임이 시작되기 전에 뗀 빠른 `Ctrl+Z`도 인식됩니다. 백엔드는 키 이벤트 시점의 Shift와 Ctrl 상태를 그 프레임까지 유지합니다.
- SDL2 백엔드는 `SDL_RenderGeometryRaw`로 그리므로 SDL 2.0.18 이상이 필요합니다.

## 다른 렌더러로 그리기

렌더러 없이 백엔드를 만들고, `finishFrame`이 반환한 데이터를 직접 그립니다.
다음 코드는 OpenGL로 그립니다.
`gl`의 준비 방법은 [OpenGL 백엔드](opengl.ko.md)를 참고하세요.

```cpp
cx::gui::sdl3::Backend backend(win);
const cx::gui::DrawData& data = backend.finishFrame(ui);
int w, h;
backend.framebufferSize(w, h);
gl.render(data, ui.fonts, w, h);
```
