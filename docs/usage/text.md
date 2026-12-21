[English](text.md) | [한국어](text.ko.md)

[Documentation](../index.md) / Usage

# Fonts and text input

Loading fonts, single-line and multi-line text input, keyboard shortcuts and undo.
For developers who build a UI with gui.

## Contents

- [Fonts](#fonts)
- [Text input](#text-input)
- [Keyboard and mouse](#keyboard-and-mouse)
- [Undo and redo](#undo-and-redo)
- [IME composition](#ime-composition)

## Fonts

```cpp
cx::gui::Context ui;
ui.fonts.addFontFromFile("DejaVuSans.ttf");
ui.fonts.addFontFromFile("NanumGothic.ttf");
```

The library does not include a font.
`addFontFromFile(path)` loads a `.ttf` or `.otf` file, and `addFontFromMemory(data, size)` loads a font from memory.
Both return `false` if the font cannot be loaded.

- Load at least one font before the first frame. `ui.fonts.hasFonts()` reports whether a font is loaded.
- Fonts form a fallback chain. The first font that contains a glyph is used for it.
- Add a font that has Hangul glyphs to display Korean text.
- Glyphs are rasterized when they are first used, so any size and any code point that the fonts contain can be displayed.

## Text input

```cpp
std::string name;
std::string notes;
std::string code;

ui.inputText("Name", name);
ui.inputMultiline("##notes", notes, {.width = -1, .height = 80});
ui.inputMultiline("##code", code, {.width = -1, .height = 150, .wrap = false});
```

| Widget | Description |
|---|---|
| `inputText` | Single-line input |
| `inputMultiline` | Multi-line input. Long lines wrap at word boundaries |

Both return `true` when the text changes.

- `.wrap = false` turns wrapping off in `inputMultiline`. The input scrolls sideways instead, which suits code.
- A word that is wider than the field breaks between characters.
- The text after `##` in a label is not displayed. It only tells apart widgets that have the same label, as in `"##notes"`.
- The selection color is the `selection` property. See [Styles](styles.md#properties).

## Keyboard and mouse

| Action | Keys |
|---|---|
| Select a word | Double-click |
| Select a paragraph | Triple-click. In a single-line input, this selects all text |
| Extend the selection | `Shift`+click, `Shift`+arrow keys |
| Select all, copy, cut, paste | `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` |
| Undo, redo | `Ctrl+Z`, `Ctrl+Shift+Z` or `Ctrl+Y` |
| Move by word | `Ctrl+Left`, `Ctrl+Right` |
| Delete by word | `Ctrl+Backspace`, `Ctrl+Delete` |
| Start or end of the line | `Home`, `End` |
| Start or end of the text | `Ctrl+Home`, `Ctrl+End` |

- On macOS, `Cmd` takes the place of `Ctrl`.
- Pasting into a single-line input replaces newlines and tabs with spaces.
- In a multi-line input, `Up` and `Down` keep the horizontal position.
- On a wrapped line, `Home` and `End` act on the displayed line.
- Copied text contains no newlines that wrapping added.

## Undo and redo

- Consecutive typing, or consecutive Backspace and Delete, is one undo step.
- A pause longer than 1.5 s or a caret move starts a new step.
- Undo restores the selection.
- The history keeps 200 steps.
- The history is discarded when the application changes the text itself.

## IME composition

The text that the IME is composing is drawn underlined at the caret.
While composing, the IME handles the editing keys.

The backend must start the platform text input and forward the composing text.
See [Custom backends](../backends/custom.md#input-and-ime).
