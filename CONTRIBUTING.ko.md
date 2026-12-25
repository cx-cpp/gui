# 기여 방법

[English](CONTRIBUTING.md) | 한국어

## 개발 환경

| 플랫폼 | 준비 |
|---|---|
| Windows | MSYS2와 ucrt64 패키지 `mingw-w64-ucrt-x86_64-gcc`, `mingw-w64-ucrt-x86_64-cmake`, 그리고 Git |
| Linux | C++20을 지원하는 GCC 또는 Clang, CMake 3.21 이상, Git, SDL3용 X11 또는 Wayland 개발 패키지 |

SDL3가 설치되어 있지 않으면 첫 빌드에서 내려받아 컴파일합니다.

## 빌드와 테스트

```
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Windows에서 MinGW를 사용하면 세 번째 명령에 `-G "MinGW Makefiles"`를 추가합니다.

| 항목 | 내용 |
|---|---|
| 화면 | 필요하지 않음. 테스트는 SDL3의 dummy 비디오 드라이버를 사용 |
| 폰트 | 테스트 18개는 `/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf`의 DejaVu Sans가 필요(Ubuntu에서는 `fonts-dejavu-core`). 없으면 건너뜀으로 보고됨 |
| 폰트가 없으면 건너뛰는 테스트 | `collapse` `contextmenu` `dialog` `icon` `input` `list` `parts` `spin` `splitter` `statusbar` `table` `tabs` `text` `textarea` `toast` `toggle` `tooltip` `tree` |
| 파일 창 테스트 | `filedialog`는 Linux에서만 빌드되며, 열 수 없는 파일 창이 빈 값을 돌려주는지 확인 |
| 확인한 환경 | Ubuntu 24.04, GCC 13.3과 Clang 18.1. AddressSanitizer와 UndefinedBehaviorSanitizer로도 확인 |
| 실행하지 않음 | Windows와 macOS의 자동 테스트 |

저장소에는 기능 테스트만 있습니다. 성능 테스트와 벤치마크 결과는 없습니다.

테스트 하나만 실행하려면 이름을 줍니다: `ctest --test-dir build -R tabs --output-on-failure`.

Linux의 GCC 또는 Clang으로 메모리 오류를 검사하는 방법입니다.

```
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build-asan --output-on-failure
```

시스템의 폰트와 비디오 라이브러리도 누수를 보고할 수 있어 누수 검사는 끕니다.

## 프로젝트 구조

| 경로 | 내용 |
|---|---|
| `include/cx/gui/` | 공개 헤더 |
| `src/` | 구현과 내부 헤더 |
| `tests/` | 분야마다 테스트 프로그램 하나 |
| `examples/` | 예제 프로그램 |
| `docs/` | 문서 |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h`, `nanosvgrast.h` |
| `assets/icons/` | 기본 아이콘. CMake가 빌드 폴더에 `cx_gui_icons.cpp`로 만듦. 여기에 SVG 파일을 넣으면 기본 아이콘이 추가됨 |

| 소스 | 역할 |
|---|---|
| `window.cpp` `renderer.cpp` | SDL3를 통한 창, 입력, 파일 창, 그리기 |
| `ui.cpp` | 위젯, 이벤트, 포커스, 메뉴, 팝업, 대화상자, 툴팁, 알림 |
| `input.cpp` | `input`, `textarea`, `spin`의 글자 편집 |
| `part.cpp` | `checkbox::box` 같은 꾸밀 수 있는 위젯 부분과 스크롤 막대 |
| `icon.cpp` | `icon()`, nanosvg로 SVG 그리기, `mark-shape` 그리기 |
| `draw.cpp` | 렌더링 전에 모아 두는 그리기 명령 |
| `box.cpp` | 행과 열 배치 |
| `css.cpp` `color.cpp` `motion.cpp` | CSS 해석, 기본 스타일, 색, 전환 효과 |
| `font.cpp` `text.cpp` `image.cpp` | 글리프, 줄바꿈, 그림 |
| `file.cpp` | 파일 읽기와 쓰기, 파일 찾기, 시스템 폰트 |

| 공개 헤더 | 내용 |
|---|---|
| `ui.hpp` | `Ui`와 모든 위젯 함수. 다른 헤더를 포함함 |
| `window.hpp` | `Window`, 창 옵션, `FileFilter`, `FileDialog` |
| `renderer.hpp` `draw.hpp` | `Renderer`, 색, 그리기 명령 |
| `event.hpp` | `Event`, `Key` |
| `font.hpp` `image.hpp` | `Font`, `Image` |
| `layout.hpp` `look.hpp` | CSS가 정하는 배치와 모양 값 |
| `cursor.hpp` | 마우스 포인터 모양 |

## 코드 규칙

| 항목 | 규칙 |
|---|---|
| 표준 | C++20 |
| 들여쓰기 | 공백 4칸 |
| 타입 | `PascalCase` |
| 함수 | `camelCase` |
| 변수 | `snake_case`. 비공개 멤버는 끝에 `_`를 추가 |
| 상수 | `kName` |
| 공개 헤더 | SDL3 헤더를 포함하지 않음 |
| 공개 헤더의 보조 함수 | 헤더에 필요하지만 사용자가 직접 쓰지 않는 함수, 트레이트, 타입은 `namespace cx::gui::detail`에 둠 |
| 경고 | `-Wall -Wextra`에서 없어야 함 |
| 다시 그리기 | 화면에 바뀐 것이 있을 때만 수행 |

## 브랜치와 Pull Request

1. `main`에서 브랜치를 만듭니다. `main`에 바로 푸시하지 않습니다.
2. 변경에 맞는 테스트를 추가하거나 수정합니다.
3. 모든 테스트를 실행합니다.
4. 동작이 바뀌면 영어와 한국어 문서를 함께 수정하고, [CHANGES.md](CHANGES.md)와 [CHANGES.ko.md](CHANGES.ko.md)에 변경을 적습니다.
5. `main`으로 Pull Request를 열고 사용자에게 달라지는 점을 설명합니다.

커밋 메시지는 영어로 쓰고, 동사로 시작하고, 커밋 하나에는 한 가지 주제만 담습니다.

```
Add images
Break long words instead of widening a row
```

## 이슈

[GitHub Issues](https://github.com/cx-cpp/gui/issues)를 사용합니다.

| 구분 | 포함할 내용 |
|---|---|
| 버그 | 문제를 재현하는 가장 짧은 코드, 기대한 결과, 실제 결과, 운영체제, 컴파일러 |
| 기능 제안 | 해결하려는 문제, 작성하고 싶은 코드의 예 |
