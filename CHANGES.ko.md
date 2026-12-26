# 변경 이력

[English](CHANGES.md) | 한국어

아직 번호가 붙은 릴리스가 없습니다. 변경 사항은 릴리스별로 최신순으로 정리하며, 같은 릴리스 안에서는 추가된 순서대로 기록합니다.

## 미출시

### 추가

| 항목 | 설명 |
|---|---|
| `button` 텍스트 인자와 `pick` | 버튼 텍스트에 바인딩된 변수를 사용할 수 있습니다. `pick(flag, yes, no)`는 두 텍스트 중 하나를 선택합니다. |
| `combo` | `int`에 바인딩되는 드롭다운 목록 |
| 키보드 포커스 | Tab과 Shift+Tab으로 위젯 사이에서 포커스를 이동합니다. CSS `outline`과 `outline-*` 속성을 지원합니다. |
| `textarea` | 여러 줄 텍스트 입력. `input`과 `textarea`에 `:placeholder` 의사 클래스를 지원합니다. |
| `radio` | 하나의 `int`를 공유하는 라디오 버튼 |
| 의사 요소 | `checkbox::box`, `slider::thumb`, `menu::popup` 등의 선택자. `all: unset`, `currentcolor`, `accentcolor`, `mark-shape`, `stroke-width`를 지원합니다. |
| 기본 밝은 스타일 | 모든 위젯에 CSS로 작성한 기본 스타일을 적용하며, 애플리케이션 CSS로 덮어씁니다 |
| `tabs` | 탭 버튼 행이 있는 페이지 |
| `list` | 한 행을 선택하는 스크롤 목록 |
| `dialog` | 배경 레이어가 있는 모달 대화 상자 |
| `tooltip` | 포인터가 위젯 위에 머무르면 표시하는 텍스트. CSS `show-delay`를 지원합니다. |
| `contextmenu` | 오른쪽 클릭, Shift+F10, 메뉴 키로 여는 메뉴. `Key::Menu`를 추가했습니다. |
| `spin` | 증감 버튼이 있는 숫자 입력 |
| `toggle` | `bool`에 바인딩되는 켜기/끄기 스위치 |
| `collapse` | 열고 닫을 수 있는 섹션. `:expanded` 의사 클래스를 지원합니다. |
| `hsplit`, `vsplit` | 끌어서 크기를 조절하는 분할선이 있는 두 패널 |
| `statusbar` | 창 아래쪽에 고정된 표시줄 |
| 토스트 알림 | `ui.toast()`. 알림은 모서리에 쌓이며 일정 시간이 지나면 닫힙니다. |
| `table` | 정렬과 열 너비 조절을 지원하는 행과 열 |
| `tree` | 펼치고 접을 수 있는 행. `TreeNode`를 추가했습니다. |
| 파일 대화 상자 | `openFile`, `openFiles`, `saveFile`, `openFolder`, `FileFilter` |
| 벡터로 만드는 `column`과 `row` | 반복문에서 만든 위젯용 `column(std::vector<NodePtr>)`, `row(std::vector<NodePtr>)` |
| 분할 패널 | `.minSize(first, second)`로 패널의 최소 크기를 지정합니다. `.collapsible(Pane, bool&)`로 분할선 더블 클릭이나 Enter로 접을 패널을 지정합니다. `:collapsed` 의사 클래스를 지원합니다. |
| CSS `@import` | CSS 파일에서 다른 CSS 파일을 가져옵니다. 경로는 가져오는 파일을 기준으로 합니다. `watchStyle`은 가져온 파일을 모두 감시합니다. 없는 파일과 순환 참조는 `styleError()`가 보고합니다. |
| 메서드 체이닝 | 모든 위젯 함수 뒤에 `.icon()`, `.style()`, `.enabled()`, `.tooltip()`을 사용합니다. 예: `button("Save", callback).icon("save").style("primary")`. 감싸는 형식도 계속 사용할 수 있습니다. |
| `.enabled(bool)`, `.enabled(condition)` | `.enabled(false)`, `enabled(false, widget)`는 상태를 값으로 고정합니다. `.enabled([&] { return changed; })`는 조건 함수를 호출합니다. `.enabled(bool&)`는 계속 변수에 바인딩됩니다. |
| `.shortcut()` | `item(...).shortcut("F5")`, `check(...).shortcut(keys)`는 단축키 텍스트와 키를 지정하고, 인자로 준 단축키를 대체합니다. |
| `App` | 한 프로그램에서 여러 창을 사용합니다. `app.open()`은 새 창의 `Ui`를 반환하며 콜백 안에서도 호출할 수 있습니다. `app.run()`은 모든 창을 처리합니다. `ui.onClose()`, `WindowOptions::parent`, `WindowOptions::modal`을 추가했습니다. |
| `pages` | `pages(int&, widget...)`, `pages(int&, std::vector<T>&, make)`는 탭 행 없이 인덱스의 페이지만 표시합니다. 제목 표시줄의 `tabbar`와 함께 사용합니다. |
| 텍스트 파일 | `readText(path, out)`은 UTF-8 텍스트 파일을 BOM 없이 `\n` 줄 끝으로 읽습니다. `writeText(path, text[, LineEnd])`는 임시 파일을 거쳐 저장합니다. |
| `tabbar` | `tabbar(int&, std::vector<T>&, make)`는 제목 표시줄 등에 둘 탭 줄만 만듭니다. `tab(text...)`은 내용 없는 탭을 만듭니다. |
| 메뉴 표시줄의 위젯, `spacer()` | `menuBar()`가 메뉴 외에 버튼, 콤보, 레이블 등 다른 위젯을 받습니다. `spacer()`는 행, 열, 제목 표시줄, 메뉴 표시줄에서 남는 공간을 차지합니다. |
| 단축키 `Plus`, `Minus` | `Ctrl++`, `Ctrl+Plus`, `Ctrl+Minus`가 기본 키보드와 숫자 키패드에서 동작합니다. `ui.shortcutError()`는 읽지 못한 단축키를 반환합니다. 숫자 키패드 `+`용 `Key::Plus`를 추가했습니다. |
| 콜백 메서드 | `.onClick()`, `.onChange()`, `.onSubmit()`, `.onOpen()`으로 콜백을 추가합니다. `button(text...)`, `item(text)`, `item(text, shortcut)`은 콜백 없이 위젯을 만듭니다. `input`은 편집할 때마다 `.onChange()` 콜백을 호출합니다. |
| 위젯을 담는 `radio` | `radio(int&, value, widget)`는 위젯 전체를 하나의 선택 항목으로 만듭니다. CSS `radioitem`을 지원합니다. |
| 벡터로 만드는 탭 | `tabs(int&, std::vector<T>&, make)`는 원소마다 탭을 만들고 벡터의 변경을 따라갑니다. `tab(...).closable(callback)`은 닫기 버튼을 추가하고 가운데 버튼 클릭으로도 닫습니다. 콜백은 이벤트 처리가 끝난 뒤에 호출하므로 원소를 지울 수 있습니다. `tab(...).dirty(bool&)`는 저장하지 않은 변경을 점으로 표시합니다. 탭 행이 넘치면 가로로 스크롤됩니다. CSS `tabbutton::close`, `tabbutton::dirty`를 지원합니다. |
| 아이콘 | `icon(name or path)`, 기본 SVG 아이콘 44개, `button`·`item`·`tab`·`toggle`·`collapse`의 첫 번째 인자로 쓰는 아이콘, CSS 타입 `icon`, `icon-size`, 상태 색상, `ui.iconError()`. `mark-shape`도 같은 SVG 도형을 사용합니다. `third_party/`에 nanosvg를 추가했습니다. |
| 값을 가지는 위젯 | `input(hint)`, `textarea(hint)`, `checkbox(text)`, `toggle(text)`, `check(text, true)`, `combo({...})`, `list({...})`, `slider(min, max, value)`, `spin(min, max, value)`는 값을 직접 보관하고 핸들 `Input`, `TextArea`, `Check`, `Combo`, `List`, `Slider`, `Spin`을 반환합니다. 변수를 받는 형식은 그대로입니다. |
| id | `.id(name)`, CSS `#name`, `ui.find<T>(name)`, `ui.on(name, callback)`, `ui.on(name, event, callback)`, `ui.idError()` |
| 만드는 함수를 받는 `App::open` | `app.open(title, width, height[, options], build)`는 `build(ui)`를 호출합니다. `ui.app()`은 창의 `App`을 반환합니다. `ui.openNew()`는 같은 방식으로 창을 하나 더 엽니다. |
| 컴포넌트 | `Component(make, behave)`는 창의 한 부분과 그 동작을 묶습니다. `app.add(component)`는 모든 창에 붙입니다. 연 창이 없으면 `App::run()`이 `App(title, width, height)`에 준 제목과 크기로 기본 창을 엽니다. `app.loadStyle()`과 `app.watchStyle()`은 모든 창에 같은 스타일을 적용합니다. |
| `tabbar({...})` | 목록을 직접 보관하는 탭 줄. `TabBar` 핸들을 반환합니다. `ui.on(name, "close", callback)`은 닫기 버튼으로 닫힌 탭의 인덱스를 받습니다. |
| `pages(make)` | `tabbar({...}).pages(id)`로 연결한 탭마다 만드는 페이지. 페이지마다 상태를 따로 유지합니다. `Pages` 핸들을 반환합니다. |
| 창 닫기 | `ui.onCloseRequest(callback)`은 콜백이 `false`를 반환하면 창을 닫지 않습니다 |
| 메시지 상자 | `ui.ask(text, buttons, callback)`. CSS `dialog.ask`를 지원합니다. |
| 다른 스레드에서 넘기기 | `ui.post(callback)`과 `ui.poster()`는 메인 스레드에서 콜백을 실행합니다 |
| 끌어다 놓기 | `.onDrop(callback)`과 `ui.onDrop(callback)`이 끌어다 놓은 파일을 받습니다. `EventType::Drop`, `Event::files`를 추가했습니다. |
| 클립보드 | `ui.clipboard()`, `ui.setClipboard(text)` |
| 창 상태 | `ui.windowState()`, `ui.restoreWindowState(state)` |
| `@media (prefers-color-scheme)` | 시스템의 밝은 모드와 어두운 모드에 따른 CSS 규칙이며, 모드가 바뀌면 다시 적용합니다 |
| 메뉴 액세스 키 | `menu`, `item`, `check` 텍스트의 `&`. Alt+키, 왼쪽 Alt 단독 입력, 열린 메뉴 안의 키를 지원합니다. `Key::Alt`를 추가했습니다. |
| 위젯 살펴보기 | `ui.inspect(true)`와 F12로 포인터 아래 위젯의 선택자 경로, 크기, 맞는 CSS 규칙을 표시합니다 |
| 메모장 예제 | `examples/notepad`는 함수와 id로 창을 만듭니다 |

