cmake_minimum_required(VERSION 3.22)

project(embedded_ai_lab
    VERSION 0.3.0
    LANGUAGES CXX
)

# -----------------------------------------------------------------------------
# Build Options & Sanitizer Mutual Exclusion Guard
# -----------------------------------------------------------------------------
option(EMBEDDED_AI_ENABLE_ASAN_UBSAN "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(EMBEDDED_AI_ENABLE_TSAN       "Enable ThreadSanitizer" OFF)
option(EMBEDDED_AI_BUILD_TESTS       "Build unit and stress tests" ON)

if(EMBEDDED_AI_ENABLE_ASAN_UBSAN AND EMBEDDED_AI_ENABLE_TSAN)
    message(FATAL_ERROR
        "Cannot enable ASan/UBSan and TSan in the same build target "
        "(mutually exclusive shadow memory layouts and runtime interceptors). "
        "Configure separate presets: 'asan-ubsan' or 'tsan'."
    )
endif()

# -----------------------------------------------------------------------------
# Interface Targets: Strict Warnings & Sanitizers (No Global Flag Pollution)
# -----------------------------------------------------------------------------
add_library(project_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(project_warnings INTERFACE
        -Wall
        -Wextra
        -Werror
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wshadow
    )
elseif(MSVC)
    target_compile_options(project_warnings INTERFACE /W4 /WX)
endif()

add_library(project_sanitizers INTERFACE)
if(EMBEDDED_AI_ENABLE_ASAN_UBSAN)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "ASan/UBSan preset requires GCC or Clang on Linux/WSL.")
    endif()
    target_compile_options(project_sanitizers INTERFACE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -g
        -O1
    )
    target_link_options(project_sanitizers INTERFACE
        -fsanitize=address,undefined
    )
elseif(EMBEDDED_AI_ENABLE_TSAN)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "TSan preset requires GCC or Clang on Linux/WSL.")
    endif()
    target_compile_options(project_sanitizers INTERFACE
        -fsanitize=thread
        -g
        -O1
    )
    target_link_options(project_sanitizers INTERFACE
        -fsanitize=thread
    )
endif()

# -----------------------------------------------------------------------------
# Core Library Target (w02 baseline + w03 header-only concurrency modules)
# -----------------------------------------------------------------------------
find_package(Threads REQUIRED)

add_library(embedded_ai_core STATIC
    src/core/virtual_frame_buffer.cpp
)
add_library(embedded_ai::core ALIAS embedded_ai_core)

target_compile_features(embedded_ai_core PUBLIC cxx_std_17)
set_target_properties(embedded_ai_core PROPERTIES CXX_EXTENSIONS OFF)

target_include_directories(embedded_ai_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(embedded_ai_core
    PUBLIC
        Threads::Threads
        project_sanitizers
    PRIVATE
        project_warnings
)

# -----------------------------------------------------------------------------
# Tests (Auto-enabled once w03 stress test source is authored)
# -----------------------------------------------------------------------------
if(EMBEDDED_AI_BUILD_TESTS)
    enable_testing()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_bounded_queue_stress.cpp")
        add_executable(test_bounded_queue_stress
            tests/test_bounded_queue_stress.cpp
        )
        target_link_libraries(test_bounded_queue_stress
            PRIVATE
                embedded_ai::core
                project_warnings
        )
        add_test(NAME bounded_queue_stress COMMAND test_bounded_queue_stress)
    endif()
endif()
