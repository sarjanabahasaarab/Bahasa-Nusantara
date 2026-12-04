cmake_minimum_required(VERSION 3.22.1)
project(nusantara_desktop_jni C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

get_filename_component(NUSANTARA_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../../" ABSOLUTE)
set(ARM64_SRC "${NUSANTARA_ROOT}/src/runtime/os/arch/arm64")

add_library(nusantara_desktop_jni SHARED
    desktop-compositor-jni.c
    "${ARM64_SRC}/framebuffer-native-surface.c"
    "${ARM64_SRC}/desktop-compositor-native-bridge.c"
    "${ARM64_SRC}/desktop-compositor-wire-abi-v1.c"
    "${ARM64_SRC}/desktop-compositor-host-abi-v1.c"
)
target_include_directories(nusantara_desktop_jni PRIVATE "${ARM64_SRC}")
target_compile_options(nusantara_desktop_jni PRIVATE -Wall -Wextra -Werror -Wpedantic)
target_link_libraries(nusantara_desktop_jni PRIVATE log)
