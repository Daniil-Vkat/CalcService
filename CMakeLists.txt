cmake_minimum_required(VERSION 3.16)
project(calculator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# База данных компиляции для clang-tidy (build/compile_commands.json)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ------------------------------------------------------------------------------
# Опции
# ------------------------------------------------------------------------------
option(ENABLE_CLANG_FORMAT        "Create clang-format targets (format, format-check)" OFF)
option(ENABLE_CLANG_TIDY          "Create clang-tidy targets (tidy, tidy-fix)"         OFF)
option(ENABLE_CLANG_TIDY_ON_BUILD "Run clang-tidy on every compilation"               OFF)
option(ENABLE_TESTING             "Build unit tests (Google Test)"                    ON)

# ------------------------------------------------------------------------------
# Зависимости
# ------------------------------------------------------------------------------
include(FetchContent)

# Математика из ДЗ-1: header-only библиотека (таргет mathops), остаётся без изменений
FetchContent_Declare(
    calculat
    GIT_REPOSITORY https://github.com/Daniil-Vkat/CALCULAT.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
)

# Разбор JSON
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# Логирование
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.14.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(calculat nlohmann_json spdlog)

if(ENABLE_TESTING)
    enable_testing()

    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
        GIT_SHALLOW    TRUE
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

# ------------------------------------------------------------------------------
# Ядро приложения: вся логика в классах, без свободных функций
# ------------------------------------------------------------------------------
add_library(calculator_core STATIC
    src/Application.cpp
    src/CalculatorError.cpp
    src/JsonTaskParser.cpp
    src/Logger.cpp
    src/MathEngine.cpp
)

target_include_directories(calculator_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# spdlog и nlohmann_json не выходят за границы ядра (PRIVATE):
# остальной код о них не знает
target_link_libraries(calculator_core
    PRIVATE mathops
    PRIVATE nlohmann_json::nlohmann_json
    PRIVATE spdlog::spdlog
)

target_compile_options(calculator_core PRIVATE -Wall -Wextra -Wpedantic -Werror)

# ------------------------------------------------------------------------------
# Исполняемый файл
# ------------------------------------------------------------------------------
add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE calculator_core)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic -Werror)

# ------------------------------------------------------------------------------
# Тесты
# ------------------------------------------------------------------------------
if(ENABLE_TESTING)
    add_executable(calculator_tests
        tests/main.cpp
        tests/ApplicationRunner.cpp
        tests/test_application.cpp
    )
    target_link_libraries(calculator_tests PRIVATE calculator_core GTest::gtest)
    target_compile_options(calculator_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

    include(GoogleTest)
    gtest_discover_tests(calculator_tests)
endif()

# Исходники, которые обрабатывают линтеры (зависимости из build/_deps не входят)
set(PROJECT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Application.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/CalculatorError.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/JsonTaskParser.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Logger.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/MathEngine.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Status.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Task.h
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Application.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/CalculatorError.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/JsonTaskParser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Logger.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/MathEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/ApplicationRunner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/ApplicationRunner.h
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_application.cpp
)

# ------------------------------------------------------------------------------
# clang-format
# ------------------------------------------------------------------------------
if(ENABLE_CLANG_FORMAT)
    find_program(CLANG_FORMAT_EXE NAMES clang-format)
    if(NOT CLANG_FORMAT_EXE)
        message(FATAL_ERROR "ENABLE_CLANG_FORMAT=ON, but clang-format not found in PATH.")
    endif()
    message(STATUS "clang-format enabled: ${CLANG_FORMAT_EXE}")

    add_custom_target(format
        COMMAND ${CLANG_FORMAT_EXE} -i --style=file ${PROJECT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-format: formatting sources"
        VERBATIM
    )

    add_custom_target(format-check
        COMMAND ${CLANG_FORMAT_EXE} --dry-run --Werror --style=file ${PROJECT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-format: checking code style"
        VERBATIM
    )
endif()

# ------------------------------------------------------------------------------
# clang-tidy
# ------------------------------------------------------------------------------
if(ENABLE_CLANG_TIDY)
    find_program(CLANG_TIDY_EXE NAMES clang-tidy)
    if(NOT CLANG_TIDY_EXE)
        message(FATAL_ERROR "ENABLE_CLANG_TIDY=ON, but clang-tidy not found in PATH.")
    endif()
    message(STATUS "clang-tidy enabled: ${CLANG_TIDY_EXE}")

    add_custom_target(tidy
        COMMAND ${CLANG_TIDY_EXE} -p ${CMAKE_BINARY_DIR} ${PROJECT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-tidy: static analysis"
        VERBATIM
    )

    add_custom_target(tidy-fix
        COMMAND ${CLANG_TIDY_EXE} -p ${CMAKE_BINARY_DIR} --fix ${PROJECT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "clang-tidy: analysis with auto-fix (modifies sources)"
        VERBATIM
    )

    # Встроить анализ в компиляцию только наших таргетов (зависимости не затрагиваются).
    # calculator_tests создаётся только при ENABLE_TESTING=ON, поэтому свойства
    # ему выставляются лишь при наличии таргета.
    if(ENABLE_CLANG_TIDY_ON_BUILD)
        set_target_properties(calculator_core ${PROJECT_NAME}
            PROPERTIES CXX_CLANG_TIDY "${CLANG_TIDY_EXE}")

        if(TARGET calculator_tests)
            set_target_properties(calculator_tests PROPERTIES
                CXX_CLANG_TIDY "${CLANG_TIDY_EXE}")
        endif()

        message(STATUS "clang-tidy will run on every build of the project")
    endif()
elseif(ENABLE_CLANG_TIDY_ON_BUILD)
    message(WARNING "ENABLE_CLANG_TIDY_ON_BUILD=ON has no effect without ENABLE_CLANG_TIDY=ON")
endif()

# ------------------------------------------------------------------------------
# Установка
# ------------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
