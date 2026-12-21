[English](index.md) | [한국어](index.ko.md)

[README](../README.ko.md) / 문서

# 문서

문서는 독자별로 나뉘어 있습니다.
라이브러리 설치와 첫 예제 실행은 README에서 시작합니다.

## 목차

- [라이브러리 사용](#라이브러리-사용)
- [백엔드](#백엔드)
- [라이브러리 개발](#라이브러리-개발)
- [제한 사항](#제한-사항)

## 라이브러리 사용

gui로 UI를 만드는 개발자를 위한 문서입니다.

- [창과 스크롤](usage/windows.ko.md): 창, 하위 영역, 리스트 박스, 스크롤.
- [폰트와 텍스트 입력](usage/text.ko.md): 폰트, 한 줄 입력과 여러 줄 입력, 키보드 단축키, 실행 취소.
- [스타일](usage/styles.ko.md): CSS 규칙, C++ 스타일 호출, 속성 참조.

## 백엔드

gui를 윈도우 시스템이나 렌더러에 연결하는 개발자를 위한 문서입니다.

- [SDL 백엔드](backends/sdl.ko.md): SDL3 또는 SDL2를 통한 창, 입력, IME, 클립보드, 커서.
- [OpenGL 백엔드](backends/opengl.ko.md): OpenGL 3.3 core 또는 OpenGL ES 3.0으로 `DrawData` 그리기.
- [사용자 정의 백엔드](backends/custom.ko.md): 백엔드가 받는 데이터와 제공해야 하는 입력.

## 라이브러리 개발

이 저장소를 수정하는 개발자를 위한 문서입니다.

- [빌드와 테스트](development/build-and-test.ko.md): 빌드, 테스트, 데모, 스크린샷, CMake 옵션.
- [소스 구조](development/source-layout.ko.md): 디렉터리, 소스 파일, 이름 규칙.

## 제한 사항

- [제한 사항](limitations.ko.md): 제공하지 않는 기능.
