# 사용 방법

[English](usage.md) | 한국어

- [프로젝트에 추가](#프로젝트에-추가)
- [창과 실행](#창과-실행)
- [위젯](#위젯)
- [배치](#배치)
- [타이틀바](#타이틀바)
- [메뉴](#메뉴)
- [스타일](#스타일)
- [폰트와 이미지](#폰트와-이미지)
- [파일](#파일)
- [수명과 스레드](#수명과-스레드)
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
| `CX_GUI_FETCH_SDL` | `ON` | SDL3가 설치되어 있지 않으면 내려받음 |
| `CX_GUI_BUILD_EXAMPLES` | 이 저장소에서만 `ON` | 예제를 빌드 |
| `CX_GUI_BUILD_TESTS` | 이 저장소에서만 `ON` | 테스트를 빌드 |

### stoke

[stoke](https://github.com/dvdsvds/stoke) 1.3.0 이상은 `assets` 폴더도 프로그램 옆에 복사합니다.

```
stoke add cx-cpp/gui@main --target cx_gui
```

## 창과 실행

```cpp
Window window("Title", 480, 320, {.resizable = false});
Renderer renderer(window);
if (!window.ok() || !renderer.ok()) return 1;

Ui ui(window, renderer);
ui.add(column(label("Hello"), button("Quit", [&] { ui.close(); })));
ui.run();
```

| 창 옵션 | 기본값 | 동작 |
|---|---|---|
| `resizable` | `true` | 사용자가 창 크기를 조절할 수 있음 |
| `high_dpi` | `true` | 고해상도 화면을 요청 |
| `fullscreen` | `false` | 화면 전체를 사용 |
| `borderless` | `false` | 제목 표시줄과 테두리를 숨김 |
| `maximized` | `false` | 최대화된 상태로 시작 |
| `always_on_top` | `false` | 다른 창보다 위에 표시 |
| `transparent` | `false` | 투명한 창을 요청 |

옵션은 표의 순서대로 작성합니다.

| `Ui` 함수 | 동작 |
|---|---|
| `add(widget)` | 창에 위젯을 추가 |
| `setTitleBar(bar)` | 시스템 타이틀바를 대신할 타이틀바를 지정 |
| `setMenuBar(bar)` | 메뉴바를 지정 |
| `every(milliseconds, function)` | `run()` 중에 정해진 간격으로 함수를 실행 |
| `run()` | 창이 닫힐 때까지 실행 |
| `close()` | `run()`을 종료 |

`run()`은 이벤트를 처리할 때마다 연결된 변수와 화면을 비교합니다.
따라서 위젯의 함수에서 바꾼 변수는 바로 화면에 나타납니다.

## 위젯

```cpp
std::string name;
bool agree = false;
int count = 0;

ui.add(column(
    label("Count: ", count),
    button("Add", [&] { ++count; }),
    checkbox("Agree", agree),
    input("Name", name, [&] { ++count; }),
    enabled(agree, button("Send", [&] { name.clear(); })),
    scroll(120, label(name))));
```

| 함수 | 결과 |
|---|---|
| `label(parts...)` | 문자열, 숫자, `bool` 값을 이어 붙인 글자 |
| `button(text, function)` | 누르면 함수를 실행 |
| `checkbox(text, bool&)` | 변수를 표시하고 변경 |
| `input(hint, std::string&)` | 한 줄 입력칸 |
| `input(hint, std::string&, function)` | Enter를 누르면 함수도 실행 |
| `slider(number&, min, max)` | 끌어서 변수를 변경 |
| `slider(number&, min, max, function)` | 값이 바뀔 때마다 함수도 실행 |
| `progress(number&, min, max)` | 변수를 막대로 표시 |
| `image(path)` | PNG 또는 JPEG 파일을 표시 |
| `scroll(height, widget)` | 높이가 고정되고 세로로 스크롤되는 영역 |
| `enabled(bool&, widget)` | 변수가 `false`인 동안 위젯을 비활성화 |
| `style(names, widget)` | CSS에서 사용할 이름을 위젯에 지정 |

`label`과 `image`에 전달한 변수는 연결된 상태를 유지합니다.
문자열 리터럴과 임시 값은 한 번만 복사합니다.

한글을 조합하는 중에 Enter를 누르면 글자를 먼저 넣은 다음 함수를 한 번 실행합니다.

| 입력칸의 키 | 동작 |
|---|---|
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | 전체 선택, 복사, 잘라내기, 붙여넣기 |
| Ctrl+Z, Ctrl+Y 또는 Ctrl+Shift+Z | 실행 취소, 다시 실행 |
| Ctrl+Left, Ctrl+Right | 단어 단위로 이동 |
| Home, End | 처음 또는 끝으로 이동 |
| Shift와 이동 키 | 선택 |
| Tab, Shift+Tab | 다음 또는 이전 입력칸이나 슬라이더로 이동 |

### 슬라이더와 시간

```cpp
int position = 0;
int length = 222;
float volume = 0.7f;
bool playing = true;

ui.add(column(
    slider(position, 0, length),
    slider(volume, 0, 1),
    progress(position, 0, length)));

ui.every(1000, [&] { if (playing && position < length) ++position; });
```

`min`이나 `max`에 전달한 변수는 연결된 상태를 유지합니다. 값에는 모든 정수와 실수 타입을 사용할 수 있습니다.

| 슬라이더의 키 | 동작 |
|---|---|
| Left, Down | 범위의 5%만큼 감소 |
| Right, Up | 범위의 5%만큼 증가 |
| Home, End | 최솟값 또는 최댓값으로 이동 |

`every`의 간격마다 프로그램이 깨어나지만, 화면에 바뀐 것이 있을 때만 다시 그립니다.
함수는 메인 스레드에서 실행됩니다. Windows에서 창을 끌거나 크기를 조절하는 동안에는 실행을 미룹니다.

## 배치

```cpp
ui.add(row(
    column(label("Left"), button("A", [] {})),
    column(label("Right"), button("B", [] {}))));
```

| 함수 | 방향 |
|---|---|
| `column(widgets...)` | 위에서 아래 |
| `row(widgets...)` | 왼쪽에서 오른쪽 |

크기, 간격, 정렬은 [CSS](style.ko.md#배치-속성)로 지정합니다.

## 타이틀바

```cpp
std::string search;

ui.setTitleBar(titleBar(
    image("assets/logo.png"),
    label("My app"),
    input("Search", search)));
```

| 코드 | 타이틀바 |
|---|---|
| `setTitleBar`를 사용하지 않음 | 시스템 타이틀바 |
| `setTitleBar(titleBar())` | 창 제목이 있는 기본 모양 타이틀바 |
| `setTitleBar(titleBar(widgets...))` | 직접 넣은 위젯이 있는 타이틀바 |
| `setTitleBar(nullptr)` | 시스템 타이틀바로 되돌림 |

최소화, 최대화, 닫기 버튼은 오른쪽에 자동으로 추가됩니다.
`resizable`을 끄면 최대화 버튼이 없습니다.

빈 곳이나 글자를 끌면 창이 움직입니다. 가장자리를 끌면 크기가 바뀝니다.

```css
titlebar { height: 40px; background: #12151c; color: white; }
titlebutton:hover { background: #2a3140; }
titlebutton.close:hover { background: #d8452e; }
```

| 선택자 | 대상 |
|---|---|
| `titlebar` | 타이틀바 전체 |
| `titlebutton` | 창 버튼 세 개 |
| `.minimize` `.maximize` `.close` | 창 버튼 하나 |

창의 모서리와 그림자는 `window` 규칙으로 지정합니다.

| 규칙 | 창 |
|---|---|
| `border-radius`를 지정하지 않음 | 둥근 모서리 |
| `border-radius: 0` | 각진 모서리 |
| `border-radius: 4px` 이하 | 조금 둥근 모서리 |
| `border-radius`가 `4px`보다 큼 | 둥근 모서리 |
| `box-shadow`를 지정하지 않음 | 그림자 있음 |
| `box-shadow: none` | 그림자 없음 |

모서리와 그림자는 Windows가 그리므로 다른 크기와 그림자 색은 적용되지 않습니다.
둥근 모서리는 Windows 11부터 나옵니다. Linux와 macOS에서는 이 규칙을 무시합니다.

## 메뉴

```cpp
bool dark = false;
std::vector<std::string> recent{"a.txt", "b.txt"};
std::string opened;

ui.setMenuBar(menuBar(
    menu("File",
         item("New", "Ctrl+N", [&] { opened.clear(); }),
         menu("Recent", items(recent, [&](const std::string& path) { opened = path; })),
         separator(),
         item("Quit", [&] { ui.close(); })),
    menu("View", check("Dark", "Ctrl+D", dark))));
```

| 함수 | 결과 |
|---|---|
| `menu(title, entries...)` | 메뉴. 메뉴 안에 넣으면 하위 메뉴 |
| `item(text, function)` | 함수를 실행하는 항목 |
| `item(text, shortcut, function)` | 단축키가 있는 항목 |
| `check(text, bool&)` | 변수를 켜고 끄는 항목 |
| `check(text, shortcut, bool&)` | 단축키가 있는 켜고 끄는 항목 |
| `items(std::vector<std::string>&, function)` | 목록의 문자열마다 항목을 하나씩 표시 |
| `separator()` | 구분선 |

단축키는 `Ctrl`, `Shift`, `Alt`와 키를 `+`로 이어서 작성합니다.
macOS에서는 Command 키가 `Ctrl`로 동작합니다.

## 스타일

```cpp
if (!ui.watchStyle("assets/style.css"))
    std::printf("%s\n", ui.styleError().c_str());
```

| 함수 | 동작 |
|---|---|
| `setStyle(css)` | CSS 문자열을 사용 |
| `loadStyle(path)` | CSS 파일을 한 번 읽음 |
| `watchStyle(path)` | CSS 파일을 저장할 때마다 다시 읽음 |
| `styleError()` | 줄 번호가 포함된 오류를 반환 |

앞의 세 함수는 오류가 있으면 `false`를 반환합니다. 오류가 없는 규칙은 그대로 적용됩니다.

`watchStyle`은 약 500 ms마다 파일을 확인합니다. 다른 두 함수는 주기적인 작업을 하지 않습니다.

지원하는 CSS는 [스타일](style.ko.md)에 있습니다.

## 폰트와 이미지

```cpp
Font font;
Font bold;
if (!font.load("assets/font.ttf") || !bold.load("assets/font-bold.ttf")) return 1;

Ui ui(window, renderer);
ui.setFont(font, 16);
ui.setBoldFont(bold);
```

`setFont`를 사용하지 않으면 `run()`이 시스템에 설치된 폰트를 사용합니다.

| 시스템 | 우선 폰트 |
|---|---|
| Windows | 맑은 고딕 |
| macOS | Apple SD 산돌고딕 Neo |
| Linux | Noto Sans KR |

굵은 폰트가 없으면 글자를 조금 옆에 한 번 더 그려서 굵게 표시합니다.

`image(path)`는 사진의 원래 크기를 사용합니다. CSS의 `width`, `height`, `object-fit`으로 변경합니다.

## 파일

스타일, 이미지, 폰트의 상대 경로는 다음 순서로 찾습니다.

| 순서 | 폴더 |
|---|---|
| 1 | CSS 파일이 있는 폴더. CSS의 `url()`에만 적용 |
| 2 | 현재 폴더 |
| 3 | 프로그램이 있는 폴더 |

프로그램을 배포할 때는 `assets` 폴더를 프로그램 옆에 둡니다.

경로는 UTF-8을 사용합니다.

## 수명과 스레드

| 대상 | 규칙 |
|---|---|
| 위젯 | `add` 또는 `setMenuBar`에 전달한 뒤에는 `Ui`가 소유 |
| 연결된 변수 | `Ui`보다 오래 유지되어야 함 |
| `Window`, `Renderer`, `Font` | `Ui`보다 오래 유지되어야 함 |

변수, 창, 렌더러, 폰트는 `Ui`보다 먼저 선언합니다.

모든 객체는 메인 스레드에서 사용합니다. 라이브러리는 연결된 변수를 잠그지 않습니다.

생성 오류와 파일 오류는 `ok()`, `error()`, `styleError()`와 반환값으로 알립니다.

## 문제 해결

### 빌드 오류

| 문제 | 해결 방법 |
|---|---|
| Windows에서 CMake가 Visual Studio나 NMake를 찾음 | MinGW를 사용하면 `-G "MinGW Makefiles"`를 추가 |
| `SDL3 was not found` | SDL3를 설치하거나 `CX_GUI_FETCH_SDL=ON`으로 설정 |
| Linux에서 SDL3가 X11 또는 Wayland가 없다고 알림 | [개발 패키지](https://wiki.libsdl.org/SDL3/README-linux)를 설치 |
| `cannot open output file` | 실행 중인 프로그램을 닫고 다시 빌드 |

### 실행 중 문제

| 문제 | 해결 방법 |
|---|---|
| 스타일이 적용되지 않음 | `ui.styleError()`를 출력하고 `assets`가 프로그램 옆에 있는지 확인 |
| 글자가 나오지 않음 | `setFont`로 폰트 파일을 지정 |
| 소스에 쓴 한글이 깨짐 | 소스 파일을 UTF-8로 저장 |
| Windows에서 콘솔 창이 열림 | [gui-template](https://github.com/cx-cpp/gui-template)처럼 `WIN32_EXECUTABLE` 속성을 설정 |

문제를 제보할 때는 운영체제, 컴파일러 버전, CMake 버전, 전체 오류 문구를 포함합니다.

## 제한 사항

| 분야 | 지원하지 않는 기능 |
|---|---|
| 입력 | 여러 줄 입력, 비밀번호 입력칸 |
| 글자 | 여러 종류의 폰트, 기울임, 한 글자 위젯 안의 여러 색 |
| 스크롤 | 가로 스크롤, 새 내용을 자동으로 따라가기 |
| 키보드 | Tab으로 버튼, 체크박스, 메뉴에 이동 |
| 위젯 | 콤보박스, 세로 슬라이더, 표, 탭, 툴팁 |
| 이미지 | PNG와 JPEG 이외의 형식, 사진 회전 정보, 애니메이션 |
| CSS | [지원하지 않는 CSS](style.ko.md#지원하지-않는-css) 참고 |
| 접근성 | 화면 낭독기 |
