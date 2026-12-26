# 기여 가이드

[English](CONTRIBUTING.md) | 한국어

## 개발 환경

| 플랫폼 | 구성 |
|---|---|
| Windows | ucrt64 패키지 `mingw-w64-ucrt-x86_64-gcc`, `mingw-w64-ucrt-x86_64-cmake`를 설치한 MSYS2와 Git |
| Linux | C++20을 지원하는 GCC 또는 Clang, CMake 3.21 이상, Git, SDL3용 X11 또는 Wayland 개발 패키지 |

SDL3가 설치되어 있지 않으면 첫 빌드에서 SDL3를 내려받아 컴파일합니다.

## 빌드와 테스트

```bash
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Windows에서 MinGW를 사용할 때는 첫 번째 `cmake` 명령에 `-G "MinGW Makefiles"`를 추가합니다.

| 항목 | 내용 |
|---|---|
| 디스플레이 | 필요하지 않습니다. 테스트는 SDL3의 `dummy` 비디오 드라이버를 사용합니다. |
| 글꼴 | 테스트 18개에는 `/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf`의 DejaVu Sans(Ubuntu의 `fonts-dejavu-core`)가 필요합니다. 글꼴이 없으면 건너뛴 것으로 보고됩니다. |
| 글꼴이 필요한 테스트 | `collapse` `contextmenu` `dialog` `icon` `input` `list` `parts` `spin` `splitter` `statusbar` `table` `tabs` `text` `textarea` `toast` `toggle` `tooltip` `tree` |
| 파일 대화 상자 테스트 | `filedialog`는 Linux에서만 빌드되며, 열 수 없는 대화 상자가 빈 값을 반환하는지 확인합니다 |
| 검증한 환경 | Ubuntu 24.04, GCC 13.3과 Clang 18.1, AddressSanitizer와 UndefinedBehaviorSanitizer 포함 |
| 실행하지 않은 환경 | Windows와 macOS의 자동 테스트 |

저장소에는 기능 테스트만 있으며 성능 테스트와 벤치마크 결과는 없습니다.

테스트 하나만 실행하려면 이름을 지정합니다: `ctest --test-dir build -R tabs --output-on-failure`.

Linux에서 GCC 또는 Clang으로 메모리 오류를 검사하는 방법은 다음과 같습니다.

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build-asan --output-on-failure
```

시스템의 글꼴 라이브러리와 비디오 라이브러리가 자체적으로 누수를 보고할 수 있으므로 누수 검사는 끕니다.

## 프로젝트 구조

