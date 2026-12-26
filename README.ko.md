# gui

[English](README.md) | 한국어

`gui`(`cx::gui`)는 위젯으로 데스크톱 애플리케이션을 만드는 C++20 라이브러리입니다.

위젯은 한 번 선언하면 프로그램 변수에 바인딩됩니다. 위젯은 바인딩된 변수의 현재 값을 표시하고 사용자 입력을 변수에 기록하므로, UI와 프로그램 사이에서 값을 복사하는 코드가 필요하지 않습니다.

스타일은 CSS 문법으로 작성합니다. 라이브러리의 기본 밝은 스타일이 먼저 적용되고, 애플리케이션 CSS가 이를 덮어씁니다.

![음악 플레이어 예제](docs/images/player.png)

이 창의 소스 코드는 [예제](docs/examples.ko.md#플레이어)에 있습니다.

- [주요 기능](#주요-기능)
- [요구 사항](#요구-사항)
- [설치 및 빌드](#설치-및-빌드)
- [사용 방법](#사용-방법)
- [API 문서](#api-문서)
- [프로젝트 구조](#프로젝트-구조)
- [테스트](#테스트)
- [문제 해결](#문제-해결)
- [기여](#기여)
- [버전 및 호환성](#버전-및-호환성)
- [라이선스](#라이선스)

## 주요 기능

| 기능 | 범위 |
|---|---|
| 텍스트 | `label`, `pick`, 자동 줄 바꿈, 말줄임표, 굵은 글꼴 |
| 버튼과 선택 | `button`, `checkbox`, `radio`, `toggle` |
| 텍스트 입력 | `input`(한 줄), `textarea`(여러 줄), 안내 문구(placeholder), 선택, 클립보드, 한글 IME 조합 |
| 숫자 | `spin`, `slider`, `progress` |
| 목록 | `combo`, `list`, `table`(정렬, 열 너비 조절), `tree`(펼침과 접기) |
| 컨테이너 | `column`, `row`, `scroll`, `hsplit`과 `vsplit`(최소 크기, 패널 접기), `collapse`, `tabs`(고정 페이지, 또는 벡터 원소마다 닫을 수 있는 탭), `tabbar`(탭 줄만), `pages`(탭 없이 한 페이지의 내용만), `spacer` |
| 오버레이 | `dialog`(모달), `tooltip`, `contextmenu`, 토스트 알림 |
| 창 | `App`으로 한 프로그램에서 여러 창 사용, 부모 창과 모달 창 |
| 창 구성 요소 | 시스템 제목 표시줄 또는 위젯으로 만든 제목 표시줄, 하위 메뉴, 단축키, 다른 위젯을 둘 수 있는 메뉴 표시줄, 상태 표시줄 |
| 키보드 | Tab·Shift+Tab 포커스 이동, 방향키, Enter, Space, Esc, 메뉴 키 |
| 메서드 체이닝 | 모든 위젯 함수 뒤에 `.icon()`, `.style()`, `.enabled()`, `.tooltip()`, `.onClick()`, `.onChange()`, `.onSubmit()`, `.onOpen()`, `.shortcut()` 사용 |
| 레이아웃 | CSS flexbox 속성을 사용하는 행과 열 |
| 스타일 | CSS 선택자, 의사 클래스, 의사 요소(`checkbox::box`), 변수, 그라데이션, 그림자, 전환 효과, 외곽선 |
| 스타일 파일 | 가져오는 파일 기준의 상대 경로를 쓰는 `@import`, 실행 중 가져온 파일까지 다시 읽기 |
| 아이콘 | 글자색으로 그리는 기본 SVG 아이콘 44개, SVG·PNG 파일, 버튼·메뉴·탭·토글·접기 섹션의 아이콘 |
| 이미지 | PNG, JPEG |
| 파일 | UTF-8 텍스트 파일용 `readText`, `writeText`(BOM, 줄 끝, 안전한 교체), 시스템 열기·저장·폴더 선택 대화 상자 |

이 표의 모든 기능에는 자동 테스트가 있습니다. 시스템 파일 대화 상자는 대화 상자를 열 수 없는 경우만 테스트합니다. 실험적 기능은 없습니다.

지원하지 않는 기능은 [제한 사항](docs/usage.ko.md#제한-사항)에 정리되어 있습니다.

## 요구 사항

| 항목 | 요구 사항 |
|---|---|
| 언어 | C++20 |
| 빌드 시스템 | CMake 3.21 이상 |
| Git | 빌드 중 SDL3를 내려받을 때 필요 |
| SDL3 | 설치된 SDL3를 사용하거나 3.4.8을 내려받아 빌드합니다. 정적으로 링크합니다. |
| 글꼴 | 시작할 때 시스템 글꼴을 불러옵니다. `setFont`로 `.ttf` 또는 `.ttc` 파일을 지정할 수 있습니다. |

| 플랫폼 | 컴파일러 | 상태 |
|---|---|---|
| Windows | MinGW-w64 GCC 15.2 (MSYS2 ucrt64) | 빌드와 실행을 직접 확인했습니다. 자동 테스트는 실행하지 않았습니다. |
| Linux (Ubuntu 24.04) | GCC 13.3, Clang 18.1 | 자동 테스트 통과, AddressSanitizer 포함 |
| Windows | Visual Studio | 테스트하지 않음 |
| macOS | Apple Clang | 테스트하지 않음 |

Linux에서 SDL3를 빌드하려면 [X11 또는 Wayland 개발 패키지](https://wiki.libsdl.org/SDL3/README-linux)가 필요합니다.

Linux의 파일 대화 상자는 런타임에 `xdg-desktop-portal` 또는 `zenity`가 필요합니다.

## 설치 및 빌드

### 템플릿으로 새 프로젝트 만들기

[gui-template](https://github.com/cx-cpp/gui-template)은 바로 빌드할 수 있는 프로젝트입니다.

Windows, MinGW (PowerShell):

```powershell
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\myapp.exe
```

Linux:

```bash
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build
cmake --build build
./build/myapp
```

첫 빌드에서는 SDL3도 함께 컴파일합니다.

### 기존 CMake 프로젝트

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui
  GIT_TAG main)
FetchContent_MakeAvailable(gui)

target_link_libraries(myapp PRIVATE cx::gui)
```

| 옵션 | 기본값 | 동작 |
|---|---|---|
| `CX_GUI_FETCH_SDL` | `ON` | SDL3가 설치되어 있지 않으면 내려받습니다 |
| `CX_GUI_BUILD_EXAMPLES` | 이 저장소가 최상위 프로젝트일 때만 `ON` | 예제를 빌드합니다 |
| `CX_GUI_BUILD_TESTS` | 이 저장소가 최상위 프로젝트일 때만 `ON` | 테스트를 빌드합니다 |

빌드 폴더에 별칭 `cx::gui`를 가진 정적 라이브러리 `cx_gui`가 만들어집니다. 별도의 설치 단계는 없으며 시스템 폴더에 파일을 복사하지 않습니다.

### stoke

[stoke](https://github.com/dvdsvds/stoke)는 CMake 프로젝트를 만들고, GitHub 저장소의 라이브러리를 추가하고, 빌드와 실행을 수행하는 도구입니다.

```bash
stoke init myapp
cd myapp
stoke add cx-cpp/gui@main --target cx_gui
stoke build
stoke run
```

stoke 설치, 커밋 고정, 첫 `main.cpp`, `assets` 폴더는 [사용 가이드](docs/usage.ko.md#stoke)에서 설명합니다.

### 이 저장소 빌드

```bash
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

Windows에서 MinGW를 사용할 때는 첫 번째 `cmake` 명령에 `-G "MinGW Makefiles"`를 추가합니다.

예제는 `build/cx_gui_example_window`와 `build/examples/<이름>/`의 `cx_gui_example_player`, `cx_gui_example_showcase`, `cx_gui_example_memo`, `cx_gui_example_notepad`로 빌드되며, 각 실행 파일 옆에 `assets` 폴더가 복사됩니다.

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
    ui.add(
        column(
            label("Count: ", count),
            button("Add").icon("plus").onClick([&] { ++count; }),
            button("Quit").onClick([&] { ui.close(); })
        )
    );
    ui.run();
}
```

카운터를 표시하는 예제입니다. 레이블은 `count`에 바인딩되어 있고, 첫 번째 버튼이 값을 1씩 늘립니다.

| 단계 | 코드 | 역할 |
|---|---|---|
| 초기화 | `Window`, `Renderer` | 창과 그리기 표면을 만듭니다. 성공 여부는 `ok()`, 실패 원인은 `error()`로 확인합니다. |
| 구성 | `Ui ui(window, renderer)`, `ui.add(...)` | 위젯을 추가합니다. 위젯은 바인딩된 변수의 참조를 보관합니다. |
| 스타일 | `ui.loadStyle("assets/style.css")` | 선택 사항입니다. 기본 스타일을 덮어씁니다. |
| 실행 | `ui.run()` | 창이 닫히거나 `ui.close()`가 호출될 때까지 이벤트를 처리합니다 |
| 종료 | `main` 끝 | 객체가 선언의 역순으로 소멸합니다 |

프로그램 구조, 여러 창, 글꼴, 파일 경로, 타이머, 스레드는 [사용 가이드](docs/usage.ko.md)에서 설명합니다.

## API 문서

| 문서 | 내용 |
|---|---|
| [위젯](docs/widgets.ko.md) | 위젯 함수와 `Ui` 함수: 시그니처, 매개변수, 소유권, 콜백, 키보드 동작 |
| [스타일](docs/style.ko.md) | CSS: 불러오기, 기본 스타일, 선택자, 의사 클래스, 의사 요소, 속성, `@import`, 위젯별 레퍼런스 |
| [사용 가이드](docs/usage.ko.md) | 프로젝트 설정, 프로그램 구조, 여러 창, 글꼴, 파일 경로, 타이머, 수명과 스레드, 플랫폼별 차이, 문제 해결, 제한 사항 |
| [예제](docs/examples.ko.md) | 소스 코드와 스크린샷을 포함한 전체 프로그램 |
| [변경 이력](CHANGES.ko.md) | 변경 사항과 코드 이전 방법 |

## 프로젝트 구조

| 경로 | 내용 |
|---|---|
| `include/cx/gui/` | 공개 헤더입니다. `ui.hpp`가 프로그램에 필요한 헤더를 모두 포함합니다. |
| `src/` | 구현입니다. API에 포함되지 않습니다. |
| `assets/icons/` | 라이브러리에 컴파일되는 기본 SVG 아이콘 |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h`, `nanosvgrast.h` |
| `tests/` | 영역별로 하나씩 있는 자동 테스트 프로그램 |
| `examples/` | 예제 프로그램과 각 `assets` 폴더 |
| `docs/` | 문서와 스크린샷 |

소스 파일별 역할은 [기여 가이드](CONTRIBUTING.ko.md#프로젝트-구조)에 있습니다.

## 테스트

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

테스트는 SDL3의 `dummy` 비디오 드라이버와 `software` 렌더러를 사용하므로 디스플레이가 필요하지 않습니다.

기능 테스트만 있으며 성능 테스트와 벤치마크 결과는 없습니다.

텍스트를 측정하는 테스트에는 DejaVu Sans 글꼴(Ubuntu의 `fonts-dejavu-core`)이 필요합니다. 글꼴이 없으면 해당 테스트는 건너뛴 것으로 보고됩니다.

AddressSanitizer를 사용한 테스트는 [기여 가이드](CONTRIBUTING.ko.md#빌드와-테스트)에서 설명합니다.

## 문제 해결

| 문제 | 원인과 해결 방법 |
|---|---|
| `SDL3 was not found` | `CX_GUI_FETCH_SDL`이 `OFF`이고 SDL3가 설치되어 있지 않습니다. 옵션을 `ON`으로 바꾸거나 SDL3를 설치합니다. |
| Linux에서 SDL3 빌드 실패 | X11 또는 Wayland 개발 패키지가 없습니다 |
| `window.ok()`가 `false` 반환 | `window.error()`를 확인합니다. 디스플레이가 없는 경우가 많습니다. |
| Linux에서 파일 대화 상자가 빈 값 반환 | `xdg-desktop-portal` 또는 `zenity`가 설치되어 있지 않습니다 |
| 스타일이 적용되지 않음 | `loadStyle`이 `false`를 반환했습니다. `ui.styleError()`를 확인합니다. |
| VS Code가 `button` 등 일부 함수에 "identifier is undefined"를 표시하지만 빌드는 됨 | IntelliSense가 코드를 C++17로 해석해 `requires`가 있는 선언을 무시합니다. VS Code에서 프로젝트 폴더를 열거나, 프로젝트의 `compile_commands.json`을 사용하는 C/C++ 구성을 선택하거나, `.vscode/c_cpp_properties.json`에 `"cppStandard": "c++20"`을 지정합니다. |

그 밖의 빌드 오류, 런타임 오류, 전체 제한 사항은 [문제 해결](docs/usage.ko.md#문제-해결)과 [제한 사항](docs/usage.ko.md#제한-사항)에 있습니다.

문제를 보고할 때는 운영체제, 컴파일러와 버전, CMake 버전, 이 라이브러리의 커밋을 함께 적습니다.

## 기여

[기여 가이드](CONTRIBUTING.ko.md)는 개발 환경, 코드 스타일, 브랜치, 커밋, Pull Request, 버그 보고와 기능 제안 방법을 설명합니다.

## 버전 및 호환성

아직 번호가 붙은 릴리스가 없습니다. `main`의 커밋 사이에서 API가 바뀔 수 있으며, 기존 코드와 호환되지 않는 변경도 포함될 수 있습니다.

호환되지 않는 변경과 코드 이전 방법은 [변경 이력](CHANGES.ko.md)에 기록합니다.

빌드를 재현하려면 `GIT_TAG`에 `main` 대신 커밋 해시를 지정합니다.

## 라이선스

이 프로젝트는 [MIT 라이선스](LICENSE)를 따릅니다.

| 의존성 | 라이선스 | 위치 |
|---|---|---|
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | 빌드 중 내려받으며 저장소에 포함되지 않음 |
| [stb_truetype, stb_image](https://github.com/nothings/stb) | 퍼블릭 도메인 또는 MIT | `third_party/`, 각 파일 끝에 라이선스 전문 |
| [nanosvg, nanosvgrast](https://github.com/memononen/nanosvg) | zlib | `third_party/`, 각 파일 앞에 라이선스 전문 |
