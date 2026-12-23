# 기여 방법

[English](CONTRIBUTING.md) | 한국어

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
| 폰트 | 테스트용 폰트가 없으면 `text`와 `input` 테스트를 건너뜀 |
| 확인한 환경 | Ubuntu 24.04, GCC 13.3과 Clang 18.1 |

저장소에는 기능 테스트만 있습니다. 벤치마크는 없습니다.

Linux의 GCC 또는 Clang으로 메모리 오류를 검사하는 방법입니다.

```
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build-asan --output-on-failure
```

시스템의 폰트와 비디오 라이브러리도 누수를 보고할 수 있어 누수 검사는 끕니다.

## 프로젝트 구조

| 경로 | 내용 |
|---|---|
| `include/cx/gui/` | 공개 헤더 |
| `src/` | 구현과 내부 헤더 |
| `tests/` | 분야별 테스트 프로그램 |
| `examples/` | 예제 프로그램 |
| `docs/` | 문서 |
| `third_party/` | `stb_truetype.h`, `stb_image.h` |

| 소스 | 역할 |
|---|---|
| `window.cpp` `renderer.cpp` | SDL3를 사용하는 창, 입력, 그리기 |
| `ui.cpp` `input.cpp` | 위젯, 이벤트, 메뉴, 글자 입력 |
| `box.cpp` | 행과 열 배치 |
| `css.cpp` `color.cpp` `motion.cpp` | CSS, 색, 전환 효과 |
| `font.cpp` `text.cpp` `image.cpp` | 글자 모양, 줄바꿈, 사진 |
| `file.cpp` | 파일 찾기, 시스템 폰트 |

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
| 경고 | `-Wall -Wextra`에서 없어야 함 |
| 다시 그리기 | 화면에 바뀐 것이 있을 때만 수행 |

## Pull Request

1. `main`에서 브랜치를 만듭니다.
2. 변경에 맞는 테스트를 추가하거나 수정합니다.
3. 모든 테스트를 실행합니다.
4. 동작이 바뀌면 영어와 한국어 문서를 함께 수정합니다.
5. `main`으로 Pull Request를 열고 사용자에게 달라지는 점을 설명합니다.

커밋 메시지는 동사로 시작하고, 커밋 하나에는 한 가지 주제만 담습니다.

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
