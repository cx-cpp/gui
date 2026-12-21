[English](widgets.md) | [한국어](widgets.ko.md)

[README](../README.ko.md) / 위젯

# 위젯

gui의 위젯을 설명합니다. 창은 [창](window.ko.md), 위젯의 위치는 [배치](layout.ko.md)에서 설명합니다.

## 목차

- [예제](#예제)
- [공통 옵션](#공통-옵션)
- [위젯 목록](#위젯-목록)
- [리스트 박스](#리스트-박스)
- [콤보박스](#콤보박스)
- [탭](#탭)
- [트리](#트리)
- [색 선택기](#색-선택기)
- [스타일 클래스](#스타일-클래스)

## 예제

다음 프로그램은 기본 위젯, 값을 고르는 위젯, 표와 열이 있는 탭을 세 개의 창에 보여 줍니다.

![위젯 예제](widgets_example.png)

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
    Window window("widgets", 980, 560);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: widgets <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;

    bool enabled = true, more = true, project = true, src = true;
    float volume = 0.6f;
    int clicks = 0, size = 1, mode = 1, file = 1, tab = 0, picked = 0;
    Color tint = Color::hex(0x5b8cff);
    std::string name = "gui";
    std::string notes = "Long lines wrap at word boundaries.";
    const std::vector<std::string> modes = {"Fast", "Balanced", "Small"};
    const std::vector<std::string> files = {"main.cpp", "window.cpp", "style.css", "README.md"};
    const std::vector<std::string> tabs = {"Table", "Columns"};
    const char* rows[][2] = {{"main.cpp", "4 KB"}, {"window.cpp", "12 KB"}, {"style.css", "2 KB"}};

    sdl::Backend backend(window, renderer);
    while (!backend.pollEvents(ui).close()) {
        backend.sync(ui);
        ui.newFrame();

        if (ui.begin("Basic", {.pos = {20, 20}, .width = 300})) {
            if (ui.button("Default")) ++clicks;
            ui.tooltip("A plain button");
            ui.sameLine();
            if (ui.button("Primary", {.cls = "primary"})) ++clicks;
            ui.sameLine();
            ui.button("Disabled", {.disabled = true});
            ui.label("Clicked " + std::to_string(clicks) + " times", {.cls = "muted"});
            ui.separator();
            ui.checkbox("Enabled", enabled);
            ui.radioButton("Small", size, 0);
            ui.sameLine();
            ui.radioButton("Medium", size, 1);
            ui.sameLine();
            ui.radioButton("Large", size, 2);
            ui.slider("Volume", volume, 0.f, 1.f, "%.2f");
            ui.progress(volume);
            if (ui.header("More", more)) ui.label("Shown while the header is open", {.cls = "muted"});
            ui.inputText("Name", name);
            ui.inputMultiline("##notes", notes, {.width = -1, .height = 64});
            ui.end();
        }

        if (ui.begin("Choose", {.pos = {340, 20}, .width = 300})) {
            ui.combo("Mode", mode, modes);
            ui.colorEdit("Tint", tint);
            ui.listBox("files", file, files, {.height = 84});
            if (ui.treeNode("project", project)) {
                if (ui.treeNode("src", src)) {
                    if (ui.selectable("main.cpp", picked == 0)) picked = 0;
                    if (ui.selectable("window.cpp", picked == 1)) picked = 1;
                    ui.treePop();
                }
                if (ui.selectable("README.md", picked == 2)) picked = 2;
                ui.treePop();
            }
            ui.end();
        }

        if (ui.begin("Layout", {.pos = {660, 20}, .width = 300})) {
            ui.tabBar("layout", tab, tabs);
            if (tab == 0) {
                ui.beginTable({"Name", "Size"}, {2.f, 1.f});
                for (const auto& row : rows) {
                    ui.label(row[0]);
                    ui.nextColumn();
                    ui.label(row[1]);
                    ui.nextColumn();
                }
                ui.endTable();
            } else {
                ui.beginColumns(2);
                ui.button("Left", {.width = -1});
                ui.nextColumn();
                ui.button("Right", {.width = -1});
                ui.nextColumn();
                ui.endColumns();
            }
            ui.end();
        }

        renderer.fill(11, 12, 15, 255);
        backend.draw(ui);
        renderer.show();
    }
}
```

- 위젯의 값은 프로그램의 변수입니다. `bool`, `float`, `int`, `Color`, `std::string`을 사용합니다.
- `button`은 클릭된 프레임에 `true`를 반환합니다. `.cls = "primary"`는 스타일 클래스를 고르고, `.disabled = true`는 위젯을 비활성화합니다.
- `radioButton("Small", size, 0)`은 클릭되면 `size`를 0으로 바꿉니다. 한 그룹의 버튼은 같은 변수를 사용합니다.
- `slider(label, value, min, max, format)`는 `value`를 편집합니다. `progress(fraction)`은 0에서 1 사이의 값을 받습니다.
- `header(label, open)`은 클릭하면 `open`을 바꾸고 그 값을 반환합니다.
- `tooltip`은 바로 앞의 위젯에 대한 설명을 보여 줍니다. [툴팁](window.ko.md#툴팁)을 참고하세요.
- `listBox`, `combo`, `colorEdit`, `treeNode`, `tabBar`는 아래에서 설명합니다.
- [시작하기](../README.ko.md#시작하기)와 같은 방법으로 빌드하고, 이 코드를 `main.cpp`로 사용합니다. 폰트 파일은 첫 번째 인자로 넘깁니다.

## 공통 옵션

대부분의 위젯은 옵션 인자를 받습니다.

| 옵션 | 설명 |
|---|---|
| `cls` | 위젯의 스타일 클래스. [스타일 클래스](#스타일-클래스)를 참고하세요 |
| `width` | `0`은 자동, 양수는 픽셀, 음수는 줄의 남은 너비를 채웁니다 |
| `height` | `0`이면 스타일에서 높이를 가져옵니다 |
| `disabled` | `true`이면 위젯이 흐려지고 마우스에 반응하지 않습니다 |
| `wrap` | `inputMultiline`에만 있습니다. `false`이면 긴 줄이 가로로 스크롤됩니다 |

레이블에서 `##` 뒤의 글자는 ID에만 쓰이고 화면에는 표시되지 않습니다.
한 창에 레이블이 같은 위젯이 둘 있으면 ID가 달라야 합니다. 레이블에 `##이름`을 붙이거나 `pushId`를 사용합니다.

## 위젯 목록

| 함수 | 설명 |
|---|---|
| `label(text)` | 글자 한 줄 |
| `button(label)` | 클릭된 프레임에 `true`를 반환합니다 |
| `checkbox(label, value)` | `bool`을 바꿉니다. 값이 바뀌면 `true`를 반환합니다 |
| `radioButton(label, value, mine)` | 클릭되면 `int`인 `value`를 `mine`으로 바꿉니다. 값이 바뀌면 `true`를 반환합니다 |
| `slider(label, value, min, max, format)` | `float`를 편집합니다. `format`은 printf 형식이며 기본값은 `"%.2f"`입니다. 값이 바뀌면 `true`를 반환합니다 |
| `progress(fraction)` | 진행 바. `fraction`은 0에서 1 사이입니다 |
| `header(label, open)` | 클릭하면 `open`을 바꾸고 그 값을 반환하는 행 |
| `separator()` | 가로선 |
| `selectable(label, selected)` | 선택할 수 있는 행. 클릭되면 `true`를 반환합니다 |
| `listBox(id, selected, items)` | 스크롤되는 목록. [리스트 박스](#리스트-박스)를 참고하세요 |
| `combo(label, selected, items)` | 드롭다운 목록. [콤보박스](#콤보박스)를 참고하세요 |
| `tabBar(id, current, labels)` | 탭 줄. [탭](#탭)을 참고하세요 |
| `treeNode(label, open)`와 `treePop()` | 열고 닫는 노드. [트리](#트리)를 참고하세요 |
| `colorEdit(label, color)` | 선택기가 있는 색 견본. [색 선택기](#색-선택기)를 참고하세요 |
| `inputText(label, text)` | 한 줄 텍스트 입력. [텍스트 입력](usage.ko.md#텍스트-입력)을 참고하세요 |
| `inputMultiline(label, text)` | 여러 줄 텍스트 입력. [텍스트 입력](usage.ko.md#텍스트-입력)을 참고하세요 |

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

## 콤보박스

```cpp
const std::vector<std::string> modes = {"Fast", "Balanced", "Small"};
int mode = 1;
if (ui.combo("Mode", mode, modes)) std::printf("%s\n", modes[mode].c_str());
```

`combo(label, selected, items)`는 선택한 항목을 필드에 보여 줍니다. 필드를 클릭하면 아래에 목록이 열립니다.
선택이 바뀌면 `true`를 반환합니다.

- `selected`는 `items`의 인덱스입니다. `-1`이면 필드가 비어 있습니다.
- 목록은 필드와 너비가 같고, 220 px를 넘으면 스크롤됩니다.
- 항목을 고르면 목록이 닫힙니다. 목록 밖을 클릭하거나, 필드를 다시 클릭하거나, `Escape`를 눌러도 닫힙니다.
- 레이블은 필드의 오른쪽에 그려집니다. `width`는 필드의 너비를 정합니다.

## 탭

```cpp
int tab = 0;
ui.tabBar("layout", tab, {"Table", "Columns"});
if (tab == 0) {
    ui.label("The table");
} else {
    ui.label("The columns");
}
```

`tabBar(id, current, labels)`는 탭을 그리고, 사용자가 탭을 클릭하면 `current`를 바꿉니다.
`current`가 바뀌면 `true`를 반환합니다.

- `tabBar`는 아무것도 숨기지 않습니다. 탭의 내용은 `current`에 대한 `if`로 보여 줍니다.
- `id`는 탭 줄의 이름입니다. 탭은 나란히 놓이며 스크롤되지 않습니다.

## 트리

```cpp
bool open = true;
if (ui.treeNode("src", open)) {
    ui.selectable("main.cpp", false);
    ui.treePop();
}
```

`treeNode(label, open)`는 클릭하면 `open`을 바꾸고 그 값을 반환합니다.

- 자식은 들여쓰기됩니다. 들여쓰기는 `tree` 규칙의 `size`이며 기본값은 18 px입니다.
- `treePop()`은 자식 다음에, `treeNode`가 `true`를 반환했을 때만 호출합니다.
- 노드는 중첩할 수 있습니다. 자식이 없는 노드는 `selectable`입니다.

## 색 선택기

```cpp
cx::gui::Color tint = cx::gui::Color::hex(0x5b8cff);
if (ui.colorEdit("Tint", tint)) apply(tint);
```

`colorEdit(label, color)`는 색을 견본으로 보여 줍니다. 견본을 클릭하면 선택기가 있는 팝업이 열립니다.
색이 바뀌면 `true`를 반환합니다.

- 선택기에는 채도와 명도를 고르는 사각형, 색조 바, 알파 슬라이더가 있습니다. 그 아래의 16진수 값은 빨강, 초록, 파랑 부분을 보여 줍니다.
- 알파는 `Color`의 `a` 필드입니다.
- 채도나 명도가 0인 동안에도 색조는 유지됩니다.
- `width`는 견본의 너비를 정합니다. 기본값은 44 px입니다.

## 스타일 클래스

기본 테마가 정의하는 클래스입니다. 직접 만든 클래스는 CSS에 정의합니다. [스타일](usage.ko.md#스타일)을 참고하세요.

| 클래스 | 위젯 | 모양 |
|---|---|---|
| `primary` | `button` | 강조 색 |
| `danger` | `button` | 빨강 |
| `ghost` | `button` | 마우스를 올리기 전에는 배경이 없습니다 |
| `muted` | `label` | 흐린 글자 |
| `heading` | `label` | 큰 글자 |
| `accent` | `label` | 강조 색 |
