cmake_minimum_required(VERSION 3.21)
project(cx_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fail early with a readable message instead of dozens of errors about std::expected.
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("#include <expected>
int main() { std::expected<int, int> e = 1; return *e - 1; }" CX_GUI_HAS_STD_EXPECTED)
if(NOT CX_GUI_HAS_STD_EXPECTED)
  message(FATAL_ERROR "cx::gui needs std::expected (C++23): GCC 13+ or Clang 19+. "
                      "Found ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}.")
endif()
if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Examples and tests are built only when this is the top-level project, so adding it with
# add_subdirectory() to a bigger build brings in just the libraries.
option(CX_GUI_BUILD_EXAMPLES "Build examples" ${PROJECT_IS_TOP_LEVEL})
option(CX_GUI_BUILD_TESTS "Build tests" ${PROJECT_IS_TOP_LEVEL})
option(CX_GUI_BUILD_SDL2 "Build the SDL2 backend if SDL2 is found" ON)

# ---- core: no platform or GPU dependencies.  Link with cx::gui
add_library(cx_gui
  src/font.cpp
  src/draw.cpp
  src/style.cpp
  src/theme.cpp
  src/context.cpp
  src/widgets.cpp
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
  if(TARGET cx_gui_sdl2)
    add_executable(cx_gui_demo examples/sdl_demo.cpp)
    target_include_directories(cx_gui_demo PRIVATE examples)
    target_compile_definitions(cx_gui_demo PRIVATE CX_GUI_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")
    target_link_libraries(cx_gui_demo PRIVATE cx_gui_sdl2 cx_gui_gl)
  endif()
endif()

if(CX_GUI_BUILD_TESTS)
  enable_testing()
  add_executable(cx_gui_test_core tests/test_core.cpp)
  target_include_directories(cx_gui_test_core PRIVATE examples)
  target_link_libraries(cx_gui_test_core PRIVATE cx_gui_software)
  add_test(NAME cx_gui_core COMMAND cx_gui_test_core)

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
