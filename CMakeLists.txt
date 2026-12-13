cmake_minimum_required(VERSION 3.16)
project(edge_vision_lab VERSION 0.1.0 LANGUAGES CXX)

option(ENABLE_ASAN "Enable AddressSanitizer and UBSan" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(BUILD_TESTING "Build unit tests" ON)

if(ENABLE_ASAN AND ENABLE_TSAN)
    message(FATAL_ERROR "ENABLE_ASAN and ENABLE_TSAN cannot be enabled simultaneously.")
endif()

add_library(frame_core STATIC
    src/frame_buffer.cpp
)
target_include_directories(frame_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(frame_core PUBLIC cxx_std_17)
target_compile_options(frame_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(frame_cli
    src/main.cpp
)
target_link_libraries(frame_cli PRIVATE frame_core)
target_compile_options(frame_cli PRIVATE -Wall -Wextra -Wpedantic)

if(ENABLE_ASAN)
    foreach(tgt IN ITEMS frame_core frame_cli)
        target_compile_options(${tgt} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -g)
        # [예제 2 재현 시 아래 1줄을 주석 처리해 링크 에러와 --verbose 출력을 확인]
         target_link_options(${tgt} PRIVATE -fsanitize=address,undefined)
    endforeach()
elseif(ENABLE_TSAN)
    foreach(tgt IN ITEMS frame_core frame_cli)
        target_compile_options(${tgt} PRIVATE -fsanitize=thread -fno-omit-frame-pointer -g)
        target_link_options(${tgt} PRIVATE -fsanitize=thread)
    endforeach()
endif()
