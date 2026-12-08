cmake_minimum_required(VERSION 3.16)
project(ShootingRangeSimulatorCpp VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SR_BUILD_GAME "Build the raylib desktop application" ON)
option(SR_BUILD_TESTS "Build the display-independent rule tests" ON)
option(SR_FETCH_RAYLIB "Download raylib 5.5 if no installed package is found" ON)
option(SR_ENABLE_SANITIZERS "Enable address/undefined-behavior sanitizers" OFF)

function(sr_configure_target target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(SR_ENABLE_SANITIZERS)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

add_library(range_core STATIC src/range_model.cpp)
target_include_directories(range_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
sr_configure_target(range_core)

if(SR_BUILD_GAME)
    find_package(raylib 5.5 QUIET)
    if(NOT TARGET raylib)
        if(NOT SR_FETCH_RAYLIB)
            message(FATAL_ERROR "raylib 5.5+ was not found. Install raylib or enable SR_FETCH_RAYLIB.")
        endif()
        include(FetchContent)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
        set(CUSTOMIZE_BUILD OFF CACHE BOOL "" FORCE)
        set(SUPPORT_FILEFORMAT_MP3 ON CACHE BOOL "" FORCE)
        FetchContent_Declare(raylib
            URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5
            URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
        )
        FetchContent_MakeAvailable(raylib)
    endif()

    add_executable(shooting_range
        src/main.cpp
        src/app.cpp
        src/audio.cpp
        src/instructor.cpp
        src/vfx.cpp
        src/video_bg.cpp
        src/ui.cpp
        src/screens.cpp
        src/clipboard.cpp
    )
    target_include_directories(shooting_range PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(shooting_range PRIVATE range_core raylib)
    if(WIN32)
        target_link_libraries(shooting_range PRIVATE mfplat mfreadwrite mfuuid ole32)
    endif()

    set_target_properties(shooting_range PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
    foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        set_target_properties(shooting_range PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${config} "${CMAKE_BINARY_DIR}/bin"
        )
    endforeach()
    sr_configure_target(shooting_range)

    add_custom_target(range_assets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets" "${CMAKE_BINARY_DIR}/bin/assets"
        COMMENT "Copying bundled fonts and optional results music"
        VERBATIM
    )
    add_dependencies(shooting_range range_assets)
    install(TARGETS shooting_range RUNTIME DESTINATION bin)
    install(DIRECTORY assets/ DESTINATION bin/assets)
endif()

if(SR_BUILD_TESTS)
    enable_testing()
    add_executable(range_tests tests/test_range.cpp)
    target_link_libraries(range_tests PRIVATE range_core)
    sr_configure_target(range_tests)
    add_test(NAME range_rules COMMAND range_tests)
endif()
