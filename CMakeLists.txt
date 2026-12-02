cmake_minimum_required(VERSION 3.22)
project(sgsuggest_v2 CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Scrabble GO Suggester v2 payload. Layered per RESEARCH-REBUILD:
# sdk/ (platform shell: resolver, hooks, obfuscation), core/
# (pure logic), model/ (generated-model constants), solvers/
# (DAWG core + strategies), modes live in src/payload.cpp with
# the shell (licensing, overlay, bug report).
#
# Third-party static libs (curl/OpenSSL) are reused from the
# v1 tree's prebuilt arm64 archives until v2 grows its own
# third_party build; override with -DSG_TP_DIR=...
set(SG_TP_DIR "${CMAKE_SOURCE_DIR}/../scrabble-go-suggester/native/third_party"
    CACHE PATH "v1 third_party dir with curl-android/openssl-android")
if(NOT EXISTS ${SG_TP_DIR}/curl-android/lib/libcurl.a OR
   NOT EXISTS ${SG_TP_DIR}/openssl-android/lib/libssl.a)
    message(FATAL_ERROR
        "Static curl/OpenSSL not found under SG_TP_DIR=${SG_TP_DIR}")
endif()

add_library(sgsuggest_payload SHARED
    src/payload.cpp
    shell/keyauth.cpp
    shell/license_manager.cpp
    solvers/dawg_gb.cpp
    solvers/dawg_naspa.cpp
    solvers/dawg_us.cpp
    third_party/And64InlineHook/And64InlineHook.cpp
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/backends/imgui_impl_opengl3.cpp
)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

# Per-build random seed for sgobf.h (never committed).
set(SG_SEED_HPP ${CMAKE_BINARY_DIR}/sg_seed.h)
add_custom_command(
    OUTPUT ${SG_SEED_HPP}
    COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_SOURCE_DIR}/tools/gen_seed.py ${SG_SEED_HPP}
    COMMENT "Generating per-build obfuscation seed")
target_sources(sgsuggest_payload PRIVATE ${SG_SEED_HPP})

# Embedded UI font header from the committed TTF.
set(SG_FONT_HPP ${CMAKE_BINARY_DIR}/sg_font_generated.h)
add_custom_command(
    OUTPUT ${SG_FONT_HPP}
    COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_SOURCE_DIR}/tools/gen_font_header.py
            ${CMAKE_SOURCE_DIR}/third_party/Roboto-Regular.ttf
            ${SG_FONT_HPP}
    DEPENDS ${CMAKE_SOURCE_DIR}/third_party/Roboto-Regular.ttf
    COMMENT "Generating embedded font header")
target_sources(sgsuggest_payload PRIVATE ${SG_FONT_HPP})

# Bug-report webhook, injected at build time from the v1 tree
# into a generated header in the build dir (never committed).
# If the v1 tree is absent the build proceeds with an empty
# webhook and the bug report explains itself in the menu.
set(SG_WEBHOOK_HPP ${CMAKE_BINARY_DIR}/webhook_generated.hpp)
add_custom_command(
    OUTPUT ${SG_WEBHOOK_HPP}
    COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_SOURCE_DIR}/tools/gen_webhook_header.py
            ${SG_WEBHOOK_HPP}
    COMMENT "Injecting bug-report webhook (build-time only)")
target_sources(sgsuggest_payload PRIVATE ${SG_WEBHOOK_HPP})

target_include_directories(sgsuggest_payload PRIVATE
    ${CMAKE_SOURCE_DIR}/sdk
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/solvers
    ${CMAKE_SOURCE_DIR}/model
    ${CMAKE_SOURCE_DIR}/shell
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party
    ${CMAKE_SOURCE_DIR}/third_party/And64InlineHook
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_BINARY_DIR}
    ${SG_TP_DIR}/curl-android/include
    ${SG_TP_DIR}/openssl-android/include
)

target_link_libraries(sgsuggest_payload PRIVATE
    ${SG_TP_DIR}/curl-android/lib/libcurl.a
    ${SG_TP_DIR}/openssl-android/lib/libssl.a
    ${SG_TP_DIR}/openssl-android/lib/libcrypto.a
    EGL
    GLESv3
    android
    log
    dl
)

target_compile_options(sgsuggest_payload PRIVATE
    -Wall -Wno-unused-parameter -fvisibility=hidden)

set(SG_LAB_VERSION_STR "5.0.0-lab.4" CACHE STRING "payload version string")
target_compile_definitions(sgsuggest_payload PRIVATE
    SG_LAB_VERSION_STR="${SG_LAB_VERSION_STR}")
