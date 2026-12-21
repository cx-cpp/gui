[English](index.md) | [한국어](index.ko.md)

[README](../README.md) / Documentation

# Documentation

The documents are grouped by reader.
Start with the README to install the library and run the first example.

## Contents

- [Using the library](#using-the-library)
- [Backends](#backends)
- [Developing the library](#developing-the-library)
- [Limitations](#limitations)

## Using the library

For developers who build a UI with gui.

- [Windows and scrolling](usage/windows.md): windows, child regions, list boxes and scrolling.
- [Fonts and text input](usage/text.md): fonts, single-line and multi-line input, keyboard shortcuts and undo.
- [Styles](usage/styles.md): CSS rules, C++ style calls and the property reference.

## Backends

For developers who connect gui to a window system or a renderer.

- [SDL backend](backends/sdl.md): window, input, IME, clipboard and cursor through SDL3 or SDL2.
- [OpenGL backend](backends/opengl.md): drawing `DrawData` with OpenGL 3.3 core or OpenGL ES 3.0.
- [Custom backends](backends/custom.md): the data a backend receives and the input it must provide.

## Developing the library

For developers who change this repository.

- [Build and test](development/build-and-test.md): build, tests, demos, screenshots and CMake options.
- [Source layout](development/source-layout.md): directories, source files and naming.

## Limitations

- [Limitations](limitations.md): features that are not available.