| 경로 | 내용 |
|---|---|
| `include/cx/gui/` | 공개 헤더 |
| `src/` | 구현과 내부 헤더 |
| `tests/` | 영역별 테스트 프로그램 |
| `examples/` | 예제 프로그램 |
| `docs/` | 문서 |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h`, `nanosvgrast.h` |
| `assets/icons/` | 기본 아이콘. CMake가 빌드 폴더에 `cx_gui_icons.cpp`를 생성합니다. 이 폴더에 SVG 파일을 추가하면 기본 아이콘이 추가됩니다. |

| 소스 파일 | 역할 |
|---|---|
| `window.cpp` `renderer.cpp` | SDL3를 사용하는 창, 입력, 파일 대화 상자, 렌더링 |
| `app.cpp` | `App`: 하나의 이벤트 루프에서 처리하는 여러 창, 창 닫기, 모달 창 |
| `ui.cpp` | 위젯, 이벤트, 포커스, 메뉴, 팝업, 대화 상자, 툴팁, 토스트 알림 |
| `input.cpp` | `input`, `textarea`, `spin`의 텍스트 편집 |
| `part.cpp` | `checkbox::box` 등의 의사 요소와 스크롤 막대 |
| `icon.cpp` | `icon()`, nanosvg를 사용하는 SVG 렌더링, `mark-shape` 렌더링 |
| `draw.cpp` | 렌더링 전에 모으는 그리기 명령 |
| `box.cpp` | 행과 열 레이아웃 |
| `css.cpp` `color.cpp` `motion.cpp` | CSS 파서, 기본 스타일, 색상, 전환 효과 |
| `font.cpp` `text.cpp` `image.cpp` | 글리프, 줄 바꿈, 이미지 |
| `file.cpp` | 파일 읽기와 쓰기, 경로 검색, 시스템 글꼴 |

| 공개 헤더 | 내용 |
|---|---|
| `ui.hpp` | `Ui`, 모든 위젯 함수, `NodePtr`, `TreeNode`, `Pane`. 다른 헤더를 모두 포함합니다. |
| `app.hpp` | `App` |
| `window.hpp` | `Window`, `WindowOptions`, `FileFilter`, `Size` |
| `renderer.hpp` | `Renderer` |
| `draw.hpp` | `Color` |
| `event.hpp` | `Event`, `EventType`, `Key`, `MouseButton` |
| `font.hpp` | `Font` |
| `text_file.hpp` | `readText`, `writeText`, `LineEnd` |
| `image.hpp` `layout.hpp` `look.hpp` `cursor.hpp` | 다른 헤더가 사용하는 `cx::gui::detail`의 내부 타입 |

## 코드 스타일

| 항목 | 규칙 |
|---|---|
| 표준 | C++20 |
| 들여쓰기 | 공백 4칸 |
| 타입 | `PascalCase` |
| 함수 | `camelCase` |
| 변수 | `snake_case`, private 멤버는 끝에 `_` |
| 상수 | `kName` |
| 공개 헤더 | SDL3 헤더를 포함하지 않습니다 |
| 공개 헤더의 보조 코드 | 헤더에는 필요하지만 사용자가 호출하지 않는 함수, 트레이트, 타입은 `namespace cx::gui::detail`에 둡니다 |
| 경고 | `-Wall -Wextra`에서 경고가 없어야 합니다 |
| 렌더링 | 화면에 바뀐 내용이 있을 때만 다시 그립니다 |

## 문서

| 항목 | 규칙 |
|---|---|
| 언어 | 모든 문서는 영어판과 한국어판이 있습니다. 두 문서는 같은 사실을 다루고 같은 코드를 사용합니다. |
| CSS | 선택자, 의사 클래스, 의사 요소는 `docs/style.md`에만 기록합니다 |
| 코드 블록 | 언어를 반드시 지정합니다: `cpp`, `css`, `cmake`, `bash`, `powershell`, `text` |
| 예제 | 현재 API로 컴파일되어야 합니다 |
| 줄 나눔 | 80열에 들어가지 않는 호출은 인자를 한 줄에 하나씩 4칸 들여 쓰고, 닫는 괄호는 호출과 같은 들여쓰기로 별도의 줄에 둡니다. 한 줄에 들어가는 호출은 한 줄로 씁니다. 줄을 나눈 호출 안의 `column`, `row`, `hsplit`, `vsplit`은 레이아웃 구조가 보이도록 항상 줄을 나눕니다. |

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

## 브랜치와 Pull Request

1. `main`에서 브랜치를 만듭니다. `main`에 직접 푸시하지 않습니다.
2. 변경 사항에 대한 테스트를 추가하거나 수정합니다.
3. 모든 테스트를 실행합니다.
4. 동작이 바뀌면 영어 문서와 한국어 문서를 모두 수정하고, [CHANGES.md](CHANGES.md)와 [CHANGES.ko.md](CHANGES.ko.md)에 변경 사항을 기록합니다.
5. `main`을 대상으로 Pull Request를 열고, 사용자 입장에서 바뀌는 점을 설명합니다.

커밋 메시지는 영어로 작성하고 동사로 시작하며, 커밋 하나에는 한 가지 주제만 담습니다.

```text
Add images
Break long words instead of widening a row
```

## 이슈

[GitHub Issues](https://github.com/cx-cpp/gui/issues)를 사용합니다.

| 종류 | 포함할 내용 |
|---|---|
| 버그 보고 | 문제를 재현하는 최소 코드, 예상 결과, 실제 결과, 운영체제, 컴파일러 |
| 기능 제안 | 해결하려는 문제와 작성하려는 코드의 예 |
