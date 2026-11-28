cmake_minimum_required(VERSION 3.16)

project(pow_links VERSION 0.1.0 LANGUAGES C CXX)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/SHA3IUF/sha3.c")
    execute_process(
        COMMAND git submodule update --init --recursive
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE AND NOT IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build universal macOS binary")
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS deployment version")
    endif()
endif()

set(CMAKE_XCODE_ATTRIBUTE_EXCLUDED_ARCHS[sdk=iphonesimulator*] "")

set(LIB_PATH "${CMAKE_BINARY_DIR}/build")
set(BIN_PATH "${CMAKE_BINARY_DIR}/build")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${LIB_PATH}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${BIN_PATH}")

set(public_headers "${CMAKE_CURRENT_SOURCE_DIR}/src/bridge.hpp")

set(POW_LINKS_SOURCES
    src/bridge.hpp
    src/bridge.cpp
    src/pow_links.cpp
    SHA3IUF/sha3.c
)
if(WIN32)
    list(APPEND POW_LINKS_SOURCES src/bridge.def)
endif()

add_library(pow_links SHARED ${POW_LINKS_SOURCES})

if(MSVC)
    target_compile_options(pow_links PRIVATE /W3 /O2)
elseif(MINGW)
    target_compile_options(pow_links PRIVATE -Wall -O3)
    target_link_options(pow_links PRIVATE -static -static-libstdc++ -static-libgcc)
elseif(ANDROID)
    # 16 KB ELF page alignment required for Android 15+ devices (Google Play),
    # with section GC so stripped Release builds stay compact and self-contained
    # when linked against c++_static (no libc++_shared.so runtime dependency).
    target_compile_options(pow_links PRIVATE -Wall -O3 -ffunction-sections -fdata-sections)
    target_link_options(pow_links PRIVATE -Wl,-z,max-page-size=16384 -Wl,--gc-sections)
elseif(APPLE)
    target_compile_options(pow_links PRIVATE -Wall -O3)
else()
    target_compile_options(pow_links PRIVATE -Wall -O3)
    target_link_options(pow_links PRIVATE -static-libstdc++ -static-libgcc)
endif()

if(NOT ANDROID AND NOT IOS AND (WIN32 OR UNIX))
    add_executable(generator src/generator.cpp src/pow_links.cpp SHA3IUF/sha3.c)
    if(MSVC)
        target_compile_options(generator PRIVATE /W3 /O2)
    elseif(MINGW)
        target_compile_options(generator PRIVATE -Wall -O3)
        target_link_options(generator PRIVATE -static -static-libstdc++ -static-libgcc)
    elseif(APPLE)
        target_compile_options(generator PRIVATE -Wall -O3)
    else()
        target_compile_options(generator PRIVATE -Wall -O3)
        target_link_options(generator PRIVATE -static-libstdc++ -static-libgcc)
    endif()
endif()

if(APPLE)
    set_target_properties(pow_links PROPERTIES
        FRAMEWORK TRUE
        FRAMEWORK_VERSION C
        MACOSX_FRAMEWORK_IDENTIFIER network.zenon.powlinks
        MACOSX_FRAMEWORK_BUNDLE_VERSION "1"
        MACOSX_FRAMEWORK_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        VERSION "${PROJECT_VERSION}"
        SOVERSION 1.0.0
        PUBLIC_HEADER "${public_headers}"
    )
endif()
