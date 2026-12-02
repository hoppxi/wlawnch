cmake_minimum_required(VERSION 3.17)
project(wlawnch VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)
include(CTest)

if(NOT TARGET Lawnch::liblawnch)
  find_package(Lawnch REQUIRED)
endif()

find_package(CLI11 CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(WAYLAND REQUIRED wayland-client wayland-protocols wayland-egl)
pkg_check_modules(XKBCOMMON REQUIRED xkbcommon)
pkg_check_modules(WLR_PROTOCOLS REQUIRED wlr-protocols)
pkg_check_modules(TOMLPLUSPLUS REQUIRED tomlplusplus)
pkg_check_modules(FONTCONFIG REQUIRED fontconfig)

find_path(BLEND2D_INCLUDE_DIR NAMES blend2d.h PATH_SUFFIXES blend2d)
find_library(BLEND2D_LIBRARY NAMES blend2d)
if(NOT BLEND2D_INCLUDE_DIR OR NOT BLEND2D_LIBRARY)
  message(FATAL_ERROR "Blend2D not found via find_path/find_library")
endif()

find_path(NANOSVG_INCLUDE_DIR NAMES nanosvg.h PATH_SUFFIXES nanosvg)
if(NOT NANOSVG_INCLUDE_DIR)
  message(FATAL_ERROR "nanosvg.h not found")
endif()

find_program(WAYLAND_SCANNER_EXECUTABLE wayland-scanner)
if(NOT WAYLAND_SCANNER_EXECUTABLE)
  message(FATAL_ERROR "wayland-scanner not found.")
endif()

pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)
pkg_get_variable(WLR_PROTO_DIR wlr-protocols pkgdatadir)

set(XDG_SHELL_XML "${WAYLAND_PROTOCOLS_DIR}/stable/xdg-shell/xdg-shell.xml")
set(XDG_SHELL_CLIENT_HEADER "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-client-protocol.h")
set(XDG_SHELL_PRIVATE_CODE "${CMAKE_CURRENT_BINARY_DIR}/xdg-shell-protocol.c")

set(WLR_LAYER_SHELL_XML "${WLR_PROTO_DIR}/unstable/wlr-layer-shell-unstable-v1.xml")
set(WLR_LAYER_SHELL_CLIENT_HEADER "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-unstable-v1-client-protocol.h")
set(WLR_LAYER_SHELL_PRIVATE_CODE "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-unstable-v1-protocol.c")

add_custom_command(
  OUTPUT ${XDG_SHELL_CLIENT_HEADER}
  COMMAND ${WAYLAND_SCANNER_EXECUTABLE} client-header ${XDG_SHELL_XML} ${XDG_SHELL_CLIENT_HEADER}
  DEPENDS ${XDG_SHELL_XML}
)
add_custom_command(
  OUTPUT ${XDG_SHELL_PRIVATE_CODE}
  COMMAND ${WAYLAND_SCANNER_EXECUTABLE} private-code ${XDG_SHELL_XML} ${XDG_SHELL_PRIVATE_CODE}
  DEPENDS ${XDG_SHELL_XML}
)

add_custom_command(
  OUTPUT ${WLR_LAYER_SHELL_CLIENT_HEADER}
  COMMAND ${WAYLAND_SCANNER_EXECUTABLE} client-header ${WLR_LAYER_SHELL_XML} ${WLR_LAYER_SHELL_CLIENT_HEADER}
  DEPENDS ${WLR_LAYER_SHELL_XML}
)
add_custom_command(
  OUTPUT ${WLR_LAYER_SHELL_PRIVATE_CODE}
  COMMAND ${WAYLAND_SCANNER_EXECUTABLE} private-code ${WLR_LAYER_SHELL_XML} ${WLR_LAYER_SHELL_PRIVATE_CODE}
  DEPENDS ${WLR_LAYER_SHELL_XML}
)

add_library(wayland_protocols STATIC
  ${WLR_LAYER_SHELL_CLIENT_HEADER}
  ${WLR_LAYER_SHELL_PRIVATE_CODE}
  ${XDG_SHELL_CLIENT_HEADER}
  ${XDG_SHELL_PRIVATE_CODE}
)
set_target_properties(wayland_protocols PROPERTIES LINKER_LANGUAGE C)
target_include_directories(wayland_protocols PUBLIC ${CMAKE_CURRENT_BINARY_DIR})

