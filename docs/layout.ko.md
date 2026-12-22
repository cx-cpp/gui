[English](layout.md) | [한국어](layout.ko.md)

[README](../README.ko.md) / 배치

# 배치

창 안에서 위젯이 놓이는 위치를 설명합니다.

## 목차

- [예제](#예제)
- [같은 줄](#같은-줄)
- [너비](#너비)
- [열](#열)
- [표](#표)

## 예제

다음 프로그램은 위젯을 한 줄에 놓고, 너비를 정하고, 열과 표로 배치합니다.

![배치 예제](layout_example.png)

```cpp
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

using namespace cx::gui;

int main(int argc, char** argv) {
    const char* font = argc > 1 ? argv[1] : std::getenv("CX_GUI_FONT");
    Window window("layout", 640, 560);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: layout <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;

    float volume = 0.4f;
    const char* names[] = {"A1", "A2", "A3", "B1", "B2", "B3"};
    const char* rows[][3] = {{"main.cpp", "C++", "4 KB"}, {"style.css", "CSS", "2 KB"}, {"logo.png", "Image", "18 KB"}};

    sdl::Backend backend(window, renderer);
    while (!backend.pollEvents(ui).close()) {
        backend.sync(ui);
        ui.newFrame();

        if (auto _ = ui.window("Layout", {.pos = {20, 20}, .width = 600})) {
            ui.label("Same line", {.cls = "muted"});
            ui.button("One");
            ui.sameLine();
            ui.button("Two");
            ui.sameLine(24);
            ui.button("Three");
            ui.space(8);

            ui.label("Width", {.cls = "muted"});
            ui.button("Fills the row", {.width = -1});
            ui.button("Half of the row", {.width = ui.availableWidth() * 0.5f});
            ui.slider("Volume", volume, 0.f, 1.f, "%.2f", {.width = -1});
            ui.space(8);

            ui.label("Columns", {.cls = "muted"});
            if (auto _ = ui.columns(3)) {
                for (const char* name : names) {
                    ui.button(name, {.width = -1});
                    ui.nextColumn();
                }
            }
            ui.space(8);

            ui.label("Table", {.cls = "muted"});
            if (auto _ = ui.table({"Name", "Type", "Size"}, {2.f, 1.f, 1.f})) {
                for (const auto& row : rows) {
                    for (const char* cell : row) {
                        ui.label(cell);
                        ui.nextColumn();
                    }
                }
            }
        }

        renderer.fill(11, 12, 15, 255);
        backend.draw(ui);
        renderer.show();
    }
}
```

- `sameLine()`은 다음 위젯을 이전 위젯의 오른쪽에 놓습니다. `sameLine(24)`는 둘 사이를 24 px 띄웁니다.
- `space(8)`은 8 px의 빈 공간을 추가합니다.
- `.width = -1`은 줄의 남은 너비를 채우고, `ui.availableWidth() * 0.5f`는 그 절반입니다.
- `columns(3)`은 너비가 같은 열 세 개를 만듭니다. `nextColumn()`은 다음 칸으로 옮깁니다.
- `table(headers, ratios)`는 머리글 줄이 있는 열을 만듭니다. 비율 `{2, 1, 1}`은 첫 열을 두 배 넓게 합니다.
- [시작하기](../README.ko.md#시작하기)와 같은 방법으로 빌드하고, 이 코드를 `main.cpp`로 사용합니다. 폰트 파일은 첫 번째 인자로 넘깁니다.

## 같은 줄

기본적으로 위젯은 이전 위젯 아래에 놓입니다.

| 함수 | 설명 |
|---|---|
| `sameLine(spacing)` | 다음 위젯을 이전 위젯과 같은 줄에 놓습니다.<br>`spacing`은 간격(픽셀)이며, 기본값은 창의 `spacing`입니다 |
| `space(pixels)` | 다음 줄을 `pixels`만큼 아래로 옮깁니다 |

## 너비

위젯의 `width` 옵션이 너비를 정합니다.

| 값 | 결과 |
|---|---|
| `0` | 자동. 너비가 위젯의 내용을 따릅니다 |
| 양수 | 너비(픽셀) |
| 음수 | 줄의 남은 너비를 채웁니다 |

`availableWidth()`는 현재 줄에 남은 너비를 반환합니다. 위젯을 줄의 일부 크기로 정할 때 사용합니다.

## 열

```cpp
if (auto _ = ui.columns(2, {1.f, 3.f})) {
    ui.button("Narrow", {.width = -1});
    ui.nextColumn();
    ui.button("Wide", {.width = -1});
    ui.nextColumn();
}
```

| 함수 | 설명 |
|---|---|
| `columns(count, ratios)` | 열 `count`개를 만듭니다. `ratios`는 상대 너비이며, 없으면 열의 너비가 같습니다 |
| `nextColumn()` | 다음 열로 옮깁니다. 마지막 열 다음에는 다음 행을 시작합니다 |

- 한 행의 마지막 칸을 포함해, 모든 칸 다음에 `nextColumn()`을 호출합니다.
- 블록이 끝나면 열도 끝납니다. 그 뒤의 위젯은 다시 전체 너비를 사용합니다.
- 위젯은 자기 열의 너비를 사용합니다. 너비 `-1`은 열을 채웁니다.
- 행의 높이는 가장 높은 칸을 따릅니다.
- 열 사이의 간격은 창의 `spacing`입니다.

## 표

```cpp
if (auto _ = ui.table({"Name", "Size"}, {2.f, 1.f})) {
    ui.label("main.cpp");
    ui.nextColumn();
    ui.label("4 KB");
    ui.nextColumn();
}
```

`table(headers, ratios)`는 머리글마다 열 하나를 만들고, 머리글 줄과 그 아래의 선을 그립니다.
칸은 열과 같은 방법으로 채웁니다. 칸마다 `nextColumn()`을 호출합니다.
블록이 끝나면 표도 끝납니다.
