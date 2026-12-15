cmake_minimum_required(VERSION 3.20)
project(solitaire CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build flavours:
#   -DSOLITAIRE_BACKEND=none   host: core + tests (+ screenshot tool) only
#   -DSOLITAIRE_BACKEND=sdl    host: desktop simulator
#   -DSOLITAIRE_BACKEND=fbink  device: Kobo e-ink build (cross, cmake/kobo-toolchain.cmake)
set(SOLITAIRE_BACKEND "none" CACHE STRING "Rendering backend: none | sdl | fbink")
option(BUILD_TESTS "Build host unit tests and the screenshot tool" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# --- Portable core: pure logic, no OS calls ---
add_library(solitaire_core STATIC
  src/core/game.cpp
  src/core/settings.cpp
  src/core/gesture_recognizer.cpp
)
target_include_directories(solitaire_core PUBLIC src third_party)

# --- Persistence: atomic JSON files ---
add_library(solitaire_persist STATIC
  src/persist/paths.cpp
  src/persist/store.cpp
)
target_link_libraries(solitaire_persist PUBLIC solitaire_core)

# --- UI: renderer-agnostic screens, widgets and the app shell ---
add_library(solitaire_ui STATIC
  src/ui/theme.cpp
  src/ui/widgets.cpp
  src/ui/board_view.cpp
  src/ui/icons.cpp
  src/ui/page.cpp
  src/ui/screens/new_game_screen.cpp
  src/ui/screens/board_screen.cpp
  src/ui/screens/settings_screen.cpp
  src/ui/screens/rules_screen.cpp
  src/app_shell.cpp
)
target_link_libraries(solitaire_ui PUBLIC solitaire_core solitaire_persist)

if(SOLITAIRE_BACKEND STREQUAL "sdl")
  find_package(SDL2 REQUIRED)
  add_executable(solitaire
    src/main.cpp
    src/platform/softcanvas.cpp
    src/platform/sdl/sdl_renderer.cpp
    src/platform/sdl/mouse_touch.cpp
  )
  target_compile_definitions(solitaire PRIVATE SOLITAIRE_BACKEND_SDL SDL_MAIN_HANDLED)
  target_link_libraries(solitaire PRIVATE solitaire_ui SDL2::SDL2)
elseif(SOLITAIRE_BACKEND STREQUAL "fbink")
  # Cross build (cmake/kobo-toolchain.cmake). FBInk is built by tools/build-fbink.sh.
  set(FBINK_LIB "${CMAKE_SOURCE_DIR}/third_party/FBInk/Release/libfbink.a")
  set(FBINK_I2C_LIB "${CMAKE_SOURCE_DIR}/third_party/FBInk/libi2c-staged/lib/libi2c.a")
  if(NOT EXISTS "${FBINK_LIB}" OR NOT EXISTS "${FBINK_I2C_LIB}")
    message(FATAL_ERROR "FBInk not built. Run tools/build-fbink.sh first.")
  endif()
  add_executable(solitaire
    src/main.cpp
    src/platform/softcanvas.cpp
    src/platform/kobo/fbink_renderer.cpp
    src/platform/kobo/evdev_touch.cpp
    src/platform/kobo/nickel_nudge.cpp
    src/platform/kobo/frontlight.cpp
    src/platform/kobo/power_probe.cpp
    src/platform/kobo/power_irq.cpp
  )
  target_compile_definitions(solitaire PRIVATE SOLITAIRE_BACKEND_FBINK)
  target_include_directories(solitaire PRIVATE third_party/FBInk)
  target_link_libraries(solitaire PRIVATE solitaire_ui "${FBINK_LIB}" "${FBINK_I2C_LIB}" m rt pthread)
endif()

if(BUILD_TESTS)
  enable_testing()
  add_executable(solitaire_tests
    tests/main.cpp
    tests/test_game.cpp
    tests/test_persist.cpp
    tests/test_gesture_recognizer.cpp
    tests/test_power_irq.cpp
    tests/test_region_copy.cpp
    tests/test_tilt_tracker.cpp
    tests/test_ini_read.cpp
    src/platform/kobo/power_irq.cpp
  )
  target_link_libraries(solitaire_tests PRIVATE solitaire_core solitaire_persist)
  add_test(NAME core COMMAND solitaire_tests)

  # Renders real screens with a fake display and scripted taps (layout checks, UI fuzzing).
  add_executable(solitaire_screens tools/screens.cpp src/platform/softcanvas.cpp)
  target_link_libraries(solitaire_screens PRIVATE solitaire_ui)
endif()
