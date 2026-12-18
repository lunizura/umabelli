cmake_minimum_required(VERSION 3.16)
project(umabelli VERSION 1.2.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(ENGINE_SOURCES
    src/math_util.c
    src/roster.c
    src/lists.c
    src/support.c
    src/scenario.c
    src/physics.c
    src/telemetry.c
    src/career.c
)

set(APP_SOURCES
    src/main.c
    src/hud.c
    ${ENGINE_SOURCES}
)

function(umabelli_apply_warnings target)
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    if(MSVC)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror -pedantic)
    endif()
endfunction()

add_executable(umabelli ${APP_SOURCES})
umabelli_apply_warnings(umabelli)

option(UMABELLI_BUILD_TESTS "Build automated engine test suite" ON)
if(UMABELLI_BUILD_TESTS)
    include(CTest)
    add_executable(test_engine tests/test_engine.c src/hud.c ${ENGINE_SOURCES})
    umabelli_apply_warnings(test_engine)

    add_test(NAME engine_unit_tests COMMAND test_engine)
    add_test(NAME cli_help COMMAND umabelli --help)
    add_test(NAME cli_version COMMAND umabelli --version)
    add_test(NAME cli_quick_sim COMMAND umabelli --quick-sim --seed 42 --sims 25 --ascii --no-color)
endif()
