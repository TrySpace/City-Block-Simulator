# Chronography Prototype, stage 2.
# Targets: sim_core (library), sim_settings (JSON settings), sim_tests, sim_bench, sim_viewer.
cmake_minimum_required(VERSION 3.28)
# One version per build handed over (see IMPLEMENTATION.md). Raise it before making the next one.
project(chronography_sim VERSION 0.58 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SIM_BUILD_VIEWER "Build the SDL + Dear ImGui viewer (downloads SDL and ImGui)" ON)

if(MSVC)
  set(SIM_WARNINGS /W4 /permissive- /utf-8)
else()
  set(SIM_WARNINGS -Wall -Wextra -Wpedantic)
endif()

include(FetchContent)
FetchContent_Declare(nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.12.0
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(nlohmann_json)

# The type definitions are built into the core, so that it needs no files.
set(TYPES_FILE ${CMAKE_CURRENT_SOURCE_DIR}/data/types.json)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${TYPES_FILE})
file(READ ${TYPES_FILE} types_hex HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," types_bytes "${types_hex}")
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/builtin_types.h
  CONTENT "// Generated from data/types.json. Do not edit.\nstatic const unsigned char kBuiltinTypes[] = {@types_bytes@};\n" @ONLY)

# So are the maps, in the order of their file names, each ending in a zero byte.
file(GLOB MAP_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data/maps/*.json)
list(SORT MAP_FILES)
set(maps_bytes "")
foreach(map_file IN LISTS MAP_FILES)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${map_file})
  file(READ ${map_file} map_hex HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," map_bytes "${map_hex}")
  string(APPEND maps_bytes "${map_bytes}0x00,")
endforeach()
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/builtin_maps.h
  CONTENT "// Generated from data/maps. Do not edit.\nstatic const unsigned char kBuiltinMaps[] = {@maps_bytes@0x00};\n" @ONLY)

# The simulation itself. No UI, graphics, engine or file dependencies.
add_library(sim_core STATIC core/src/simulation.cpp core/src/behaviour.cpp core/src/records.cpp core/src/rifts.cpp core/src/obstacles.cpp core/src/possession.cpp core/src/play.cpp core/src/solids.cpp core/src/incidents.cpp core/src/jobs.cpp core/src/interiors.cpp
    core/src/routes.cpp core/src/player.cpp core/src/taxonomy.cpp core/src/nav.cpp core/src/mapgen.cpp)
target_include_directories(sim_core PUBLIC core/include)
target_include_directories(sim_core PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(sim_core PRIVATE nlohmann_json::nlohmann_json)
target_compile_options(sim_core PRIVATE ${SIM_WARNINGS})

# Settings and crash marker, shared by the viewer and the tests.
add_library(sim_settings STATIC viewer/settings.cpp viewer/session.cpp viewer/measure.cpp)
target_include_directories(sim_settings PUBLIC viewer)
target_link_libraries(sim_settings PUBLIC sim_core PRIVATE nlohmann_json::nlohmann_json)
target_compile_options(sim_settings PRIVATE ${SIM_WARNINGS})
target_compile_definitions(sim_settings PUBLIC CHRONO_VERSION="${PROJECT_VERSION}")

enable_testing()
add_executable(sim_tests tests/tests.cpp)
target_link_libraries(sim_tests PRIVATE sim_core sim_settings)
target_compile_definitions(sim_tests PRIVATE LEVELS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/levels")
target_compile_options(sim_tests PRIVATE ${SIM_WARNINGS})
add_test(NAME determinism COMMAND sim_tests)

# Rules the timeline must keep through rewinds, rifts and conflicts (tests/timeline.cpp).
add_executable(sim_timeline tests/timeline.cpp)
target_link_libraries(sim_timeline PRIVATE sim_core sim_settings)
target_compile_definitions(sim_timeline PRIVATE LEVELS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/levels")
target_compile_options(sim_timeline PRIVATE ${SIM_WARNINGS})
add_test(NAME timeline COMMAND sim_timeline)

add_executable(sim_bench tests/bench.cpp)
target_link_libraries(sim_bench PRIVATE sim_core sim_settings)
target_compile_options(sim_bench PRIVATE ${SIM_WARNINGS})

if(SIM_BUILD_VIEWER)
  set(SDL_SHARED OFF)
  set(SDL_STATIC ON)
  set(SDL_TEST_LIBRARY OFF)
  FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.22
    GIT_SHALLOW TRUE)
  FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.1
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(SDL3 imgui)

  # Dear ImGui ships no CMake file, so the parts the viewer needs are listed here.
  add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp)
  target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
  target_link_libraries(imgui PUBLIC SDL3::SDL3-static)
  target_compile_definitions(imgui PUBLIC IMGUI_USE_WCHAR32)  # the symbols lie past 16 bits

  add_executable(sim_viewer viewer/main.cpp)
  if(WIN32)  # the icon of the file, which SDL also gives the window and the taskbar
    target_sources(sim_viewer PRIVATE data/icon/app.rc)
  endif()
  target_link_libraries(sim_viewer PRIVATE sim_core sim_settings imgui SDL3::SDL3-static nlohmann_json::nlohmann_json)
  target_compile_options(sim_viewer PRIVATE ${SIM_WARNINGS})
  # The types file goes beside the program, where it can be edited without rebuilding.
  add_custom_command(TARGET sim_viewer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${TYPES_FILE} $<TARGET_FILE_DIR:sim_viewer>/types.json)
  target_compile_definitions(sim_viewer PRIVATE CHRONO_BUILD="$<CONFIG>"
    LEVELS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/levels")
  # Release builds go to a folder per version, so that earlier versions stay runnable.
  set_target_properties(sim_viewer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/../builds/v${PROJECT_VERSION}"
    OUTPUT_NAME_RELEASE "sim_viewer_v${PROJECT_VERSION}")
  add_custom_command(TARGET sim_viewer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${CMAKE_CURRENT_SOURCE_DIR}/config/defaults.json $<TARGET_FILE_DIR:sim_viewer>/defaults.json)
  add_custom_command(TARGET sim_viewer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${CMAKE_CURRENT_SOURCE_DIR}/data/icons.json $<TARGET_FILE_DIR:sim_viewer>/icons.json)
  # Levels too: editable beside the program, read at every start.
  add_custom_command(TARGET sim_viewer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
      ${CMAKE_CURRENT_SOURCE_DIR}/data/levels $<TARGET_FILE_DIR:sim_viewer>/levels)
endif()
