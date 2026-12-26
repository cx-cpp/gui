# 예제

[English](examples.md) | 한국어

- [예제 빌드](#예제-빌드)
- [플레이어](#플레이어)
- [쇼케이스](#쇼케이스)
- [메모](#메모)
- [메모장](#메모장)
- [빈 창](#빈-창)

## 예제 빌드

```bash
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

Windows에서 MinGW를 사용할 때는 첫 번째 `cmake` 명령에 `-G "MinGW Makefiles"`를 추가합니다.

| 예제 | Windows (MinGW) | Linux |
|---|---|---|
| 플레이어 | `.\build\examples\player\cx_gui_example_player.exe` | `./build/examples/player/cx_gui_example_player` |
| 쇼케이스 | `.\build\examples\showcase\cx_gui_example_showcase.exe` | `./build/examples/showcase/cx_gui_example_showcase` |
| 메모 | `.\build\examples\memo\cx_gui_example_memo.exe` | `./build/examples/memo/cx_gui_example_memo` |
| 메모장 | `.\build\examples\notepad\cx_gui_example_notepad.exe` | `./build/examples/notepad/cx_gui_example_notepad` |
| 빈 창 | `.\build\cx_gui_example_window.exe` | `./build/cx_gui_example_window` |

## 플레이어

위젯으로 만든 제목 표시줄을 사용하는 음악 플레이어 창입니다. 오디오는 재생하지 않습니다.

![음악 플레이어 예제](images/player.png)

| 파일 | 내용 |
|---|---|
| [main.cpp](../examples/player/main.cpp) | 제목 표시줄, 카드, 목록, 슬라이더 |
| [style.css](../examples/player/assets/style.css) | 창 전체의 스타일 |

## 쇼케이스

대부분의 위젯을 한 창에 표시합니다. View 메뉴에서 두 CSS 파일을 전환합니다.

![어두운 스타일의 쇼케이스](images/showcase-dark.png)

![밝은 스타일의 쇼케이스](images/showcase-light.png)

| 파일 | 내용 |
|---|---|
| [main.cpp](../examples/showcase/main.cpp) | 위젯, 메뉴, 단축키 |
| [dark.css](../examples/showcase/assets/dark.css) | 어두운 스타일 |
| [light.css](../examples/showcase/assets/light.css) | 밝은 스타일 |

두 CSS 파일은 파일 맨 위의 색상 변수만 다릅니다.

## 메모

입력 상자에서 Enter를 누르거나 버튼을 클릭하면 메모를 추가합니다.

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
        std::printf(
            "%s\n%s\n",
            window.error().c_str(),
            renderer.error().c_str()
        );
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
    ui.add(
        column(
            label("Notes: ", count).style("title"),
            row(
                input("Write a note and press Enter", typed, add),
                button("Add", add)
            ),
            scroll(180, label(notes)).style("notes")
        )
    );

    if (!ui.loadStyle("assets/style.css"))
        std::printf("%s\n", ui.styleError().c_str());

    ui.run();
}
```

입력 상자와 버튼의 `add` 콜백이 `notes`, `count`, `typed`를 변경합니다. 레이블과 입력 상자는 이 변수들에 바인딩되어 있으므로 별도의 코드 없이 새 값을 표시합니다.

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

## 메모장

창을 여러 개 여는 메모장입니다. 창 하나를 함수 하나로 만들고, 메뉴와 편집 칸은 [id](widgets.ko.md#id)로 찾습니다.

[examples/notepad/main.cpp](../examples/notepad/main.cpp), [examples/notepad/assets/style.css](../examples/notepad/assets/style.css)

| 부분 | 코드 |
|---|---|
| 구조 | `notepadMenu()`와 `notepadBody()`는 인자 없이 `.id(...)`를 붙인 위젯을 반환합니다 |
| 동작 | `notepadWindow(Ui&)`에서 `ui.find<TextArea>("editor")`와 `ui.on("save", ...)`를 사용합니다 |
| 값 | `textarea(hint, 20)`와 `check(text, true)`가 값을 직접 보관합니다. 창 하나의 공유 상태는 콜백이 캡처한 `std::shared_ptr` 값에 둡니다. |
| 새 창 | `ui.app().open("메모장", 900, 600, notepadWindow)` |
| 닫기 | `ui.onCloseRequest`와 `ui.ask`로 변경 내용을 저장할지 묻습니다 |
| 메뉴 | 메뉴 텍스트의 `&`로 Alt 액세스 키를 지정합니다 |

## 빈 창

위젯 없이 창을 열고 창이 닫힐 때까지 기다립니다. `<cx/gui/window.hpp>`만 사용합니다.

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
