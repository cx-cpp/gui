# 사용 가이드

[English](usage.md) | 한국어

라이브러리를 프로젝트에 추가하는 방법과 프로그램의 구조를 설명합니다. 위젯 함수는 [위젯](widgets.ko.md), CSS는 [스타일](style.ko.md) 문서에서 설명합니다.

- [프로젝트에 추가](#프로젝트에-추가)
- [프로그램 구조](#프로그램-구조)
- [창 옵션](#창-옵션)
- [여러 창](#여러-창)
- [컴포넌트](#컴포넌트)
- [창 닫기](#창-닫기)
- [레이아웃](#레이아웃)
- [글꼴과 이미지](#글꼴과-이미지)
- [파일 경로](#파일-경로)
- [텍스트 파일](#텍스트-파일)
- [타이머](#타이머)
- [수명과 스레드](#수명과-스레드)
- [플랫폼별 차이](#플랫폼별-차이)
- [문제 해결](#문제-해결)
- [제한 사항](#제한-사항)

## 프로젝트에 추가

### CMake

```cmake
cmake_minimum_required(VERSION 3.21)
project(myapp LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui
  GIT_TAG main)
FetchContent_MakeAvailable(gui)

add_executable(myapp src/main.cpp)
target_link_libraries(myapp PRIVATE cx::gui)
```

| 옵션 | 기본값 | 동작 |
|---|---|---|
| `CX_GUI_FETCH_SDL` | `ON` | SDL3가 설치되어 있지 않으면 내려받습니다 |
| `CX_GUI_BUILD_EXAMPLES` | 이 저장소가 최상위 프로젝트일 때만 `ON` | 예제를 빌드합니다 |
| `CX_GUI_BUILD_TESTS` | 이 저장소가 최상위 프로젝트일 때만 `ON` | 테스트를 빌드합니다 |

빌드하면 별칭 `cx::gui`를 가진 정적 라이브러리 `cx_gui`가 만들어집니다. 설치 단계는 없으며, 같은 CMake 빌드에서 타깃을 링크합니다.

### stoke

[stoke](https://github.com/dvdsvds/stoke)는 C/C++ 패키지 관리자이자 빌드 도구입니다. CMake 프로젝트를 만들고, GitHub 저장소의 라이브러리를 추가하고, 빌드와 실행을 수행합니다.

1. stoke [README](https://github.com/dvdsvds/stoke#installation)에 따라 stoke를 설치합니다.

   | 시스템 | 설치 방법 |
   |---|---|
   | Windows | [최신 릴리스](https://github.com/dvdsvds/stoke/releases/latest)의 `stoke-setup-X.Y.Z.exe`를 실행하고 **Add stoke to PATH environment variable**을 선택합니다 |
   | macOS, Linux | [최신 릴리스](https://github.com/dvdsvds/stoke/releases/latest)에서 시스템에 맞는 `.tar.gz` 파일을 내려받고, 내려받은 폴더에서 아래 명령을 실행합니다 |

   ```bash
   mkdir -p ~/.local/share
   tar xzf stoke-*.tar.gz -C ~/.local/share
   echo 'export PATH="$HOME/.local/share/stoke:$PATH"' >> ~/.bashrc
   ```

   stoke를 사용하려면 CMake, C++ 컴파일러, Git도 필요합니다. 이 라이브러리는 CMake 3.21 이상이 필요합니다. 새 터미널을 열고 `stoke --version`으로 설치를 확인합니다.

2. 프로젝트를 만들고 라이브러리를 추가합니다.

   ```bash
   stoke init myapp
   cd myapp
   stoke add cx-cpp/gui@main --target cx_gui
   ```

   `stoke init`은 `src/main.cpp`가 포함된 C++20 CMake 프로젝트를 만듭니다. `stoke add`는 이 저장소를 내려받아 프로젝트와 함께 빌드하고 링크합니다. `--target cx_gui`는 링크할 라이브러리 타깃의 이름입니다.

   | `@` 뒤의 값 | `stoke update` 동작 |
   |---|---|
   | `main` 또는 다른 브랜치 | 브랜치의 최신 커밋으로 옮깁니다 |
   | 태그 | 같은 형식의 더 새로운 태그로 옮깁니다 |
   | 커밋 해시 | 해당 커밋에 고정됩니다 |

   사용 중인 커밋은 `stoke.lock`에 기록됩니다.

3. `src/main.cpp`를 다음 코드로 바꿉니다.

   ```cpp
   #include <cx/gui/ui.hpp>

   using namespace cx::gui;

   int main() {
       Window window("myapp", 360, 200);
       Renderer renderer(window);
       if (!window.ok() || !renderer.ok()) return 1;

       int count = 0;
       Ui ui(window, renderer);
       ui.add(
           column(
               label("Count: ", count),
               button("Add", [&] { ++count; }).icon("plus")
           )
       );
       ui.loadStyle("assets/style.css");
       ui.run();
   }
   ```

4. 프로젝트 폴더의 `src/` 옆에 `assets/style.css`를 만듭니다.

   ```css
   window { padding: 24px; }
   button { background: #3b6cf6; color: white; border: none; }
   ```

   stoke 1.3.0 이상은 빌드할 때마다 `assets/`를 실행 파일 옆에 복사합니다. 예를 들어 `.stoke/build/debug/assets/style.css`에 복사됩니다. 라이브러리는 현재 폴더와 실행 파일 폴더를 차례로 검색하므로 두 위치 모두에서 파일을 찾습니다. 이전 버전의 stoke는 `assets/`를 복사하지 않으므로, 프로젝트 폴더에서 실행할 때만 파일을 찾습니다.

5. 빌드하고 실행합니다.

   ```bash
   stoke build
   stoke run
   ```

   첫 빌드에서는 SDL3도 함께 컴파일합니다. 빌드 결과는 `.stoke/build/`에 생성됩니다. `stoke watch`는 파일이 바뀔 때마다 다시 빌드하고 프로그램을 다시 실행합니다.

## 프로그램 구조

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    Window window("Title", 480, 320);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) return 1;

    int count = 0;
    Ui ui(window, renderer);
    ui.add(
        column(
            label("Count: ", count),
            button("Add", [&] { ++count; }),
            button("Quit", [&] { ui.close(); })
        )
    );
    ui.loadStyle("assets/style.css");
    ui.run();
}
```

| 단계 | 코드 |
|---|---|
| 창 생성 | `Window window(title, width, height, options)` |
| 렌더러 생성 | `Renderer renderer(window)` |
| 오류 확인 | `window.ok()`, `renderer.ok()`, `window.error()`, `renderer.error()` |
| UI 생성 | `Ui ui(window, renderer)` |
| 위젯 추가 | `ui.add(...)`, `setTitleBar`, `setMenuBar`, `setStatusBar` |
| 스타일 적용 | `setStyle`, `loadStyle`, `watchStyle` |
| 실행 | `ui.run()`은 창이 닫히거나 `ui.close()`가 호출되면 반환됩니다 |
| 정리 | `main`이 끝나면 객체가 선언의 역순으로 소멸합니다 |

콜백에서 바인딩된 변수를 바꾸면 화면에 바로 반영됩니다.

## 창 옵션

```cpp
Window window("Title", 480, 320, {.resizable = false});
```

| `WindowOptions` 멤버 | 기본값 | 동작 |
|---|---|---|
| `resizable` | `true` | 사용자가 창 크기를 바꿀 수 있습니다 |
| `high_dpi` | `true` | 고해상도 그리기 표면을 요청합니다 |
| `fullscreen` | `false` | 화면 전체를 채웁니다 |
| `borderless` | `false` | 제목 표시줄과 테두리를 숨깁니다 |
| `maximized` | `false` | 최대화된 상태로 시작합니다 |
| `always_on_top` | `false` | 다른 창보다 항상 위에 표시합니다 |
| `transparent` | `false` | 투명한 창을 요청합니다 |
| `parent` | `nullptr` | 부모 창의 `Ui`입니다. 창이 부모 창보다 항상 위에 표시됩니다. |
| `modal` | `false` | `parent`와 함께 지정하면 창이 열려 있는 동안 부모 창이 입력을 받지 않습니다 |

지정 초기화자(designated initializer)는 표의 순서대로 작성해야 합니다.

`App` 없이 사용하면 운영체제가 부모 창을 소멸시킬 때 자식 창도 함께 소멸시킵니다. 부모 `Window`를 `parent`로 지정하는 창보다 먼저 선언해 더 나중에 소멸되도록 합니다. `App` 없이 `modal`이 부모 창의 입력을 막는 방식은 운영체제에 따라 다릅니다.

## 여러 창

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    App app;
    Ui& main = app.open("메모장", 760, 480);
    main.setMenuBar(
        menuBar(
            menu(
                "파일",
                item("새 창").onClick([&] {
                    Ui& other = app.open("메모장", 760, 480);
                    other.add(label("새 창"));
                }),
                item("창 닫기").onClick([&] { main.close(); })
            )
        )
    );
    main.add(label("첫 번째 창"));
    app.run();
}
```

`App`은 여러 창을 하나의 이벤트 루프에서 처리합니다. 창이 하나인 프로그램은 지금처럼 `Window`, `Renderer`, `Ui`와 `ui.run()`을 사용할 수 있습니다.

| 함수 | 설명 |
|---|---|
| `Ui& App::open(const std::string& title, int width, int height, const WindowOptions& options = {})` | 창을 열고 그 창의 `Ui`를 반환합니다. `run()` 전에도, 콜백 안에서도 호출할 수 있습니다. |
| `Ui& App::open(title, width, height, build)`, `Ui& App::open(title, width, height, options, build)` | 창을 열고 그 창의 `Ui`로 `build(ui)`를 호출한 뒤 `Ui`를 반환합니다. `build`는 `std::function<void(Ui&)>`입니다. |
| `App& Ui::app() const` | 이 창을 연 `App`입니다. `App::open`으로 만들지 않은 `Ui`에서는 `std::logic_error`를 던집니다. |
| `bool Ui::openNew()` | `App::open`이 이 창을 열 때 쓴 제목, 크기, 옵션, 만드는 함수로 창을 하나 더 엽니다. 만드는 함수 없이 연 창이면 빈 창을 엽니다. `App::open`으로 만들지 않은 `Ui`에서는 아무것도 하지 않고 `false`를 반환합니다. |
| `App()`, `App(std::string title, int width, int height)` | 앱을 만듭니다. 제목과 크기는 연 창이 없을 때 `run()`이 여는 창에 쓰입니다. |
| `bool App::loadStyle(const std::string& path)`, `bool App::watchStyle(const std::string& path)` | 나중에 여는 창을 포함한 앱의 모든 창에 같은 [스타일](style.ko.md#스타일-불러오기)을 적용합니다. 스타일 오류가 있는 창이 있으면 `false`를 반환합니다. 연 창이 없으면 `true`를 반환합니다. |
| `const std::string& App::styleError() const` | 처음 열린 창의 스타일 오류를 한 줄에 하나씩 반환합니다 |
| `void App::run()` | 모든 창의 이벤트를 처리합니다. 마지막 창이 닫히거나 `quit()`이 호출되면 반환됩니다. |
| `void App::quit()` | 모든 창을 닫습니다 |
| `std::size_t App::windows() const` | 열려 있는 창의 수를 반환합니다 |
| `const std::string& App::error() const` | 마지막으로 열지 못한 창의 실패 원인을 반환합니다 |
| `void Ui::onClose(std::function<void()> callback)` | 창이 닫힐 때 한 번 호출됩니다. `App` 없이 `ui.run()`을 사용할 때도 호출됩니다. |

| 항목 | 규칙 |
|---|---|
| 창 닫기 | 닫기 버튼, `ui.close()`, 시스템의 닫기 요청은 해당 창 하나만 닫습니다. 창은 처리 중인 이벤트와 그 콜백이 모두 끝난 뒤에 제거됩니다. |
| 부모 창 닫기 | `parent`를 지정해 연 창은 부모 창과 함께 닫힙니다. 이 창들의 `onClose` 콜백은 부모 창의 콜백보다 먼저 호출됩니다. |
| 프로그램 종료 | 열린 창이 없으면 `App::run()`이 반환됩니다. 콘솔의 Ctrl+C 같은 시스템의 종료 요청은 모든 창을 닫습니다. |
| `Ui&` | 해당 창의 `onClose` 콜백이 반환될 때까지 유효합니다 |
| 바인딩된 변수 | 해당 창의 `onClose` 콜백이 반환될 때까지 유지되어야 합니다. 콜백 안에서 소멸시킬 수 있습니다. |
| 열지 못한 창 | `open`은 닫힌 상태의 `Ui`를 반환합니다. 실패 원인은 `error()`로 확인하며, `onClose` 콜백은 호출되지 않습니다. |
| 글꼴 | `setFont`를 호출하지 않은 창들은 시스템 글꼴 하나를 함께 사용합니다 |
| 위치 | 새 창은 마지막으로 연 창에서 오른쪽과 아래로 32px 떨어진 위치에 열립니다. `parent`를 지정한 창은 부모 창의 가운데에 열립니다. |
| `ui.run()` | `open`이 반환한 `Ui`에서 호출하면 `App::run()`을 호출합니다 |
| 함께 사용 | `App`에 열린 창이 있는 동안 별도의 `Window`를 `ui.run()`으로 실행하지 않습니다 |
| 스레드 | `App`은 메인 스레드에서만 사용합니다 |

```cpp
bool done = false;
Ui& settings = app.open(
    "설정",
    360,
    240,
    {.resizable = false, .parent = &main, .modal = true}
);
settings.add(button("확인", [&] { settings.close(); }));
settings.onClose([&] { done = true; });
```

| `WindowOptions` 멤버 | `App`에서의 동작 |
|---|---|
| `parent` | 창이 부모 창보다 항상 위에 표시되며, 부모 창이 닫히면 함께 닫힙니다 |
| `modal` | `parent`와 함께 지정하면 창이 닫힐 때까지 부모 창이 마우스와 키보드 입력을 받지 않습니다. 부모 창을 누르면 이 창을 앞으로 가져옵니다. |

창 하나를 만드는 함수가 있으면 같은 종류의 창을 더 열 수 있습니다. 창마다 위젯, [값](widgets.ko.md#값을-가지는-위젯), [id](widgets.ko.md#id)를 따로 가집니다.

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

void notepadWindow(Ui& ui) {
    ui.setMenuBar(
        menuBar(
            menu(
                "File",
                item("New Window").id("new-window").shortcut("Ctrl+Shift+N")
            )
        )
    );
    ui.add(textarea("Text").id("editor"));
    ui.on("new-window", [&ui] { ui.openNew(); });
}

int main() {
    App app;
    app.open("Notepad", 900, 600, notepadWindow);
    app.run();
}
```

## 컴포넌트

```cpp
// include/menubar/menubar.hpp
#pragma once
#include <cx/gui/ui.hpp>

cx::gui::Component menubar();
```

```cpp
// src/menubar/menubar.cpp
#include "menubar/menubar.hpp"

using namespace cx::gui;

Component menubar() {
    return Component(
        [] {
            return menuBar(
                menu(
                    "File",
                    item("New Window").id("new-window").shortcut("Ctrl+Shift+N"),
                    item("Exit").id("exit")
                )
            );
        },
        [](Ui& ui) {
            ui.on("new-window", [&ui] { ui.openNew(); });
            ui.on("exit", [&ui] { ui.close(); });
        }
    );
}
```

```cpp
// src/main.cpp
#include "menubar/menubar.hpp"

int main() {
    cx::gui::App notepad("Notepad", 1280, 720);
    notepad.watchStyle("style/style.css");
    notepad.add(menubar());
    notepad.run();
}
```

컴포넌트는 메뉴 표시줄처럼 창을 이루는 한 부분과 그 동작을 묶은 것입니다. 파일 하나에 따로 정의할 수 있습니다.

| 함수 | 설명 |
|---|---|
| `Component(std::function<NodePtr()> make, std::function<void(Ui&)> behave = nullptr)` | `make`는 그 부분의 위젯을 만듭니다. `behave`는 주로 [`ui.on`](widgets.ko.md#id)으로 동작을 붙입니다. |
| `void App::add(const Component& component)` | 앱의 모든 창에 컴포넌트를 붙입니다. 나중에 여는 창에도 붙습니다. |
| `void Component::attach(Ui& ui) const` | 창 하나에 컴포넌트를 붙입니다 |

| 항목 | 규칙 |
|---|---|
| 위치 | `menuBar`는 메뉴 표시줄, `titleBar`는 제목 표시줄, `statusbar`는 상태 표시줄에 들어가고, 그 밖의 위젯은 창 내용에 추가됩니다 |
| 순서 | 창마다 `make`를 실행하고 위젯을 배치한 뒤 `behave`를 실행합니다. 컴포넌트는 `add`한 순서대로, `App::open`의 만드는 함수보다 먼저 붙습니다. |
| 창 | `parent`로 연 창에는 컴포넌트를 붙이지 않습니다 |
| 기본 창 | 연 창이 없으면 `App::run()`이 `App` 생성자에 준 제목과 크기로 창을 하나 엽니다. `App()`은 확장자를 뺀 프로그램 파일 이름과 960 × 640을 사용합니다. |
| 수명 | 컴포넌트는 복사됩니다. `make`와 `behave`가 캡처한 변수는 창을 여는 동안 유지되어야 합니다. |

## 창 닫기

```cpp
bool changed = false;
ui.onCloseRequest([&] {
    if (!changed) return true;
    ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int picked) {
        if (picked == 2) return;
        changed = false;
        ui.close();
    });
    return false;
});
```

| 함수 | 설명 |
|---|---|
| `void Ui::onCloseRequest(std::function<bool()> callback)` | 창이 닫히기 전에 호출됩니다. `true`를 반환하면 창이 닫히고, `false`를 반환하면 열려 있습니다. |

| 항목 | 규칙 |
|---|---|
| 요청 | 닫기 버튼, Alt+F4, `ui.close()`, `App::quit()`, 시스템의 종료 요청 |
| 나중에 닫기 | `false`를 반환한 뒤 상태를 바꾸고 `ui.close()`를 다시 호출합니다. 콜백이 다시 호출되어 바뀐 상태로 결정합니다. |
| 콜백 안 | 콜백 안에서 호출한 `ui.close()`는 무시됩니다 |
| 메시지 상자 | [`ask`](widgets.ko.md#ask) 상자가 열려 있는 동안 닫기 버튼, Alt+F4, 시스템의 종료 요청은 무시됩니다. `ui.close()`와 `App::quit()`는 콜백을 호출합니다. |
| `App::quit()` | 창마다 콜백을 호출합니다. `false`를 반환한 창은 열려 있고 `App::run()`도 계속 실행됩니다. |
| 딸린 창 | `parent`로 연 창은 자기 콜백을 호출하지 않고 부모와 함께 닫힙니다 |
| `onClose` | 창이 닫힌 뒤에 호출됩니다. 창이 닫히는 것을 막을 수 없습니다. |

## 레이아웃

```cpp
ui.add(
    row(
        column(
            label("Left"),
            button("A", [] {})
        ),
        column(
            label("Right"),
            button("B", [] {})
        )
    )
);
```

`column`은 위젯을 위에서 아래로, `row`는 왼쪽에서 오른쪽으로 배치합니다. 크기, 간격, 정렬은 [레이아웃 속성](style.ko.md#레이아웃-속성)으로 지정합니다.

## 글꼴과 이미지

```cpp
Font font;
Font bold;
if (!font.load("assets/font.ttf") || !bold.load("assets/font-bold.ttf")) {
    return 1;
}

Ui ui(window, renderer);
ui.setFont(font, 16);
ui.setBoldFont(bold);
```

| 함수 | 설명 |
|---|---|
| `bool Font::load(const std::string& path)` | `.ttf` 또는 `.ttc` 파일을 불러옵니다. 실패하면 `false`를 반환합니다. |
| `void Ui::setFont(const Font& font, int size = 16)` | 글꼴과 크기(px)를 지정합니다 |
| `void Ui::setBoldFont(const Font& font)` | 굵은 텍스트에 사용할 글꼴을 지정합니다 |

`setFont`를 호출하지 않으면 `run()`이 시스템 글꼴을 불러옵니다.

| 시스템 | 우선 사용하는 글꼴 |
|---|---|
| Windows | 맑은 고딕(Malgun Gothic) |
| macOS | Apple SD Gothic Neo |
| Linux | Noto Sans KR |

굵은 글꼴이 없으면 굵은 텍스트를 조금 어긋나게 두 번 그립니다.

## 파일 경로

스타일, 이미지, 아이콘, 글꼴의 상대 경로는 다음 순서로 검색합니다.

| 순서 | 폴더 |
|---|---|
| 1 | CSS 파일이 있는 폴더(CSS의 `url()`에만 적용) |
| 2 | 현재 폴더 |
| 3 | 실행 파일이 있는 폴더 |

프로그램을 배포할 때는 `assets` 폴더를 실행 파일 옆에 둡니다.

경로는 UTF-8을 사용합니다.

## 텍스트 파일

```cpp
std::string text;
if (!readText("notes/메모.txt", text)) std::printf("Cannot open the file\n");
text += "\nnew line";
if (!writeText("notes/메모.txt", text)) std::printf("Cannot save the file\n");
writeText("notes/unix.txt", text, LineEnd::LF);
```

| 함수 | 설명 |
|---|---|
| `bool readText(const std::string& path, std::string& out)` | 파일 전체를 `out`에 읽습니다. 맨 앞의 UTF-8 BOM을 제거하고 `\r\n`, `\r`을 `\n`으로 바꿉니다. 파일을 읽지 못하면 `false`를 반환하며 `out`은 바뀌지 않습니다. |
| `bool writeText(const std::string& path, const std::string& text)` | 플랫폼의 줄 끝으로 저장합니다. Windows는 `\r\n`, 그 밖의 시스템은 `\n`입니다. |
| `bool writeText(const std::string& path, const std::string& text, LineEnd end)` | `LineEnd::CRLF` 또는 `LineEnd::LF`로 저장합니다. 파일을 쓰지 못하면 `false`를 반환합니다. |

| 항목 | 규칙 |
|---|---|
| 경로 | UTF-8을 사용하며 현재 폴더 기준입니다. 텍스트 파일 함수는 실행 파일 폴더를 검색하지 않습니다. |
| 인코딩 | 텍스트를 BOM 없이 그대로 저장합니다. 올바른 UTF-8인지는 검사하지 않습니다. |
| 줄 끝 | `writeText`는 텍스트 안의 `\r\n`, `\r`, `\n`을 지정한 줄 끝으로 바꿉니다 |
| 저장 방식 | `writeText`는 같은 폴더에 임시 파일을 쓴 뒤 대상 파일과 바꾸므로, 쓰기에 실패해도 기존 파일이 손상되지 않습니다 |
| 스레드 | `Ui`를 사용하지 않으므로 어느 스레드에서든 호출할 수 있습니다 |

## 타이머

```cpp
int seconds = 0;
ui.add(label("Seconds: ", seconds));
ui.every(1000, [&] { ++seconds; });
```

`ui.every(milliseconds, callback)`는 지정한 간격(밀리초)마다 콜백을 호출합니다.

콜백은 메인 스레드에서 실행되므로 바인딩된 변수를 직접 변경할 수 있습니다.

Windows에서는 사용자가 창을 끌거나 크기를 바꾸는 동안 콜백이 호출되지 않습니다.

## 수명과 스레드

| 객체 | 규칙 |
|---|---|
| 위젯 | `add`, `setTitleBar`, `setMenuBar`, `setStatusBar`에 전달하면 `Ui`가 소유합니다 |
| 바인딩된 변수 | `Ui`보다 오래 유지되어야 합니다 |
| `Window`, `Renderer`, `Font` | `Ui`보다 오래 유지되어야 합니다 |
| 참조로 전달한 목록 | `combo`, `list`, `table`, `tree`는 목록의 참조를 보관합니다. 목록은 `Ui`보다 오래 유지되어야 합니다. |

변수, 창, 렌더러, 글꼴은 `Ui`보다 먼저 선언합니다.

모든 객체는 메인 스레드에서만 사용합니다. 바인딩된 변수에는 잠금(lock)이 적용되지 않습니다. 파일 대화 상자의 콜백도 메인 스레드에서 실행됩니다.

```cpp
int progress = 0;
ui.add(label("Progress: ", progress, "%"));
std::thread worker([post = ui.poster(), &progress] {
    for (int i = 1; i <= 100; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        post([&progress, i] { progress = i; });
    }
});
ui.run();
worker.join();
```

| 함수 | 설명 |
|---|---|
| `void Ui::post(std::function<void()> callback)` | 다음 프레임 전에 메인 스레드에서 콜백을 실행합니다. 어느 스레드에서든 호출할 수 있습니다. |
| `Poster Ui::poster() const` | 이 창으로 콜백을 넘기는, 복사할 수 있는 객체를 반환합니다. `bool Poster::operator()(callback)`은 콜백을 넘기고, 창이 닫혔으면 `false`를 반환합니다. 창이 닫힌 뒤에는 `explicit operator bool`이 `false`입니다. |

| 항목 | 규칙 |
|---|---|
| 순서 | 넘긴 순서대로 실행합니다 |
| 깨우기 | 콜백을 넘기면 이벤트 루프가 깨어납니다. 다른 입력이 없어도 실행됩니다. |
| 닫힌 창 | 창이 닫힌 뒤에 넘긴 콜백과, 창이 닫힐 때까지 실행되지 않은 콜백은 호출하지 않고 버립니다 |
| `ui.post`와 `Poster` | `ui.post`는 `Ui`가 살아 있어야 합니다. 창보다 오래 실행될 수 있는 스레드는 `ui.poster()`의 복사본을 사용합니다. 이 복사본은 `Ui`가 파괴된 뒤에도 안전합니다. |
| 수명 | 콜백이 사용하는 변수는 콜백이 실행되거나 창이 닫힐 때까지 유지되어야 합니다 |

오류는 `ok()`, `error()`, `styleError()`, `iconError()`, `idError()`와 반환값으로 보고합니다. 예외를 던지는 함수는 `Ui::app()`뿐입니다.

## 플랫폼별 차이

| 항목 | Windows | Linux | macOS |
|---|---|---|---|
| [CSS](style.ko.md#window)로 지정하는 창 모서리와 그림자 | Windows 11 | 무시 | 무시 |
| 파일 대화 상자 | 시스템 대화 상자 | XDG desktop portal 또는 `zenity` | 테스트하지 않음 |
| 기본 글꼴 | 맑은 고딕 | Noto Sans KR | Apple SD Gothic Neo |
| 단축키의 `Ctrl` | Ctrl | Ctrl | Command |
| `writeText`의 기본 줄 끝 | `\r\n` | `\n` | `\n` |

## 문제 해결

### 빌드 오류

| 문제 | 해결 방법 |
|---|---|
| Windows에서 CMake가 Visual Studio 또는 NMake를 찾음 | MinGW를 사용할 때는 `-G "MinGW Makefiles"`를 추가합니다 |
| `SDL3 was not found` | SDL3를 설치하거나 `CX_GUI_FETCH_SDL=ON`을 지정합니다 |
| Linux에서 SDL3가 X11 또는 Wayland 누락을 보고함 | [개발 패키지](https://wiki.libsdl.org/SDL3/README-linux)를 설치합니다 |
| `cannot open output file` | 실행 중인 프로그램을 종료하고 다시 빌드합니다 |
| 위젯 함수에서 `static_assert` 메시지 발생 | 인자의 타입이 맞지 않습니다. 메시지에 필요한 인자가 표시됩니다. |

### 런타임 오류

| 문제 | 해결 방법 |
|---|---|
| 스타일이 적용되지 않음 | `ui.styleError()`를 출력하고, 실행 파일 옆에 `assets`가 있는지 확인합니다 |
| 텍스트가 표시되지 않음 | `setFont`로 글꼴 파일을 불러옵니다 |
| 소스 코드의 한글이 깨짐 | 소스 파일을 UTF-8로 저장합니다 |
| Windows에서 콘솔 창이 함께 열림 | [gui-template](https://github.com/cx-cpp/gui-template)처럼 `WIN32_EXECUTABLE` 타깃 속성을 지정합니다 |
| Linux에서 파일 대화 상자가 즉시 빈 경로를 반환함 | `xdg-desktop-portal` 또는 `zenity`를 설치합니다 |
| 변수를 바꿔도 위젯이 바뀌지 않음 | 값이 임시 객체로 전달되어 복사되었습니다. 변수 자체를 전달합니다. |
| 목록을 변경한 뒤 프로그램이 비정상 종료됨 | 참조로 전달한 목록이 `Ui`보다 먼저 소멸했습니다 |

문제를 보고할 때는 운영체제, 컴파일러 버전, CMake 버전, 전체 오류 메시지를 함께 적습니다.

## 제한 사항

| 항목 | 지원하지 않는 기능 |
|---|---|
| 텍스트 입력 | 비밀번호 입력 |
| 텍스트 | 여러 글꼴 패밀리, 기울임꼴, 한 레이블 안의 여러 색상 |
| 스크롤 | 가로 스크롤, 새 내용으로 자동 스크롤 |
| 표 | 가로 스크롤, 여러 행 선택, 셀 편집 |
| 목록, 표, 트리 | `a`–`z`, `0`–`9` 이외 문자의 입력 검색 |
| 숫자 입력 | 증감 버튼을 누르고 있을 때 반복 |
| 토글 | 손잡이 애니메이션 |
| 탭 | 측면·하단 탭, 끌어서 탭 순서 변경 |
| 메뉴 | 메뉴 안의 방향키 이동, Tab으로 메뉴 표시줄 포커스 |
| 위젯 | 세로 슬라이더, 색상 선택기, 날짜 선택기 |
| 이미지 | PNG·JPEG 이외 형식, EXIF 방향 정보, 애니메이션 |
| 아이콘 | SVG 아이콘 안의 텍스트, 이미지, 여러 색상. 그라데이션은 한 가지 색으로 그립니다. |
| CSS | [지원하지 않는 CSS](style.ko.md#지원하지-않는-css)에 정리된 항목 |
| 접근성 | 화면 낭독기 |
