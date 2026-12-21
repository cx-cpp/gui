[English](windows.md) | [한국어](windows.ko.md)

[문서](../index.ko.md) / 사용

# 창과 스크롤

창, 하위 영역, 리스트 박스, 스크롤을 설명합니다.
gui로 UI를 만드는 개발자를 위한 문서입니다.

## 목차

- [창](#창)
- [하위 영역](#하위-영역)
- [리스트 박스](#리스트-박스)
- [스크롤](#스크롤)

## 창

```cpp
if (ui.begin("Log", {.width = 320, .max_height = 200})) {
    ui.label("Ready");
    ui.end();
}
```

`begin`은 창을 열고 `end`는 창을 닫습니다.
`begin`의 두 번째 인자로 옵션을 지정합니다.

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `pos` | `{40, 40}` | 처음 위치 |
| `width` | `340` | 너비(픽셀) |
| `cls` | 없음 | 창의 스타일 클래스 |
| `movable` | `true` | 제목줄을 끌면 창이 움직입니다 |
| `resizable` | `true` | `false`이면 크기 조절을 끕니다 |
| `max_height` | `0` | `0`이면 높이가 내용을 따릅니다.<br>더 큰 값이면 높이를 제한하고, 넘치는 내용은 스크롤됩니다 |
| `min_width` | `160` | 최소 너비(픽셀) |

### 크기 조절

- 오른쪽 아래 모서리를 끌면 너비와 높이가 바뀝니다.
- 오른쪽 가장자리를 끌면 너비가, 아래 가장자리를 끌면 높이가 바뀝니다.
- 사용자가 바꾼 방향은 그 크기로 고정됩니다. 바꾸지 않은 방향은 계속 자동입니다.
- 최소 높이는 제목줄 높이에 40 px를 더한 값입니다.

### 창 정보

```cpp
cx::gui::WindowInfo info;
if (ui.windowInfo("Log", info)) std::printf("%.0f x %.0f\n", info.size.x, info.size.y);
```

`windowInfo(title, info)`는 이전 프레임에 만든 창의 상태를 `info`에 채웁니다.
해당 창이 없으면 `false`를 반환합니다.
창 레이아웃을 저장할 때 사용합니다.

| 필드 | 설명 |
|---|---|
| `pos`, `size` | 위치와 크기 |
| `scroll`, `max_scroll` | 세로 스크롤 위치와 그 최댓값. 내용이 모두 보이면 `max_scroll`은 0입니다 |
| `scroll_x`, `max_scroll_x` | 가로 방향의 같은 값 |

## 하위 영역

```cpp
std::vector<std::string> lines = {"first", "second", "third"};
if (ui.beginChild("log", {0, 120})) {
    for (const std::string& line : lines) ui.selectable(line.c_str(), false);
    ui.endChild();
}
```

`beginChild(id, size)`는 창 안에 스크롤되는 영역을 만듭니다.

- 너비가 0 이하이면 한 줄을 채웁니다.
- 하위 영역에는 다른 하위 영역을 포함해 모든 위젯을 넣을 수 있습니다.
- `selectable(label, selected)`는 클릭되면 `true`를 반환하는 행입니다.

## 리스트 박스

```cpp
std::vector<std::string> names = {"a.txt", "b.txt", "c.txt"};
int selected = -1;
if (ui.listBox("files", selected, names, {.height = 126})) std::printf("%s\n", names[selected].c_str());
```

`listBox`는 선택이 바뀌면 `true`를 반환합니다.

- 리스트 박스를 클릭하면 포커스를 받습니다. 이후 `Up`, `Down`, `Home`, `End`로 선택을 옮깁니다.
- 선택한 항목은 화면 안으로 스크롤됩니다.
- `height`를 지정하지 않으면 여섯 행이 보입니다.

## 스크롤

창, 하위 영역, 여러 줄 입력은 내용이 보이는 영역보다 크면 스크롤됩니다.
내용이 보이는 영역보다 넓으면 가로 스크롤바가 나타납니다.

| 동작 | 결과 |
|---|---|
| 마우스 휠 | 휠 한 칸에 48 px씩 세로로 스크롤합니다 |
| `Shift`와 마우스 휠, 또는 가로 휠 | 가로로 스크롤합니다 |
| 가로로만 스크롤되는 영역 위의 휠 | 가로로 스크롤합니다 |
| 스크롤바 손잡이 끌기 | 손잡이 위치로 스크롤합니다 |
| 스크롤바 트랙 클릭 | 클릭한 위치로 이동합니다 |

- 휠은 마우스 아래에서 해당 방향으로 더 스크롤할 수 있는 가장 안쪽 영역이 받습니다. 그 영역이 끝에 닿으면 바깥 영역이 스크롤됩니다.
- 보이는 영역 밖의 위젯은 잘려서 보이지 않으며 마우스에 반응하지 않습니다.
- 스크롤바와 크기 조절 손잡이의 모양은 `scrollbar` 규칙과 `grip` 규칙으로 정합니다. [스타일](styles.ko.md#속성)을 참고하세요.
