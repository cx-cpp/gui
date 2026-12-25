# 위젯

[English](widgets.md) | 한국어

모든 위젯과 `Ui` 함수의 설명입니다. 모든 이름은 `cx::gui` 네임스페이스에 있고 `<cx/gui/ui.hpp>`에서 가져옵니다.

- [공통 규칙](#공통-규칙), [이어 붙이기](#이어-붙이기)
- [글자](#글자): [label](#label), [pick](#pick)
- [버튼과 선택](#버튼과-선택): [button](#button), [checkbox](#checkbox), [radio](#radio), [toggle](#toggle)
- [글자 입력](#글자-입력): [input](#input), [textarea](#textarea)
- [숫자](#숫자): [spin](#spin), [slider](#slider), [progress](#progress)
- [목록](#목록): [combo](#combo), [list](#list), [table](#table), [tree](#tree)
- [담는 위젯](#담는-위젯): [column과 row](#column과-row), [scroll](#scroll), [hsplit과 vsplit](#hsplit과-vsplit), [collapse](#collapse), [tabs](#tabs)
- [위에 뜨는 위젯](#위에-뜨는-위젯): [dialog](#dialog), [tooltip](#tooltip), [contextmenu](#contextmenu)
- [감싸는 함수](#감싸는-함수): [enabled](#enabled), [style](#style)
- [그 밖의 위젯](#그-밖의-위젯): [icon](#icon), [image](#image)
- [창의 부분](#창의-부분): [타이틀바](#타이틀바), [메뉴바](#메뉴바), [상태 줄](#상태-줄)
- [Ui 함수](#ui-함수): [알림](#알림), [파일 창](#파일-창)

## 공통 규칙

| 항목 | 규칙 |
|---|---|
| 반환값 | 모든 위젯 함수는 위젯을 가리키는 `std::unique_ptr`인 `NodePtr`를 반환. 위젯 타입 자체는 내부용 |
| 소유권 | `add`, 담는 위젯, `setMenuBar`가 위젯을 가져감. 넘긴 뒤의 `NodePtr`는 보관하거나 다시 쓰지 않음 |
| 연결된 변수 | 참조로 넘긴 변수는 화면을 그릴 때마다 읽음. `Ui`보다 오래 살아 있어야 함 |
| 이어 붙이기 | `.icon()`, `.style()`, `.enabled()`, `.tooltip()`을 모든 위젯 함수 뒤에 붙일 수 있음. [이어 붙이기](#이어-붙이기)를 보세요. `.minSize()`와 `.collapsible()`은 [hsplit과 vsplit](#hsplit과-vsplit)용 |
| 복사되는 값 | 문자열 리터럴, 임시 값, `const&`나 `&&`로 넘긴 목록은 한 번 복사됨 |
| 함수 | 사용자가 조작한 뒤 `run()` 안의 메인 스레드에서 실행됨. 코드에서 변수를 바꾸면 실행되지 않음 |
| 오류 | 위젯 함수는 예외를 던지지 않고 오류를 알리지 않음. 인자 종류가 틀리면 `static_assert` 메시지와 함께 컴파일이 멈춤 |
| 스레드 | 위젯 생성과 연결된 변수 변경은 메인 스레드에서만. 잠금은 없음 |

### 글자 조각

`label`, `button`, `tab`, `dialog`, `tooltip`, `collapse`, `statusbar`, `toast`는 조각으로 된 글자를 받습니다.

| 조각 | 결과 |
|---|---|
| 문자열 리터럴, `const char*`, `std::string` 값 | 한 번 복사됨 |
| `std::string&`, 숫자 변수, `bool` 변수 | 화면을 그릴 때마다 다시 읽음 |
| 숫자 | 정수는 그대로, 실수는 끝의 0을 뺌 |
| `bool` | `true` 또는 `false` |
| `pick(flag, yes, no)` | 변수가 `true`이면 `yes`, 아니면 `no` |

### 이어 붙이기

```cpp
bool never = false;
ui.add(row(button("Save", [] {}).icon("save"),
           button("Delete", [] {}).icon("trash").style("danger"),
           button("Print", [] {})
               .icon("file")
               .enabled(never)
               .tooltip("Not available")));
```

| 호출 | 결과 |
|---|---|
| `.icon(이름 또는 경로)` | `button`, `item`, `tab`, `toggle`, `checkbox`, `radio`, `collapse`의 글자 앞에 [아이콘](#icon)을 붙임. 다른 위젯은 무시함 |
| `.style(이름)` | `style(이름, 위젯)`과 같음. 부를 때마다 이름이 더해짐 |
| `.enabled(bool&)` | `enabled(flag, 위젯)`과 같음 |
| `.tooltip(조각...)` | `tooltip(조각..., 위젯)`과 같음 |

| 항목 | 규칙 |
|---|---|
| 위치 | `icon()`을 포함한 모든 위젯 함수 뒤. 위젯을 그대로 돌려주므로 계속 이어 붙일 수 있음 |
| 결과 | `std::move` 없이 `row`, `column`, `tabs`, `ui.add` 같은 함수에 바로 넘김 |
| 순서 | `.tooltip()` 뒤의 `.style()`은 `tooltip()`을 `style()`로 감쌀 때처럼 툴팁 상자에 이름을 줌. `.tooltip()` 뒤의 `.icon()`은 그대로 위젯에 붙음 |
| 감싸는 방식 | `style(...)`, `enabled(...)`, `tooltip(...)`, `button(icon(...), ...)`처럼 감싸는 방식도 계속 되고 결과도 같음 |

### 키보드 포커스

Tab은 선언한 순서대로 다음 위젯으로, Shift+Tab은 이전 위젯으로 옮깁니다.

| 규칙 | 내용 |
|---|---|
| 포커스를 받는 위젯 | `button` `checkbox` `radio` `toggle` `input` `textarea` `spin` `slider` `combo` `list` `table` `tree` `collapse` `hsplit` `vsplit`, 선택된 탭 |
| 건너뜀 | 비활성 위젯, 닫힌 `collapse`의 내용, 선택되지 않은 탭의 페이지 |
| 순서 | 타이틀바, 창 내용, 상태 줄 순서. 메뉴바와 창 버튼은 가지 않음 |
| 대화상자 | 대화상자가 열려 있는 동안 Tab은 그 안에서만 움직임 |
| 마우스 | 포커스를 받는 위젯을 누르면 포커스도 옮겨짐 |

포커스가 있는 위젯은 `:focus` 상태가 됩니다. 기본 스타일은 파란 외곽선을 그립니다.

## 글자

### label

```cpp
int count = 3;
std::string name = "Kim";
ui.add(label("Hello, ", name, ". Files: ", count));
```

| 함수 모양 | 결과 |
|---|---|
| `label(조각...)` | [글자 조각](#글자-조각)으로 된 글자 |

긴 글자는 부모의 너비에서 줄이 바뀝니다. CSS 종류: `label`.

### pick

```cpp
bool playing = false;
ui.add(column(label(pick(playing, "Playing", "Stopped")),
              button(pick(playing, "Pause", "Play"), [&] { playing = !playing; })));
```

| 함수 모양 | 결과 |
|---|---|
| `pick(bool&, yes, no)` | 변수를 따라 바뀌는 글자 조각 |

`yes`와 `no`는 글자 조각입니다. 임시 `bool`은 컴파일되지 않습니다.

## 버튼과 선택

### button

```cpp
int count = 0;
ui.add(row(button("Clicked ", count, " times", [&] { ++count; }),
           button("Save", [] {}).icon("save"),
           button(icon("settings"), [] {})));
```

| 함수 모양 | 결과 |
|---|---|
| `button(조각..., 함수)` | 누르면 함수를 실행. 마지막 인자가 함수 |
| `button(조각..., 함수).icon(...)`, `button(icon(...), 조각..., 함수)` | 글자 앞에 [아이콘](#icon)을 보여 줌 |
| `button(icon(...), 함수)` | 아이콘만 보여 줌 |

아이콘과 글자 사이 간격은 버튼의 `gap`이고, 기본 6 px입니다.

| 키 | 동작 |
|---|---|
| Space, Enter | 누름 |

CSS 종류: `button`. 상태: `:hover` `:active` `:focus` `:disabled`.

### checkbox

```cpp
bool agree = false;
ui.add(checkbox("I agree", agree));
```

| 함수 모양 | 결과 |
|---|---|
| `checkbox(글자, bool&)` | 변수를 보여 주고 바꿈 |

| 키 | 동작 |
|---|---|
| Space | 바꿈 |

| CSS 부분 | 대상 |
|---|---|
| `checkbox::box` | 네모 상자 |
| `checkbox::mark` | 체크 표시. `mark-shape`로 그림 |
| `checkbox::label` | 글자 |

변수가 `true`인 동안 `:checked`가 켜집니다.

### radio

```cpp
int size = 1;
ui.add(column(radio("Small", size, 0),
              radio("Medium", size, 1),
              radio("Large", size, 2, [&] { size = 2; })));
```

| 함수 모양 | 결과 |
|---|---|
| `radio(글자, int&, 번호)` | 변수가 번호와 같으면 선택됨. 누르면 변수를 번호로 바꿈 |
| `radio(글자, int&, 번호, 함수)` | 눌러서 변수가 바뀌면 함수도 실행 |

같은 변수를 쓰는 라디오가 한 묶음입니다. 라디오마다 Tab으로 따로 갑니다. 방향키로 묶음 안을 이동하지 않습니다.

| 키 | 동작 |
|---|---|
| Space | 선택 |

| CSS 부분 | 대상 |
|---|---|
| `radio::box` | 원 |
| `radio::dot` | 가운데 점 |
| `radio::label` | 글자 |

### toggle

```cpp
bool wifi = true;
ui.add(toggle("Wi-Fi", wifi, [&] { ui.toast(wifi ? "On" : "Off"); }));
```

| 함수 모양 | 결과 |
|---|---|
| `toggle(글자, bool&)` | 변수를 보여 주고 바꾸는 스위치 |
| `toggle(글자, bool&, 함수)` | 누른 뒤 함수도 실행 |
| `toggle(...).icon(...)`, `toggle(icon(...), 글자, bool&[, 함수])` | 스위치와 글자 사이에 [아이콘](#icon)을 보여 줌 |

| 키 | 동작 |
|---|---|
| Space | 바꿈 |

| CSS 부분 | 대상 |
|---|---|
| `toggle::track` | 바탕 막대 |
| `toggle::thumb` | 원. 꺼지면 왼쪽, 켜지면 오른쪽 |
| `toggle::label` | 글자 |

손잡이는 애니메이션 없이 움직입니다.

## 글자 입력

### input

```cpp
std::string name;
ui.add(input("Name", name, [&] { ui.toast("Hello, ", name); }));
```

| 함수 모양 | 결과 |
|---|---|
| `input(안내, std::string&)` | 한 줄 입력칸. 글자가 비어 있으면 안내 글자를 보여 줌 |
| `input(안내, std::string&, 함수)` | Enter를 누르면 함수도 실행 |

한글을 조합하는 중에 Enter를 누르면 그 글자를 먼저 넣은 뒤 함수를 한 번 실행합니다.

| 키 | 동작 |
|---|---|
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | 전체 선택, 복사, 잘라내기, 붙여넣기 |
| Ctrl+Z, Ctrl+Y 또는 Ctrl+Shift+Z | 되돌리기, 다시 하기 |
| Left, Right, Ctrl+Left, Ctrl+Right | 글자나 단어 단위로 이동 |
| Home, End | 처음이나 끝으로 이동 |
| 이동 키와 Shift | 선택 |

| CSS | 대상 |
|---|---|
| `input` | 상자 |
| `input:placeholder` | 안내 글자 |
| `input::caret` | 글자 커서. `width`와 `background` |
| `input::selection` | 선택한 글자. `background`와 `color` |

### textarea

```cpp
std::string memo;
ui.add(textarea("Memo", memo, 6, [&] { std::printf("%zu\n", memo.size()); }));
```

| 함수 모양 | 결과 |
|---|---|
| `textarea(안내, std::string&)` | 4줄이 보이는 여러 줄 입력칸 |
| `textarea(안내, std::string&, 줄 수)` | 보이는 줄 수 |
| `textarea(안내, std::string&, 줄 수, 함수)` | 글자가 바뀔 때마다 함수도 실행 |

긴 줄은 줄이 바뀝니다. 글자가 상자보다 길면 상자 안에서 스크롤됩니다.

| 키 | 동작 |
|---|---|
| Enter | 줄바꿈 |
| Up, Down | 줄 단위로 이동 |
| PageUp, PageDown | 보이는 높이만큼 이동 |
| Home, End | 줄의 처음이나 끝으로 이동 |
| Tab | 다음 위젯으로 포커스를 옮김. 탭 문자를 넣지 않음 |

나머지 키는 `input`과 같습니다. CSS: `textarea`, `textarea:placeholder`, `textarea::caret`, `textarea::selection`, `textarea > scrollbar`.

## 숫자

### spin

```cpp
int count = 5;
float scale = 1.5f;
ui.add(column(spin(count, 0, 10, [&] { std::printf("%d\n", count); }),
              spin(scale, 0.5, 2.0, 0.1)));
```

| 함수 모양 | 결과 |
|---|---|
| `spin(숫자&, 최소, 최대)` | 위아래 버튼이 있는 숫자 칸. 간격 1 |
| `spin(숫자&, 최소, 최대, 간격)` | 버튼과 방향키의 간격 |
| `spin(숫자&, 최소, 최대, 함수)` | 사용자가 값을 바꾸면 함수를 실행 |
| `spin(숫자&, 최소, 최대, 간격, 함수)` | 둘 다 |

| 항목 | 규칙 |
|---|---|
| 값의 종류 | 모든 정수와 실수 종류 |
| `최소`, `최대` | 숫자 또는 변수. 변수는 연결된 상태를 유지. `최소`가 `최대`보다 크면 서로 바꿈 |
| 입력 | 숫자, `.`, `,`, `-`, `+`. 쉼표는 소수점으로 읽음 |
| 입력한 글자 적용 | Enter, 칸에서 나감, 버튼 누름. 잘못된 글자는 지금 값으로 돌아감 |
| 범위 | 값은 범위 안으로 맞춤. 정수 변수는 반올림 |
| 버튼 | 최대에서는 위 버튼, 최소에서는 아래 버튼이 비활성 |

| 키 | 동작 |
|---|---|
| Up, Down | 한 간격 |
| PageUp, PageDown | 열 간격 |
| Enter | 입력한 글자를 적용하고 선택 |

| CSS 부분 | 대상 |
|---|---|
| `spin::up`, `spin::down` | 버튼. 화살표는 padding 안쪽에 `mark-shape`로 그림 |
| `spin::caret`, `spin::selection` | `input`과 같음 |

버튼을 누르고 있어도 값은 한 번만 바뀝니다.

### slider

```cpp
int position = 0;
float volume = 0.7f;
ui.add(column(slider(position, 0, 222),
              slider(volume, 0, 1, [&] { std::printf("%.2f\n", volume); })));
```

| 함수 모양 | 결과 |
|---|---|
| `slider(숫자&, 최소, 최대)` | 끌어서 변수를 바꿈 |
| `slider(숫자&, 최소, 최대, 함수)` | 바뀔 때마다 함수도 실행 |

| 키 | 동작 |
|---|---|
| Left, Down | 범위의 5%만큼 줄임 |
| Right, Up | 범위의 5%만큼 늘림 |
| Home, End | 최소나 최대 |

| CSS 부분 | 대상 |
|---|---|
| `slider::track` | 막대 |
| `slider::fill` | 막대의 채워진 부분 |
| `slider::thumb` | 손잡이 |

### progress

```cpp
int done = 40;
ui.add(progress(done, 0, 100));
```

| 함수 모양 | 결과 |
|---|---|
| `progress(숫자&, 최소, 최대)` | 변수를 막대로 보여 줌 |

CSS 부분: `progress::track`, `progress::fill`.

## 목록

### combo

```cpp
int fruit = 0;
std::vector<std::string> fruits{"Apple", "Banana", "Grape"};
ui.add(combo(fruit, fruits, [&] {
    std::printf("%s\n", fruits[static_cast<std::size_t>(fruit)].c_str());
}));
```

| 함수 모양 | 결과 |
|---|---|
| `combo(int&, std::vector<std::string>&)` | 펼쳐지는 목록. 변수는 고른 항목의 번호 |
| `combo(int&, const std::vector<std::string>&)`, `combo(int&, {...})` | 목록이 한 번 복사됨 |
| `combo(int&, 목록, 함수)` | 사용자가 다른 항목을 고르면 함수를 실행 |

번호가 목록 밖이면 아무것도 고르지 않은 것으로 보입니다.

| 키 | 동작 |
|---|---|
| Space, Enter, Up, Down | 목록을 엶 |
| Up, Down | 열린 목록 안에서 이동 |
| Enter | 고름 |
| Esc | 닫음 |

| CSS | 대상 |
|---|---|
| `combo` | 닫힌 상자 |
| `combo::arrow` | 오른쪽 화살표 |
| `combo::popup` | 열린 목록 |
| `option` | 목록의 항목. 고른 항목은 `:checked` |
| `option::mark` | 고른 항목의 체크 표시 |

### list

```cpp
int file = 0;
std::vector<std::string> files{"main.cpp", "ui.cpp", "style.css"};
ui.add(list(file, files, 8,
            [&] { std::printf("%d\n", file); },
            [&] { std::printf("open\n"); }));
```

| 함수 모양 | 결과 |
|---|---|
| `list(int&, 항목)` | 6줄이 보이는 목록. 변수는 선택한 줄의 번호 |
| `list(int&, 항목, 줄 수)` | 보이는 줄 수. CSS `height`가 우선 |
| `list(int&, 항목, 줄 수, 바뀔 때)` | 사용자가 다른 줄을 고르면 실행 |
| `list(int&, 항목, 줄 수, 바뀔 때, 열 때)` | 더블클릭이나 Enter에 실행 |

`항목`은 연결된 상태를 유지하려면 `std::vector<std::string>&`, 복사하려면 `const&`나 `{...}`로 넘깁니다. 한 줄만 고를 수 있습니다. 코드에서 변수를 바꾸면 그 줄을 고르고 그 줄까지 스크롤합니다. 번호가 목록 밖이면 아무것도 고르지 않습니다.

| 키 | 동작 |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | 선택을 옮김 |
| 글자나 숫자 | 그 글자로 시작하는 다음 줄. `a`–`z`와 `0`–`9`만 됨 |
| Enter | `열 때` |

CSS: `list`, `listitem` (`:hover` `:checked` `:disabled`), `list > scrollbar`, `scrollbar::thumb`.

### table

```cpp
int row = 0;
std::vector<std::vector<std::string>> rows{
    {"main.cpp", "12"},
    {"ui.cpp", "430"},
    {"style.css", "8"},
};
ui.add(table(row, {"Name", "Size"}, rows, 6,
             [&] { std::printf("%d\n", row); },
             [&] { std::printf("open\n"); }));
```

| 함수 모양 | 결과 |
|---|---|
| `table(int&, 열, 줄)` | 8줄이 보이는 표 |
| `table(int&, 열, 줄, 보이는 줄)` | 보이는 줄 수 |
| `table(int&, 열, 줄, 보이는 줄, 바뀔 때)` | 사용자가 다른 줄을 고르면 실행 |
| `table(int&, 열, 줄, 보이는 줄, 바뀔 때, 열 때)` | 더블클릭이나 Enter에 실행 |

| 항목 | 규칙 |
|---|---|
| `열` | 머리글 제목의 `std::vector<std::string>` |
| `줄` | 연결된 상태를 유지하려면 `std::vector<std::vector<std::string>>&`, 복사하려면 `const&`나 `{...}`. 없는 칸은 비어 있음 |
| 선택 | 변수는 화면의 위치가 아니라 `줄` 안의 번호. 정렬해도 바뀌지 않음 |
| 정렬 | 머리글을 누르면 그 열로 정렬. 다시 누르면 반대로. 두 칸이 모두 숫자면 숫자로, 아니면 글자로 비교 |
| 열 너비 | 머리글과 처음 200줄 중 가장 넓은 것으로 시작. 머리글 사이의 선을 끌어서 바꿈. 마지막 열은 남은 자리를 채움. 최소 40 px |
| 머리글 | 줄이 스크롤되어도 위에 남음 |

| 키 | 동작 |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | 화면 순서대로 선택을 옮김 |
| 글자나 숫자 | 정렬한 열, 또는 첫 열이 그 글자로 시작하는 다음 줄 |
| Enter | `열 때` |

| CSS | 대상 |
|---|---|
| `table` | 상자 |
| `tablehead` | 머리글 띠 |
| `tablecolumn` | 머리글 칸. 그 열로 정렬된 동안 `:checked` |
| `tablecolumn::arrow` | 정렬 화살표. `mark-shape`를 정하지 않으면 오름차순은 위, 내림차순은 아래 |
| `tablecolumn::handle` | 열 너비를 바꾸는 머리글 사이의 선 |
| `tablerow` | 줄. `:hover` `:checked` `:disabled`. 칸은 `tablecolumn`의 가로 padding을 사용 |

표보다 넓은 열은 잘립니다. 가로 스크롤은 없습니다.

### tree

```cpp
int node = 0;
std::vector<TreeNode> folders{
    {"src", {{"main.cpp"}, {"ui.cpp"}}, true},
    {"README.md"},
};
ui.add(tree(node, folders, 8, [&] { std::printf("%d\n", node); }));
```

```cpp
struct TreeNode {
    std::string text;
    std::vector<TreeNode> children;
    bool open = false;
    int id = -1;
};
```

| 함수 모양 | 결과 |
|---|---|
| `tree(int&, 항목)` | 8줄이 보이는 트리 |
| `tree(int&, 항목, 줄 수)` | 보이는 줄 수 |
| `tree(int&, 항목, 줄 수, 바뀔 때)` | 사용자가 다른 항목을 고르면 실행 |
| `tree(int&, 항목, 줄 수, 바뀔 때, 열 때)` | 더블클릭이나 Enter에 실행 |

| 항목 | 규칙 |
|---|---|
| `항목` | 연결된 상태를 유지하려면 `std::vector<TreeNode>&`, 복사하려면 `const&`나 `{...}` |
| 선택 | 변수는 고른 항목의 `id`. `id`가 음수인 항목은 트리 전체에서의 순서 번호를 사용. 닫힌 폴더 안의 항목도 셈 |
| 열기 | 항목의 `open`을 바꿈. 고른 항목이 든 폴더를 닫으면 그 폴더를 고름 |
| 변경 | `항목`이 바뀌면 트리를 다시 읽음. 항목을 넣거나 뺄 때 선택을 유지하려면 `id`를 줌 |

| 키 | 동작 |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | 선택을 옮김 |
| Right | 폴더를 엶. 열려 있으면 첫 자식으로 이동 |
| Left | 폴더를 닫음. 닫혀 있으면 부모로 이동 |
| 글자나 숫자 | 그 글자로 시작하는 다음 항목 |
| Enter | `열 때`. `열 때`가 없으면 폴더를 열고 닫음 |

| CSS | 대상 |
|---|---|
| `tree` | 상자 |
| `treeitem` | 줄. `:hover` `:checked` `:disabled`, 열린 폴더는 `:expanded` |
| `treeitem::indent` | 한 단계의 너비 |
| `treeitem::arrow` | 폴더 화살표. `mark-shape`를 정하지 않으면 닫히면 오른쪽, 열리면 아래 |

## 담는 위젯

### column과 row

```cpp
ui.add(row(
    column(
        label("Left"),
        button("A", [] {})),
    column(
        label("Right"),
        button("B", [] {}))));
```

| 함수 모양 | 방향 |
|---|---|
| `column(위젯...)` | 위에서 아래 |
| `row(위젯...)` | 왼쪽에서 오른쪽 |
| `column(std::vector<NodePtr>)`, `row(std::vector<NodePtr>)` | 같음. 반복문에서 만든 위젯을 넣음. vector는 `std::move`로 넘김 |

```cpp
std::vector<std::string> files = {"main.cpp", "ui.cpp", "style.css"};
std::vector<NodePtr> lines;
for (const std::string& name : files) lines.push_back(label(name));
ui.add(column(std::move(lines)));
```

크기, 간격, 정렬은 [CSS](style.ko.md#배치-속성)로 정합니다.

### scroll

```cpp
std::string text = "Long text";
ui.add(scroll(120, label(text)));
```

| 함수 모양 | 결과 |
|---|---|
| `scroll(높이, 위젯)` | 높이가 정해져 있고 세로로 스크롤되는 영역 |

CSS: `scroll`, `scroll > scrollbar`, `scrollbar::thumb`.

### hsplit과 vsplit

```cpp
float side = 0.3f;
std::string memo;
ui.add(hsplit(label("Files"),
              vsplit(textarea("Memo", memo), label("Output")),
              side));
```

```cpp
float side = 0.25f;
float bottom = 0.7f;
bool panel_closed = false;
std::string code;
NodePtr editor_area = vsplit(textarea("Code", code), label("Output"), bottom)
                          .minSize(120, 80)
                          .collapsible(Pane::Second, panel_closed);
ui.add(column(button("Panel", [&] { panel_closed = !panel_closed; }),
              hsplit(label("Files"), std::move(editor_area), side).minSize(160, 240)));
```

| 함수 모양 | 결과 |
|---|---|
| `hsplit(첫째, 둘째)` | 나란히 놓인 두 칸. 반씩 |
| `hsplit(첫째, 둘째, float&)` | 변수는 첫째 칸의 비율. 0부터 1 |
| `vsplit(첫째, 둘째)`, `vsplit(첫째, 둘째, float&)` | 위아래로 놓인 두 칸 |
| `.minSize(첫째, 둘째)` | 각 칸의 가장 작은 크기(px). `hsplit`은 너비, `vsplit`은 높이 |
| `.collapsible(Pane)` | 선을 두 번 누르면 접히는 칸: `Pane::First`(기본), `Pane::Second`, `Pane::None` |
| `.collapsible(Pane, bool&)` | 같은 동작에 더해 칸이 접혀 있는 동안 변수가 `true`. 코드에서 바꾸면 접히거나 펴짐 |

| 항목 | 규칙 |
|---|---|
| 크기 바꾸기 | 칸 사이의 선을 끎. 잡는 영역은 7 px |
| 최소 | `.minSize()`가 있으면 그 값, 없으면 각 칸의 `min-width`(`hsplit`)나 `min-height`(`vsplit`), 그것도 없으면 24 px |
| 자리가 모자랄 때 | 첫째 칸이 최소 크기를 지키고 둘째 칸이 자기 최소보다 작아짐. 자리가 첫째 최소보다도 작으면 첫째 칸이 전부 가짐 |
| 접기 | 선을 두 번 누르거나, 포커스가 있을 때 Enter를 누르거나, 변수를 바꿈. 접힌 칸은 숨고 다른 칸이 자리를 다 가짐. 선은 남아 있어서 다시 두 번 누를 수 있음 |
| 펴기 | 다시 두 번 누르기, Enter, 변수를 `false`로, 또는 선을 끌기. 접기 전 비율로 돌아감. 접어도 `float&`는 바뀌지 않음 |
| 겹치기 | 분할 칸 안에 다른 분할을 넣을 수 있음 |
| 크기 | `column` 안에서 너비를 다 차지함. 남은 높이도 차지하려면 CSS로 `flex: 1`을, 크기를 고정하려면 `width`와 `height`를 줌 |
| 다른 위젯 | 분할이 아닌 위젯에서 `.minSize()`와 `.collapsible()`은 아무것도 안 함 |

| 키, 포커스가 있을 때 | 동작 |
|---|---|
| Left, Right(`hsplit`), Up, Down(`vsplit`) | 선을 10 px, Shift와 함께 50 px 옮김 |
| Home, End | 선을 처음이나 끝으로 옮김 |
| Enter | `.collapsible()`로 고른 칸을 접거나 폄 |

CSS 종류: `hsplit`, `vsplit`, 둘 다는 `splitter`. 부분: `::handle`, `:hover`와 `:active`. `width`(`hsplit`)나 `height`(`vsplit`)가 두께입니다. 칸이 접힌 분할은 `:collapsed` 상태가 되어 `vsplit:collapsed::handle`로 선을 꾸밀 수 있습니다.

### collapse

```cpp
bool open = true;
bool autosave = false;
int count = 3;
ui.add(column(collapse("General", checkbox("Auto save", autosave), open),
              collapse("Advanced (", count, ")", label("Hidden"))));
```

| 함수 모양 | 결과 |
|---|---|
| `collapse(조각..., 위젯)` | 제목을 눌러 여닫는 구역. 닫힌 채로 시작 |
| `collapse(...).icon(...)`, `collapse(icon(...), 조각..., 위젯)` | 화살표와 제목 사이에 [아이콘](#icon)을 보여 줌 |
| `collapse(조각..., 위젯, bool&)` | 열려 있는 동안 변수가 `true` |

제목은 [글자 조각](#글자-조각)으로 만듭니다. 닫힌 내용은 자리를 차지하지 않고 Tab도 건너뜁니다.

| 키 | 동작 |
|---|---|
| Space, Enter | 열거나 닫음 |
| Right, Left | 엶, 닫음 |

| CSS | 대상 |
|---|---|
| `collapse` | 구역 전체. 열려 있는 동안 `:checked`와 `:expanded` |
| `collapse::header` | 제목 줄. `:focus`의 외곽선을 여기에 그림 |
| `collapse::arrow` | `mark-shape`로 그리는 화살표 |
| `collapse::body` | 내용을 둘러싼 영역 |

### tabs

```cpp
int page = 0;
std::string name;
ui.add(tabs(page,
            tab("General", input("Name", name)),
            tab("About", label("gui")),
            [&] { std::printf("%d\n", page); }));
```

| 함수 모양 | 결과 |
|---|---|
| `tab(조각..., 위젯)` | 한 페이지. 제목은 [글자 조각](#글자-조각)으로 만듦 |
| `tab(...).icon(...)`, `tab(icon(...), 조각..., 위젯)` | 제목 앞에 [아이콘](#icon)을 보여 줌 |
| `tabs(int&, tab(...)...)` | 변수는 보이는 페이지의 번호 |
| `tabs(int&, tab(...)..., 함수)` | 사용자가 페이지를 바꾸면 실행 |

| 항목 | 규칙 |
|---|---|
| 숨은 페이지 | 상태를 유지하고, 그리지 않고, Tab이 건너뜀 |
| 높이 | 가장 높은 페이지의 높이 |
| 번호가 페이지 밖 | 첫 페이지를 보여 줌 |
| 비활성 탭 | `tab(...).enabled(flag)` 또는 `enabled(flag, tab(...))` |

| 키 | 동작 |
|---|---|
| 탭에서 Space, Enter | 그 탭을 고름 |
| 탭에서 Left, Right | 이전이나 다음 탭 |
| Ctrl+Tab, Ctrl+Shift+Tab | 어디서든 다음이나 이전 탭 |
| Tab | 고른 탭에만 간 뒤 그 페이지로 감 |

CSS: `tabs`, `tabbar`, `tabbutton` (`:hover` `:checked` `:focus` `:disabled`), `tabpage`.

## 위에 뜨는 위젯

### dialog

```cpp
bool ask = false;
int removed = 0;
ui.add(column(button("Delete", [&] { ask = true; }),
              dialog(ask, "Delete file",
                     column(label("Delete it?"),
                            row(button("Cancel", [&] { ask = false; }),
                                button("Delete", [&] { ++removed; ask = false; }))),
                     [&] { std::printf("closed\n"); })));
```

| 함수 모양 | 결과 |
|---|---|
| `dialog(bool&, 조각..., 위젯)` | 변수가 `true`인 동안 창 가운데에 뜨는 모달 창 |
| `dialog(bool&, 조각..., 위젯, 함수)` | 대화상자가 닫힐 때마다 함수를 실행 |

| 항목 | 규칙 |
|---|---|
| 열고 닫기 | 변수를 바꿈. Esc와 닫기 버튼은 변수를 `false`로 바꿈. 바깥을 눌러도 아무 일도 없음 |
| 뒤쪽 | 대화상자 뒤의 클릭, 휠, 키를 막음. 열린 메뉴와 콤보 목록은 닫힘 |
| 포커스 | 안의 첫 위젯으로 옮겨짐. Tab은 안에서만 움직임. 닫히면 원래 포커스가 있던 위젯으로 돌아감 |
| 여러 개 | 대화상자 안에서 연 대화상자는 위에 그려짐. 가장 위의 것만 입력을 받음 |
| 코드 위치 | 어디든 됨. 선언한 자리에서 공간을 차지하지 않음 |
| 크기 | 내용에 맞춤, 또는 CSS `width`와 `height`. 창 크기가 바뀌어도 가운데에 있음 |

| CSS | 대상 |
|---|---|
| `dialog` | 상자 |
| `dialog::backdrop` | 상자 뒤의 어두운 막. 타이틀바 아래 전체를 덮음 |
| `dialog::title` | 제목 글자 |
| `dialog::close` | 닫기 버튼. `mark-shape`, `:hover`, `:active`, `:focus`. `display: none`이면 숨김 |
| `dialog::body` | 내용을 둘러싼 영역 |

### tooltip

```cpp
int count = 3;
ui.add(row(button("Save", [] {}).tooltip("Save (Ctrl+S)"),
           button("Clean", [&] { --count; }).tooltip("Files: ", count)));
```

| 함수 모양 | 결과 |
|---|---|
| `위젯.tooltip(조각...)`, `tooltip(조각..., 위젯)` | 위젯 아래의 상자에 글자를 보여 줌 |

| 항목 | 규칙 |
|---|---|
| 나타남 | 마우스를 올리거나 키보드 포커스가 온 뒤 `show-delay`(500 ms)가 지나면 |
| 사라짐 | 마우스가 나가거나, 클릭, 키, 휠이 있으면 |
| 옮겨 가기 | 툴팁이 보이는 동안 툴팁이 있는 다른 위젯으로 가면 새 툴팁이 바로 뜸 |
| 위치 | 위젯 아래 가운데, 4 px 떨어짐. 아래에 자리가 없으면 위. 창 안에 들어오게 맞춤 |
| 글자 | `\n`으로 줄을 바꿈. `max-width`보다 긴 줄은 줄이 바뀜 |
| 비활성 위젯 | 툴팁은 그대로 뜸 |
| 뜨지 않음 | 메뉴나 콤보 목록이 열려 있는 동안 |

툴팁 자체는 공간을 차지하지 않고 CSS 선택자에 나타나지 않으므로, 감싼 버튼에도 `row > button`이 그대로 적용됩니다.

| CSS | 대상 |
|---|---|
| `tooltip` | 상자. `show-delay`로 지연 시간을 정함 |
| `.name tooltip` | 위젯 이름이 `name`인 툴팁 상자 |

### contextmenu

```cpp
std::string last;
bool never = false;
ui.add(contextmenu(button("Right-click here", [] {}),
                   item("Copy", "Ctrl+C", [&] { last = "copy"; }),
                   separator(),
                   menu("More", item("Rename", [&] { last = "rename"; })),
                   item("Unavailable", [] {}).enabled(never)));
```

| 함수 모양 | 결과 |
|---|---|
| `contextmenu(위젯, 항목...)` | 위젯을 오른쪽 클릭하면 메뉴를 엶 |

항목은 [메뉴](#메뉴바)와 같습니다: `item`, `check`, `items`, `separator`, 하위 메뉴는 `menu`.

| 항목 | 규칙 |
|---|---|
| 열기 | 위젯 위에서 오른쪽 버튼을 뗄 때. 메뉴는 마우스 위치에 열림 |
| 키보드 | 위젯에 포커스가 있을 때 Shift+F10이나 메뉴 키. 메뉴는 위젯 아래에 열림 |
| 위치 | 창 안에 들어오게 맞춤. 아래에 자리가 없으면 위로 열림 |
| 닫기 | 항목을 고르거나, Esc, 바깥 클릭. 바깥 클릭은 아래 위젯에 전달되지 않음 |
| 단축키 | 메뉴에 보이지만, 메뉴가 닫혀 있을 때는 항목을 실행하지 않음 |

CSS: 감싸개는 `contextmenu`, 그리고 `menu::popup`, `item`, `item::shortcut`, `item::arrow`, `separator`. 감싸개는 위젯의 선택자에서 빠지므로 `.box > button`이 그대로 적용됩니다. 감싸개의 이름은 메뉴에 적용됩니다: `.name menu::popup`.

## 감싸는 함수

### enabled

```cpp
bool agree = false;
ui.add(column(checkbox("Agree", agree), button("Send", [] {}).enabled(agree)));
```

| 함수 모양 | 결과 |
|---|---|
| `위젯.enabled(bool&)`, `enabled(bool&, 위젯)` | 변수가 `false`인 동안 위젯과 그 안의 모든 위젯을 비활성으로 만듦 |

비활성 위젯은 `:disabled`가 되고, 입력을 받지 않고, Tab이 건너뜁니다.

### style

```cpp
ui.add(column(label("Title"), button("OK", [] {})).style("card #main"));
```

| 함수 모양 | 결과 |
|---|---|
| `위젯.style(이름)`, `style(이름, 위젯)` | 띄어쓰기로 나눈 이름을 위젯에 줌. `#name`은 `#name`으로, 다른 이름은 `.name`으로 선택 |

## 그 밖의 위젯

### icon

```cpp
ui.add(row(icon("save"),
           icon("warning").style("big"),
           icon("assets/logo.svg"),
           icon("assets/logo.png")));
```

| 함수 모양 | 결과 |
|---|---|
| `icon(이름)` | 기본 아이콘 |
| `icon(경로)` | SVG, PNG, JPEG 파일. `.`, `/`, `\`가 들어 있으면 경로 |

아이콘은 따로 쓰거나, `button`, `item`, `tab`, `toggle`, `collapse`의 맨 앞에 넣을 수 있습니다.

| 묶음 | 기본 이름 |
|---|---|
| 파일 | `file` `file-new` `folder` `folder-open` `save` `download` `upload` |
| 편집 | `copy` `cut` `paste` `undo` `redo` `edit` `trash` |
| 동작 | `plus` `minus` `close` `check` `search` `refresh` `settings` `filter` `sort` |
| 방향 | `arrow-up` `arrow-down` `arrow-left` `arrow-right` `chevron-up` `chevron-down` `chevron-left` `chevron-right` |
| 상태 | `info` `warning` `error` `success` `help` |
| 기타 | `menu` `more` `home` `user` `lock` `unlock` `eye` `eye-off` |

| 항목 | 규칙 |
|---|---|
| 기본 파일 | 이 저장소의 `assets/icons/*.svg`: 24×24 격자, 1.5 두께 선, 둥근 끝. 빌드할 때 라이브러리 안에 넣으므로 프로그램 옆에 아이콘 파일이 필요 없음 |
| 크기 | CSS `icon-size`. 기본은 글자 크기. 아이콘은 정사각형 |
| 색 | SVG 아이콘은 글자 색(`color`)으로 칠함. SVG 파일에 적힌 색은 쓰지 않음. PNG와 JPEG는 원래 색 그대로 |
| 상태 색 | 기본 스타일의 색: `info` `#3b6cf6`, `warning` `#d97706`, `error` `#e5484d`, `success` `#16a34a`, `help` `#6b7280` |
| 담은 위젯의 색 | 아이콘을 담은 위젯에 직접 쓴 CSS로 `color`를 주면, 아이콘 색을 직접 정한 규칙이 없는 한 상태 색 대신 그 색을 씀 |
| 선 두께 | CSS `stroke-width`는 모든 도형의 선 두께를 그려지는 크기 기준 px로 바꿈. 없으면 파일의 두께를 아이콘 크기에 맞춰 늘림 |
| SVG 지원 범위 | path, line, rect, circle, ellipse, polygon, polyline과 선·채우기. SVG 안의 글자와 그림은 그리지 않음. 그라데이션은 글자 색의 도형으로 그림 |
| 오류 | 없는 이름이나 읽을 수 없는 파일은 아이콘 크기의 빈 자리로 남음. `ui.iconError()`가 한 줄에 하나씩 알려 줌 |
| 그리기 | 크기와 색마다 한 번만 그리고 다시 씀 |
| 상대 경로 | 이미지처럼 현재 폴더, 그다음 프로그램의 폴더에서 찾음 |

| CSS | 대상 |
|---|---|
| `icon` | 모든 아이콘. 담은 위젯이 비활성이면 `:disabled` |
| `icon.save` | 이름으로 고른 기본 아이콘 |
| `button icon`, `.danger icon` | 다른 위젯 안의 아이콘 |

### image

```cpp
std::string path = "assets/logo.png";
ui.add(column(image("assets/logo.png"), image(path)));
```

| 함수 모양 | 결과 |
|---|---|
| `image(경로)` | PNG나 JPEG 파일을 보여 줌 |
| `image(std::string&)` | 변수가 바뀌면 파일을 다시 읽음 |

읽을 수 없는 파일은 아무것도 보여 주지 않습니다. CSS로 `width`, `height`, `object-fit`을 정합니다.

## 창의 부분

### 타이틀바

```cpp
std::string search;
ui.setTitleBar(titleBar(label("My app"), input("Search", search)));
```

| 코드 | 타이틀바 |
|---|---|
| `setTitleBar` 없음 | 시스템의 타이틀바 |
| `setTitleBar(titleBar())` | 창 제목이 들어간 라이브러리 타이틀바 |
| `setTitleBar(titleBar(위젯...))` | 직접 넣은 위젯이 있는 타이틀바 |
| `setTitleBar(nullptr)` | 시스템의 타이틀바로 돌아감 |

최소화, 최대화, 닫기 버튼은 오른쪽에 붙습니다. `resizable`이 아니면 최대화 버튼이 없습니다. 빈 곳이나 `label`을 끌면 창이 움직입니다. 가장자리를 끌면 크기가 바뀝니다.

CSS: `titlebar`, `titlebutton`, `titlebar::minimize`, `titlebar::maximize`, `titlebar::close`. 모서리와 그림자는 [사용 방법](usage.ko.md#타이틀바)을 보세요.

### 메뉴바

```cpp
bool dark = false;
std::vector<std::string> recent{"a.txt", "b.txt"};
std::string opened;

ui.setMenuBar(menuBar(
    menu("File",
         item("New", "Ctrl+N", [&] { opened.clear(); }),
         menu("Recent",
              items(recent, [&](const std::string& path) { opened = path; })),
         separator(),
         item("Quit", [&] { ui.close(); })),
    menu("View", check("Dark", "Ctrl+D", dark))));
```

| 함수 | 결과 |
|---|---|
| `menuBar(메뉴...)` | `setMenuBar`에 넘기는 메뉴바 |
| `menu(제목, 항목...)` | 메뉴. 메뉴 안에 넣으면 하위 메뉴 |
| `item(글자, 함수)` | 함수를 실행하는 항목 |
| `item(글자, 단축키, 함수)` | 단축키가 있는 항목 |
| `item(...).icon(...)`, `item(icon(...), 글자[, 단축키], 함수)` | 글자 앞에 [아이콘](#icon)이 있는 항목. 메뉴의 일부 항목에 아이콘이 있으면 모든 항목의 글자가 같은 위치에 맞춰짐 |
| `check(글자, bool&)`, `check(글자, 단축키, bool&)` | 변수를 바꾸는 항목 |
| `items(std::vector<std::string>&, 함수)` | 문자열마다 항목 하나. 함수는 그 문자열을 받음 |
| `separator()` | 구분선 |

단축키는 `Ctrl`, `Shift`, `Alt`와 키를 `+`로 이은 것입니다. macOS에서는 Command 키가 `Ctrl`로 동작합니다. 대화상자가 열려 있는 동안에는 단축키가 실행되지 않습니다.

CSS: `menubar`, `menu`, `menu::popup`, `item` (`:hover` `:checked` `:disabled`), `item::shortcut`, `item::arrow`, `item::mark`, `separator`.

### 상태 줄

```cpp
int line = 1;
ui.setStatusBar(statusbar("Line ", line, label("UTF-8"), button("Bell", [] {})));
```

| 함수 모양 | 결과 |
|---|---|
| `statusbar(조각과 위젯...)` | 창 아래에 고정된 줄. 이어진 글자 조각은 `label` 하나가 됨 |
| `ui.setStatusBar(bar)` | 상태 줄을 정함. `statusbar`가 아닌 위젯은 `statusbar`로 감쌈 |
| `ui.setStatusBar(nullptr)` | 상태 줄을 없앰 |

창 내용은 남은 높이를 차지합니다. 안의 위젯은 입력을 받고, 창 내용 다음에 Tab 포커스를 받습니다. 상태 줄 안 위젯의 함수에서 `setStatusBar`를 호출하지 않습니다.

CSS 종류: `statusbar`.

## Ui 함수

| 함수 | 효과 |
|---|---|
| `add(위젯)` | 창에 위젯을 추가 |
| `setTitleBar(bar)`, `setMenuBar(bar)`, `setStatusBar(bar)` | [창의 부분](#창의-부분)을 보세요 |
| `setFont(font, size)`, `setBoldFont(font)` | [사용 방법](usage.ko.md#폰트와-이미지)을 보세요 |
| `setStyle(css)`, `loadStyle(path)`, `watchStyle(path)`, `styleError()` | [사용 방법](usage.ko.md#스타일)을 보세요 |
| `every(밀리초, 함수)` | `run()` 동안 정한 간격마다 함수를 실행 |
| `toast(조각...)`, `toast(조각..., 시간)` | [알림](#알림)을 보세요 |
| `openFile`, `openFiles`, `saveFile`, `openFolder` | [파일 창](#파일-창)을 보세요 |
| `iconError()` | 찾거나 읽지 못한 아이콘을 한 줄에 하나씩 반환 |
| `run()` | 창이 닫힐 때까지 실행 |
| `close()` | `run()`을 끝냄 |

`handle`, `paint`, `needsRedraw`, `drawList`, `cursor`, `setClock`은 테스트가 `run()` 없이 `Ui`를 움직일 때 사용합니다. `drawList`와 `cursor`는 `cx::gui::detail`의 타입을 돌려주며, 버전마다 바뀔 수 있습니다.

### 알림

```cpp
using namespace std::chrono_literals;
int count = 3;
ui.add(button("Save", [&] {
    ui.toast("Saved");
    ui.toast("Cleaned ", count, " files", 6s);
}));
```

| 함수 모양 | 결과 |
|---|---|
| `ui.toast(조각...)` | 오른쪽 아래에 메시지를 3초 동안 보여 줌 |
| `ui.toast(조각..., 시간)` | 마지막 인자인 `std::chrono::duration`으로 시간을 정함 |
| `ui.showToast(글자, 밀리초)` | 같음. 문자열과 숫자로 받음 |

| 항목 | 규칙 |
|---|---|
| 글자 | 알림을 만들 때 한 번 읽음 |
| 쌓임 | 새 알림이 아래에 나타남. 최대 5개까지 보이고, 오래된 것은 사라짐 |
| 마우스 올림 | 마우스를 올린 알림은 남아 있음. 마우스가 나가고 1초 뒤에 닫힘 |
| 클릭 | 알림을 닫음. 클릭은 아래 위젯에 전달되지 않음 |
| 위치 | 상태 줄 위, `toasts`의 `padding` 안쪽 |

CSS: `toasts`(`padding`, `gap`)와 `toast`(`:hover`, `max-width`를 넘는 글자는 줄이 바뀜).

### 파일 창

```cpp
std::string chosen;
ui.add(column(
    button("Open", [&] {
        ui.openFile({{"Images", "png;jpg"}, {"All files", "*"}},
                    [&](const std::string& path) { chosen = path; });
    }),
    button("Open several", [&] {
        ui.openFiles([&](const std::vector<std::string>& paths) {
            chosen = std::to_string(paths.size());
        });
    }),
    button("Save", [&] {
        ui.saveFile({{"Text", "txt"}}, "memo.txt",
                    [&](const std::string& path) { chosen = path; });
    }),
    button("Folder", [&] {
        ui.openFolder([&](const std::string& path) { chosen = path; });
    }),
    label("Chosen: ", chosen)));
```

| 함수 | 결과 |
|---|---|
| `openFile(함수)`, `openFile(필터, 함수)` | 파일 하나. 함수는 경로를 받음 |
| `openFiles(함수)`, `openFiles(필터, 함수)` | 여러 파일. 함수는 경로 목록을 받음 |
| `saveFile(함수)`, `saveFile(이름, 함수)`, `saveFile(필터, 이름, 함수)` | 저장할 곳. `이름`은 처음에 넣어 둘 파일 이름 |
| `openFolder(함수)` | 폴더 하나 |

```cpp
struct FileFilter {
    std::string name;
    std::string pattern;
};
```

| 항목 | 규칙 |
|---|---|
| 패턴 | `;`나 `,`로 나눈 확장자. `png;jpg`, `*.png`, `*`를 받음 |
| 결과 | 경로는 UTF-8. 취소하거나 창을 열 수 없으면 빈 문자열이나 빈 목록 |
| 시점 | 함수는 바로 반환. 창이 계속 동작하는 동안 파일 창이 열려 있음 |
| 스레드 | 결과 함수는 `run()` 중 이벤트를 처리할 때 메인 스레드에서 실행 |
| 수명 | 결과 함수에서 쓰는 변수는 그 함수가 실행될 때까지 살아 있어야 함 |

| 플랫폼 | 파일 창 |
|---|---|
| Windows | 시스템의 파일 창 |
| Linux | XDG desktop portal 또는 `zenity`. 둘 다 없으면 결과가 비어 있음 |
| macOS | 시스템의 파일 창. 확인하지 않음 |
