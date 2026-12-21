[English](limitations.md) | [한국어](limitations.ko.md)

[README](../README.md) / Limitations

# Limitations

Features that gui does not provide.
For developers who decide whether gui fits a project.

## Widgets

- Images are not supported.
- A menu has one level, and only one popup is open at a time.
- Tables do not sort, resize their columns or keep the header in view while scrolling.
- A tab bar does not scroll when the tabs do not fit.
- Accessibility is not supported.

## Text

- The UI does not draw the IME candidate window. The platform draws it.
- Word wrap is recalculated every frame, so very long text can be slow.
- Right-to-left text is not supported.
- Text is not scaled for HiDPI displays and looks soft.

## Rendering

- OpenGL is the only GPU renderer. Other graphics APIs need a [custom backend](usage.md#custom-backends).
- The font atlas has a fixed size of 1024 x 1024.

## Other

- There is no built-in default font.
- There is no C API.
