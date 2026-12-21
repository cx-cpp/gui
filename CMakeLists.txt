cmake_minimum_required(VERSION 3.21)
project(cx_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  # Sources are UTF-8 (tests and examples contain Korean string literals).  Without this MSVC reads
  # them in the system code page, e.g. CP949 on Korean Windows.
  add_compile_options(/utf-8)
endif()
if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Examples and tests are built only when this is the top-level project, so adding it with
# add_subdirectory() to a bigger build brings in just the libraries.
option(CX_GUI_BUILD_EXAMPLES "Build examples" ${PROJECT_IS_TOP_LEVEL})
option(CX_GUI_BUILD_TESTS "Build tests" ${PROJECT_IS_TOP_LEVEL})
option(CX_GUI_BUILD_SDL3 "Build the SDL3 backend if SDL3 is found" ON)
option(CX_GUI_BUILD_SDL2 "Build the SDL2 backend if SDL2 is found" ON)

# ---- core: no platform or GPU dependencies.  Link with cx::gui
add_library(cx_gui
  src/font.cpp
  src/draw.cpp
  src/style.cpp
  src/theme.cpp
  src/context.cpp
  src/widgets.cpp
  src/widgets_ext.cpp
  src/scroll.cpp
  src/textedit.cpp)
add_library(cx::gui ALIAS cx_gui)
target_include_directories(cx_gui PUBLIC include PRIVATE src)
# SYSTEM: warnings inside the vendored stb headers are not ours to fix.
target_include_directories(cx_gui SYSTEM PRIVATE third_party)
if(MSVC)
  target_compile_options(cx_gui PRIVATE /W4)
else()
  target_compile_options(cx_gui PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# ---- CPU rasteriser backend (screenshots, tests, reference output).  cx::gui_software
add_library(cx_gui_software backends/software.cpp)
add_library(cx::gui_software ALIAS cx_gui_software)
target_include_directories(cx_gui_software SYSTEM PRIVATE third_party)
target_link_libraries(cx_gui_software PUBLIC cx_gui)

# ---- SDL3 window backend (optional, the current SDL).  cx::gui_sdl3
if(CX_GUI_BUILD_SDL3)
  find_package(SDL3 QUIET CONFIG)
  if(SDL3_FOUND)
    add_library(cx_gui_sdl3 backends/sdl3.cpp)
    add_library(cx::gui_sdl3 ALIAS cx_gui_sdl3)
    target_link_libraries(cx_gui_sdl3 PUBLIC cx_gui SDL3::SDL3)
  else()
    message(STATUS "SDL3 not found: skipping cx_gui_sdl3")
  endif()
endif()

# ---- SDL2 window backend (optional).  cx::gui_sdl2
if(CX_GUI_BUILD_SDL2)
  find_package(SDL2 QUIET)
  if(SDL2_FOUND)
    add_library(cx_gui_sdl2 backends/sdl2.cpp)
    add_library(cx::gui_sdl2 ALIAS cx_gui_sdl2)
    target_link_libraries(cx_gui_sdl2 PUBLIC cx_gui SDL2::SDL2)
  else()
    message(STATUS "SDL2 not found: skipping cx_gui_sdl2")
  endif()
endif()

# ---- OpenGL 3.3 core / ES 3.0 renderer. Needs no GL headers or libraries: the app passes a loader.  cx::gui_gl
add_library(cx_gui_gl backends/opengl.cpp)
add_library(cx::gui_gl ALIAS cx_gui_gl)
target_link_libraries(cx_gui_gl PUBLIC cx_gui)

if(CX_GUI_BUILD_EXAMPLES)
  add_executable(cx_gui_screenshot examples/screenshot.cpp)
  target_include_directories(cx_gui_screenshot PRIVATE examples)
  target_compile_definitions(cx_gui_screenshot PRIVATE CX_GUI_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")
  target_link_libraries(cx_gui_screenshot PRIVATE cx_gui_software)
  # The window demo.  cx_gui_demo uses SDL3 when it is available and SDL2 otherwise;
  # with both installed, cx_gui_demo_sdl2 is built as well.
  function(cx_gui_add_demo name backend sdl_version)
    add_executable(${name} examples/sdl_demo.cpp)
    target_include_directories(${name} PRIVATE examples)
    target_compile_definitions(${name} PRIVATE CX_GUI_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples"
                                               CX_GUI_DEMO_SDL${sdl_version}=1)
    target_link_libraries(${name} PRIVATE ${backend} cx_gui_gl)
    if(sdl_version EQUAL 2 AND TARGET SDL2::SDL2main)
      # On Windows SDL2 renames main() to SDL_main(); SDL2main provides the real entry point.
      # (SDL3 does this with the header-only SDL3/SDL_main.h, which the demo includes.)
      target_link_libraries(${name} PRIVATE SDL2::SDL2main)
    endif()
    if(WIN32)
      # Put SDL3.dll / SDL2.dll next to the executable so it starts by double-click.
      add_custom_command(TARGET ${name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${name}> $<TARGET_FILE_DIR:${name}>
        COMMAND_EXPAND_LISTS)
    endif()
  endfunction()
  if(TARGET cx_gui_sdl3)
    cx_gui_add_demo(cx_gui_demo cx_gui_sdl3 3)
    if(TARGET cx_gui_sdl2)
      cx_gui_add_demo(cx_gui_demo_sdl2 cx_gui_sdl2 2)
    endif()
  elseif(TARGET cx_gui_sdl2)
    cx_gui_add_demo(cx_gui_demo cx_gui_sdl2 2)
  endif()
endif()

if(CX_GUI_BUILD_TESTS)
  enable_testing()
  add_executable(cx_gui_test_core tests/test_core.cpp)
  target_include_directories(cx_gui_test_core PRIVATE examples)
  target_link_libraries(cx_gui_test_core PRIVATE cx_gui_software)
  add_test(NAME cx_gui_core COMMAND cx_gui_test_core)

  if(TARGET cx_gui_sdl3)
    add_executable(cx_gui_test_window tests/test_window.cpp)
    target_link_libraries(cx_gui_test_window PRIVATE cx_gui_sdl3)
    add_test(NAME cx_gui_window COMMAND cx_gui_test_window)
    set_tests_properties(cx_gui_window PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
  endif()

  # Headless OpenGL test (EGL pbuffer): compares the GL output with the CPU rasteriser.
  find_library(CX_GUI_EGL_LIB NAMES EGL)
  find_library(CX_GUI_GL_LIB NAMES GL OpenGL)
  find_path(CX_GUI_EGL_INC EGL/egl.h)
  find_path(CX_GUI_GL_INC GL/gl.h)
  if(CX_GUI_EGL_LIB AND CX_GUI_GL_LIB AND CX_GUI_EGL_INC AND CX_GUI_GL_INC)
    add_executable(cx_gui_test_gl tests/test_gl.cpp)
    target_include_directories(cx_gui_test_gl PRIVATE examples ${CX_GUI_EGL_INC} ${CX_GUI_GL_INC})
    target_link_libraries(cx_gui_test_gl PRIVATE cx_gui_gl cx_gui_software ${CX_GUI_EGL_LIB} ${CX_GUI_GL_LIB})
    add_test(NAME cx_gui_gl COMMAND cx_gui_test_gl)
  else()
    message(STATUS "EGL/OpenGL not found: skipping cx_gui_test_gl")
  endif()
endif()
