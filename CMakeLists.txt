cmake_minimum_required(VERSION 3.21)
project(cx_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL3 CONFIG REQUIRED)

add_library(cx_gui src/window.cpp src/renderer.cpp src/draw.cpp src/font.cpp src/ui.cpp src/input.cpp src/box.cpp src/css.cpp src/color.cpp src/motion.cpp src/image.cpp src/file.cpp)
add_library(cx::gui ALIAS cx_gui)
target_include_directories(cx_gui PUBLIC include)
target_include_directories(cx_gui SYSTEM PRIVATE third_party)
target_link_libraries(cx_gui PRIVATE SDL3::SDL3)
target_compile_options(cx_gui PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra>)

option(CX_GUI_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
if(CX_GUI_BUILD_TESTS)
  enable_testing()
  add_executable(cx_gui_test_window tests/test_window.cpp)
  target_link_libraries(cx_gui_test_window PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME window COMMAND cx_gui_test_window)
  set_tests_properties(window PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")

  add_executable(cx_gui_test_event tests/test_event.cpp)
  target_link_libraries(cx_gui_test_event PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME event COMMAND cx_gui_test_event)
  set_tests_properties(event PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")

  add_executable(cx_gui_test_ui tests/test_ui.cpp)
  target_link_libraries(cx_gui_test_ui PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME ui COMMAND cx_gui_test_ui)
  set_tests_properties(ui PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_layout tests/test_layout.cpp)
  target_link_libraries(cx_gui_test_layout PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME layout COMMAND cx_gui_test_layout)
  set_tests_properties(layout PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_menu tests/test_menu.cpp)
  target_link_libraries(cx_gui_test_menu PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME menu COMMAND cx_gui_test_menu)
  set_tests_properties(menu PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_text tests/test_text.cpp)
  target_link_libraries(cx_gui_test_text PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME text COMMAND cx_gui_test_text)
  set_tests_properties(text PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_input tests/test_input.cpp)
  target_link_libraries(cx_gui_test_input PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME input COMMAND cx_gui_test_input)
  set_tests_properties(input PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_scroll tests/test_scroll.cpp)
  target_link_libraries(cx_gui_test_scroll PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME scroll COMMAND cx_gui_test_scroll)
  set_tests_properties(scroll PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_css tests/test_css.cpp)
  target_link_libraries(cx_gui_test_css PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME css COMMAND cx_gui_test_css)
  set_tests_properties(css PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_image tests/test_image.cpp)
  target_link_libraries(cx_gui_test_image PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME image COMMAND cx_gui_test_image)
  set_tests_properties(image PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_file tests/test_file.cpp)
  target_link_libraries(cx_gui_test_file PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME file COMMAND cx_gui_test_file)
  set_tests_properties(file PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_look tests/test_look.cpp)
  target_link_libraries(cx_gui_test_look PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME look COMMAND cx_gui_test_look)
  set_tests_properties(look PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_effects tests/test_effects.cpp)
  target_link_libraries(cx_gui_test_effects PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME effects COMMAND cx_gui_test_effects)
  set_tests_properties(effects PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_draw tests/test_draw.cpp)
  target_link_libraries(cx_gui_test_draw PRIVATE cx::gui)
  add_test(NAME draw COMMAND cx_gui_test_draw)

  add_executable(cx_gui_test_renderer tests/test_renderer.cpp)
  target_link_libraries(cx_gui_test_renderer PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME renderer COMMAND cx_gui_test_renderer)
  set_tests_properties(renderer PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
endif()
