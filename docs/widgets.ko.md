# 위젯

[English](widgets.md) | 한국어

모든 위젯 함수와 `Ui` 함수의 API 레퍼런스입니다. 모든 이름은 `cx::gui` 네임스페이스에 있으며 `<cx/gui/ui.hpp>`에 선언되어 있습니다. 위젯별 선택자와 의사 요소는 [스타일](style.ko.md#위젯별-레퍼런스) 문서에 있습니다.

- [공통 규칙](#공통-규칙): [텍스트 인자](#텍스트-인자), [메서드 체이닝](#메서드-체이닝), [값을 가지는 위젯](#값을-가지는-위젯), [id](#id), [키보드 포커스](#키보드-포커스)
- [텍스트](#텍스트): [label](#label), [pick](#pick)
- [버튼과 선택](#버튼과-선택): [button](#button), [checkbox](#checkbox), [radio](#radio), [toggle](#toggle)
- [텍스트 입력](#텍스트-입력): [input](#input), [textarea](#textarea)
- [숫자](#숫자): [spin](#spin), [slider](#slider), [progress](#progress)
- [목록](#목록): [combo](#combo), [list](#list), [table](#table), [tree](#tree)
- [컨테이너](#컨테이너): [column and row](#column-and-row), [scroll](#scroll), [hsplit and vsplit](#hsplit-and-vsplit), [collapse](#collapse), [tabs](#tabs), [pages](#pages)
- [오버레이](#오버레이): [dialog](#dialog), [tooltip](#tooltip), [contextmenu](#contextmenu)
- [수정자](#수정자): [enabled](#enabled), [style](#style)
- [아이콘과 이미지](#아이콘과-이미지): [icon](#icon), [image](#image)
- [창 구성 요소](#창-구성-요소): [title bar](#title-bar), [menu bar](#menu-bar), [status bar](#status-bar)
- [Ui 함수](#ui-함수): [toast](#toast), [file dialogs](#file-dialogs), [ask](#ask), [drag and drop](#drag-and-drop), [clipboard](#clipboard), [window state](#window-state), [inspector](#inspector)

## 공통 규칙

| 항목 | 규칙 |
|---|---|
| 반환값 | 모든 위젯 함수는 위젯을 가리키는 `std::unique_ptr`인 `NodePtr`를 반환합니다. 변수 없이 만든 값 위젯은 대신 [핸들](#값을-가지는-위젯)을 반환합니다. |
| 소유권 | `ui.add`, 컨테이너, `setTitleBar`, `setMenuBar`, `setStatusBar`가 위젯의 소유권을 가져갑니다. 전달한 뒤에는 `NodePtr`를 사용하지 않습니다. |
| 바인딩된 변수 | const가 아닌 참조로 전달한 변수는 위젯에 바인딩됩니다. 위젯은 변수의 현재 값을 표시하고, 사용자 입력을 변수에 기록합니다. 변수는 `Ui`보다 오래 유지되어야 합니다. |
| 복사되는 값 | 문자열 리터럴, 임시 객체, `const&` 또는 `&&`로 전달한 목록은 한 번 복사됩니다 |
| 콜백 | 따로 명시하지 않으면 `std::function<void()>`입니다. 사용자 입력이 있은 뒤 `run()` 안에서 메인 스레드로 호출됩니다. 코드에서 바인딩된 변수를 바꾸면 호출되지 않습니다. |
| 오류 | 위젯 함수는 예외를 던지지 않으며 오류를 보고하지 않습니다. 타입이 맞지 않는 인자는 `static_assert` 메시지와 함께 컴파일에 실패합니다. |
| 스레드 | 위젯 생성과 바인딩된 변수 변경은 메인 스레드에서만 수행합니다. 바인딩된 변수에는 잠금이 적용되지 않습니다. |

### 텍스트 인자

`label`, `button`, `tab`, `dialog`, `tooltip`, `collapse`, `statusbar`, `toast`는 하나 이상의 인자로 구성한 텍스트를 받습니다. 아래에서는 `text...`로 표기합니다.

| 인자 | 결과 |
|---|---|
| 문자열 리터럴, `const char*`, `std::string` 값 | 한 번 복사됩니다 |
| `std::string&`, 숫자 변수, `bool` 변수 | 바인딩됩니다. 텍스트가 변수의 값을 따릅니다. |
| 숫자 | 정수는 그대로, 부동소수점 값은 끝의 0을 제외하고 표시합니다 |
| `bool` | `true` 또는 `false` |
| `pick(flag, yes, no)` | `flag`가 `true`이면 `yes`, 아니면 `no` |

### 메서드 체이닝

```cpp
bool changed = true;
ui.add(
    row(
        button("Save")
            .icon("save")
            .enabled([&] { return changed; })
            .onClick([&] { changed = false; }),
        button("Delete").icon("trash").style("danger"),
        button("Print")
            .icon("file")
            .enabled(false)
            .tooltip("Not available")
    )
);
```

| 메서드 | 결과 |
|---|---|
| `.icon(name or path)` | `button`, `item`, `tab`, `toggle`, `checkbox`, `radio`, `collapse`의 텍스트 앞에 [아이콘](#icon)을 추가합니다. 다른 위젯에서는 무시됩니다. |
| `.style(names)` | `style(names, widget)`과 같습니다. 호출할 때마다 이름이 추가됩니다. |
| `.enabled(bool&)`, `.enabled(bool)`, `.enabled(condition)` | [enabled](#enabled)의 각 형식과 같습니다 |
| `.onClick(callback)` | `button`, `item`: 클릭하거나 단축키를 누르면 호출합니다 |
| `.onChange(callback)` | 사용자가 값을 바꾼 뒤 호출합니다: `checkbox`, `check`, `radio`, `toggle`, `slider`, `spin`, `input`, `textarea`, `combo`, `list`, `table`, `tree`, `tabs` |
| `.onSubmit(callback)` | `input`: Enter를 누르면 호출합니다 |
| `.onOpen(callback)` | `list`, `table`, `tree`: 두 번 클릭하거나 Enter를 누르면 호출합니다 |
| `.shortcut(keys)` | 메뉴 `item`, `check`: [단축키](#menu-bar)를 지정합니다 |
| `.id(name)` | [id](#id)를 지정합니다. 다시 호출하면 바뀝니다. |
| `.onDrop(callback)` | 위젯에 파일을 [끌어다 놓으면](#drag-and-drop) 호출합니다 |
| `.tooltip(text...)` | `tooltip(text..., widget)`과 같습니다 |
| `.minSize(first, second)`, `.collapsible(...)` | [hsplit and vsplit](#hsplit-and-vsplit) 전용입니다 |

| 항목 | 규칙 |
|---|---|
| 위치 | `icon()`을 포함한 모든 위젯 함수 뒤에 사용할 수 있습니다. 각 메서드가 위젯을 반환하므로 연속해서 호출할 수 있습니다. |
| 결과 | `std::move` 없이 `row`, `column`, `tabs`, `ui.add` 등의 함수에 바로 전달할 수 있습니다 |
| 순서 | `.tooltip()` 뒤의 `.style()`은 `tooltip()`을 감싼 `style()`처럼 툴팁 상자에 이름을 지정합니다. `.tooltip()` 뒤의 `.icon()`은 위젯에 적용됩니다. |
| 감싸는 형식 | `style(...)`, `enabled(...)`, `tooltip(...)`, `button(icon(...), ...)`도 같은 결과를 냅니다 |
| 콜백 | 마지막 인자로 넘긴 콜백을 먼저 호출하고, 체이닝한 콜백을 호출한 순서대로 이어서 호출합니다. 해당 이벤트가 없는 위젯에서는 무시됩니다. |

### 값을 가지는 위젯

```cpp
auto name = input("Name");
auto agree = checkbox("I agree");
auto size = combo({"Small", "Medium", "Large"}, 1);
ui.add(
    column(
        name,
        agree,
        size,
        button("Send", [name, agree, size] {
            if (agree.checked()) std::printf("%s %d\n", name.text().c_str(), size.index());
        })
    )
);
```

값 위젯을 변수 없이 만들면 위젯이 값을 직접 보관하고 핸들을 반환합니다. 값은 핸들로 읽고 바꿉니다.

| 함수 | 핸들 | 값 함수 |
|---|---|---|
| `input(hint)` | `Input` | `std::string text() const`, `void setText(std::string) const` |
| `textarea(hint)`, `textarea(hint, lines)` | `TextArea` | `std::string text() const`, `void setText(std::string) const` |
| `checkbox(text)`, `checkbox(text, true)` | `Check` | `bool checked() const`, `void setChecked(bool) const` |
| `toggle(text)`, `toggle(text, true[, callback])` | `Check` | `checkbox`와 같습니다 |
| `check(text, true)`, `check(text, shortcut, true)` | `Check` | `checkbox`와 같습니다 |
| `combo({...}[, index][, callback])` | `Combo` | `int index() const`, `void setIndex(int) const` |
| `list({...}[, rows][, on_change][, on_open])` | `List` | `int index() const`, `void setIndex(int) const`. 처음에는 선택된 행이 없습니다(`-1`). |
| `slider(min, max, value[, callback])` | `Slider` | `double value() const`, `void setValue(double) const` |
| `spin(min, max, value[, step][, callback])` | `Spin` | `double value() const`, `void setValue(double) const` |
| `tabbar({...})` | `TabBar` | [탭을 직접 보관하는 tabbar](#탭을-직접-보관하는-tabbar)를 참고합니다 |
| `pages(make)` | `Pages` | [탭 줄에 연결한 pages](#탭-줄에-연결한-pages)를 참고합니다 |

| 항목 | 규칙 |
|---|---|
| 복사 | 핸들은 공유 참조입니다. 복사본도 같은 위젯을 가리키므로 람다에 값으로 캡처할 수 있습니다. |
| 전달 | `NodePtr`를 받는 곳이면 어디든 핸들을 전달할 수 있습니다. 처음 전달할 때 위젯이 옮겨지고, 그 뒤에 전달하면 빈 `NodePtr`가 됩니다. |
| 메서드 체이닝 | [체이닝 메서드](#메서드-체이닝)는 같은 핸들 타입을 반환합니다 |
| 수명 | 위젯이 파괴될 때까지 값이 유지됩니다. 창이 닫힌 뒤에는 `if (handle)`이 `false`이고, 읽으면 `""`, `false`, `-1`, `0`을 반환하며, 바꾸는 함수는 아무것도 하지 않습니다. |
| 숫자 타입 | `slider`와 `spin`은 `min`, `max`, `value`가 모두 정수이면 값을 반올림합니다 |
| 콜백 | `setText`, `setChecked`, `setIndex`, `setValue`는 `onChange`를 호출하지 않습니다 |
| 변수 | 변수를 받는 형식은 그대로입니다. `radio`, `table`, `tree`는 변수를 받는 형식만 있습니다. |
| 스레드 | 핸들은 메인 스레드에서만 사용합니다. 다른 스레드에서는 [`ui.post`](usage.ko.md#수명과-스레드)를 사용합니다. |

### id

```cpp
NodePtr notepadMenu() {
    return menuBar(
        menu(
            "File",
            item("Save").id("save").shortcut("Ctrl+S")
        )
    );
}

NodePtr notepadBody() {
    return textarea("Text").id("editor");
}

void notepadWindow(Ui& ui) {
    ui.setMenuBar(notepadMenu());
    ui.add(notepadBody());
    auto editor = ui.find<TextArea>("editor");
    ui.on("save", [editor] { writeText("memo.txt", editor.text()); });
}
```

```css
#editor { flex: 1; }
```

| 함수 | 설명 |
|---|---|
| `.id(name)` | 위젯에 이름을 붙입니다. CSS에서는 `#name`으로 선택합니다. `.style("#name")`도 같은 id를 지정합니다. |
| `T Ui::find<T>(const std::string& name)` | 그 id를 가진 위젯의 핸들을 반환합니다. `T`는 `Input`, `TextArea`, `Check`, `Combo`, `List`, `Slider`, `Spin`, `TabBar`, `Pages`, `Widget` 중 하나입니다. `T`를 생략하면 `Widget`을 반환합니다. |
| `void Ui::on(const std::string& name, std::function<void()> callback)` | 기본 이벤트에 콜백을 추가합니다. 값 위젯은 `onChange`, 그 밖의 위젯은 `onClick`입니다. |
| `void Ui::on(const std::string& name, const std::string& event, std::function<void()> callback)` | `"click"`, `"change"`, `"submit"`, `"open"`, `"close"` 중 지정한 이벤트에 콜백을 추가합니다 |
| `void Ui::on(const std::string& name, const std::string& event, std::function<void(int)> callback)` | 탭 줄의 `"close"` 전용입니다. 콜백은 닫힌 탭이 있던 인덱스를 받습니다. 다른 이벤트이면 `idError()`에 한 줄이 남습니다. |
| `void Ui::on(const std::string& name, std::function<void(const std::string&)> callback)` | `items()` 전용입니다. 콜백은 클릭한 항목의 문자열을 받습니다. 다른 위젯이면 `idError()`에 한 줄이 남습니다. |
| `const std::string& Ui::idError() const` | id 관련 문제를 한 줄에 하나씩 반환합니다 |

| 항목 | 규칙 |
|---|---|
| 범위 | `Ui` 하나입니다. 창 내용, 제목 표시줄, 메뉴 표시줄, 상태 표시줄에서 찾습니다. |
| 없는 id | `find`는 빈 핸들을 반환하고 `on`은 아무것도 하지 않습니다. `idError()`에 그 id가 남습니다. |
| 겹치는 id | `find`는 빈 핸들을 반환합니다. `idError()`에 id와 위젯 수가 남습니다. |
| 타입 불일치 | `find`는 빈 핸들을 반환합니다. `idError()`에 위젯의 타입과 요청한 타입이 남습니다. |
| `Widget` | 모든 핸들의 기반 클래스입니다. `if (widget)`으로 위젯이 있는지 확인합니다. 값 함수는 없습니다. |
| 시점 | `ui.add`, `setMenuBar`, `setTitleBar`, `setStatusBar`로 위젯을 추가한 뒤에 `find`와 `on`을 호출합니다 |

### 키보드 포커스

Tab은 선언 순서상 다음 위젯으로, Shift+Tab은 이전 위젯으로 포커스를 옮깁니다. 포커스를 가진 위젯에는 `:focus` 의사 클래스가 적용됩니다.

| 항목 | 규칙 |
|---|---|
| 포커스를 받는 위젯 | `button` `checkbox` `radio` `toggle` `input` `textarea` `spin` `slider` `combo` `list` `table` `tree` `collapse` `hsplit` `vsplit`, 선택된 탭 |
| 제외 | 비활성화된 위젯, 닫힌 `collapse`의 내용, 선택되지 않은 탭의 페이지 |
| 순서 | 제목 표시줄, 창 내용, 상태 표시줄 순서입니다. 메뉴 표시줄과 창 버튼은 포커스를 받지 않습니다. |
| 대화 상자 | 대화 상자가 열려 있는 동안 포커스는 대화 상자 안에서만 이동합니다 |
| 마우스 | 포커스를 받는 위젯을 클릭하면 포커스도 이동합니다 |

## 텍스트

### label

```cpp
int count = 3;
std::string name = "Kim";
ui.add(label("Hello, ", name, ". Files: ", count));
```

| 시그니처 | 설명 |
|---|---|
| `label(text...)` | [텍스트 인자](#텍스트-인자)로 구성한 텍스트 |

긴 텍스트는 부모의 너비에서 줄 바꿈됩니다.

### pick

```cpp
bool playing = false;
ui.add(
    column(
        label(pick(playing, "Playing", "Stopped")),
        button(pick(playing, "Pause", "Play"), [&] { playing = !playing; })
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `pick(bool&, yes, no)` | 변수의 값에 따라 `yes` 또는 `no`를 표시하는 텍스트 인자 |

`yes`와 `no`도 텍스트 인자입니다. 임시 `bool` 값을 전달하면 컴파일되지 않습니다.

## 버튼과 선택

### button

```cpp
int count = 0;
ui.add(
    row(
        button("Clicked ", count, " times", [&] { ++count; }),
        button("Reset").onClick([&] { count = 0; }),
        button("Save", [] {}).icon("save"),
        button(icon("settings"), [] {})
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `button(text...)` | 콜백이 없는 버튼입니다. `.onClick()`으로 콜백을 추가합니다. |
| `button(text..., callback)` | 클릭하면 콜백을 호출합니다. 마지막 인자가 콜백입니다. |
| `button(text..., callback).icon(...)`, `button(icon(...), text..., callback)` | 텍스트 앞에 [아이콘](#icon)을 표시합니다 |
| `button(icon(...), callback)` | 아이콘만 표시합니다 |

| 키 | 동작 |
|---|---|
| Space, Enter | 클릭 |

### checkbox

```cpp
bool agree = false;
ui.add(checkbox("I agree", agree));
```

| 시그니처 | 설명 |
|---|---|
| `checkbox(text, bool&)` | 변수의 값을 표시하고 클릭하면 값을 반전합니다 |
| `checkbox(text)`, `checkbox(text, true)` | 값을 직접 보관합니다. [`Check`](#값을-가지는-위젯)를 반환합니다. |

| 키 | 동작 |
|---|---|
| Space | 반전 |

### radio

```cpp
int size = 1;
ui.add(
    column(
        radio("Small", size, 0),
        radio("Medium", size, 1),
        radio("Large", size, 2, [&] { size = 2; })
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `radio(text, int&, value)` | 변수가 `value`와 같으면 선택된 상태입니다. 클릭하면 변수에 `value`를 대입합니다. |
| `radio(text, int&, value, callback)` | 클릭으로 변수가 바뀌면 콜백도 호출합니다 |
| `radio(int&, value, widget)` | 원과 텍스트 대신 위젯을 표시합니다. 위젯 전체가 하나의 항목이며, 위젯 안 어디를 클릭해도 선택됩니다. |
| `radio(int&, value, widget, callback)` | 클릭으로 변수가 바뀌면 콜백도 호출합니다 |

```cpp
int session = 2;
ui.add(
    column(
        radio(
            session,
            1,
            row(
                icon("file"),
                column(
                    label("Editor tabs"),
                    label("Running").style("status")
                )
            )
        ),
        radio(
            session,
            2,
            row(
                icon("file"),
                column(
                    label("GUI library"),
                    label("Stopped 13 hours ago").style("status")
                )
            )
        )
    )
);
```

같은 변수에 바인딩된 라디오 버튼이 하나의 그룹이 됩니다. 각 라디오 버튼은 개별적으로 Tab 포커스를 받으며, 그룹 안에서 방향키로 이동하지 않습니다.

`radio(int&, value, widget)` 안의 위젯은 마우스 입력과 Tab 포커스를 받지 않습니다. 항목은 `column`의 너비를 채웁니다.

| 키 | 동작 |
|---|---|
| Space | 선택 |

### toggle

```cpp
bool wifi = true;
ui.add(toggle("Wi-Fi", wifi, [&] { ui.toast(wifi ? "On" : "Off"); }));
```

| 시그니처 | 설명 |
|---|---|
| `toggle(text, bool&)` | 변수에 바인딩된 스위치 |
| `toggle(text, bool&, callback)` | 클릭한 뒤 콜백도 호출합니다 |
| `toggle(text)`, `toggle(text, true[, callback])` | 값을 직접 보관합니다. [`Check`](#값을-가지는-위젯)를 반환합니다. |
| `toggle(...).icon(...)`, `toggle(icon(...), text, bool&[, callback])` | 스위치와 텍스트 사이에 [아이콘](#icon)을 표시합니다 |

| 키 | 동작 |
|---|---|
| Space | 반전 |

## 텍스트 입력

### input

```cpp
std::string name;
ui.add(input("Name", name).onSubmit([&] { ui.toast("Hello, ", name); }));
```

| 시그니처 | 설명 |
|---|---|
| `input(hint, std::string&)` | 한 줄 텍스트 입력. 텍스트가 비어 있으면 안내 문구 `hint`를 표시합니다. |
| `input(hint, std::string&, callback)` | Enter를 누르면 콜백도 호출합니다. `.onSubmit(callback)`과 같습니다. |
| `input(...).onChange(callback)` | 편집할 때마다 콜백을 호출합니다 |
| `input(hint)` | 텍스트를 직접 보관합니다. [`Input`](#값을-가지는-위젯)을 반환합니다. |

한글 조합 중에 Enter를 누르면 조합 중인 글자를 먼저 입력한 뒤 콜백을 한 번 호출합니다.

| 키 | 동작 |
|---|---|
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | 전체 선택, 복사, 잘라내기, 붙여넣기 |
| Ctrl+Z, Ctrl+Y 또는 Ctrl+Shift+Z | 실행 취소, 다시 실행 |
| Left, Right, Ctrl+Left, Ctrl+Right | 글자 또는 단어 단위 이동 |
| Home, End | 처음 또는 끝으로 이동 |
| Shift와 이동 키 | 선택 영역 확장 |

### textarea

```cpp
std::string memo;
ui.add(textarea("Memo", memo, 6, [&] { std::printf("%zu\n", memo.size()); }));
```

| 시그니처 | 설명 |
|---|---|
| `textarea(hint, std::string&)` | 4줄을 표시하는 여러 줄 텍스트 입력 |
| `textarea(hint, std::string&, lines)` | 표시할 줄 수를 지정합니다 |
| `textarea(hint, std::string&, lines, callback)` | 텍스트가 바뀔 때마다 콜백도 호출합니다 |
| `textarea(hint)`, `textarea(hint, lines)` | 텍스트를 직접 보관합니다. [`TextArea`](#값을-가지는-위젯)를 반환합니다. |

긴 줄은 줄 바꿈됩니다. 텍스트가 상자보다 높으면 상자 안에서 스크롤됩니다.

| 키 | 동작 |
|---|---|
| Enter | 줄 바꿈 |
| Up, Down | 줄 단위 이동 |
| PageUp, PageDown | 보이는 높이만큼 이동 |
| Home, End | 줄의 처음 또는 끝으로 이동 |
| Tab | 다음 위젯으로 포커스를 옮깁니다. 탭 문자를 입력하지 않습니다. |

나머지 키는 `input`과 같습니다.

## 숫자

### spin

```cpp
int count = 5;
float scale = 1.5f;
ui.add(
    column(
        spin(count, 0, 10, [&] { std::printf("%d\n", count); }),
        spin(scale, 0.5, 2.0, 0.1)
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `spin(number&, min, max)` | 증감 버튼이 있는 숫자 입력. 증감 단위는 1입니다. |
| `spin(number&, min, max, step)` | 버튼과 방향키의 증감 단위를 지정합니다 |
| `spin(number&, min, max, callback)` | 사용자가 값을 바꾸면 콜백을 호출합니다 |
| `spin(number&, min, max, step, callback)` | 두 기능을 함께 사용합니다 |
| `spin(min, max, value[, step][, callback])` | 값을 직접 보관합니다. [`Spin`](#값을-가지는-위젯)을 반환합니다. |

| 항목 | 규칙 |
|---|---|
| 값의 타입 | 모든 정수 타입과 부동소수점 타입 |
| `min`, `max` | 숫자 또는 변수. 변수는 바인딩됩니다. `min`이 `max`보다 크면 두 값을 바꿉니다. |
| 입력 | 숫자, `.`, `,`, `-`, `+`. 쉼표는 소수점으로 처리합니다. |
| 입력 적용 | Enter, 입력 상자에서 포커스 이동, 증감 버튼 클릭. 잘못된 입력은 현재 값으로 되돌립니다. |
| 범위 | 값은 범위 안으로 제한됩니다. 정수 변수는 반올림합니다. |
| 증감 버튼 | 최댓값에서는 증가 버튼, 최솟값에서는 감소 버튼이 비활성화됩니다 |

| 키 | 동작 |
|---|---|
| Up, Down | 한 단계 |
| PageUp, PageDown | 열 단계 |
| Enter | 입력을 적용하고 선택합니다 |

### slider

```cpp
int position = 0;
float volume = 0.7f;
ui.add(
    column(
        slider(position, 0, 222),
        slider(volume, 0, 1, [&] { std::printf("%.2f\n", volume); })
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `slider(number&, min, max)` | 끌어서 변수의 값을 바꿉니다 |
| `slider(number&, min, max, callback)` | 값이 바뀔 때마다 콜백도 호출합니다 |
| `slider(min, max, value[, callback])` | 값을 직접 보관합니다. [`Slider`](#값을-가지는-위젯)를 반환합니다. |

| 키 | 동작 |
|---|---|
| Left, Down | 범위의 5%만큼 감소 |
| Right, Up | 범위의 5%만큼 증가 |
| Home, End | 최솟값 또는 최댓값 |

### progress

```cpp
int done = 40;
ui.add(progress(done, 0, 100));
```

| 시그니처 | 설명 |
|---|---|
| `progress(number&, min, max)` | 변수의 값을 막대로 표시합니다 |

## 목록

### combo

```cpp
int fruit = 0;
std::vector<std::string> fruits{"Apple", "Banana", "Grape"};
ui.add(
    combo(fruit, fruits, [&] {
        std::printf("%s\n", fruits[static_cast<std::size_t>(fruit)].c_str());
    })
);
```

| 시그니처 | 설명 |
|---|---|
| `combo(int&, std::vector<std::string>&)` | 드롭다운 목록. 변수는 선택된 옵션의 인덱스이며, 목록은 바인딩됩니다. |
| `combo(int&, const std::vector<std::string>&)`, `combo(int&, {...})` | 목록을 한 번 복사합니다 |
| `combo(int&, list, callback)` | 사용자가 다른 옵션을 선택하면 콜백을 호출합니다 |
| `combo({...}[, index][, callback])` | 선택 번호를 직접 보관합니다. [`Combo`](#값을-가지는-위젯)를 반환합니다. 목록은 복사됩니다. |

인덱스가 목록 범위를 벗어나면 아무 옵션도 선택되지 않습니다.

| 키 | 동작 |
|---|---|
| Space, Enter, Up, Down | 목록 열기 |
| Up, Down | 열린 목록에서 이동 |
| Enter | 선택 |
| Esc | 닫기 |

### list

```cpp
int file = 0;
std::vector<std::string> files{"main.cpp", "ui.cpp", "style.css"};
ui.add(
    list(
        file,
        files,
        8,
        [&] { std::printf("%d\n", file); },
        [&] { std::printf("open\n"); }
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `list(int&, items)` | 6행을 표시하는 목록. 변수는 선택된 행의 인덱스입니다. |
| `list(int&, items, rows)` | 표시할 행 수를 지정합니다 |
| `list(int&, items, rows, on_change)` | 사용자가 다른 행을 선택하면 `on_change`를 호출합니다 |
| `list(int&, items, rows, on_change, on_open)` | 더블 클릭하거나 Enter를 누르면 `on_open`을 호출합니다 |
| `list({...}[, rows][, on_change][, on_open])` | 선택 번호를 직접 보관합니다. [`List`](#값을-가지는-위젯)를 반환합니다. 항목은 복사됩니다. |

| 항목 | 규칙 |
|---|---|
| `items` | `std::vector<std::string>&`는 바인딩되고, `const&`와 `{...}`는 복사됩니다 |
| 선택 | 한 행만 선택합니다. 코드에서 변수를 바꾸면 해당 행을 선택하고 그 위치로 스크롤합니다. 범위를 벗어난 인덱스는 아무 행도 선택하지 않습니다. |

| 키 | 동작 |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | 선택 이동 |
| 영문자 또는 숫자 | 그 문자로 시작하는 다음 행. `a`–`z`, `0`–`9`만 지원합니다. |
| Enter | `on_open` |

### table

```cpp
int row = 0;
std::vector<std::vector<std::string>> rows{
    {"main.cpp", "12"},
    {"ui.cpp", "430"},
    {"style.css", "8"},
};
ui.add(
    table(
        row,
        {"Name", "Size"},
        rows,
        6,
        [&] { std::printf("%d\n", row); },
        [&] { std::printf("open\n"); }
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `table(int&, columns, rows)` | 8행을 표시하는 표 |
| `table(int&, columns, rows, visible)` | 표시할 행 수를 지정합니다 |
| `table(int&, columns, rows, visible, on_change)` | 사용자가 다른 행을 선택하면 `on_change`를 호출합니다 |
| `table(int&, columns, rows, visible, on_change, on_open)` | 더블 클릭하거나 Enter를 누르면 `on_open`을 호출합니다 |

| 항목 | 규칙 |
|---|---|
| `columns` | 머리글 제목의 `std::vector<std::string>` |
| `rows` | `std::vector<std::vector<std::string>>&`는 바인딩되고, `const&`와 `{...}`는 복사됩니다. 없는 셀은 빈 셀로 표시합니다. |
| 선택 | 변수는 화면상의 위치가 아니라 `rows`의 인덱스입니다. 정렬해도 바뀌지 않습니다. |
| 정렬 | 머리글을 클릭하면 해당 열로 정렬하고, 다시 클릭하면 순서를 뒤집습니다. 두 셀이 모두 숫자이면 숫자로, 아니면 텍스트로 비교합니다. |
| 열 너비 | 머리글과 처음 200행 중 가장 넓은 값으로 시작합니다. 머리글 셀 사이의 선을 끌어 너비를 조절합니다. 마지막 열은 남은 너비를 채웁니다. 최소 너비는 40 px입니다. |
| 머리글 | 행을 스크롤해도 맨 위에 고정됩니다 |
| 너비 | 표보다 넓은 열은 잘립니다. 가로 스크롤은 지원하지 않습니다. |

| 키 | 동작 |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | 화면 순서로 선택 이동 |
| 영문자 또는 숫자 | 정렬 기준 열(없으면 첫 번째 열)이 그 문자로 시작하는 다음 행 |
| Enter | `on_open` |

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

| 시그니처 | 설명 |
|---|---|
| `tree(int&, items)` | 8행을 표시하는 트리 |
| `tree(int&, items, rows)` | 표시할 행 수를 지정합니다 |
| `tree(int&, items, rows, on_change)` | 사용자가 다른 항목을 선택하면 `on_change`를 호출합니다 |
| `tree(int&, items, rows, on_change, on_open)` | 더블 클릭하거나 Enter를 누르면 `on_open`을 호출합니다 |

| 항목 | 규칙 |
|---|---|
| `items` | `std::vector<TreeNode>&`는 바인딩되고, `const&`와 `{...}`는 복사됩니다 |
| 선택 | 변수는 선택된 항목의 `id`입니다. `id`가 음수인 항목은 닫힌 폴더를 포함한 트리 전체에서의 순서 번호를 사용합니다. |
| 열기 | 항목의 `open`에 기록합니다. 선택된 항목을 포함한 폴더를 닫으면 그 폴더가 선택됩니다. |
| 변경 | `items`를 바꾸면 트리에 반영됩니다. 항목을 추가하거나 제거할 때 선택을 유지하려면 `id`를 지정합니다. |

| 키 | 동작 |
|---|---|
| Up, Down, Home, End, PageUp, PageDown | 선택 이동 |
| Right | 폴더 열기 또는 첫 번째 자식으로 이동 |
| Left | 폴더 닫기 또는 부모로 이동 |
| 영문자 또는 숫자 | 그 문자로 시작하는 다음 항목 |
| Enter | `on_open`. `on_open`이 없으면 폴더를 열거나 닫습니다. |

## 컨테이너

### column and row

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

| 시그니처 | 방향 |
|---|---|
| `column(widgets...)` | 위에서 아래 |
| `row(widgets...)` | 왼쪽에서 오른쪽 |
| `column(std::vector<NodePtr>)`, `row(std::vector<NodePtr>)` | 반복문에서 만든 위젯용입니다. 벡터는 `std::move`로 전달합니다. |
| `spacer()` | `row`, `column`, 제목 표시줄, 메뉴 표시줄에서 남는 공간을 차지하는 빈 위젯입니다 |

```cpp
ui.add(
    row(
        label("Left"),
        spacer(),
        button("Right")
    )
);
```

```cpp
std::vector<std::string> files = {"main.cpp", "ui.cpp", "style.css"};
std::vector<NodePtr> lines;
for (const std::string& name : files) lines.push_back(label(name));
ui.add(column(std::move(lines)));
```

크기, 간격, 정렬은 [레이아웃 속성](style.ko.md#레이아웃-속성)으로 지정합니다.

### scroll

```cpp
std::string text = "Long text";
ui.add(scroll(120, label(text)));
```

| 시그니처 | 설명 |
|---|---|
| `scroll(height, widget)` | 높이가 고정되고 세로로 스크롤되는 영역 |

### hsplit and vsplit

```cpp
float side = 0.3f;
std::string memo;
ui.add(
    hsplit(
        label("Files"),
        vsplit(
            textarea("Memo", memo),
            label("Output")
        ),
        side
    )
);
```

```cpp
float side = 0.25f;
float bottom = 0.7f;
bool panel_closed = false;
std::string code;
NodePtr editor_area = vsplit(textarea("Code", code), label("Output"), bottom)
    .minSize(120, 80)
    .collapsible(Pane::Second, panel_closed);
ui.add(
    column(
        button("Panel", [&] { panel_closed = !panel_closed; }),
        hsplit(
            label("Files"),
            std::move(editor_area),
            side
        )
            .minSize(160, 240)
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `hsplit(first, second)` | 좌우로 나란히 놓인 두 패널. 각각 절반을 차지합니다. |
| `hsplit(first, second, float&)` | 변수는 첫 번째 패널의 비율(0~1)입니다 |
| `vsplit(first, second)`, `vsplit(first, second, float&)` | 위아래로 놓인 두 패널 |
| `.minSize(first, second)` | 각 패널의 최소 크기(px). `hsplit`은 너비, `vsplit`은 높이입니다. |
| `.collapsible(Pane)` | 분할선을 더블 클릭할 때 접을 패널. `Pane::First`(기본값), `Pane::Second`, `Pane::None` |
| `.collapsible(Pane, bool&)` | 위와 같으며, 패널이 접혀 있으면 변수가 `true`입니다. 코드에서 변수를 바꾸면 패널을 접거나 엽니다. |

| 항목 | 규칙 |
|---|---|
| 크기 조절 | 분할선을 끌어서 조절합니다. 잡을 수 있는 영역의 너비는 7 px입니다. |
| 최소 크기 | `.minSize()`를 호출하면 그 값, 아니면 각 패널의 `min-width`(`hsplit`) 또는 `min-height`(`vsplit`), 둘 다 없으면 24 px입니다 |
| 공간 부족 | 첫 번째 패널은 최소 크기를 유지하고 두 번째 패널이 최소 크기보다 작아집니다. 공간이 첫 번째 패널의 최소 크기보다 작으면 첫 번째 패널이 전체를 차지합니다. |
| 접기 | 분할선을 더블 클릭하거나, 분할선에 포커스가 있을 때 Enter를 누르거나, 변수를 바꿉니다. 접힌 패널은 숨겨지고 다른 패널이 그 공간을 차지합니다. 분할선은 계속 표시됩니다. |
| 펴기 | 다시 더블 클릭하거나, Enter를 누르거나, 변수를 `false`로 바꾸거나, 분할선을 끕니다. 패널은 접기 전의 비율로 돌아갑니다. 접어도 `float&` 값은 바뀌지 않습니다. |
| 중첩 | 분할 위젯을 다른 분할 위젯의 패널로 사용할 수 있습니다 |
| 다른 위젯 | 분할 위젯이 아닌 위젯에서 `.minSize()`와 `.collapsible()`은 효과가 없습니다 |

| 키(포커스가 있을 때) | 동작 |
|---|---|
| Left, Right(`hsplit`), Up, Down(`vsplit`) | 분할선을 10 px 이동합니다. Shift를 누르면 50 px 이동합니다. |
| Home, End | 분할선을 처음 또는 끝으로 이동합니다 |
| Enter | `.collapsible()`로 지정한 패널을 접거나 폅니다 |

### collapse

```cpp
bool open = true;
bool autosave = false;
int count = 3;
ui.add(
    column(
        collapse("General", checkbox("Auto save", autosave), open),
        collapse("Advanced (", count, ")", label("Hidden"))
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `collapse(text..., widget)` | 제목을 클릭해 여닫는 섹션. 닫힌 상태로 시작합니다. |
| `collapse(...).icon(...)`, `collapse(icon(...), text..., widget)` | 화살표와 제목 사이에 [아이콘](#icon)을 표시합니다 |
| `collapse(text..., widget, bool&)` | 열려 있으면 변수가 `true`입니다 |

제목은 [텍스트 인자](#텍스트-인자)로 구성합니다. 닫힌 내용은 공간을 차지하지 않으며 Tab 포커스에서 제외됩니다.

| 키 | 동작 |
|---|---|
| Space, Enter | 열기 또는 닫기 |
| Right, Left | 열기, 닫기 |

### tabs

```cpp
int page = 0;
std::string name;
ui.add(
    tabs(
        page,
        tab("General", input("Name", name)),
        tab("About", label("gui")),
        [&] { std::printf("%d\n", page); }
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `tab(text..., widget)` | 페이지 하나. 제목은 [텍스트 인자](#텍스트-인자)로 구성합니다. |
| `tab(...).icon(...)`, `tab(icon(...), text..., widget)` | 제목 앞에 [아이콘](#icon)을 표시합니다 |
| `tabs(int&, tab(...)...)` | 변수는 표시 중인 페이지의 인덱스입니다 |
| `tabs(int&, tab(...)..., callback)` | 사용자가 페이지를 바꾸면 콜백을 호출합니다 |

```cpp
struct File {
    std::string name;
    std::string text;
    bool changed = false;
};

std::vector<File> files{{"main.cpp", ""}, {"ui.cpp", ""}};
int page = 0;
ui.add(
    tabs(page, files, [&](File& file) {
        return tab(
            file.name,
            textarea("Code", file.text, 20, [&file] { file.changed = true; })
        )
            .closable([&files, &file] {
                files.erase(files.begin() + (&file - files.data()));
            })
            .dirty(file.changed);
    })
);
```

| 시그니처 | 설명 |
|---|---|
| `tabs(int&, std::vector<T>&, make)` | 벡터의 원소마다 탭을 하나씩 만듭니다. `make`는 `T&`를 받아 `tab(...)`을 반환합니다. 벡터는 바인딩됩니다. |
| `tabs(int&, std::vector<T>&, make, callback)` | 사용자가 페이지를 바꾸면 콜백도 호출합니다 |
| `tab(...).closable(callback)` | 탭에 닫기 버튼을 추가합니다. 버튼을 클릭하거나 탭을 가운데 버튼으로 클릭하면 콜백을 호출합니다. |
| `tab(...).dirty(bool&)` | 변수가 `true`인 동안 점을 표시합니다. 닫기 버튼이 있는 탭에서는 포인터가 탭 위에 올라올 때까지 점이 닫기 버튼 자리에 표시됩니다. |
| `tabbar(int&, std::vector<T>&, make[, callback])` | 페이지 없이 탭 줄만 만듭니다. `make`는 내용이 없는 `tab(text...)`을 반환합니다. 내용은 같은 변수에 바인딩한 [pages](#pages)로 표시합니다. |
| `tab(text...)` | `tabbar`용 내용 없는 탭 |

```cpp
std::vector<std::string> files{"a.txt", "b.txt"};
std::vector<std::string> texts{"first", "second"};
int page = 0;
ui.setTitleBar(
    titleBar(
        tabbar(page, files, [](std::string& name) { return tab(name); }),
        button(icon("plus")).onClick([&] {
            files.push_back("new.txt");
            texts.push_back("");
        })
    )
);
ui.add(pages(page, texts, [](std::string& text) { return label(text); }));
```

벡터 변경, 닫기, 닫은 뒤 페이지, 넘침은 아래 벡터 탭 규칙을 따릅니다. 제목 표시줄 안에서 탭을 끌면 탭이 선택되고, 탭 옆의 빈 곳을 끌면 창이 이동합니다.

#### 탭을 직접 보관하는 tabbar

```cpp
auto files = tabbar({"Untitled"}).id("tabs");
ui.setTitleBar(
    titleBar(
        files,
        button(icon("plus")).onClick([files] { files.add("Untitled"); })
    )
);
ui.on("tabs", [files] { std::printf("%d\n", files.index()); });
ui.on("tabs", "close", [](int index) { std::printf("%d\n", index); });
```

| 함수 | 설명 |
|---|---|
| `TabBar tabbar(std::vector<std::string> tabs)` | 탭 텍스트 목록을 직접 보관하는 탭 줄입니다. 모든 탭에 닫기 버튼이 있고, 처음에는 첫 탭이 선택됩니다. |
| `void TabBar::add(std::string text) const` | 맨 끝에 탭을 추가하고 그 탭을 선택합니다 |
| `void TabBar::remove(int index) const` | 탭을 제거합니다 |
| `int TabBar::index() const`, `void TabBar::setIndex(int) const` | 선택된 탭입니다. 탭이 없으면 `index()`는 `-1`입니다. |
| `int TabBar::size() const` | 탭 개수 |
| `std::string TabBar::text(int) const`, `void TabBar::setText(int, std::string) const` | 탭 텍스트 |
| `void TabBar::setDirty(int, bool) const` | 탭의 점을 표시하거나 숨깁니다 |
| `TabBar TabBar::pages(const std::string& name) const` | 탭 줄을 그 id의 [pages](#탭-줄에-연결한-pages)와 연결합니다 |

| 항목 | 규칙 |
|---|---|
| 닫기 버튼 | 현재 이벤트 처리가 끝난 뒤 탭을 제거합니다. 그다음 탭이 있던 인덱스로 `"close"` 콜백을 호출합니다. 닫힌 탭이 선택된 탭이었으면 그 뒤에 변경 콜백을 호출합니다. |
| 제거한 뒤 선택 | 벡터 탭의 닫은 뒤 페이지 규칙과 같습니다. 닫기 버튼과 `remove` 모두에 적용됩니다. |
| 콜백 | `ui.on(name, callback)`은 사용자가 다른 탭을 선택할 때 호출됩니다. `add`, `remove`, `setIndex`는 콜백을 호출하지 않습니다. |
| 창 | `tabbar({...})`를 호출할 때마다 목록이 새로 만들어집니다. 여러 창에 붙인 [컴포넌트](usage.ko.md#컴포넌트)는 창마다 따로 탭을 가집니다. |
| 범위 밖 인덱스 | `remove`, `setIndex`, `text`, `setText`, `setDirty`는 아무것도 하지 않으며, `text`는 `""`를 반환합니다 |
| 제목 표시줄 | 변수를 받는 `tabbar`와 같습니다 |

| 항목 | 규칙 |
|---|---|
| 숨겨진 페이지 | 상태를 유지하며, 그리지 않고, Tab 포커스에서 제외됩니다 |
| 높이 | 가장 높은 페이지의 높이 |
| 범위를 벗어난 인덱스 | 첫 번째 페이지를 표시합니다 |
| 비활성화된 탭 | `tab(...).enabled(flag)`, `tab(...).enabled(false)` 또는 `enabled(flag, tab(...))` |
| 벡터 변경 | 벡터의 크기가 바뀌거나 저장 공간이 재할당되면 원소마다 `make`를 호출해 탭을 다시 만듭니다. `textarea`의 스크롤 위치처럼 페이지 위젯 안에만 있는 상태는 초기화됩니다. 원소의 값만 바뀌면 탭을 다시 만들지 않고 바인딩된 텍스트에 반영합니다. |
| 닫기 콜백 | 현재 이벤트 처리가 끝난 뒤에 호출하므로, 콜백 안에서 벡터의 원소를 지울 수 있습니다. 원소를 지우지 않으면 탭은 그대로 남습니다. |
| 닫은 뒤의 페이지 | 표시 중인 페이지보다 앞의 탭을 닫으면 변수를 1 줄여 같은 페이지를 계속 표시합니다. 표시 중인 탭을 닫으면 그 자리에 오는 탭이나 새 마지막 탭을 표시하고 `tabs`의 콜백을 호출합니다. |
| 넘침 | 탭이 위젯보다 넓으면 마우스 휠로 탭 행을 가로로 스크롤합니다. 선택된 탭은 보이는 위치로 스크롤됩니다. |
| 빈 벡터 | 탭과 페이지를 표시하지 않습니다 |
| 순서 변경 | 끌어서 탭 순서를 바꾸는 기능은 지원하지 않습니다 |
| 수명 | 벡터와 `make`가 바인딩하는 변수는 `Ui`보다 오래 유지되어야 합니다 |

| 키 | 동작 |
|---|---|
| 탭에서 Space, Enter | 탭 선택 |
| 탭에서 Left, Right | 이전 또는 다음 탭 |
| Ctrl+Tab, Ctrl+Shift+Tab | 포커스 위치와 관계없이 다음 또는 이전 탭 |
| Tab | 선택된 탭에만 포커스를 준 뒤 그 페이지로 이동합니다 |

### pages

```cpp
int step = 0;
ui.add(
    column(
        pages(
            step,
            label("Step 1"),
            label("Step 2")
        ),
        button("Next").onClick([&] { step = 1; })
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `pages(int&, widget...)` | 변수의 인덱스에 해당하는 위젯만 표시합니다. 탭 행은 없습니다. |
| `pages(int&, std::vector<T>&, make)` | 벡터의 원소마다 페이지를 하나씩 만듭니다. `make`는 `T&`를 받아 위젯을 반환합니다. 벡터는 바인딩됩니다. |

```cpp
struct Note {
    std::string name;
    std::string text;
};

std::vector<Note> notes{{"a.txt", "first"}, {"b.txt", "second"}};
int page = 0;
ui.setTitleBar(
    titleBar(
        tabbar(page, notes, [](Note& note) { return tab(note.name); })
    )
);
ui.add(
    pages(page, notes, [](Note& note) {
        return textarea("Text", note.text, 12);
    })
);
```

숨겨진 페이지, 높이, 비활성화된 페이지, 벡터 변경, 수명은 [tabs](#tabs) 규칙을 따릅니다. 다른 점은 다음과 같습니다.

| 항목 | 규칙 |
|---|---|
| 범위를 벗어난 인덱스 | 아무 페이지도 표시하지 않습니다 |
| 콜백 | 없습니다. `pages`는 Ctrl+Tab 외에는 변수를 바꾸지 않습니다. |
| 빈 벡터 | 아무것도 표시하지 않습니다 |

| 키 | 동작 |
|---|---|
| Ctrl+Tab, Ctrl+Shift+Tab | 창에서 앞에 있는 `tabs`가 없으면 다음 또는 이전 페이지로 바꿉니다. 포커스가 페이지 안에 있었다면 포커스를 해제합니다. |
| Tab | 표시 중인 페이지의 위젯 사이에서만 이동합니다 |

#### 탭 줄에 연결한 pages

```cpp
ui.setTitleBar(
    titleBar(
        tabbar({"Untitled"}).pages("documents").id("tabs")
    )
);
ui.add(pages([] { return textarea("Text"); }).id("documents"));
auto tabs = ui.find<TabBar>("tabs");
auto documents = ui.find<Pages>("documents");
std::string text;
if (readText("notes.txt", text)) {
    tabs.add("notes.txt");
    documents.current<TextArea>().setText(text);
}
```

| 함수 | 설명 |
|---|---|
| `Pages pages(std::function<NodePtr()> make)` | 연결된 `tabbar`의 탭마다 페이지를 하나씩 둡니다. 각 페이지의 위젯은 `make`로 만듭니다. 연결된 `tabbar`가 없으면 페이지도 없습니다. |
| `TabBar TabBar::pages(const std::string& name) const` | `tabbar({...})`를 같은 `Ui` 안에서 그 id를 가진 `pages`와 연결합니다 |
| `T Pages::current<T>() const` | 선택된 탭에 대해 `make`가 반환한 위젯의 핸들을 반환합니다. `T`를 생략하면 `Widget`을 반환합니다. |
| `T Pages::at<T>(int index) const` | 같은 동작을 그 인덱스의 탭에 대해 수행합니다 |
| `int Pages::size() const` | 페이지 개수이며, 탭 개수와 같습니다 |

| 항목 | 규칙 |
|---|---|
| 탭 추가 | `add`와 처음 탭은 `make`로 페이지를 만듭니다. `current`와 `at`은 그 페이지를 바로 반환합니다. |
| 탭 제거 | 닫기 버튼과 `remove`는 현재 이벤트 처리가 끝난 뒤 그 탭의 페이지를 파괴합니다. 그 뒤 페이지 위젯의 핸들은 비게 됩니다. `"close"` 콜백 안에서 `current`와 `at`은 이미 남은 탭을 기준으로 동작합니다. |
| 탭 선택 | 선택된 탭의 페이지를 표시합니다. 다른 페이지는 텍스트, 실행 취소 기록, 커서 위치, 스크롤 위치를 포함한 상태를 유지합니다. |
| 창 | 창마다 페이지를 따로 가집니다 |
| 순서 | `tabbar`와 `pages`는 어느 쪽을 먼저 추가해도 됩니다. 둘 다 `Ui`에 들어가면 연결됩니다. |
| id 문제 | 찾을 수 없는 id, `pages`가 아닌 id, 페이지의 위젯과 맞지 않는 `T`를 `idError()`에 남깁니다. 이때 `current`와 `at`은 빈 핸들을 반환합니다. |

## 오버레이

### dialog

```cpp
bool ask = false;
int removed = 0;
ui.add(
    column(
        button("Delete", [&] { ask = true; }),
        dialog(
            ask,
            "Delete file",
            column(
                label("Delete it?"),
                row(
                    button("Cancel", [&] { ask = false; }),
                    button("Delete", [&] { ++removed; ask = false; })
                )
            ),
            [&] { std::printf("closed\n"); }
        )
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `dialog(bool&, text..., widget)` | 변수가 `true`인 동안 창 가운데에 표시되는 모달 대화 상자 |
| `dialog(bool&, text..., widget, callback)` | 대화 상자가 닫힐 때마다 콜백을 호출합니다 |

| 항목 | 규칙 |
|---|---|
| 열기와 닫기 | 변수로 제어합니다. Esc와 닫기 버튼은 변수를 `false`로 바꿉니다. 대화 상자 바깥을 클릭해도 닫히지 않습니다. |
| 뒤쪽 입력 | 대화 상자 뒤의 클릭, 휠, 키 입력은 차단됩니다. 열려 있던 메뉴와 콤보 목록은 닫힙니다. |
| 포커스 | 안쪽의 첫 번째 포커스 가능한 위젯으로 이동하고 대화 상자 밖으로 나가지 않습니다. 대화 상자가 닫히면 이전에 포커스를 가졌던 위젯으로 돌아갑니다. |
| 중첩 | 대화 상자에서 연 대화 상자는 위에 표시되며, 맨 위의 대화 상자만 입력을 받습니다 |
| 코드상 위치 | 어디에나 둘 수 있습니다. 선언한 위치에서 공간을 차지하지 않습니다. |
| 크기 | 내용에 맞춰지며, 창 크기가 바뀌어도 가운데에 유지됩니다 |

### tooltip

```cpp
int count = 3;
ui.add(
    row(
        button("Save", [] {}).tooltip("Save (Ctrl+S)"),
        button("Clean", [&] { --count; }).tooltip("Files: ", count)
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `widget.tooltip(text...)`, `tooltip(text..., widget)` | 위젯 아래의 상자에 텍스트를 표시합니다 |

| 항목 | 규칙 |
|---|---|
| 표시 | 포인터가 위젯 위에 머무르거나 위젯이 키보드 포커스를 가진 상태로 CSS `show-delay`(기본 500 ms)가 지나면 표시합니다 |
| 숨기기 | 포인터가 벗어나거나, 클릭, 키 입력, 휠이 발생하면 숨깁니다 |
| 전환 | 툴팁이 표시된 상태에서 툴팁이 있는 다른 위젯으로 옮기면 새 툴팁을 바로 표시합니다 |
| 위치 | 위젯 아래 가운데, 4 px 간격. 아래 공간이 부족하면 위에 표시하며 창 안을 벗어나지 않습니다. |
| 텍스트 | `\n`으로 줄을 바꿉니다 |
| 비활성화된 위젯 | 툴팁을 표시합니다 |
| 표시하지 않는 경우 | 메뉴나 콤보 목록이 열려 있을 때 |

툴팁은 공간을 차지하지 않습니다.

### contextmenu

```cpp
std::string last;
ui.add(
    contextmenu(
        button("Right-click here", [] {}),
        item("Copy")
            .shortcut("Ctrl+C")
            .onClick([&] { last = "copy"; }),
        separator(),
        menu("More", item("Rename", [&] { last = "rename"; })),
        item("Unavailable", [] {}).enabled(false)
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `contextmenu(widget, entries...)` | 위젯을 오른쪽 클릭하면 메뉴를 엽니다 |

항목은 [메뉴 표시줄](#menu-bar)과 같이 `item`, `check`, `items`, `separator`, 하위 메뉴용 `menu`를 사용합니다.

| 항목 | 규칙 |
|---|---|
| 열기 | 위젯 위에서 오른쪽 버튼을 놓으면 포인터 위치에 메뉴를 엽니다 |
| 키보드 | 위젯에 포커스가 있을 때 Shift+F10 또는 메뉴 키를 누르면 위젯 아래에 메뉴를 엽니다 |
| 위치 | 창 안을 벗어나지 않습니다. 아래 공간이 부족하면 위쪽으로 엽니다. |
| 닫기 | 항목 선택, Esc, 바깥 클릭. 바깥 클릭은 아래 위젯에 전달되지 않습니다. |
| 단축키 | 메뉴에 표시되지만 메뉴가 닫혀 있을 때는 동작하지 않습니다 |

## 수정자

### enabled

```cpp
bool agree = false;
std::string notes;
ui.add(
    column(
        checkbox("Agree", agree),
        textarea("Notes", notes),
        button("Send").enabled(agree),
        button("Clear")
            .enabled([&] { return !notes.empty(); })
            .onClick([&] { notes.clear(); }),
        button("Print").enabled(false)
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `widget.enabled(bool&)`, `enabled(bool&, widget)` | 변수가 `false`인 동안 위젯과 하위 위젯을 비활성화합니다 |
| `widget.enabled(bool)`, `enabled(bool, widget)` | 상태를 주어진 값으로 고정합니다. `false`이면 위젯과 하위 위젯을 비활성화합니다. |
| `widget.enabled(condition)`, `enabled(condition, widget)` | 조건이 `false`를 반환하는 동안 위젯과 하위 위젯을 비활성화합니다. 조건은 인자 없이 `bool`을 반환하는 함수입니다. |

변수를 넘기면 상태가 변수에 바인딩됩니다. `false`, `true`, `a && b` 같은 값은 위젯을 만들 때 한 번만 읽으므로, 이후 `a`나 `b`가 바뀌어도 상태는 바뀌지 않습니다. 조건은 창을 그릴 때와 입력·단축키를 처리할 때마다 호출하므로 이후 변경이 반영됩니다. 조건은 짧게 작성하고 부수 효과가 없어야 합니다.

같은 위젯에서 `.enabled()`를 다시 호출하면 이전 설정을 대체합니다.

비활성화된 위젯에는 `:disabled` 의사 클래스가 적용되며, 입력을 받지 않고 Tab 포커스에서 제외됩니다. 비활성화된 메뉴 `item`과 `menu`는 단축키에도 반응하지 않습니다.

### style

```cpp
ui.add(column(label("Title"), button("OK", [] {})).style("card #main"));
```

| 시그니처 | 설명 |
|---|---|
| `widget.style(names)`, `style(names, widget)` | 공백으로 구분한 이름을 위젯에 지정합니다. `#`으로 시작하는 이름은 ID로서 `#name` 선택자와 일치하고, 그 밖의 이름은 클래스로서 `.name` 선택자와 일치합니다. |

## 아이콘과 이미지

### icon

```cpp
ui.add(
    row(
        icon("save"),
        icon("warning").style("big"),
        icon("assets/logo.svg"),
        icon("assets/logo.png")
    )
);
```

| 시그니처 | 설명 |
|---|---|
| `icon(name)` | 기본 아이콘 |
| `icon(path)` | SVG, PNG, JPEG 파일. `.`, `/`, `\`가 포함된 문자열은 경로로 처리합니다. |

아이콘은 단독 위젯으로 사용하거나, `button`, `item`, `tab`, `toggle`, `collapse`의 첫 번째 인자로 사용합니다.

| 분류 | 기본 아이콘 이름 |
|---|---|
| 파일 | `file` `file-new` `folder` `folder-open` `save` `download` `upload` |
| 편집 | `copy` `cut` `paste` `undo` `redo` `edit` `trash` |
| 동작 | `plus` `minus` `close` `check` `search` `refresh` `settings` `filter` `sort` |
| 방향 | `arrow-up` `arrow-down` `arrow-left` `arrow-right` `chevron-up` `chevron-down` `chevron-left` `chevron-right` |
| 상태 | `info` `warning` `error` `success` `help` |
| 기타 | `menu` `more` `home` `user` `lock` `unlock` `eye` `eye-off` |

| 항목 | 규칙 |
|---|---|
| 기본 아이콘 파일 | 저장소의 `assets/icons/*.svg`입니다. 24×24 격자, 선 두께 1.5, 둥근 끝으로 그렸습니다. 라이브러리에 컴파일되므로 런타임에 아이콘 파일이 필요하지 않습니다. |
| 색상 | SVG 아이콘은 텍스트 색상을 사용합니다. PNG와 JPEG는 원래 색상을 유지합니다. |
| SVG 지원 범위 | path, line, rect, circle, ellipse, polygon, polyline과 stroke, fill. SVG 안의 텍스트와 이미지는 그리지 않으며, 그라데이션은 텍스트 색상으로 그립니다. |
| 오류 | 알 수 없는 이름이나 읽을 수 없는 파일은 아이콘 크기만큼 빈 공간으로 남습니다. `ui.iconError()`가 한 줄에 하나씩 반환합니다. |
| 상대 경로 | 현재 폴더, 실행 파일이 있는 폴더 순서로 검색합니다 |

### image

```cpp
std::string path = "assets/logo.png";
ui.add(column(image("assets/logo.png"), image(path)));
```

| 시그니처 | 설명 |
|---|---|
| `image(path)` | PNG 또는 JPEG 파일을 표시합니다 |
| `image(std::string&)` | 변수가 바뀌면 파일을 다시 불러옵니다 |

읽을 수 없는 파일은 아무것도 표시하지 않습니다.

## 창 구성 요소

### title bar

```cpp
std::string search;
ui.setTitleBar(titleBar(label("My app"), input("Search", search)));
```

| 코드 | 제목 표시줄 |
|---|---|
| `setTitleBar` 호출 없음 | 시스템 제목 표시줄 |
| `setTitleBar(titleBar())` | 창 제목을 표시하는 기본 제목 표시줄 |
| `setTitleBar(titleBar(widgets...))` | 지정한 위젯으로 구성한 제목 표시줄 |
| `setTitleBar(nullptr)` | 시스템 제목 표시줄로 되돌립니다 |

최소화, 최대화, 닫기 버튼은 오른쪽에 추가됩니다. `resizable = false`로 만든 창에는 최대화 버튼이 없습니다. 빈 영역이나 레이블을 끌면 창이 이동하고, 가장자리를 끌면 창 크기가 바뀝니다. 모서리와 그림자는 [CSS](style.ko.md#window)로 지정합니다.

### menu bar

```cpp
bool dark = false;
std::vector<std::string> recent{"a.txt", "b.txt"};
std::string opened;

ui.setMenuBar(
    menuBar(
        menu(
            "File",
            item("New")
                .shortcut("Ctrl+N")
                .onClick([&] { opened.clear(); }),
            menu(
                "Recent",
                items(recent, [&](const std::string& path) { opened = path; })
            ),
            separator(),
            item("Quit").onClick([&] { ui.close(); })
        ),
        menu("View", check("Dark", dark).shortcut("Ctrl+D"))
    )
);
```

| 함수 | 설명 |
|---|---|
| `menuBar(widgets...)` | `setMenuBar`에 전달할 메뉴 표시줄입니다. `menu` 외에 `button`, `combo`, `label`, `spacer()` 같은 위젯도 받습니다. |
| `menu(title, entries...)` | 메뉴. 메뉴 안에 두면 하위 메뉴가 됩니다. |
| `item(text)`, `item(text, shortcut)` | 콜백이 없는 항목입니다. `.onClick()`으로 콜백을 추가합니다. |
| `item(text, callback)` | 콜백을 호출하는 항목 |
| `item(text, shortcut, callback)` | 단축키가 있는 항목 |
| `item(...).icon(...)`, `item(icon(...), text[, shortcut], callback)` | 텍스트 앞에 [아이콘](#icon)이 있는 항목. 메뉴의 일부 항목에 아이콘이 있으면 모든 항목의 텍스트를 같은 위치에 정렬합니다. |
| `check(text, bool&)`, `check(text, shortcut, bool&)` | 변수를 반전하는 항목 |
| `check(text, true)`, `check(text, shortcut, true)` | 값을 직접 보관하는 항목. [`Check`](#값을-가지는-위젯)를 반환합니다. |
| `item(...).shortcut(keys)`, `check(...).shortcut(keys)` | 단축키 텍스트와 키를 함께 지정합니다. 인자로 준 단축키를 대체하며, 빈 문자열을 주면 단축키를 제거합니다. |
| `items(std::vector<std::string>&, callback)` | 문자열마다 항목을 하나씩 만듭니다. 콜백은 `std::function<void(const std::string&)>`이며 해당 문자열을 받습니다. |
| `items(std::vector<std::string>&)` | 콜백 없이 같은 항목을 만듭니다. 콜백은 `ui.on(name, callback)`으로 추가합니다. 문자열 안의 `&`는 그대로 표시합니다. |
| `separator()` | 구분선 |

```cpp
int heading = 0;
std::vector<std::string> headings{"Body", "Title"};
ui.setMenuBar(
    menuBar(
        menu("File", item("Quit").onClick([&] { ui.close(); })),
        combo(heading, headings),
        button("B"),
        spacer(),
        button(icon("settings"))
    )
);
```

`menu`가 아닌 위젯은 왼쪽부터 순서대로 배치하며 세로 가운데에 정렬합니다. 메뉴가 열린 상태에서 포인터를 올려도 다른 메뉴가 열리지 않으며, Tab 포커스를 받지 않습니다.

단축키는 수정 키(`Ctrl`, `Shift`, `Alt`) 0개 이상과 키 하나를 `+`로 연결해 지정합니다. 예: `Ctrl+Shift+S`. 이름은 대소문자를 구분하지 않으며 공백은 무시합니다. macOS에서는 Command 키가 `Ctrl`로 동작합니다. 대화 상자가 열려 있는 동안 단축키는 동작하지 않습니다.

| 키 | 이름 |
|---|---|
| 문자와 숫자 | `A`~`Z`, `0`~`9` |
| 기능 키 | `F1`~`F12` |
| 더하기 | `Plus`, `+`. `Ctrl++`는 `Ctrl+Plus`와 같습니다. Shift 여부와 관계없이 `=` 키와 숫자 키패드 `+`에 반응합니다. |
| 빼기 | `Minus`, `-`. `-` 키와 숫자 키패드 `-`에 반응합니다. |
| 기타 키 | `Esc`, `Escape`, `Enter`, `Tab`, `Backspace`, `Del`, `Delete`, `Insert`, `Space`, `Left`, `Right`, `Up`, `Down`, `Home`, `End`, `PageUp`, `PageDown`, `=`, `,`, `.`, `/` |

메뉴 표시줄에 `Ctrl+Plus`와 `Ctrl+Shift+Plus`가 함께 있으면 Ctrl+Shift+=는 Shift가 있는 항목을 실행합니다.

메뉴에는 단축키 텍스트를 지정한 그대로 표시합니다. 읽을 수 없는 단축키는 동작하지 않으며, `ui.shortcutError()`가 항목 텍스트와 함께 한 줄에 하나씩 반환합니다.

```cpp
bool saved = false;
bool wrap = true;
ui.setMenuBar(
    menuBar(
        menu(
            "&File",
            item("&Save", [&] { saved = true; }),
            item("Save && E&xit", [&] { ui.close(); })
        ),
        menu("&View", check("&Wrap", wrap))
    )
);
```

`menu`, `item`, `check`의 텍스트에서 `&`는 바로 뒤 글자를 액세스 키로 지정합니다. `&`는 화면에 표시하지 않습니다.

| 항목 | 규칙 |
|---|---|
| 텍스트 | `&&`는 `&` 하나로 표시합니다. 뒤에 공백이 오거나 맨 끝에 있는 `&`는 그대로 표시합니다. 첫 번째 `&`만 키를 지정합니다. |
| 키 | 영문자 `A`~`Z`와 숫자 `0`~`9`입니다. 그 밖의 글자는 밑줄만 그리고 키는 지정하지 않습니다. |
| Alt+키 | 그 키를 가진 메뉴 표시줄의 메뉴를 엽니다 |
| 왼쪽 Alt만 누름 | 누르고 있는 동안 밑줄을 표시합니다. 눌렀다 떼면 밑줄이 유지되고, 그 상태에서는 Alt 없이 키만 눌러도 메뉴가 열립니다. Esc, 클릭, Alt를 다시 누르면 밑줄이 사라집니다. |
| 열린 메뉴 | 키를 누르면 그 키를 가진 항목을 실행하거나 하위 메뉴를 엽니다. 컨텍스트 메뉴에서도 같습니다. |
| 우선순위 | 같은 키 조합의 단축키가 있으면 단축키를 실행합니다 |
| 오른쪽 Alt | 한국어 키보드에서 한/영 키이므로 사용하지 않습니다 |
| 대화 상자 | 대화 상자가 열려 있는 동안에는 액세스 키가 동작하지 않습니다 |

### status bar

```cpp
int line = 1;
ui.setStatusBar(
    statusbar("Line ", line, label("UTF-8"), button("Bell", [] {}))
);
```

| 시그니처 | 설명 |
|---|---|
| `statusbar(text and widgets...)` | 창 아래쪽에 고정된 행. 연속한 텍스트 인자는 하나의 레이블이 됩니다. |
| `ui.setStatusBar(bar)` | 상태 표시줄을 지정합니다. `statusbar`가 아닌 위젯은 `statusbar`로 감쌉니다. |
| `ui.setStatusBar(nullptr)` | 상태 표시줄을 제거합니다 |

창 내용은 남은 높이를 차지합니다. 상태 표시줄 안의 위젯은 창 내용 다음에 포커스를 받습니다. 상태 표시줄 안에 있는 위젯의 콜백에서 `setStatusBar`를 호출하지 않습니다.

## Ui 함수

| 함수 | 설명 |
|---|---|
| `void add(NodePtr widget)` | 창 내용에 위젯을 추가합니다 |
| `void setTitleBar(NodePtr bar)` | [제목 표시줄](#title-bar)을 지정합니다 |
| `void setMenuBar(NodePtr bar)` | [메뉴 표시줄](#menu-bar)을 지정합니다 |
| `void setStatusBar(NodePtr bar)` | [상태 표시줄](#status-bar)을 지정합니다 |
| `void setFont(const Font& font, int size = 16)`, `void setBoldFont(const Font& font)` | [글꼴](usage.ko.md#글꼴과-이미지)을 지정합니다 |
| `setStyle`, `loadStyle`, `watchStyle`, `styleError` | [스타일을 불러옵니다](style.ko.md#스타일-불러오기) |
| `void every(int milliseconds, std::function<void()> callback)` | [타이머](usage.ko.md#타이머)를 시작합니다 |
| `toast(text...)`, `toast(text..., duration)` | [토스트 알림](#toast)을 표시합니다 |
| `openFile`, `openFiles`, `saveFile`, `openFolder` | [파일 대화 상자](#file-dialogs)를 엽니다 |
| `const std::string& iconError() const` | 찾지 못했거나 읽지 못한 아이콘을 한 줄에 하나씩 반환합니다 |
| `const std::string& shortcutError() const` | 읽지 못한 메뉴 단축키를 한 줄에 하나씩 반환합니다 |
| `void run()` | 창이 닫히거나 `close()`가 호출될 때까지 이벤트를 처리합니다. `App::open`이 반환한 `Ui`에서는 [`App::run()`](usage.ko.md#여러-창)을 호출합니다. |
| `void close()` | `run()`을 종료합니다. `App`에서는 이 창만 닫습니다. |
| `void onClose(std::function<void()> callback)` | 창이 닫힐 때 한 번 호출됩니다 |
| `void onCloseRequest(std::function<bool()> callback)` | 창을 [닫을지](usage.ko.md#창-닫기) 정합니다 |
| `void post(std::function<void()> callback)`, `Poster poster() const` | [다른 스레드](usage.ko.md#수명과-스레드)에서 메인 스레드로 콜백을 넘깁니다 |
| `ask(text, buttons, callback)` | [메시지 상자](#ask)를 표시합니다 |
| `void onDrop(std::function<void(const std::vector<std::string>&)> callback)` | [끌어다 놓은 파일](#drag-and-drop)을 받습니다 |
| `clipboard`, `setClipboard` | [클립보드](#clipboard)의 텍스트 |
| `windowState`, `restoreWindowState` | [창 위치와 크기](#window-state) |
| `find`, `on`, `idError` | [id](#id) |
| `App& app() const` | 이 창을 연 `App`입니다. `App::open`으로 만들지 않은 `Ui`에서는 `std::logic_error`를 던집니다. |
| `bool openNew()` | [같은 종류의 창](usage.ko.md#여러-창)을 하나 더 엽니다 |
| `void inspect(bool on)` | [위젯 살펴보기](#inspector)를 표시합니다 |

`handle`, `paint`, `needsRedraw`, `drawList`, `cursor`, `setClock`은 이 라이브러리의 테스트에서 사용하는 함수이며 버전에 따라 바뀔 수 있습니다.

### toast

```cpp
using namespace std::chrono_literals;
int count = 3;
ui.add(
    button("Save", [&] {
        ui.toast("Saved");
        ui.toast("Cleaned ", count, " files", 6s);
    })
);
```

| 시그니처 | 설명 |
|---|---|
| `ui.toast(text...)` | 오른쪽 아래에 메시지를 3초 동안 표시합니다 |
| `ui.toast(text..., duration)` | 마지막 인자인 `std::chrono::duration`으로 표시 시간을 지정합니다 |
| `ui.showToast(std::string text, double milliseconds = 3000)` | 위와 같으며 문자열과 숫자를 받습니다 |

| 항목 | 규칙 |
|---|---|
| 텍스트 | 토스트 알림을 만들 때 한 번 평가합니다 |
| 쌓기 | 새 알림은 아래쪽에 추가됩니다. 최대 5개까지 표시하며 오래된 알림부터 제거합니다. |
| 포인터 | 포인터가 올라가 있는 알림은 닫히지 않으며, 포인터가 벗어나고 1초 뒤에 닫힙니다 |
| 클릭 | 알림을 닫습니다. 클릭은 아래 위젯에 전달되지 않습니다. |
| 위치 | 상태 표시줄 위 |

### file dialogs

```cpp
std::string chosen;
ui.add(
    column(
        button("Open", [&] {
            ui.openFile(
                {{"Images", "png;jpg"}, {"All files", "*"}},
                [&](const std::string& path) { chosen = path; }
            );
        }),
        button("Open several", [&] {
            ui.openFiles([&](const std::vector<std::string>& paths) {
                chosen = std::to_string(paths.size());
            });
        }),
        button("Save", [&] {
            ui.saveFile(
                {{"Text", "txt"}},
                "memo.txt",
                [&](const std::string& path) { chosen = path; }
            );
        }),
        button("Folder", [&] {
            ui.openFolder([&](const std::string& path) { chosen = path; });
        }),
        label("Chosen: ", chosen)
    )
);
```

| 함수 | 설명 |
|---|---|
| `openFile(callback)`, `openFile(filters, callback)` | 파일 하나를 선택합니다. 콜백은 경로를 받습니다. |
| `openFiles(callback)`, `openFiles(filters, callback)` | 파일 여러 개를 선택합니다. 콜백은 경로 목록을 받습니다. |
| `saveFile(callback)`, `saveFile(name, callback)`, `saveFile(filters, name, callback)` | 저장할 위치를 선택합니다. `name`은 제안할 파일 이름입니다. |
| `openFolder(callback)` | 폴더 하나를 선택합니다 |

| 매개변수 | 타입 |
|---|---|
| `filters` | `std::vector<FileFilter>` |
| `name` | `std::string` |
| `callback` | `std::function<void(const std::string&)>`, `openFiles`는 `std::function<void(const std::vector<std::string>&)>` |

```cpp
struct FileFilter {
    std::string name;
    std::string pattern;
};
```

| 항목 | 규칙 |
|---|---|
| 패턴 | 확장자를 `;` 또는 `,`로 구분합니다. `png;jpg`, `*.png`, `*`를 사용할 수 있습니다. |
| 결과 | 경로는 UTF-8입니다. 취소하거나 대화 상자를 열 수 없으면 빈 문자열 또는 빈 목록을 전달합니다. |
| 호출 시점 | 함수는 즉시 반환됩니다. 대화 상자가 열려 있는 동안에도 창은 계속 동작합니다. |
| 스레드 | 콜백은 `run()` 안에서 메인 스레드로 호출됩니다 |
| 수명 | 콜백에서 사용하는 변수는 콜백이 호출될 때까지 유지되어야 합니다 |

| 플랫폼 | 대화 상자 |
|---|---|
| Windows | 시스템 대화 상자 |
| Linux | XDG desktop portal 또는 `zenity`. 둘 다 없으면 빈 결과를 전달합니다. |
| macOS | 시스템 대화 상자. 테스트하지 않았습니다. |

### ask

```cpp
std::string text;
ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int picked) {
    if (picked == 0) writeText("memo.txt", text);
    if (picked != 2) ui.close();
});
```

| 시그니처 | 설명 |
|---|---|
| `void ask(std::string text, std::vector<std::string> buttons, std::function<void(int picked)> callback = nullptr)` | 문자열마다 버튼이 하나씩 있는 메시지 상자를 표시합니다. 콜백은 고른 버튼의 번호를 받습니다. |

| 항목 | 규칙 |
|---|---|
| 키 | 포커스가 첫 번째 버튼에서 시작하므로 Enter는 첫 번째 버튼을 고릅니다. Esc는 마지막 버튼을 고릅니다. |
| 닫기 버튼 | Esc와 같습니다 |
| 버튼 없음 | `OK` 버튼 하나를 표시합니다 |
| 시점 | 바로 반환합니다. 콜백은 상자가 닫힌 뒤 호출되므로 그 안에서 `ask`나 `close`를 다시 호출할 수 있습니다. |
| 여러 개 | 상자가 열려 있는 동안 새로 연 상자는 위에 표시됩니다 |
| 창 닫기 | 상자가 열려 있는 동안 닫기 버튼과 Alt+F4는 동작하지 않습니다. `ui.close()`는 동작합니다. |
| 스타일 | `dialog.ask`, `dialog.ask .message`, `dialog.ask .buttons`, `dialog.ask button.default`(첫 번째 버튼) |

### drag and drop

```cpp
std::string dropped;
ui.add(
    label("Drop an image here")
        .style("drop-zone")
        .onDrop([&](const std::vector<std::string>& paths) { dropped = paths.front(); })
);
ui.onDrop([&](const std::vector<std::string>& paths) { ui.toast(paths.size(), " files"); });
```

| 함수 | 설명 |
|---|---|
| `.onDrop(callback)` | 위젯에 놓은 파일의 경로로 콜백을 호출합니다 |
| `void Ui::onDrop(callback)` | `onDrop`이 있는 위젯이 없는 곳에 파일을 놓으면 호출합니다 |

| 항목 | 규칙 |
|---|---|
| 콜백 | `std::function<void(const std::vector<std::string>&)>`입니다. 경로는 UTF-8이고 파일이나 폴더마다 하나씩이며, 비어 있는 경우는 없습니다. |
| 대상 | 포인터 아래에서 `onDrop`이 있는 가장 안쪽 위젯입니다. 비활성화된 위젯은 건너뜁니다. |
| 대화 상자 | 대화 상자가 열려 있는 동안에는 그 안의 위젯만 파일을 받으며 `Ui::onDrop`은 호출되지 않습니다 |
| 텍스트 | 끌어다 놓은 텍스트는 무시합니다 |

### clipboard

| 함수 | 설명 |
|---|---|
| `std::string clipboard() const` | 시스템 클립보드의 텍스트를 UTF-8로 반환합니다. 텍스트가 없으면 빈 문자열입니다. |
| `void setClipboard(const std::string& text)` | 텍스트를 시스템 클립보드에 넣습니다 |

### window state

```cpp
std::string state;
if (readText("window.txt", state)) ui.restoreWindowState(state);
ui.onClose([&] { writeText("window.txt", ui.windowState()); });
```

| 함수 | 설명 |
|---|---|
| `std::string windowState() const` | 창의 위치, 크기, 최대화 여부를 `120 80 900 600 0` 같은 텍스트로 반환합니다 |
| `bool restoreWindowState(const std::string& state)` | `windowState()`가 반환한 텍스트를 적용합니다. 읽을 수 없는 텍스트면 아무것도 바꾸지 않고 `false`를 반환합니다. |

| 항목 | 규칙 |
|---|---|
| 형식 | `x y width height maximized` 순서의 정수를 공백으로 구분합니다. `maximized`는 `0` 또는 `1`입니다. |
| 최대화 | 위치와 크기는 최대화하기 전 창의 값입니다 |
| 없는 모니터 | 창의 윗부분이 어느 모니터에도 보이지 않으면 주 모니터의 가운데에 엽니다 |
| 크기 | 모니터의 사용 가능 영역보다 크면 그 영역에 맞게 줄입니다 |

### inspector

```cpp
ui.inspect(true);
```

| 항목 | 규칙 |
|---|---|
| 표시 | 포인터 아래 위젯에 테두리를 그리고, 선택자 경로, 위치와 크기, padding, border, 글자 크기, 색, 그 위젯에 맞는 CSS 규칙을 우선순위가 높은 것부터 패널에 표시합니다 |
| 규칙 | 규칙마다 파일과 줄 번호를 표시합니다. 기본 스타일의 규칙에는 `built-in`을 표시합니다. |
| F12 | `inspect(true)`를 호출한 뒤에는 F12로 패널을 숨기고 표시합니다. `inspect(true)`를 호출하지 않으면 F12는 프로그램에 전달됩니다. |
| `inspect(false)` | 패널을 숨기고 F12를 프로그램에 돌려줍니다 |
| 입력 | F12를 제외한 클릭과 키는 그대로 위젯에 전달됩니다 |
