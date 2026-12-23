# gui

[English](README.md) | 한국어

`gui`는 위젯으로 데스크톱 창을 만드는 C++20 라이브러리입니다.

위젯은 한 번만 선언하며, 이후 변수와 연결된 상태를 유지합니다.
화면에 바뀐 것이 있을 때만 창을 다시 그리고, 아무 일도 없으면 프로그램은 대기합니다.

모양은 CSS 문법으로 작성합니다. 브라우저, HTML, JavaScript는 포함하지 않습니다.

![메모 예제](docs/images/memo.png)

## 주요 기능

| 기능 | 범위 |
|---|---|
| 위젯 | 글자, 버튼, 체크박스, 한 줄 입력칸, 이미지, 스크롤 영역 |
| 메뉴 | 메뉴바, 하위 메뉴, 체크 항목, 항목 목록, 단축키 |
| 배치 | CSS flexbox 속성을 사용하는 행과 열 |
| 스타일 | CSS 선택자, 변수, 그라데이션, 그림자, 전환 효과 |
| 실시간 스타일 | 프로그램 실행 중에 CSS 파일을 다시 읽음 |
| 글자 | 줄바꿈, 줄임표, 굵은 글씨, 한글 조합 |
| 이미지 | PNG, JPEG |

지원하지 않는 기능은 [제한 사항](docs/usage.ko.md#제한-사항)에 있습니다.

## 요구 사항

| 항목 | 조건 |
|---|---|
| 언어 | C++20 |
| CMake | 3.21 이상 |
| Git | 빌드 중 SDL3를 내려받을 때 필요 |
| SDL3 | 설치된 것을 사용하거나 3.4.8을 내려받아 빌드 |

| 플랫폼 | 컴파일러 | 상태 |
|---|---|---|
| Windows | MinGW-w64 GCC 15.2 (MSYS2) | 프로그램 실행 확인. 자동 테스트는 실행하지 않음 |
| Linux (Ubuntu 24.04) | GCC 13.3, Clang 18.1 | 자동 테스트 통과 |
| Windows | Visual Studio | 확인하지 않음 |
| macOS | Apple Clang | 확인하지 않음 |

Linux에서 SDL3를 빌드하려면 [X11 또는 Wayland 개발 패키지](https://wiki.libsdl.org/SDL3/README-linux)가 필요합니다.

## 빠른 시작

[gui-template](https://github.com/cx-cpp/gui-template)은 바로 빌드할 수 있는 프로젝트입니다.

Windows (MinGW):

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

기존 프로젝트에서 사용하는 방법은 [프로젝트에 추가](docs/usage.ko.md#프로젝트에-추가)에 있습니다.

## 예제

위 사진의 창을 만드는 프로그램입니다.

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

스타일 파일은 [examples/memo/assets/style.css](examples/memo/assets/style.css)입니다.

## 문서

| 문서 | 내용 |
|---|---|
| [사용 방법](docs/usage.ko.md) | 설정, 위젯, 메뉴, 파일, 문제 해결, 제한 사항 |
| [스타일](docs/style.ko.md) | 선택자, 속성, 값 |
| [기여 방법](CONTRIBUTING.ko.md) | 빌드, 테스트, 프로젝트 구조, Pull Request |

## 버전

아직 번호가 붙은 릴리스가 없습니다. `main`의 커밋 사이에 API가 바뀔 수 있습니다.

같은 결과로 다시 빌드하려면 `GIT_TAG`에 `main` 대신 커밋 해시를 지정합니다.

## 라이선스

이 프로젝트의 라이선스는 아직 정해지지 않았습니다.

| 의존성 | 라이선스 |
|---|---|
| [SDL3](https://github.com/libsdl-org/SDL) | zlib |
| [stb_truetype, stb_image](https://github.com/nothings/stb) | 퍼블릭 도메인 또는 MIT |
