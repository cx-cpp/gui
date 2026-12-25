# 사용 방법

[English](usage.md) | 한국어

- [프로젝트에 추가](#프로젝트에-추가)
- [프로그램 흐름](#프로그램-흐름)
- [창 옵션](#창-옵션)
- [배치](#배치)
- [타이틀바](#타이틀바)
- [스타일](#스타일)
- [폰트와 이미지](#폰트와-이미지)
- [파일](#파일)
- [시간과 다시 그리기](#시간과-다시-그리기)
- [수명과 스레드](#수명과-스레드)
- [플랫폼별 차이](#플랫폼별-차이)
- [문제 해결](#문제-해결)
- [제한 사항](#제한-사항)

위젯마다의 설명은 [위젯](widgets.ko.md)에 있습니다.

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

| 옵션 | 기본값 | 효과 |
|---|---|---|
| `CX_GUI_FETCH_SDL` | `ON` | SDL3가 설치되어 있지 않으면 내려받음 |
| `CX_GUI_BUILD_EXAMPLES` | 이 저장소에서만 `ON` | 예제를 빌드 |
| `CX_GUI_BUILD_TESTS` | 이 저장소에서만 `ON` | 테스트를 빌드 |

빌드하면 정적 라이브러리 `cx_gui`와 별칭 `cx::gui`가 만들어집니다. 설치 단계는 없습니다. 위처럼 같은 CMake 빌드에서 링크합니다.

### stoke

[stoke](https://github.com/dvdsvds/stoke)는 C/C++ 패키지 관리자이자 빌드 도구입니다. CMake 프로젝트를 만들고, GitHub 저장소의 라이브러리를 추가하고, 빌드와 실행을 합니다.

1. stoke의 [README](https://github.com/dvdsvds/stoke#installation)대로 stoke를 설치합니다.

   | 시스템 | 설치 |
   |---|---|
   | Windows | [최신 릴리스](https://github.com/dvdsvds/stoke/releases/latest)의 `stoke-setup-X.Y.Z.exe`를 실행하고 **Add stoke to PATH environment variable**을 고름 |
   | macOS, Linux | [최신 릴리스](https://github.com/dvdsvds/stoke/releases/latest)에서 내 시스템의 `.tar.gz` 파일을 내려받고, 내려받은 폴더에서 아래 명령을 실행 |

   ```
   mkdir -p ~/.local/share
   tar xzf stoke-*.tar.gz -C ~/.local/share
   echo 'export PATH="$HOME/.local/share/stoke:$PATH"' >> ~/.bashrc
   ```

   stoke에는 CMake, 컴파일러, Git도 필요합니다. 이 라이브러리는 CMake 3.21 이상이 필요합니다. 새 터미널을 열고 `stoke --version`으로 설치를 확인합니다.

2. 프로젝트를 만들고 라이브러리를 추가합니다.

   ```
   stoke init myapp
   cd myapp
   stoke add cx-cpp/gui@main --target cx_gui
   ```

   `stoke init`은 `src/main.cpp`가 있는 C++20 CMake 프로젝트를 만듭니다. `stoke add`는 이 저장소를 내려받아 프로젝트와 함께 빌드하고 링크합니다. `--target cx_gui`는 링크할 라이브러리 타겟을 정합니다.

   | `@` 뒤 | 결과 |
   |---|---|
   | `main`이나 다른 브랜치 | `stoke update`가 그 브랜치의 최신 커밋으로 바꿈 |
   | 태그 | `stoke update`가 같은 형식의 더 높은 태그로 바꿈 |
   | 커밋 해시 | 그 커밋에 고정됨 |

   사용하는 커밋은 `stoke.lock`에 기록됩니다.

3. `src/main.cpp`를 바꿉니다.

   ```cpp
   #include <cx/gui/ui.hpp>

   using namespace cx::gui;

   int main() {
       Window window("myapp", 360, 200);
       Renderer renderer(window);
       if (!window.ok() || !renderer.ok()) return 1;

       int count = 0;
       Ui ui(window, renderer);
       ui.add(column(label("Count: ", count),
                     button("Add", [&] { ++count; }).icon("plus")));
       ui.loadStyle("assets/style.css");
       ui.run();
   }
   ```

4. 프로젝트 폴더의 `src/` 옆에 `assets/style.css`를 만듭니다.

   ```css
   window { padding: 24px; }
   button { background: #3b6cf6; color: white; border: none; }
   ```

   stoke 1.3.0 이상은 빌드할 때마다 `assets/`를 프로그램 옆에 복사합니다. 예: `.stoke/build/debug/assets/style.css`. 이 라이브러리는 `assets/style.css`를 현재 폴더에서 찾고, 없으면 프로그램의 폴더에서 찾으므로 두 곳 모두 됩니다. 그보다 낮은 stoke는 `assets/`를 복사하지 않습니다. 그때는 프로그램을 프로젝트 폴더에서 실행할 때만 `assets/style.css`를 찾습니다.

5. 빌드하고 실행합니다.

   ```
   stoke build
   stoke run
   ```

   첫 빌드에서는 SDL3도 함께 컴파일합니다. 빌드 결과는 `.stoke/build/`에 있습니다. `stoke watch`는 파일이 바뀌면 다시 빌드하고 실행합니다.

## 프로그램 흐름

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    Window window("Title", 480, 320);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) return 1;

    int count = 0;
    Ui ui(window, renderer);
    ui.add(column(label("Count: ", count),
                  button("Add", [&] { ++count; }),
                  button("Quit", [&] { ui.close(); })));
    ui.loadStyle("assets/style.css");
    ui.run();
}
```

| 단계 | 코드 |
|---|---|
| 창 만들기 | `Window window(제목, 너비, 높이, 옵션)` |
| 렌더러 만들기 | `Renderer renderer(window)` |
| 오류 확인 | `window.ok()`, `renderer.ok()`, `window.error()`, `renderer.error()` |
| UI 만들기 | `Ui ui(window, renderer)` |
| 위젯 추가 | `ui.add(...)`, `setTitleBar`, `setMenuBar`, `setStatusBar` |
| 모양 지정 | `setStyle`, `loadStyle`, `watchStyle` |
| 실행 | `ui.run()`은 창이 닫히거나 `ui.close()`가 호출되면 반환 |
| 종료 | `main`이 끝날 때 객체가 만든 순서의 반대로 정리됨 |

`run()`은 이벤트를 처리할 때마다 연결된 변수와 화면을 비교합니다.

그래서 위젯의 함수에서 바꾼 변수는 바로 화면에 나타납니다.

## 창 옵션

```cpp
Window window("Title", 480, 320, {.resizable = false});
```

| 창 옵션 | 기본값 | 효과 |
|---|---|---|
| `resizable` | `true` | 사용자가 창 크기를 바꿀 수 있음 |
| `high_dpi` | `true` | 고해상도 그리기 영역을 요청 |
| `fullscreen` | `false` | 화면 전체를 채움 |
| `borderless` | `false` | 타이틀바와 테두리를 숨김 |
| `maximized` | `false` | 최대화된 상태로 시작 |
| `always_on_top` | `false` | 다른 창보다 항상 위에 있음 |
| `transparent` | `false` | 투명한 창을 요청 |

옵션은 표의 순서대로 씁니다.

## 배치

```cpp
ui.add(row(
    column(
        label("Left"),
        button("A", [] {})),
    column(
        label("Right"),
        button("B", [] {}))));
```

`column`은 위젯을 위에서 아래로, `row`는 왼쪽에서 오른쪽으로 놓습니다. 크기, 간격, 정렬은 [CSS](style.ko.md#배치-속성)로 정합니다.

## 타이틀바

함수는 [위젯](widgets.ko.md#타이틀바)에 있습니다.

창의 모서리와 그림자는 `window` 규칙으로 정합니다.

| 규칙 | 창 |
|---|---|
| `border-radius`를 쓰지 않음 | 둥근 모서리 |
| `border-radius: 0` | 각진 모서리 |
| `border-radius: 4px` 이하 | 조금 둥근 모서리 |
| `border-radius`가 `4px`보다 큼 | 둥근 모서리 |
| `box-shadow`를 쓰지 않음 | 그림자 있음 |
| `box-shadow: none` | 그림자 없음 |

모서리와 그림자는 Windows가 그리므로, 다른 크기와 그림자 색은 사용되지 않습니다.

둥근 모서리는 Windows 11이 필요합니다. Linux와 macOS는 이 규칙을 무시합니다.

## 스타일

```cpp
if (!ui.watchStyle("assets/style.css"))
    std::printf("%s\n", ui.styleError().c_str());
```

| 함수 | 효과 |
|---|---|
| `setStyle(css)` | CSS 문자열을 사용 |
| `loadStyle(path)` | CSS 파일을 한 번 읽음 |
| `watchStyle(path)` | 그 파일이나 그 파일이 읽어 온 파일이 저장될 때마다 다시 읽음 |
| `styleError()` | 오류를 줄 번호와 함께 반환 |

앞의 세 함수는 오류가 있으면 `false`를 반환합니다. 오류가 없는 규칙은 그대로 적용됩니다.

모든 위젯은 기본 스타일로 이미 밝은 모양을 가지고 있고, 직접 쓴 CSS는 그 위에 적용됩니다. [스타일](style.ko.md#기본-스타일)을 보세요.

CSS 파일은 `@import`로 다른 CSS 파일을 읽을 수 있습니다. [파일 나누기](style.ko.md#파일-나누기)를 보세요.

`watchStyle`은 약 500 ms마다 그 파일과 읽어 온 파일을 확인합니다. 나머지 두 함수는 주기적인 작업을 추가하지 않습니다.

## 폰트와 이미지

```cpp
Font font;
Font bold;
if (!font.load("assets/font.ttf") || !bold.load("assets/font-bold.ttf")) return 1;

Ui ui(window, renderer);
ui.setFont(font, 16);
ui.setBoldFont(bold);
```

`setFont`를 쓰지 않으면 `run()`은 시스템에 설치된 폰트를 사용합니다.

| 시스템 | 첫 번째 후보 |
|---|---|
| Windows | 맑은 고딕 |
| macOS | Apple SD Gothic Neo |
| Linux | Noto Sans KR |

굵은 폰트가 없으면 굵은 글씨는 조금 옮겨서 두 번 그립니다.

`image(path)`는 그림의 크기를 사용합니다. 바꾸려면 CSS에서 `width`, `height`, `object-fit`을 정합니다.

## 파일

스타일, 이미지, 폰트의 상대 경로는 아래 순서로 찾습니다.

| 순서 | 폴더 |
|---|---|
| 1 | CSS 파일의 폴더. CSS 안의 `url()`에만 해당 |
| 2 | 현재 폴더 |
| 3 | 프로그램의 폴더 |

프로그램을 배포할 때는 `assets` 폴더를 프로그램 옆에 둡니다.

경로는 UTF-8입니다. 파일 창은 [위젯](widgets.ko.md#파일-창)에 있습니다.

## 시간과 다시 그리기

```cpp
int position = 0;
bool playing = true;
ui.every(1000, [&] { if (playing && position < 222) ++position; });
```

| 항목 | 규칙 |
|---|---|
| 다시 그리기 | 화면에 바뀐 것이 있을 때만. 아무 일도 없으면 프로그램은 대기 |
| `every` | 정한 간격마다 프로그램이 깨어나서 메인 스레드에서 함수를 실행 |
| 전환 효과 | CSS 전환 효과가 진행되는 동안에만 창을 연속해서 다시 그림 |
| 툴팁과 알림 | 툴팁이 뜰 때와 알림이 사라질 때 한 번 깨어남 |

Windows에서 사용자가 창을 끌거나 크기를 바꾸는 동안에는 `every`의 함수가 기다립니다.

## 수명과 스레드

| 객체 | 규칙 |
|---|---|
| 위젯 | `add`, `setTitleBar`, `setMenuBar`, `setStatusBar` 뒤에는 `Ui`가 소유 |
| 연결된 변수 | `Ui`보다 오래 살아 있어야 함 |
| `Window`, `Renderer`, `Font` | `Ui`보다 오래 살아 있어야 함 |
| 참조로 넘긴 목록 | `combo`, `list`, `table`, `tree`는 참조를 보관함. 목록은 `Ui`보다 오래 살아 있어야 함 |

변수, 창, 렌더러, 폰트는 `Ui`보다 먼저 선언합니다.

모든 객체는 메인 스레드에서 사용합니다. 라이브러리는 연결된 변수를 잠그지 않습니다. 파일 창의 결과 함수도 메인 스레드에서 실행됩니다.

생성과 파일 오류는 `ok()`, `error()`, `styleError()`와 반환값으로 알려 줍니다. 라이브러리는 예외를 던지지 않습니다.

## 플랫폼별 차이

| 분야 | Windows | Linux | macOS |
|---|---|---|---|
| CSS로 정하는 창 모서리와 그림자 | Windows 11 | 무시 | 무시 |
| 파일 창 | 시스템의 파일 창 | XDG desktop portal 또는 `zenity` | 확인하지 않음 |
| 기본 폰트 | 맑은 고딕 | Noto Sans KR | Apple SD Gothic Neo |
| 단축키 `Ctrl` | Ctrl | Ctrl | Command |

## 문제 해결

### 빌드 오류

| 문제 | 해결 |
|---|---|
| Windows에서 CMake가 Visual Studio나 NMake를 찾음 | MinGW에서는 `-G "MinGW Makefiles"`를 추가 |
| `SDL3 was not found` | SDL3를 설치하거나 `CX_GUI_FETCH_SDL=ON`으로 설정 |
| Linux에서 SDL3가 X11이나 Wayland가 없다고 알림 | [개발 패키지](https://wiki.libsdl.org/SDL3/README-linux)를 설치 |
| `cannot open output file` | 실행 중인 프로그램을 닫고 다시 빌드 |
| 위젯 함수에서 `static_assert` 메시지 | 인자의 종류가 틀림. 메시지에 받는 인자가 나옴 |

### 실행 중 문제

| 문제 | 해결 |
|---|---|
| 스타일이 적용되지 않음 | `ui.styleError()`를 출력하고, `assets`가 프로그램 옆에 있는지 확인 |
| 글자가 나오지 않음 | `setFont`로 폰트 파일을 불러옴 |
| 소스 안의 한글이 깨짐 | 소스 파일을 UTF-8로 저장 |
| Windows에서 콘솔 창이 열림 | [gui-template](https://github.com/cx-cpp/gui-template)처럼 `WIN32_EXECUTABLE` 속성을 설정 |
| Linux에서 파일 창이 바로 빈 경로를 반환 | `xdg-desktop-portal`이나 `zenity`를 설치 |
| 변수를 바꿨는데 위젯이 바뀌지 않음 | 임시 값으로 넘겨서 복사됨. 변수 자체를 넘김 |
| 목록을 바꾼 뒤 프로그램이 멈춤 | 참조로 넘긴 목록이 `Ui`보다 먼저 사라짐 |

문제를 알릴 때는 운영체제, 컴파일러 버전, CMake 버전, 전체 메시지를 함께 적습니다.

## 제한 사항

| 분야 | 지원하지 않음 |
|---|---|
| 글자 입력 | 비밀번호 칸 |
| 글자 | 여러 폰트 계열, 기울임꼴, 한 `label` 안의 여러 색 |
| 스크롤 | 가로 스크롤, 새 내용을 자동으로 따라가기 |
| 표 | 가로 스크롤, 여러 줄 선택, 칸 편집 |
| 목록, 표, 트리 | 글자를 쳐서 찾기는 `a`–`z`와 `0`–`9`만 됨 |
| spin | 버튼을 누르고 있어도 반복되지 않음 |
| 토글 | 손잡이가 애니메이션 없이 움직임 |
| 탭 | 옆이나 아래의 탭, 탭 닫기와 옮기기 |
| 메뉴 | 메뉴 안에서 방향키로 이동, Tab으로 메뉴바 이동 |
| 위젯 | 세로 슬라이더, 색과 날짜 고르기 |
| 이미지 | PNG와 JPEG 외의 형식, 사진 회전 정보, 애니메이션 |
| 아이콘 | SVG 아이콘 안의 글자, 그림, 여러 색. 그라데이션은 단색 도형으로 그림 |
| CSS | [지원하지 않는 CSS](style.ko.md#지원하지-않는-css)를 보세요 |
| 접근성 | 화면 낭독기 |
