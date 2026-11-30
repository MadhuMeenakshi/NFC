cmake_minimum_required(VERSION 3.16)

project(logger_tests C)

set(IDF_PATH "$ENV{IDF_PATH}")

add_executable(logger_tests
    test_logger.c
    ../../main/logger.c
    mock_esp_freertos.c
    mock_file.c
    ${IDF_PATH}/components/unity/unity/src/unity.c
)

target_include_directories(logger_tests PRIVATE
    stubs
    mocks
    ../../main/inc
    ${IDF_PATH}/components/unity/unity/src
)

target_compile_options(logger_tests PRIVATE
    -Wall
    -Wextra
)

target_link_options(logger_tests PRIVATE
    -Wl,--wrap=fopen
)
