[English](text.md) | [한국어](text.ko.md)

[문서](../index.ko.md) / 사용

# 폰트와 텍스트 입력

폰트 불러오기, 한 줄 입력과 여러 줄 입력, 키보드 단축키, 실행 취소를 설명합니다.
gui로 UI를 만드는 개발자를 위한 문서입니다.

## 목차

- [폰트](#폰트)
- [텍스트 입력](#텍스트-입력)
- [키보드와 마우스](#키보드와-마우스)
- [실행 취소와 다시 실행](#실행-취소와-다시-실행)
- [IME 조합](#ime-조합)

## 폰트

```cpp
cx::gui::Context ui;
ui.fonts.addFontFromFile("DejaVuSans.ttf");
ui.fonts.addFontFromFile("NanumGothic.ttf");
```

라이브러리에는 폰트가 포함되어 있지 않습니다.
`addFontFromFile(path)`는 `.ttf` 또는 `.otf` 파일을 불러오고, `addFontFromMemory(data, size)`는 메모리의 폰트를 불러옵니다.
폰트를 불러오지 못하면 둘 다 `false`를 반환합니다.

- 첫 프레임 전에 폰트를 하나 이상 불러옵니다. `ui.fonts.hasFonts()`로 폰트가 있는지 확인합니다.
- 폰트는 대체 순서로 연결됩니다. 글리프가 있는 첫 번째 폰트를 사용합니다.
- 한글을 표시하려면 한글 글리프가 있는 폰트를 추가합니다.
- 글리프는 처음 사용할 때 래스터라이즈하므로, 폰트에 있는 모든 크기와 코드 포인트를 표시할 수 있습니다.

## 텍스트 입력

```cpp
std::string name;
std::string notes;
std::string code;

ui.inputText("Name", name);
ui.inputMultiline("##notes", notes, {.width = -1, .height = 80});
ui.inputMultiline("##code", code, {.width = -1, .height = 150, .wrap = false});
```

| 위젯 | 설명 |
|---|---|
| `inputText` | 한 줄 입력 |
| `inputMultiline` | 여러 줄 입력. 긴 줄은 단어 경계에서 줄바꿈됩니다 |

둘 다 텍스트가 바뀌면 `true`를 반환합니다.

- `inputMultiline`에서 `.wrap = false`를 지정하면 줄바꿈을 끄고 옆으로 스크롤합니다. 코드 입력에 알맞습니다.
- 필드보다 넓은 단어는 글자 사이에서 끊어집니다.
- 라벨에서 `##` 뒤의 텍스트는 표시되지 않습니다. `"##notes"`처럼 라벨이 같은 위젯을 구분할 때만 쓰입니다.
- 선택 영역의 색은 `selection` 속성으로 정합니다. [스타일](styles.ko.md#속성)을 참고하세요.

## 키보드와 마우스

| 동작 | 키 |
|---|---|
| 단어 선택 | 더블클릭 |
| 문단 선택 | 트리플클릭. 한 줄 입력에서는 전체를 선택합니다 |
| 선택 확장 | `Shift`+클릭, `Shift`+방향키 |
| 전체 선택, 복사, 잘라내기, 붙여넣기 | `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` |
| 실행 취소, 다시 실행 | `Ctrl+Z`, `Ctrl+Shift+Z` 또는 `Ctrl+Y` |
| 단어 단위 이동 | `Ctrl+Left`, `Ctrl+Right` |
| 단어 단위 삭제 | `Ctrl+Backspace`, `Ctrl+Delete` |
| 줄의 처음 또는 끝 | `Home`, `End` |
| 텍스트의 처음 또는 끝 | `Ctrl+Home`, `Ctrl+End` |

- macOS에서는 `Ctrl` 대신 `Cmd`를 사용합니다.
- 한 줄 입력에 붙여넣으면 줄바꿈과 탭이 공백으로 바뀝니다.
- 여러 줄 입력에서 `Up`과 `Down`은 가로 위치를 유지합니다.
- 줄바꿈된 줄에서 `Home`과 `End`는 화면에 보이는 줄을 기준으로 동작합니다.
- 복사한 텍스트에는 줄바꿈 때문에 생긴 개행 문자가 들어가지 않습니다.

## 실행 취소와 다시 실행

- 연속 입력, 또는 연속 Backspace와 Delete는 한 단계로 묶입니다.
- 1.5초보다 오래 쉬거나 캐럿을 옮기면 새 단계가 시작됩니다.
- 실행 취소는 선택 영역도 복원합니다.
- 기록은 200단계까지 유지됩니다.
- 애플리케이션이 텍스트를 직접 바꾸면 기록은 버려집니다.

## IME 조합

IME가 조합 중인 텍스트는 캐럿 위치에 밑줄로 표시됩니다.
조합 중에는 편집 키를 IME가 처리합니다.

백엔드는 플랫폼의 텍스트 입력을 시작하고 조합 중인 텍스트를 전달해야 합니다.
[사용자 정의 백엔드](../backends/custom.ko.md#입력과-ime)를 참고하세요.
