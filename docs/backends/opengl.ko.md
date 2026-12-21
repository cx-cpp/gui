[English](opengl.md) | [한국어](opengl.ko.md)

[문서](../index.ko.md) / 백엔드

# OpenGL 백엔드

OpenGL 3.3 core 또는 OpenGL ES 3.0으로 `DrawData`를 그립니다.
OpenGL로 UI를 그리는 개발자를 위한 문서입니다.

## 목차

- [개요](#개요)
- [예제](#예제)
- [참조](#참조)

## 개요

`cx::gui::gl::Renderer`(`<cx/gui/backend/opengl.h>`, CMake 타깃 `cx::gui_gl`)는 코어의 `DrawData`를 그립니다.

- 헤더에 OpenGL 헤더가 필요 없고, 타깃은 OpenGL 라이브러리에 링크하지 않습니다.
- 애플리케이션이 함수 로더를 `init`에 전달합니다.
- 렌더러는 바인딩된 프레임버퍼에 그리고, 변경한 OpenGL 상태를 복원합니다.
  엔진의 기존 프레임 중간에서 호출해도 됩니다.

## 예제

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* name) { return (void*)SDL_GL_GetProcAddress(name); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

SDL 창에서는 렌더러 없이 백엔드를 사용합니다.
[다른 렌더러로 그리기](sdl.ko.md#다른-렌더러로-그리기)를 참고하세요.

## 참조

| 함수 | 설명 |
|---|---|
| `init(get_proc, options)` | 셰이더와 버퍼를 만듭니다. GL 컨텍스트가 현재 상태여야 합니다.<br>함수가 없거나 셰이더가 실패하면 `false`를 반환하며, 이유는 `error()`에 있습니다 |
| `render(data, atlas, fb_width, fb_height)` | 바인딩된 프레임버퍼에 그립니다. 프레임버퍼 크기를 픽셀 단위로 전달합니다 |
| `shutdown()` | GL 객체를 해제합니다. 컨텍스트가 아직 유효해야 합니다.<br>소멸자도 호출하므로, 그때 컨텍스트가 없을 수 있다면 직접 호출합니다 |
| `ready()` | `init`이 성공한 뒤에는 `true`입니다 |

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `glsl_version` | `"#version 330 core"` | 셰이더 헤더. OpenGL ES에서는 `"#version 300 es"`를 사용합니다 |
| `linear_filter` | `false` | 폰트 아틀라스의 선형 샘플링.<br>최근접 샘플링은 1배율에서 글자가 선명하고 소프트웨어 렌더러와 일치합니다. 프레임버퍼가 UI보다 크면 선형 샘플링이 더 부드럽습니다 |

- UI는 창 좌표로 동작합니다. `render`는 `data.display_size`를 프레임버퍼 전체에 대응시키므로 HiDPI에서도 추가 스케일링이 필요 없습니다.
- `get_proc`에는 `SDL_GL_GetProcAddress`, `glfwGetProcAddress`, `eglGetProcAddress` 등 `void* (*)(const char*)` 형식의 함수를 사용합니다.
- 출력은 소프트웨어 렌더러와 일치하며, `cx_gui_test_gl`이 이를 검사합니다. [빌드와 테스트](../development/build-and-test.ko.md#테스트)를 참고하세요.
