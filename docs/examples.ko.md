# 예제

[English](examples.md) | 한국어

- [예제 실행](#예제-실행)
- [플레이어](#플레이어)
- [쇼케이스](#쇼케이스)
- [메모](#메모)
- [빈 창](#빈-창)

## 예제 실행

```
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

Windows에서 MinGW를 사용하면 세 번째 명령에 `-G "MinGW Makefiles"`를 추가합니다.

| 예제 | Windows (MinGW) | Linux |
|---|---|---|
| 플레이어 | `.\build\examples\player\cx_gui_example_player.exe` | `./build/examples/player/cx_gui_example_player` |
| 쇼케이스 | `.\build\examples\showcase\cx_gui_example_showcase.exe` | `./build/examples/showcase/cx_gui_example_showcase` |
| 메모 | `.\build\examples\memo\cx_gui_example_memo.exe` | `./build/examples/memo/cx_gui_example_memo` |
| 빈 창 | `.\build\cx_gui_example_window.exe` | `./build/cx_gui_example_window` |

## 플레이어

직접 꾸민 타이틀바가 있는 음악 플레이어 창입니다. 소리는 재생하지 않습니다.

![음악 플레이어 예제](images/player.png)

| 파일 | 내용 |
|---|---|
| [main.cpp](../examples/player/main.cpp) | 타이틀바, 카드, 목록, 슬라이더 |
| [style.css](../examples/player/assets/style.css) | 창 전체의 스타일 |

## 쇼케이스

대부분의 위젯을 창 하나에 보여 줍니다. View 메뉴로 CSS 파일 두 개를 바꿔 적용합니다.

![어두운 스타일의 쇼케이스](images/showcase-dark.png)

![밝은 스타일의 쇼케이스](images/showcase-light.png)

| 파일 | 내용 |
|---|---|
| [main.cpp](../examples/showcase/main.cpp) | 위젯, 메뉴, 단축키 |
| [dark.css](../examples/showcase/assets/dark.css) | 어두운 스타일 |
| [light.css](../examples/showcase/assets/light.css) | 밝은 스타일 |

두 CSS 파일은 위쪽의 색 변수만 다릅니다.

## 메모

Enter나 버튼을 누르면 메모를 추가합니다.

![메모 예제](images/memo.png)

[examples/memo/main.cpp](../examples/memo/main.cpp)

```cpp
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>

using namespace cx::gui;

int main() {
    Window window("Memo", 480, 360);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) {
        std::printf("%s\n%s\n", window.error().c_str(), renderer.error().c_str());
        return 1;
    }

    std::string typed;
    std::string notes;
    int count = 0;

    auto add = [&] {
        if (typed.empty()) return;
        ++count;
        notes += std::to_string(count) + ". " + typed + "\n";
        typed.clear();
    };

    Ui ui(window, renderer);
    ui.add(column(
        style("title", label("Notes: ", count)),
        row(input("Write a note and press Enter", typed, add), button("Add", add)),
        style("notes", scroll(180, label(notes)))));

    if (!ui.loadStyle("assets/style.css"))
        std::printf("%s\n", ui.styleError().c_str());

    ui.run();
}
```

| 단계 | 코드 |
|---|---|
| 창 생성 | `Window`, `Renderer` |
| 오류 확인 | `ok()`, `error()` |
| 위젯 선언 | `ui.add(...)` |
| 스타일 읽기 | `ui.loadStyle(...)` |
| 창이 닫힐 때까지 실행 | `ui.run()` |

입력칸과 버튼의 함수가 `notes`, `count`, `typed`를 바꿉니다.

글자와 입력칸은 추가 코드 없이 새 값을 표시합니다.

[examples/memo/assets/style.css](../examples/memo/assets/style.css)

```css
window {
    padding: 24px;
    background: #f4f6f9;
    color: #1f2937;
    scrollbar-color: #c8ced8 #eef1f5;
}
column { gap: 14px; }
row    { gap: 10px; align-items: stretch; }
.title { font-size: 24px; font-weight: bold; }
.notes {
    align-self: stretch;
    padding: 14px;
    background: white;
    border-radius: 12px;
    line-height: 1.7;
}
input {
    flex-grow: 1;
    padding: 8px 12px;
    background: white;
    border: 1px solid #c8ced8;
    border-radius: 8px;
}
button {
    padding: 8px 16px;
    background: #2563eb;
    color: white;
    border-radius: 8px;
    font-weight: bold;
}
```

위젯은 [위젯](widgets.ko.md)에, CSS는 [스타일](style.ko.md)에 있습니다.

## 빈 창

위젯이 없는 창을 열고 닫힐 때까지 기다립니다.

[examples/window.cpp](../examples/window.cpp)

```cpp
#include <cstdio>
#include <cx/gui/window.hpp>

int main() {
    cx::gui::Window window("hello", 480, 300);
    if (!window.ok()) {
        std::fprintf(stderr, "%s\n", window.error().c_str());
        return 1;
    }
    window.waitClose();
}
```
