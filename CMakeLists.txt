cmake_minimum_required(VERSION 3.21)
project(cx_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CX_GUI_FETCH_SDL "Download SDL3 when it is not installed" ON)
if(NOT TARGET SDL3::SDL3)
  find_package(SDL3 CONFIG QUIET)
endif()
if(NOT TARGET SDL3::SDL3)
  if(NOT CX_GUI_FETCH_SDL)
    message(FATAL_ERROR "SDL3 was not found. Install it or turn on CX_GUI_FETCH_SDL.")
  endif()
  message(STATUS "cx::gui: SDL3 was not found, downloading it")
  include(FetchContent)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL3 GIT_REPOSITORY https://github.com/libsdl-org/SDL GIT_TAG release-3.4.8 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(SDL3)
endif()

file(GLOB CX_GUI_ICON_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/*.svg)
list(SORT CX_GUI_ICON_FILES)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CX_GUI_ICON_FILES})
set(CX_GUI_ICON_TABLE "")
foreach(icon_file ${CX_GUI_ICON_FILES})
  get_filename_component(icon_name ${icon_file} NAME_WE)
  file(READ ${icon_file} icon_svg)
  string(STRIP "${icon_svg}" icon_svg)
  string(APPEND CX_GUI_ICON_TABLE "    {\"${icon_name}\", R\"svg(${icon_svg})svg\"},\n")
endforeach()
list(LENGTH CX_GUI_ICON_FILES CX_GUI_ICON_COUNT)
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/cx_gui_icons.cpp @ONLY CONTENT "#include <cstddef>

namespace cx::gui {

struct BuiltinIcon {
    const char* name;
    const char* svg;
};

extern const BuiltinIcon kBuiltinIcons[] = {
@CX_GUI_ICON_TABLE@};

extern const std::size_t kBuiltinIconCount = @CX_GUI_ICON_COUNT@;

}
")

add_library(cx_gui src/app.cpp src/window.cpp src/renderer.cpp src/draw.cpp src/font.cpp src/ui.cpp src/input.cpp src/box.cpp src/css.cpp src/color.cpp src/motion.cpp src/image.cpp src/file.cpp src/text.cpp src/part.cpp src/icon.cpp ${CMAKE_CURRENT_BINARY_DIR}/cx_gui_icons.cpp)
add_library(cx::gui ALIAS cx_gui)
target_include_directories(cx_gui PUBLIC include)
target_include_directories(cx_gui SYSTEM PRIVATE third_party)
target_link_libraries(cx_gui PRIVATE SDL3::SDL3)
if(WIN32)
  target_link_libraries(cx_gui PRIVATE dwmapi)
endif()
target_compile_options(cx_gui PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra>)
target_compile_options(cx_gui PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
target_compile_features(cx_gui PUBLIC cxx_std_20)

option(CX_GUI_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
if(CX_GUI_BUILD_EXAMPLES)
  add_executable(cx_gui_example_window examples/window.cpp)
  target_link_libraries(cx_gui_example_window PRIVATE cx::gui)

  foreach(example memo notepad player showcase)
    add_executable(cx_gui_example_${example} examples/${example}/main.cpp)
    target_link_libraries(cx_gui_example_${example} PRIVATE cx::gui)
    set_target_properties(cx_gui_example_${example} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/examples/${example})
    add_custom_command(TARGET cx_gui_example_${example} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/examples/${example}/assets $<TARGET_FILE_DIR:cx_gui_example_${example}>/assets)
  endforeach()
endif()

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

  add_executable(cx_gui_test_textarea tests/test_textarea.cpp)
  target_link_libraries(cx_gui_test_textarea PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME textarea COMMAND cx_gui_test_textarea)
  set_tests_properties(textarea PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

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

  add_executable(cx_gui_test_wrap tests/test_wrap.cpp)
  target_link_libraries(cx_gui_test_wrap PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME wrap COMMAND cx_gui_test_wrap)
  set_tests_properties(wrap PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_slider tests/test_slider.cpp)
  target_link_libraries(cx_gui_test_slider PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME slider COMMAND cx_gui_test_slider)
  set_tests_properties(slider PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_combo tests/test_combo.cpp)
  target_link_libraries(cx_gui_test_combo PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME combo COMMAND cx_gui_test_combo)
  set_tests_properties(combo PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_app tests/test_app.cpp)
  target_link_libraries(cx_gui_test_app PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME app COMMAND cx_gui_test_app)
  set_tests_properties(app PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_callbacks tests/test_callbacks.cpp)
  target_link_libraries(cx_gui_test_callbacks PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME callbacks COMMAND cx_gui_test_callbacks)
  set_tests_properties(callbacks PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
  add_executable(cx_gui_test_titletabs tests/test_titletabs.cpp)
  target_link_libraries(cx_gui_test_titletabs PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME titletabs COMMAND cx_gui_test_titletabs)
  set_tests_properties(titletabs PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)
  add_executable(cx_gui_test_radio tests/test_radio.cpp)
  target_link_libraries(cx_gui_test_radio PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME radio COMMAND cx_gui_test_radio)
  set_tests_properties(radio PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_tooltip tests/test_tooltip.cpp)
  target_link_libraries(cx_gui_test_tooltip PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME tooltip COMMAND cx_gui_test_tooltip)
  set_tests_properties(tooltip PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_contextmenu tests/test_contextmenu.cpp)
  target_link_libraries(cx_gui_test_contextmenu PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME contextmenu COMMAND cx_gui_test_contextmenu)
  set_tests_properties(contextmenu PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_spin tests/test_spin.cpp)
  target_link_libraries(cx_gui_test_spin PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME spin COMMAND cx_gui_test_spin)
  set_tests_properties(spin PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_icon tests/test_icon.cpp)
  target_link_libraries(cx_gui_test_icon PRIVATE cx::gui SDL3::SDL3)
  target_compile_definitions(cx_gui_test_icon PRIVATE CX_GUI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  add_test(NAME icon COMMAND cx_gui_test_icon)
  set_tests_properties(icon PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_convenience tests/test_convenience.cpp)
  target_link_libraries(cx_gui_test_convenience PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME convenience COMMAND cx_gui_test_convenience)
  set_tests_properties(convenience PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_widgets tests/test_widgets.cpp)
  target_link_libraries(cx_gui_test_widgets PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME widgets COMMAND cx_gui_test_widgets)
  set_tests_properties(widgets PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_toggle tests/test_toggle.cpp)
  target_link_libraries(cx_gui_test_toggle PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME toggle COMMAND cx_gui_test_toggle)
  set_tests_properties(toggle PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_collapse tests/test_collapse.cpp)
  target_link_libraries(cx_gui_test_collapse PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME collapse COMMAND cx_gui_test_collapse)
  set_tests_properties(collapse PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_splitter tests/test_splitter.cpp)
  target_link_libraries(cx_gui_test_splitter PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME splitter COMMAND cx_gui_test_splitter)
  set_tests_properties(splitter PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_statusbar tests/test_statusbar.cpp)
  target_link_libraries(cx_gui_test_statusbar PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME statusbar COMMAND cx_gui_test_statusbar)
  set_tests_properties(statusbar PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_toast tests/test_toast.cpp)
  target_link_libraries(cx_gui_test_toast PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME toast COMMAND cx_gui_test_toast)
  set_tests_properties(toast PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_table tests/test_table.cpp)
  target_link_libraries(cx_gui_test_table PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME table COMMAND cx_gui_test_table)
  set_tests_properties(table PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_tree tests/test_tree.cpp)
  target_link_libraries(cx_gui_test_tree PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME tree COMMAND cx_gui_test_tree)
  set_tests_properties(tree PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  if(UNIX AND NOT APPLE)
    add_executable(cx_gui_test_filedialog tests/test_filedialog.cpp)
    target_link_libraries(cx_gui_test_filedialog PRIVATE cx::gui SDL3::SDL3)
    add_test(NAME filedialog COMMAND cx_gui_test_filedialog)
    set_tests_properties(filedialog PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_FILE_DIALOG_DRIVER=none")
  endif()

  add_executable(cx_gui_test_dialog tests/test_dialog.cpp)
  target_link_libraries(cx_gui_test_dialog PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME dialog COMMAND cx_gui_test_dialog)
  set_tests_properties(dialog PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_list tests/test_list.cpp)
  target_link_libraries(cx_gui_test_list PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME list COMMAND cx_gui_test_list)
  set_tests_properties(list PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_tabs tests/test_tabs.cpp)
  target_link_libraries(cx_gui_test_tabs PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME tabs COMMAND cx_gui_test_tabs)
  set_tests_properties(tabs PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_filetabs tests/test_filetabs.cpp)
  target_link_libraries(cx_gui_test_filetabs PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME filetabs COMMAND cx_gui_test_filetabs)
  set_tests_properties(filetabs PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_parts tests/test_parts.cpp)
  target_link_libraries(cx_gui_test_parts PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME parts COMMAND cx_gui_test_parts)
  set_tests_properties(parts PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software" SKIP_RETURN_CODE 77)

  add_executable(cx_gui_test_focus tests/test_focus.cpp)
  target_link_libraries(cx_gui_test_focus PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME focus COMMAND cx_gui_test_focus)
  set_tests_properties(focus PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

  add_executable(cx_gui_test_title tests/test_title.cpp)
  target_link_libraries(cx_gui_test_title PRIVATE cx::gui SDL3::SDL3)
  add_test(NAME title COMMAND cx_gui_test_title)
  set_tests_properties(title PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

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
