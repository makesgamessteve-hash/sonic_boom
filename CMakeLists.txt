cmake_minimum_required(VERSION 3.24)
project(sonic_boom VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(SB_COVERAGE "Instrument engine sources for gcov" OFF)
option(SB_TESTS "Build unit tests" ON)

include(FetchContent)

# --- SDL3 (zlib) ---------------------------------------------------------
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.4.8
  GIT_SHALLOW TRUE)

# --- Lua 5.4 (MIT) -------------------------------------------------------
FetchContent_Declare(lua
  GIT_REPOSITORY https://github.com/lua/lua.git
  GIT_TAG v5.4.8
  GIT_SHALLOW TRUE)

FetchContent_MakeAvailable(SDL3 lua)

file(GLOB LUA_SOURCES ${lua_SOURCE_DIR}/*.c)
list(REMOVE_ITEM LUA_SOURCES
  ${lua_SOURCE_DIR}/lua.c ${lua_SOURCE_DIR}/luac.c
  ${lua_SOURCE_DIR}/onelua.c ${lua_SOURCE_DIR}/ltests.c)
add_library(lua STATIC ${LUA_SOURCES})
target_include_directories(lua PUBLIC ${lua_SOURCE_DIR})
if(UNIX AND NOT EMSCRIPTEN)
  target_compile_definitions(lua PRIVATE LUA_USE_POSIX)
endif()
if(NOT MSVC)
  target_link_libraries(lua PUBLIC m)
endif()

# Lists executable Lua lines; used only for Lua coverage.
if(NOT EMSCRIPTEN)
  add_executable(sb_lua_lines tools/lua_lines.c)
  target_link_libraries(sb_lua_lines PRIVATE lua)
endif()

# --- Engine --------------------------------------------------------------
file(GLOB_RECURSE SB_ENGINE_SOURCES CONFIGURE_DEPENDS src/*.c)
list(REMOVE_ITEM SB_ENGINE_SOURCES ${CMAKE_SOURCE_DIR}/src/main.c)
add_library(sb_engine STATIC ${SB_ENGINE_SOURCES})
target_compile_definitions(sb_engine PUBLIC SB_VERSION="${PROJECT_VERSION}")
target_include_directories(sb_engine PUBLIC src)
target_link_libraries(sb_engine PUBLIC SDL3::SDL3 lua)

if(MSVC)
  target_compile_options(sb_engine PRIVATE /W4 /wd4100 /wd4996)
  target_compile_definitions(sb_engine PUBLIC _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(sb_engine PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

add_executable(sonic_boom src/main.c)
target_link_libraries(sonic_boom PRIVATE sb_engine)

if(SB_COVERAGE)
  foreach(t sb_engine sonic_boom)
    target_compile_options(${t} PRIVATE --coverage -O0 -g)
    target_link_options(${t} PRIVATE --coverage)
  endforeach()
endif()

if(EMSCRIPTEN)
  set_target_properties(sonic_boom PROPERTIES OUTPUT_NAME index SUFFIX ".html")
  target_link_options(sonic_boom PRIVATE
    -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH=1 -sFORCE_FILESYSTEM=1
    -sEXPORTED_RUNTIME_METHODS=FS,addRunDependency,removeRunDependency
    --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html
    --pre-js ${CMAKE_SOURCE_DIR}/web/pre.js
    --js-library ${CMAKE_SOURCE_DIR}/web/xr.js
    -lidbfs.js)
  set_property(TARGET sonic_boom APPEND PROPERTY LINK_DEPENDS
    ${CMAKE_SOURCE_DIR}/web/shell.html ${CMAKE_SOURCE_DIR}/web/pre.js ${CMAKE_SOURCE_DIR}/web/xr.js)
endif()

# Assets are never compiled in: copy data/ next to the binary.
find_package(Python3 COMPONENTS Interpreter)
add_custom_target(sb_data ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:sonic_boom>/data
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/gen_manifest.py $<TARGET_FILE_DIR:sonic_boom>/data
  COMMENT "Copying data/ next to the executable")
add_dependencies(sonic_boom sb_data)

# --- Tests ---------------------------------------------------------------
if(SB_TESTS AND NOT EMSCRIPTEN)
  enable_testing()
  add_subdirectory(tests)
endif()
