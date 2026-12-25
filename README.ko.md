# gui

[English](README.md) | 한국어

`gui`(`cx::gui`)는 위젯으로 데스크톱 창을 만드는 C++20 라이브러리입니다.

위젯은 한 번만 선언하며 이후 변수와 연결된 상태를 유지하므로, 화면과 프로그램 사이에서 값을 옮기는 코드가 필요 없습니다.

화면에 바뀐 것이 있을 때만 창을 다시 그리고, 아무 일도 없으면 프로그램은 대기합니다.

모양은 CSS 문법으로 작성합니다. 밝은 기본 스타일이 먼저 적용되고, 직접 쓴 CSS가 그 위를 덮어씁니다.

![음악 플레이어 예제](docs/images/player.png)

이 창의 코드는 [예제](docs/examples.ko.md#플레이어)에 있습니다.

- [주요 기능](#주요-기능)
- [요구 사항](#요구-사항)
- [설치와 빌드](#설치와-빌드)
- [사용 방법](#사용-방법)
- [프로젝트 구조](#프로젝트-구조)
- [API 문서](#api-문서)
- [테스트](#테스트)
- [문제 해결](#문제-해결)
- [기여](#기여)
- [버전과 호환성](#버전과-호환성)
- [라이선스](#라이선스)

## 주요 기능

| 기능 | 범위 |
|---|---|
| 글자 | `label`, `pick`, 줄바꿈, 줄임표, 굵은 글씨 |
| 버튼과 선택 | `button`, `checkbox`, `radio`, `toggle` |
| 글자 입력 | `input`(한 줄), `textarea`(여러 줄), 안내 글자, 선택, 클립보드, 한글 조합 |
| 숫자 | `spin`, `slider`, `progress` |
| 목록 | `combo`, `list`, `table`(정렬, 열 너비 조절), `tree`(펼치고 접는 줄) |
| 담는 위젯 | `column`, `row`, `scroll`, `hsplit`과 `vsplit`(최소 크기, 접히는 칸), `collapse`, `tabs` |
| 위에 뜨는 위젯 | `dialog`(모달), `tooltip`, `contextmenu`, 알림 |
| 창의 부분 | 시스템 타이틀바 또는 위젯으로 만든 타이틀바, 하위 메뉴와 단축키가 있는 메뉴바, 상태 줄 |
| 키보드 | Tab과 Shift+Tab 포커스, 방향키, Enter, Space, Esc, 메뉴 키 |
| 위젯 만들기 | 위젯 함수는 `NodePtr`를 돌려줌. 모든 위젯 함수 뒤에 `.icon()`, `.style()`, `.enabled()`, `.tooltip()`을 이어 붙일 수 있음 |
| 배치 | CSS flexbox 속성을 사용하는 행과 열 |
| 스타일 | CSS 선택자, 상태, 위젯 부분(`checkbox::box`), 변수, 그라데이션, 그림자, 전환 효과, 외곽선 |
| 스타일 파일 | `@import`로 CSS를 여러 파일로 나눔. 경로는 import를 쓴 파일 기준 |
| 실시간 스타일 | 프로그램 실행 중에 CSS 파일과 import한 파일을 전부 다시 읽음 |
| 아이콘 | 글자 색으로 칠하는 기본 SVG 아이콘 44개, 직접 만든 SVG나 PNG 파일, 버튼·메뉴·탭·토글·구역 앞의 아이콘 |
| 이미지 | PNG, JPEG |
| 파일 | 파일 읽기와 쓰기, 시스템의 열기·저장·폴더 선택 창 |

이 표의 기능은 모두 구현되어 있고 자동 테스트가 있습니다. 시스템 파일 창은 창을 열 수 없는 경우만 테스트합니다. 실험적 기능은 없습니다.

지원하지 않는 기능은 [제한 사항](docs/usage.ko.md#제한-사항)에 있습니다.

## 요구 사항

| 항목 | 조건 |
|---|---|
| 언어 | C++20 |
| 빌드 도구 | CMake 3.21 이상 |
| Git | 빌드 중 SDL3를 내려받을 때 필요 |
| SDL3 | 설치된 것을 사용하거나 3.4.8을 내려받아 빌드. 정적으로 링크 |
| 폰트 | 시작할 때 시스템 폰트를 불러옴. `setFont`로 `.ttf`나 `.ttc` 파일을 지정할 수 있음 |

| 플랫폼 | 컴파일러 | 상태 |
|---|---|---|
| Windows | MinGW-w64 GCC 15.2 (MSYS2 ucrt64) | 빌드와 실행을 직접 확인. 자동 테스트는 실행하지 않음 |
| Linux (Ubuntu 24.04) | GCC 13.3, Clang 18.1 | 자동 테스트 통과. AddressSanitizer로도 통과 |
| Windows | Visual Studio | 확인하지 않음 |
| macOS | Apple Clang | 확인하지 않음 |

Linux에서 SDL3를 빌드하려면 [X11 또는 Wayland 개발 패키지](https://wiki.libsdl.org/SDL3/README-linux)가 필요합니다.

Linux의 파일 창은 실행할 때 `xdg-desktop-portal`이나 `zenity`가 필요합니다.

## 설치와 빌드

### 새 프로젝트 시작

[gui-template](https://github.com/cx-cpp/gui-template)은 바로 빌드할 수 있는 프로젝트입니다.

Windows (MinGW, PowerShell):

```
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\myapp.exe
```

Linux:

```
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build
cmake --build build
./build/myapp
```

첫 빌드에서는 SDL3도 함께 컴파일하므로 몇 분이 걸립니다.

### 기존 프로젝트에 추가

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui
  GIT_TAG main)
FetchContent_MakeAvailable(gui)

target_link_libraries(myapp PRIVATE cx::gui)
```

| 옵션 | 기본값 | 효과 |
|---|---|---|
| `CX_GUI_FETCH_SDL` | `ON` | SDL3가 설치되어 있지 않으면 내려받음 |
| `CX_GUI_BUILD_EXAMPLES` | 이 저장소에서만 `ON` | 예제를 빌드 |
| `CX_GUI_BUILD_TESTS` | 이 저장소에서만 `ON` | 테스트를 빌드 |

빌드하면 빌드 폴더 안에 정적 라이브러리 `cx_gui`와 별칭 `cx::gui`가 만들어집니다.

설치 단계는 없고 시스템 폴더에 아무것도 복사하지 않습니다. 위처럼 같은 CMake 빌드에서 링크합니다.

### stoke로 추가

[stoke](https://github.com/dvdsvds/stoke)는 CMake 프로젝트를 만들고, GitHub 저장소의 라이브러리를 추가하고, 빌드와 실행을 합니다.

```
stoke init myapp
cd myapp
stoke add cx-cpp/gui@main --target cx_gui
stoke build
stoke run
```

stoke 설치, 커밋 고정, 첫 `main.cpp`, `assets` 폴더는 [stoke](docs/usage.ko.md#stoke)에 있습니다.

### 이 저장소 빌드

```
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

Windows에서 MinGW를 사용하면 첫 번째 `cmake` 명령에 `-G "MinGW Makefiles"`를 추가합니다.

예제는 `build/cx_gui_example_window`와, `build/examples/<이름>/` 안의 `cx_gui_example_player`, `cx_gui_example_showcase`, `cx_gui_example_memo`로 빌드되며, 옆에 `assets` 폴더가 복사됩니다.

## 사용 방법

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    Window window("Counter", 360, 200);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) return 1;

    int count = 0;
    Ui ui(window, renderer);
    ui.add(column(label("Count: ", count),
                  button("Add", [&] { ++count; }).icon("plus"),
                  button("Quit", [&] { ui.close(); })));
    ui.run();
}
```

| 단계 | 코드 | 역할 |
|---|---|---|
| 초기화 | `Window`, `Renderer` | 창과 그리기 영역을 엶. `ok()`로 확인하고, 원인은 `error()`에 있음 |
| 설정 | `Ui ui(window, renderer)`, `ui.add(...)` | 위젯 트리를 만듦. 위젯은 변수의 참조를 보관함 |
| 스타일 | `ui.loadStyle("assets/style.css")` | 선택 사항. 밝은 기본 스타일을 덮어씀 |
| 실행 | `ui.run()` | 이벤트를 처리하고, 위젯 함수를 실행하고, 바뀐 것이 있으면 다시 그림 |
| 종료 | `ui.close()` 또는 창 닫기 | `run()`이 반환되고, 객체가 만든 순서의 반대로 정리됨 |

설정, 타이틀바, 폰트, 파일, 타이머, 스레드는 [사용 방법](docs/usage.ko.md)에 있습니다.

## 프로젝트 구조

| 경로 | 내용 |
|---|---|
| `include/cx/gui/` | 공개 API. 프로그램에 필요한 것은 `ui.hpp` 하나로 모두 포함됨 |
| `src/` | 내부 구현. API가 아님 |
| `assets/icons/` | 기본 아이콘 SVG 파일. 빌드할 때 라이브러리 안에 들어감 |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h`, `nanosvgrast.h` |
| `tests/` | 자동 테스트. 분야마다 프로그램 하나 |
| `examples/` | 예제 프로그램과 각각의 `assets` 폴더 |
| `docs/` | 문서와 화면 사진 |

파일 하나하나는 [기여 방법](CONTRIBUTING.ko.md#프로젝트-구조)에 있습니다.

## API 문서

| 문서 | 내용 |
|---|---|
| [위젯](docs/widgets.ko.md) | 모든 위젯과 `Ui` 함수: 인자, 반환값, 소유권, 키보드, CSS 부분과 상태 |
| [사용 방법](docs/usage.ko.md) | 프로그램 흐름, 창 옵션, 배치, 폰트, 파일, 타이머, 스레드, 플랫폼별 차이, 문제 해결, 제한 사항 |
| [스타일](docs/style.ko.md) | 선택자, 상태, 부분, 속성, 값, 파일 나누기, 기본 스타일 |
| [예제](docs/examples.ko.md) | 전체 코드와 화면 사진이 있는 프로그램 |
| [변경 사항](CHANGES.ko.md) | 변경 내용과 코드를 옮기는 방법 |

## 테스트

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

테스트는 SDL의 `dummy` 비디오 드라이버와 `software` 렌더러로 창을 열기 때문에 화면이 필요 없습니다.

기능 테스트만 있습니다. 성능 테스트와 벤치마크 결과는 없습니다.

글자를 재는 테스트는 DejaVu Sans 폰트(Ubuntu에서는 `fonts-dejavu-core`)가 필요합니다. 폰트가 없으면 실패가 아니라 건너뜀으로 보고됩니다.

AddressSanitizer로 테스트하는 방법은 [기여 방법](CONTRIBUTING.ko.md#빌드와-테스트)에 있습니다.

## 문제 해결

| 문제 | 원인과 해결 |
|---|---|
| `SDL3 was not found` | `CX_GUI_FETCH_SDL`이 `OFF`이고 SDL3가 설치되어 있지 않음. 옵션을 켜거나 SDL3를 설치 |
| Linux에서 SDL3가 빌드되지 않음 | X11이나 Wayland 개발 패키지가 없음 |
| `window.ok()`가 `false` | `window.error()`를 읽음. 화면이 없는 경우가 많음 |
| Linux에서 파일 창이 빈 값을 반환 | `xdg-desktop-portal`이나 `zenity`가 설치되어 있지 않음 |
| 스타일이 적용되지 않음 | `loadStyle`이 `false`를 반환함. `ui.styleError()`를 읽음 |
| VS Code가 `button` 등 몇 함수에만 "identifier is undefined" 밑줄을 긋지만 빌드는 됨 | IntelliSense가 코드를 C++17로 읽어서 `requires`로 선언한 함수를 버림. VS Code에서 프로젝트 폴더를 열거나, 프로젝트의 `compile_commands.json`을 쓰는 C/C++ 설정을 고르거나, `.vscode/c_cpp_properties.json`에 `"cppStandard": "c++20"`을 넣음 |

다른 빌드·실행 문제와 전체 제한 사항은 [문제 해결](docs/usage.ko.md#문제-해결)과 [제한 사항](docs/usage.ko.md#제한-사항)에 있습니다.

문제를 알릴 때는 운영체제, 컴파일러와 그 버전, CMake 버전, 이 라이브러리의 커밋을 함께 적습니다.

## 기여

[기여 방법](CONTRIBUTING.ko.md)에 개발 환경, 코드 규칙, 브랜치, 커밋, Pull Request, 버그 제보와 기능 제안 방법이 있습니다.

## 버전과 호환성

아직 번호가 붙은 릴리스가 없습니다. `main`의 커밋 사이에 API가 바뀔 수 있고, 기존 코드가 동작하지 않게 바뀔 수도 있습니다.

호환되지 않는 변경과 코드를 옮기는 방법은 [변경 사항](CHANGES.ko.md)에 적습니다.

같은 결과로 다시 빌드하려면 `GIT_TAG`에 `main` 대신 커밋 해시를 지정합니다.

## 라이선스

이 프로젝트는 [MIT 라이선스](LICENSE)를 사용합니다.

| 의존성 | 라이선스 | 위치 |
|---|---|---|
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | 빌드 중에 내려받음. 이 저장소에는 없음 |
| [stb_truetype, stb_image](https://github.com/nothings/stb) | 퍼블릭 도메인 또는 MIT | `third_party/`. 각 파일 끝에 라이선스 전문이 있음 |
| [nanosvg, nanosvgrast](https://github.com/memononen/nanosvg) | zlib | `third_party/`. 각 파일 처음에 라이선스 전문이 있음 |
