[English](source-layout.md) | [한국어](source-layout.ko.md)

[문서](../index.ko.md) / 개발

# 소스 구조

디렉터리, 소스 파일, 이름 규칙을 설명합니다.
gui를 수정하는 개발자를 위한 문서입니다.

## 목차

- [디렉터리](#디렉터리)
- [코어 소스](#코어-소스)
- [이름 규칙](#이름-규칙)

## 디렉터리

| 경로 | 설명 |
|---|---|
| `include/cx/gui/` | 코어의 공개 헤더. `gui.h`가 모든 헤더를 포함합니다 |
| `include/cx/gui/backend/` | 백엔드의 공개 헤더 |
| `src/` | 코어 구현. 플랫폼이나 그래픽스 API에 의존하지 않습니다 |
| `backends/` | `software`, `opengl`, `sdl3`, `sdl2` 백엔드 구현 |
| `third_party/` | `stb_truetype.h`, `stb_image_write.h` |
| `examples/` | 데모, 스크린샷 도구, 샘플 CSS 파일 |
| `tests/` | 코어 테스트와 OpenGL 테스트 |
| `docs/` | 문서와 스크린샷 |

## 코어 소스

| 파일 | 설명 |
|---|---|
| `context.cpp` | 프레임 처리, 창, 레이아웃, 입력 상태, 렌더링 |
| `widgets.cpp` | 라벨, 버튼, 체크박스, 슬라이더, 헤더, 진행 막대, 구분선 |
| `scroll.cpp` | 창, 하위 영역, 여러 줄 입력이 공유하는 스크롤. 하위 영역, 선택 가능한 행, 리스트 박스 |
| `textedit.cpp` | 한 줄 입력과 여러 줄 입력의 텍스트 편집: 선택, 클립보드, 줄바꿈, 실행 취소와 다시 실행, IME 조합 |
| `style.cpp` | CSS 파서, 규칙, 변수, 스타일 결정 |
| `theme.cpp` | 내장 dark 테마와 light 테마. 두 테마는 같은 규칙을 공유하고 변수만 다릅니다 |
| `draw.cpp` | `DrawList`: 둥근 사각형, 테두리, 그림자, 선, 다각형, 텍스트를 삼각형으로 만듭니다 |
| `font.cpp` | UTF-8 도우미와 글리프 아틀라스 |
| `internal.h` | 위 파일들이 공유하는 내부 정의 |

## 이름 규칙

- 코드는 네임스페이스 `cx::gui`에 있습니다. 백엔드는 `cx::gui::sdl3`, `cx::gui::sdl2`, `cx::gui::gl`, `cx::gui::software`에 있습니다.
- 헤더는 `<cx/gui/...>` 형태로 include합니다.
- CMake 타깃은 `cx::gui`, `cx::gui_sdl3`, `cx::gui_sdl2`, `cx::gui_gl`, `cx::gui_software`입니다.
- 매크로, CMake 옵션, 환경 변수는 `CX_GUI_`로 시작합니다.