set(WLAWNCH_SOURCES
  src/main.cpp
  src/app/application.cpp
  src/app/application_events.cpp
  src/app/application_render.cpp
  src/app/launcher.cpp
  src/app/router.cpp
  src/cli/handler.cpp
  src/cli/modules.cpp
  src/cli/parser.cpp
  src/cli/themes.cpp
  src/config/backend.cpp
  src/config/ui_apply_widgets.cpp
  src/config/ui_apply_window.cpp
  src/config/ui_defaults.cpp
  src/config/manager.cpp
  src/config/validator.cpp
  src/config/color.cpp
  src/config/parse.cpp
  src/helpers/gfx.cpp
  src/helpers/fs.cpp
  src/helpers/logger.cpp
  src/helpers/process.cpp
  src/helpers/string.cpp
  src/helpers/image_cache.cpp
  src/icons/icon_renderer.cpp
  src/input/history.cpp
  src/input/keybinding_manager.cpp
  src/input/keyboard.cpp
  src/input/modifiers.cpp
  src/input/pointer.cpp
  src/ipc/client.cpp
  src/ipc/server.cpp
  src/render/buffer.cpp
  src/render/renderer.cpp
  src/render/renderer_metrics.cpp
  src/render/components/background.cpp
  src/render/components/breadcrumbs.cpp
  src/render/components/clock.cpp
  src/render/components/input_box.cpp
  src/render/components/input_prompt.cpp
  src/render/components/preview.cpp
  src/render/components/results_container.cpp
  src/render/components/results_count.cpp
  src/wayland/display.cpp
  src/wayland/layer_surface.cpp
  src/wayland/registry.cpp
  src/wayland/seat.cpp
)

add_executable(wlawnch ${WLAWNCH_SOURCES})

set_target_properties(wlawnch PROPERTIES
  INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}"
  INSTALL_RPATH_USE_LINK_PATH TRUE
)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
  target_compile_options(wlawnch PRIVATE
    -O3
    -fno-plt
    -ffast-math
  )
  target_link_options(wlawnch PRIVATE
    -Wl,--as-needed
    -Wl,-O1
  )
endif()

target_include_directories(wlawnch PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_BINARY_DIR}
  ${WAYLAND_INCLUDE_DIRS}
  ${BLEND2D_INCLUDE_DIR}
  ${XKBCOMMON_INCLUDE_DIRS}
  ${NANOSVG_INCLUDE_DIR}
  ${TOMLPLUSPLUS_INCLUDE_DIRS}
  ${FONTCONFIG_INCLUDE_DIRS}
)

target_link_libraries(wlawnch PRIVATE
  Lawnch::liblawnch
  CLI11::CLI11
  wayland_protocols
  ${WAYLAND_LIBRARIES}
  ${BLEND2D_LIBRARY}
  ${XKBCOMMON_LIBRARIES}
  ${FONTCONFIG_LIBRARIES}
  dl
  rt
)

target_compile_definitions(wlawnch PRIVATE
  WLAWNCH_VERSION="${PROJECT_VERSION}-alpha"
)

install(TARGETS wlawnch
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

file(GLOB THEME_FILES "${CMAKE_CURRENT_SOURCE_DIR}/config/themes/*.toml")
install(FILES ${THEME_FILES}
  DESTINATION ${CMAKE_INSTALL_DATADIR}/wlawnch/themes
)

file(GLOB PRESET_FILES "${CMAKE_CURRENT_SOURCE_DIR}/config/presets/*.toml")
install(FILES ${PRESET_FILES}
  DESTINATION ${CMAKE_INSTALL_DATADIR}/wlawnch/presets
)

if(BUILD_TESTING)
  add_executable(test_wlawnch
    tests/test_wlawnch.cpp
    src/app/router.cpp
    src/cli/modules.cpp
    src/cli/parser.cpp
    src/cli/themes.cpp
    src/input/modifiers.cpp
    src/config/validator.cpp
    src/config/color.cpp
    src/config/parse.cpp
    src/helpers/fs.cpp
    src/helpers/logger.cpp
    src/helpers/string.cpp
  )
  target_include_directories(test_wlawnch PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${TOMLPLUSPLUS_INCLUDE_DIRS}
  )
  target_compile_definitions(test_wlawnch PRIVATE
    WLAWNCH_VERSION="${PROJECT_VERSION}-alpha"
  )
  target_link_libraries(test_wlawnch PRIVATE
    Lawnch::liblawnch
    CLI11::CLI11
  )
  add_test(NAME wlawnch_unit_tests COMMAND test_wlawnch)
endif()
