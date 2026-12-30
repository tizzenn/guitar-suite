cmake_minimum_required(VERSION 3.20)
project(GuitarSuite VERSION 0.1.0 LANGUAGES CXX)

option(GUITAR_SUITE_BUILD_TESTS "Build host-independent DSP tests" ON)

add_library(guitar_suite_dsp STATIC
    src/dsp/InputStage.cpp
)
target_include_directories(guitar_suite_dsp PUBLIC include)
target_compile_features(guitar_suite_dsp PUBLIC cxx_std_17)
set_target_properties(guitar_suite_dsp PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(guitar_suite_dsp PRIVATE /W4 /permissive-)
else()
    target_compile_options(guitar_suite_dsp PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(GUITAR_SUITE_BUILD_TESTS)
    enable_testing()
    add_executable(guitar_suite_dsp_tests tests/dsp/InputStageTests.cpp)
    target_link_libraries(guitar_suite_dsp_tests PRIVATE guitar_suite_dsp)
    add_test(NAME guitar_suite_dsp_tests COMMAND guitar_suite_dsp_tests)
endif()
