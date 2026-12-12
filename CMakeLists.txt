cmake_minimum_required(VERSION 3.22)
project(FallOfDutyNative LANGUAGES CXX)

include(CTest)
option(FOD_DESKTOP "Build the interactive SDL2 host application" ON)
find_package(ZLIB 1.2.9 REQUIRED)

add_library(fod_core app.cpp assets.cpp audio.cpp game.cpp hud.cpp light.cpp mission.cpp mission_field.cpp mission_expo.cpp mission_operations.cpp mission_plasma.cpp mission_scout.cpp render.cpp trace.cpp host/briar_house.cpp)
set(surface_tiles "${CMAKE_CURRENT_SOURCE_DIR}/assets/desktop-surfaces.rgb565.z")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${surface_tiles}")
file(READ "${surface_tiles}" surface_bytes HEX)
string(REGEX REPLACE "(..)" "0x\\1,\n" surface_bytes "${surface_bytes}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/desktop_surfaces.inc" CONTENT "${surface_bytes}\n")
target_include_directories(fod_core PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(fod_core PRIVATE ZLIB::ZLIB)
target_include_directories(fod_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(fod_core PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(fod_core PRIVATE /W4)
else()
    target_compile_options(fod_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(fod_host host/main.cpp)
target_link_libraries(fod_host PRIVATE fod_core)
if(FOD_DESKTOP)
    find_package(SDL2 CONFIG REQUIRED)
    target_compile_definitions(fod_core PUBLIC FOD_LOCAL_DUEL=1)
    target_sources(fod_host PRIVATE host/desktop.cpp host/local_duel.cpp)
    target_link_libraries(fod_host PRIVATE SDL2::SDL2)
    target_compile_definitions(fod_host PRIVATE FOD_DESKTOP=1)
endif()

set(FOD_TEST_PACK "${CMAKE_CURRENT_SOURCE_DIR}/assets/fall-of-duty.fodp" CACHE FILEPATH "Game pack for native tests")
if(BUILD_TESTING)
    add_executable(fod_tests host/tests.cpp)
    target_link_libraries(fod_tests PRIVATE fod_core)
    add_test(NAME native_tests COMMAND fod_tests "${FOD_TEST_PACK}")
    add_executable(fod_platform_tests host/platform_tests.cpp)
    target_link_libraries(fod_platform_tests PRIVATE fod_core)
    add_test(NAME platform_tests COMMAND fod_platform_tests "${FOD_TEST_PACK}"
        "${CMAKE_CURRENT_SOURCE_DIR}/reference/fixtures/ffa-apache.fodtrace")
    if(FOD_DESKTOP)
        target_link_libraries(fod_platform_tests PRIVATE SDL2::SDL2)
        add_executable(fod_duel_tests host/local_duel_tests.cpp host/local_duel.cpp)
        target_compile_definitions(fod_duel_tests PRIVATE FOD_DUEL_DESKTOP_TEST=1)
        target_link_libraries(fod_duel_tests PRIVATE fod_core SDL2::SDL2)
        add_test(NAME local_duel_tests COMMAND fod_duel_tests "${FOD_TEST_PACK}")
        add_test(NAME desktop_init_failure COMMAND "${CMAKE_COMMAND}" -E env "SDL_VIDEODRIVER=fod-invalid-driver"
            "$<TARGET_FILE:fod_host>" --pack "${FOD_TEST_PACK}")
        set_tests_properties(desktop_init_failure PROPERTIES WILL_FAIL TRUE TIMEOUT 10)
    endif()
    find_package(Python3 3.9 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME replay_parity COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run-evidence.py"
            --host "$<TARGET_FILE:fod_host>" --pack "${CMAKE_CURRENT_SOURCE_DIR}/assets/fall-of-duty.fodp"
            --reference "${CMAKE_CURRENT_SOURCE_DIR}/reference/fixtures"
            --out "${CMAKE_CURRENT_BINARY_DIR}/replay-parity" --skip-bench)
        set(finished_replay_dir "${CMAKE_CURRENT_BINARY_DIR}/finished-replay-fixture")
        file(GENERATE OUTPUT "${finished_replay_dir}/finished-array.fodtrace" CONTENT "FODTRACE 3\nS 52 5 array-finale\nW 2400\n")
        add_test(NAME replay_after_match_end COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/run-evidence.py"
            --host "$<TARGET_FILE:fod_host>" --pack "${CMAKE_CURRENT_SOURCE_DIR}/assets/fall-of-duty.fodp"
            --reference "${finished_replay_dir}"
            --out "${CMAKE_CURRENT_BINARY_DIR}/finished-replay-evidence" --skip-bench)
    endif()
endif()
