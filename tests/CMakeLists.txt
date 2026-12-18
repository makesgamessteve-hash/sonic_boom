file(GLOB SB_UNIT_SOURCES CONFIGURE_DEPENDS unit/*.c)
add_executable(sb_unit ${SB_UNIT_SOURCES})
target_link_libraries(sb_unit PRIVATE sb_engine)
target_include_directories(sb_unit PRIVATE ${CMAKE_SOURCE_DIR}/third_party/utest)
target_compile_definitions(sb_unit PRIVATE
  SB_SOURCE_DATA="${CMAKE_SOURCE_DIR}/data"
  SB_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
  SB_BINARY_DIR="${CMAKE_BINARY_DIR}")
if(SB_COVERAGE)
  target_link_options(sb_unit PRIVATE --coverage)
endif()
add_test(NAME unit COMMAND sb_unit)
set_tests_properties(unit PROPERTIES LABELS nogl)

# Lua and game tests run inside the real engine (needs a GL context: Xvfb on CI).
set(SB_LUA_COV_DIR ${CMAKE_BINARY_DIR}/lua-coverage)
file(MAKE_DIRECTORY ${SB_LUA_COV_DIR})
file(GLOB SB_SCRIPT_TESTS CONFIGURE_DEPENDS lua/*_test.lua game/*_test.lua)
foreach(t ${SB_SCRIPT_TESTS})
  get_filename_component(name ${t} NAME_WE)
  get_filename_component(dir ${t} DIRECTORY)
  get_filename_component(kind ${dir} NAME)
  add_test(NAME ${kind}_${name}
    COMMAND sonic_boom --headless --size 320x180
      --data ${CMAKE_SOURCE_DIR}/data
      --run ${t}
      --lua-coverage ${SB_LUA_COV_DIR}/${kind}_${name}.info
      --user ${CMAKE_BINARY_DIR}/user/${kind}_${name})
  set_tests_properties(${kind}_${name} PROPERTIES LABELS gl)
endforeach()

# Expected failures: each must make the engine exit with a non-zero code.
macro(sb_expect_failure name)
  add_test(NAME ${name} COMMAND sonic_boom --headless --size 64x64 --user ${CMAKE_BINARY_DIR}/user/${name} ${ARGN})
  set_tests_properties(${name} PROPERTIES LABELS gl WILL_FAIL TRUE)
endmacro()
set(SB_DATA --data ${CMAKE_SOURCE_DIR}/data)
set_tests_properties(game_fails_test game_errors_test PROPERTIES WILL_FAIL TRUE)
sb_expect_failure(fail_bad_arg --bogus)
sb_expect_failure(fail_missing_data --data ${CMAKE_CURRENT_SOURCE_DIR}/no-such-dir)
sb_expect_failure(fail_missing_test ${SB_DATA} --run ${CMAKE_CURRENT_SOURCE_DIR}/no-such-test.lua)
sb_expect_failure(fail_main_not_table --data ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/notable)
sb_expect_failure(fail_main_missing --data ${CMAKE_CURRENT_SOURCE_DIR}/fixtures)
sb_expect_failure(fail_script_quit --data ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/quitter)
add_test(NAME smoke_frames COMMAND sonic_boom --headless --size 64x64 --user ${CMAKE_BINARY_DIR}/user/smoke ${SB_DATA} --frames 3
  --screenshot ${CMAKE_BINARY_DIR}/smoke.png)
add_test(NAME smoke_no_shaders COMMAND sonic_boom --headless --size 64x64 --user ${CMAKE_BINARY_DIR}/user/smoke
  --data ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/bare --frames 3)
set_tests_properties(smoke_frames smoke_no_shaders PROPERTIES LABELS gl)

# Opens a real (dummy-driver) audio device in the game loop.
add_test(NAME smoke_audio_device COMMAND sonic_boom --headless --audio --size 64x64 --user ${CMAKE_BINARY_DIR}/user/smoke ${SB_DATA} --frames 30)
set_tests_properties(smoke_audio_device PROPERTIES LABELS gl ENVIRONMENT "SDL_AUDIO_DRIVER=dummy")