### 변경

| 변경 사항 | 코드 이전 방법 |
|---|---|
| `menu`, `item`, `check` 텍스트에서 글자가 뒤따르는 `&`는 액세스 키를 지정하며 화면에 표시하지 않습니다 | `&`를 그대로 표시하려면 `&&`로 씁니다. 뒤에 공백이 오는 `&`는 그대로 표시합니다. |
| `Node`, `Layout`, `Look`, `DrawList`, `Rect`, `TextStyle`, `Cursor` 등 내부 타입을 `cx::gui::detail`로 옮겼습니다 | 위젯 함수, `Ui`, `Window`, `Renderer`, `Font`, `NodePtr` 등 공개 타입만 사용하는 프로그램은 수정할 필요가 없습니다. 내부 타입을 직접 사용하는 코드는 이름 앞에 `detail::`을 붙입니다. |
| `makeButton`, `makeColumn`, `addChild`, `labelPart` 등 내부 함수를 `cx::gui::detail`로 옮겨 편집기의 자동 완성에 표시되지 않습니다 | `button`, `column` 등 위젯 함수는 바뀌지 않았습니다. `makeColumn()` 또는 `makeRow()`와 `addChild`를 사용하던 코드는 `std::vector<NodePtr>`와 `column(std::move(list))` 또는 `row(std::move(list))`를 사용합니다. |
| 기본 스타일이 밝은 스타일로 바뀌었습니다. 흰색 창, 어두운 텍스트, 강조색 `#3b6cf6`을 사용합니다. 이전에는 어두운 스타일이었습니다. | 어두운 스타일이 필요하면 [showcase/assets/dark.css](examples/showcase/assets/dark.css)처럼 `window`와 사용하는 위젯에 `background`와 `color`를 지정합니다. 필요 없는 기본 규칙은 `all: unset`으로 제거합니다. |
| `slider`가 막대에 `background`, 손잡이에 `color`를 더 이상 사용하지 않습니다 | `slider::track { background: ... }`와 `slider::thumb { background: ... }`를 사용합니다. 채워진 부분은 `slider::fill`입니다. |
| `slider`의 `height`가 막대가 아니라 위젯 전체의 높이를 나타냅니다 | 막대 높이는 `slider::track { height: ... }`로 지정합니다 |
| `checkbox`의 `background`, `border`, `border-radius`가 사각형이 아니라 행 전체에 적용됩니다 | `checkbox::box`에 지정하고, 체크된 사각형은 `checkbox:checked::box`에 지정합니다 |
| 버튼, 체크박스 등 [키보드 포커스](docs/widgets.ko.md#키보드-포커스)에 나열된 위젯이 Tab으로 포커스를 받고 외곽선을 표시합니다 | 외곽선을 숨기거나 바꾸려면 `button:focus { outline: none; }`, `checkbox:focus::box { outline: none; }`처럼 기본 포커스 규칙을 덮어씁니다. 위젯별 포커스 규칙은 [기본 스타일](docs/style.ko.md#기본-스타일)에 있습니다. |
