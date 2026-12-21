[English](window.md) | [한국어](window.ko.md)

[README](../README.ko.md) / 창

# 창

창, 하위 영역, 리스트 박스, 스크롤을 설명합니다.

## 목차

- [예제](#예제)
- [옵션](#옵션)
- [제목줄](#제목줄)
- [크기 조절](#크기-조절)
- [창 정보](#창-정보)
- [하위 영역](#하위-영역)
- [리스트 박스](#리스트-박스)
- [스크롤](#스크롤)

## 예제

다음 프로그램은 라이브러리의 모든 위젯을 세 개의 창에 보여 줍니다.

![창 예제](window_example.png)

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
    Window window("gui example", 760, 460);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: example <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;

    bool enabled = true, more = true, show_lists = true;
    float volume = 0.6f;
    int clicks = 0, file = 1;
    std::string name = "gui";
    std::string notes = "Long lines wrap at word boundaries.";
    const std::vector<std::string> files = {"main.cpp", "window.cpp", "style.css", "README.md"};
    std::vector<std::string> log;
    for (int i = 1; i <= 12; ++i) log.push_back("Log line " + std::to_string(i));

    {
        sdl::Backend backend(window, renderer);
        while (!backend.pollEvents(ui).close()) {
            backend.sync(ui);
            ui.newFrame();

            if (ui.begin("Widgets", {.pos = {20, 20}, .width = 390, .collapsible = true})) {
                ui.label("Buttons", {.cls = "muted"});
                if (ui.button("Default")) ++clicks;
                ui.sameLine();
                if (ui.button("Primary", {.cls = "primary"})) ++clicks;
                ui.sameLine();
                if (ui.button("Danger", {.cls = "danger"})) ++clicks;
                ui.sameLine();
                ui.button("Disabled", {.disabled = true});
                ui.label("Clicked " + std::to_string(clicks) + " times");
                ui.separator();
                ui.checkbox("Enabled", enabled);
                ui.checkbox("Show the lists window", show_lists);
                ui.slider("Volume", volume, 0.f, 1.f, "%.2f");
                ui.progress(volume);
                ui.space(8);
                if (ui.header("More", more)) ui.label("Shown while the header is open", {.cls = "muted"});
                ui.end();
            }

            if (ui.begin("Text and lists", {.pos = {430, 20}, .width = 310, .open = &show_lists})) {
                ui.inputText("Name", name);
                ui.inputMultiline("##notes", notes, {.width = -1, .height = 64});
                ui.listBox("files", file, files, {.height = 80});
                if (ui.beginChild("log", {0, 70})) {
                    for (const std::string& line : log) ui.selectable(line.c_str(), false);
                    ui.endChild();
                }
                ui.end();
            }

            if (ui.begin("Status", {.pos = {20, 368}, .width = 390, .resizable = false, .title_bar = false})) {
                ui.label(enabled ? "Ready" : "Disabled", {.cls = "muted"});
                ui.end();
            }

            renderer.fill(11, 12, 15, 255);
            backend.draw(ui);
            renderer.show();
        }
    }
}
```

- 위젯의 값은 프로그램의 변수에 있습니다. `bool`, `float`, `int`, `std::string`을 사용합니다.
- `ui.begin(title, options)`와 `ui.end()`는 창을 열고 닫습니다. 제목이 다르면 다른 창입니다.
- `sameLine()`은 다음 위젯을 같은 줄에 놓습니다.
- `{.cls = "primary"}`와 `{.cls = "danger"}`는 스타일 클래스를 고릅니다. `{.disabled = true}`는 위젯을 비활성화합니다.
- `slider(label, value, min, max, format)`는 `value`를 편집하고 `format`으로 표시합니다. `progress(fraction)`은 0에서 1 사이의 값을 받습니다.
- `header(label, open)`은 클릭하면 `open`을 바꾸고 그 값을 반환합니다.
- `.collapsible = true`는 제목줄에 화살표를 추가합니다. 창을 접으면 본문이 숨겨지고 `begin`은 `false`를 반환합니다.
- `.open = &show_lists`는 닫기 버튼을 추가합니다. 누르면 `show_lists`가 `false`가 되고, 값이 다시 `true`가 될 때까지 창은 숨겨집니다.
- `.title_bar = false`는 제목줄을 없앱니다. Status 창이 사용합니다.
- 레이블에서 `##` 뒤의 글자는 ID에만 쓰이고 화면에는 표시되지 않습니다.
- `{.width = -1}`은 줄의 남은 너비를 채웁니다.
- `listBox`와 `beginChild`는 행이 영역보다 많으면 스크롤됩니다. [리스트 박스](#리스트-박스)와 [하위 영역](#하위-영역)을 참고하세요.
- [시작하기](../README.ko.md#시작하기)와 같은 방법으로 빌드하고, 이 코드를 `main.cpp`로 사용합니다. 폰트 파일은 첫 번째 인자로 넘깁니다.

## 옵션

```cpp
if (ui.begin("Log", {.width = 320, .max_height = 200})) {
    ui.label("Ready");
    ui.end();
}
```

`begin`은 창을 열고 `end`는 창을 닫습니다.
`begin`의 두 번째 인자로 옵션을 지정합니다.

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `pos` | `{40, 40}` | 처음 위치 |
| `width` | `340` | 너비(픽셀) |
| `cls` | 없음 | 창의 스타일 클래스 |
| `movable` | `true` | 제목줄을 끌면 창이 움직입니다 |
| `resizable` | `true` | `false`이면 크기 조절을 끕니다 |
| `max_height` | `0` | `0`이면 높이가 내용을 따릅니다.<br>더 큰 값이면 높이를 제한하고, 넘치는 내용은 스크롤됩니다 |
| `min_width` | `160` | 최소 너비(픽셀) |
| `open` | `nullptr` | `bool`을 가리키는 포인터. 제목줄에 닫기 버튼을 추가합니다.<br>누르면 값이 `false`가 됩니다. 값이 `false`인 동안 창은 숨겨지고 `begin`은 `false`를 반환합니다 |
| `collapsible` | `false` | 제목줄에 본문을 숨기고 보이는 화살표를 추가합니다.<br>창이 접혀 있는 동안 `begin`은 `false`를 반환합니다 |
| `title_bar` | `true` | `false`이면 제목줄을 없애며, 제목, 닫기 버튼, 화살표, 끌어서 옮기기도 함께 없어집니다 |

## 제목줄

```cpp
bool show = true;
if (ui.begin("Tools", {.open = &show, .collapsible = true})) {
    ui.label("Ready");
    ui.end();
}
```

- `open`은 닫기 버튼을, `collapsible`은 접기 화살표를 추가합니다. 함께 쓰거나 하나만 쓸 수 있습니다.
- 창을 다시 열려면 `show`를 `true`로 바꿉니다. 예를 들어 다른 창의 체크박스에서 바꿉니다.
- `begin`이 `false`를 반환하면 `end()`를 호출하지 않습니다. 접힌 창도 마찬가지입니다.
- 창은 닫혀 있거나 접혀 있는 동안에도 위치, 크기, 스크롤 위치를 유지합니다.
- 접힌 창은 제목줄만 보이며 크기를 조절할 수 없습니다.
- 닫기 버튼과 화살표는 `grip` 규칙의 `mark` 색을 사용합니다. [스타일](usage.ko.md#속성)을 참고하세요.
- 제목줄이 없으면 사용자가 창을 옮길 수 없고 `movable`은 효과가 없습니다.

## 크기 조절

- 오른쪽 아래 모서리를 끌면 너비와 높이가 바뀝니다.
- 오른쪽 가장자리를 끌면 너비가, 아래 가장자리를 끌면 높이가 바뀝니다.
- 사용자가 바꾼 방향은 그 크기로 고정됩니다. 바꾸지 않은 방향은 계속 자동입니다.
- 최소 높이는 제목줄 높이에 40 px를 더한 값입니다.

## 창 정보

```cpp
cx::gui::WindowInfo info;
if (ui.windowInfo("Log", info)) std::printf("%.0f x %.0f\n", info.size.x, info.size.y);
```

`windowInfo(title, info)`는 이전 프레임에 만든 창의 상태를 `info`에 채웁니다.
해당 창이 없으면 `false`를 반환합니다.
창 레이아웃을 저장할 때 사용합니다.

| 필드 | 설명 |
|---|---|
| `pos`, `size` | 위치와 크기 |
| `scroll`, `max_scroll` | 세로 스크롤 위치와 그 최댓값. 내용이 모두 보이면 `max_scroll`은 0입니다 |
| `scroll_x`, `max_scroll_x` | 가로 방향의 같은 값 |

## 하위 영역

```cpp
std::vector<std::string> lines = {"first", "second", "third"};
if (ui.beginChild("log", {0, 120})) {
    for (const std::string& line : lines) ui.selectable(line.c_str(), false);
    ui.endChild();
}
```

`beginChild(id, size)`는 창 안에 스크롤되는 영역을 만듭니다.

- 너비가 0 이하이면 한 줄을 채웁니다.
- 하위 영역에는 다른 하위 영역을 포함해 모든 위젯을 넣을 수 있습니다.
- `selectable(label, selected)`는 클릭되면 `true`를 반환하는 행입니다.

## 리스트 박스

```cpp
std::vector<std::string> names = {"a.txt", "b.txt", "c.txt"};
int selected = -1;
if (ui.listBox("files", selected, names, {.height = 126})) std::printf("%s\n", names[selected].c_str());
```

`listBox`는 선택이 바뀌면 `true`를 반환합니다.

- 리스트 박스를 클릭하면 포커스를 받습니다. 이후 `Up`, `Down`, `Home`, `End`로 선택을 옮깁니다.
- 선택한 항목은 화면 안으로 스크롤됩니다.
- `height`를 지정하지 않으면 여섯 행이 보입니다.

## 스크롤

창, 하위 영역, 여러 줄 입력은 내용이 보이는 영역보다 크면 스크롤됩니다.
내용이 보이는 영역보다 넓으면 가로 스크롤바가 나타납니다.

| 동작 | 결과 |
|---|---|
| 마우스 휠 | 휠 한 칸에 48 px씩 세로로 스크롤합니다 |
| `Shift`와 마우스 휠, 또는 가로 휠 | 가로로 스크롤합니다 |
| 가로로만 스크롤되는 영역 위의 휠 | 가로로 스크롤합니다 |
| 스크롤바 손잡이 끌기 | 손잡이 위치로 스크롤합니다 |
| 스크롤바 트랙 클릭 | 클릭한 위치로 이동합니다 |

- 휠은 마우스 아래에서 해당 방향으로 더 스크롤할 수 있는 가장 안쪽 영역이 받습니다. 그 영역이 끝에 닿으면 바깥 영역이 스크롤됩니다.
- 보이는 영역 밖의 위젯은 잘려서 보이지 않으며 마우스에 반응하지 않습니다.
- 스크롤바와 크기 조절 손잡이의 모양은 `scrollbar` 규칙과 `grip` 규칙으로 정합니다. [스타일](usage.ko.md#속성)을 참고하세요.
