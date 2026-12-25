# 변경 사항

[English](CHANGES.md) | 한국어

아직 번호가 붙은 릴리스는 없습니다. 변경 사항은 릴리스별로 묶어 최근 릴리스부터 적고, 묶음 안에서는 추가된 순서대로 적습니다.

## 아직 릴리스되지 않음

### 추가

| 항목 | 내용 |
|---|---|
| `button` 글자 조각과 `pick` | 버튼 글자에 변수를 보여 줄 수 있음. `pick(flag, yes, no)`는 두 글자 중 하나를 고름 |
| `combo` | `int`에 연결된 펼침 목록 |
| 키보드 포커스 | Tab과 Shift+Tab으로 위젯 사이를 이동. CSS `outline`과 `outline-*` 속성 |
| `textarea` | 여러 줄 글자 입력. `input`과 `textarea`의 `:placeholder` 상태 |
| `radio` | `int` 하나를 함께 쓰는 라디오 버튼 |
| 위젯 부분 | `checkbox::box`, `slider::thumb`, `menu::popup` 같은 선택자. `all: unset`, `currentcolor`, `accentcolor`, `mark-shape`, `stroke-width` |
| 밝은 기본 스타일 | 모든 위젯의 기본 모양을 CSS로 작성. 직접 쓴 CSS가 덮어씀 |
| `tabs` | 탭 버튼 줄이 있는 페이지 |
| `list` | 한 줄을 고르는 스크롤 목록 |
| `dialog` | 뒤를 막는 모달 대화상자 |
| `tooltip` | 위젯에 마우스를 올려 두면 뜨는 글자. CSS `show-delay` |
| `contextmenu` | 오른쪽 클릭, Shift+F10, 메뉴 키로 여는 메뉴. `Key::Menu` |
| `spin` | 간격 버튼이 있는 숫자 입력 |
| `toggle` | `bool`에 연결된 켜고 끄는 스위치 |
| `collapse` | 열고 닫는 구역. `:expanded` 상태 |
| `hsplit`, `vsplit` | 끌 수 있는 선으로 나눈 두 칸 |
| `statusbar` | 창 아래에 고정된 줄 |
| `toast` | 구석에 쌓이고 스스로 닫히는 알림 |
| `table` | 정렬과 열 너비 조절이 되는 줄과 열 |
| `tree` | 펼치고 접는 줄. `TreeNode` |
| 파일 창 | `openFile`, `openFiles`, `saveFile`, `openFolder`, `FileFilter` |
| vector로 `column`·`row` | 반복문에서 만든 위젯을 `column(std::vector<NodePtr>)`, `row(std::vector<NodePtr>)`로 넣음 |
| 분할 칸 | `.minSize(첫째, 둘째)`로 칸의 최소 크기. 선을 두 번 누르거나 Enter로 칸 접기, 접을 칸은 `.collapsible(Pane, bool&)`로 고름. `:collapsed` 상태 |
| CSS `@import` | CSS 파일이 다른 CSS 파일을 읽음. 경로는 import를 쓴 파일 기준. `watchStyle`이 읽어 온 파일도 전부 지켜봄. 없는 파일과 순환은 `styleError()`에 알림 |
| 이어 붙이기 | 모든 위젯 함수 뒤에 `.icon()`, `.style()`, `.enabled()`, `.tooltip()`. 예: `button("Save", fn).icon("save").style("primary")`. 감싸는 방식도 계속 됨 |
| 아이콘 | `icon(이름 또는 경로)`, 기본 SVG 아이콘 44개, `button`·`item`·`tab`·`toggle`·`collapse` 맨 앞의 아이콘, CSS 종류 `icon`, `icon-size`, 상태 색, `ui.iconError()`. `mark-shape`도 같은 SVG 선을 씀. `third_party/`에 nanosvg 추가 |

### 호환되지 않는 변경

| 변경 | 코드를 옮기는 방법 |
|---|---|
| `Node`, `Layout`, `Look`, `DrawList`, `Rect`, `TextStyle`, `Cursor` 같은 내부 타입도 `cx::gui::detail`로 옮김 | 위젯 함수, `Ui`, `Window`, `Renderer`, `Font`, `NodePtr` 같은 공개 타입만 쓰는 프로그램은 바꿀 것 없음. 내부 타입 이름을 쓴 코드는 앞에 `detail::`을 붙임 |
| `makeButton`, `makeColumn`, `addChild`, `labelPart` 같은 속 함수를 `cx::gui::detail`로 옮겨서 편집기 자동 완성에 안 보임 | `button`, `column` 같은 위젯 함수는 그대로. `makeColumn()`·`makeRow()`와 `addChild`로 만들던 코드는 `std::vector<NodePtr>`에 담아 `column(std::move(list))`나 `row(std::move(list))`로 씀 |
| 기본 모양이 밝아짐: 흰 창, 어두운 글자, 강조색 `#3b6cf6`. 전에는 어두웠음 | 어두운 모양은 [showcase/assets/dark.css](examples/showcase/assets/dark.css)처럼 `window`와 사용하는 위젯에 `background`와 `color`를 정함. 원하지 않는 기본 규칙은 `all: unset`으로 지울 수 있음 |
| `slider`가 더 이상 `background`를 막대로, `color`를 손잡이로 쓰지 않음 | `slider::track { background: ... }`와 `slider::thumb { background: ... }`로 씀. 채워진 부분은 `slider::fill` |
| `slider`의 `height`가 막대가 아니라 위젯 전체의 높이 | 막대 높이는 `slider::track { height: ... }`로 정함 |
| `checkbox`의 `background`, `border`, `border-radius`가 네모 상자가 아니라 줄 전체를 꾸밈 | `checkbox::box`에 쓰고, 체크된 상자는 `checkbox:checked::box`에 씀 |
| 버튼, 체크박스와 [키보드 포커스](docs/widgets.ko.md#키보드-포커스)의 다른 위젯이 Tab으로 포커스를 받고 외곽선을 그림 | 외곽선을 없애거나 바꾸려면 기본 포커스 규칙을 덮어씀. 예: `button:focus { outline: none; }`, `checkbox:focus::box { outline: none; }`. 위젯마다의 포커스 규칙은 [기본 스타일](docs/style.ko.md#기본-스타일)에 있음 |
