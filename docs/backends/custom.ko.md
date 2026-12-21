[English](custom.md) | [한국어](custom.ko.md)

[문서](../index.ko.md) / 백엔드

# 사용자 정의 백엔드

백엔드가 받는 데이터와 제공해야 하는 입력을 설명합니다.
포함되지 않은 윈도우 시스템이나 렌더러에 gui를 연결하는 개발자를 위한 문서입니다.

## 목차

- [개요](#개요)
- [그리기 데이터](#그리기-데이터)
- [입력과 IME](#입력과-ime)
- [코어와 백엔드](#코어와-백엔드)

## 개요

백엔드는 두 가지 일을 합니다.

- `ui.newFrame()` 전에 매 프레임 `ui.io`를 채웁니다.
- `ui.render()`가 반환한 `DrawData`를 `ui.fonts`의 폰트 아틀라스로 그립니다.

코어는 윈도우 시스템이나 그래픽스 API에 의존하지 않습니다.
이 저장소의 백엔드가 기준 구현입니다: [SDL 백엔드](sdl.ko.md), [OpenGL 백엔드](opengl.ko.md).

## 그리기 데이터

`ui.render()`는 `DrawData`를 반환합니다. 데이터는 `render()`를 다시 호출할 때까지 유효합니다.
정점마다 색이 있는 삼각형 목록과 공유 텍스처 하나로 이루어져 있습니다.

| 멤버 | 설명 |
|---|---|
| `vtx` | `DrawVert`: `pos`(`Vec2`), `uv`(`Vec2`), `col`(RGBA8, 가장 낮은 바이트가 빨강) |
| `idx` | `vtx`를 가리키는 32비트 인덱스 |
| `cmds` | `DrawCmd`: `clip`(`Rect`), `idx_offset`, `idx_count`. 인덱스 범위마다 해당 클립 사각형을 적용해 그립니다 |
| `display_size` | 창 좌표 기준 UI 크기 |

텍스처는 `ui.fonts`의 폰트 아틀라스입니다.

| 함수 | 설명 |
|---|---|
| `pixels()` | A8 픽셀, `width() * height()` 바이트 |
| `width()`, `height()` | 텍스처 크기 |
| `version()` | 픽셀이 바뀔 때마다 증가합니다. 값이 바뀌면 텍스처를 다시 업로드합니다 |
| `whiteUV()` | 흰색 텍셀의 UV. 텍스처가 없는 도형이 사용합니다 |

소스 알파와 소스 알파의 보수를 색에 쓰는 알파 블렌딩으로 그립니다.
텍셀은 글자의 알파를, 정점 색은 색을 제공합니다.

`<cx/gui/backend/software.h>`의 `cx::gui::software::render(data, atlas, image, clear)`는 이 과정의 CPU 구현입니다.
GPU 백엔드는 이 출력을 재현해야 합니다.

## 입력과 IME

`ui.io`의 다음 멤버를 매 프레임 설정합니다.

| 멤버 | 설명 |
|---|---|
| `display_size` | 창 좌표 기준 창 크기 |
| `dt` | 프레임 시간(초) |
| `mouse_pos` | 마우스 위치 |
| `mouse_down[3]` | 왼쪽, 오른쪽, 가운데 버튼 |
| `mouse_wheel`, `mouse_wheel_x` | 해당 프레임의 휠 이동량. 세로 값이 양수이면 위로 스크롤합니다 |
| `shift`, `ctrl` | 보조 키. macOS에서 `ctrl`은 `Cmd`입니다 |
| `clipboard_get`, `clipboard_set` | 클립보드 함수. 없으면 복사와 붙여넣기가 라이브러리 안에서만 동작합니다 |

키보드 입력은 다음 함수로 전달합니다.

| 함수 | 설명 |
|---|---|
| `addUtf8(text)`, `addChar(cp)` | 확정된 텍스트 |
| `addKey(key)` | 키 입력. 키 반복도 입력으로 셉니다 |
| `setComposition(text, cursor)` | IME가 조합 중인 텍스트와 글자 단위 캐럿 위치 |

- 키는 `Backspace`, `Delete`, `Left`, `Right`, `Up`, `Down`, `Home`, `End`, `Enter`, `Escape`, `Tab`입니다.
- `A`, `C`, `V`, `X`, `Z`, `Y`는 `ctrl`이 눌린 동안에만 보냅니다.
- 키 이벤트 시점의 Shift와 Ctrl 상태를 그 이벤트를 처리하는 프레임까지 유지합니다. 그렇지 않으면 빠른 `Ctrl+Z`가 사라집니다.
- 텍스트가 확정되면 조합을 비웁니다: `io.composition.clear()`.
- `ui.wantTextInput()`이 `true`인 동안에만 플랫폼의 텍스트 입력을 시작하고, 후보 창을 `ui.imeRect()`에 배치합니다.
- `ui.wantCaptureMouse()`와 `ui.wantCaptureKeyboard()`는 UI가 입력을 사용하는지 알려 줍니다. `true`이면 입력을 애플리케이션에 전달하지 않습니다.

## 코어와 백엔드

| 작업 | 코어 | 백엔드 |
|---|---|---|
| 휠 | 방향을 정합니다. 예를 들어 `Shift`와 휠은 가로로 스크롤합니다 | 휠 값을 전달합니다 |
| 커서 모양 | `ui.cursor()`로 정합니다 | 창에 적용합니다 |
| IME 조합 | 조합 중인 텍스트를 텍스트 필드에 그립니다 | 플랫폼에서 받아 `setComposition`으로 보냅니다 |
| 텍스트 입력 상태와 후보 창 | `wantTextInput()`과 `imeRect()`를 알려 줍니다 | 텍스트 입력을 시작하고 멈추며 창을 배치합니다 |
| 클립보드 | `clipboard_get`과 `clipboard_set`을 호출합니다 | 시스템 클립보드에 연결합니다 |
| 실행 취소와 다시 실행 | 기록을 유지합니다 | `Ctrl+Z`와 `Ctrl+Y`를 키로 보냅니다 |
