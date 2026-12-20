cmake_minimum_required(VERSION 3.22)

project(MeetPlace
    VERSION 0.1.0
    LANGUAGES C CXX
)

include(CTest)

# Project configuration

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Keep third-party libraries inside the application binary where possible.
# In particular, a shared libdatachannel dylib makes the macOS bundle depend
# on the build machine unless deployment copies and rewrites it correctly.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build third-party libraries statically" FORCE)

if(APPLE AND NOT IOS)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS version")
endif()

# Qt

find_package(Qt6 6.10 REQUIRED COMPONENTS
    Core
    Quick
    VirtualKeyboard
    Multimedia
    Network
    WebSockets
)

qt_standard_project_setup(REQUIRES 6.10)

# Dependencies

include(FetchContent)

# Mbed TLS

set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)

set(USE_STATIC_MBEDTLS_LIBRARY ON CACHE BOOL "" FORCE)
set(USE_SHARED_MBEDTLS_LIBRARY OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    mbedtls_archive
    URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.7/mbedtls-3.6.7.tar.bz2
    URL_HASH SHA256=a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6
)

FetchContent_MakeAvailable(mbedtls_archive)

set(mbedtls_SOURCE_DIR "${mbedtls_archive_SOURCE_DIR}")

target_compile_definitions(mbedtls
    PUBLIC MBEDTLS_SSL_DTLS_SRTP
)

list(PREPEND CMAKE_MODULE_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake"
)

# libdatachannel

set(USE_MBEDTLS ON CACHE BOOL "" FORCE)
set(USE_GNUTLS OFF CACHE BOOL "" FORCE)

set(ENABLE_MBEDTLS OFF CACHE BOOL "" FORCE)
set(ENABLE_OPENSSL OFF CACHE BOOL "" FORCE)
set(ENABLE_NSS OFF CACHE BOOL "" FORCE)

set(ENABLE_WARNINGS ON CACHE BOOL "" FORCE)
set(ENABLE_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

set(PREFER_SYSTEM_LIB OFF CACHE BOOL "" FORCE)
set(USE_SYSTEM_SRTP OFF CACHE BOOL "" FORCE)
set(USE_SYSTEM_JUICE OFF CACHE BOOL "" FORCE)
set(USE_SYSTEM_USRSCTP OFF CACHE BOOL "" FORCE)
set(USE_SYSTEM_PLOG OFF CACHE BOOL "" FORCE)
set(USE_SYSTEM_JSON OFF CACHE BOOL "" FORCE)

set(NO_EXAMPLES ON CACHE BOOL "" FORCE)
set(NO_TESTS ON CACHE BOOL "" FORCE)
set(LIBSRTP_TEST_APPS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    libdatachannel
    GIT_REPOSITORY https://github.com/paullouisageneau/libdatachannel.git
    GIT_TAG 6b1e2e620f1e37f0eafeee702eaea0043cb305fd
    GIT_SUBMODULES_RECURSE TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=<SOURCE_DIR>
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ApplyRelayPolicy.cmake"
)

FetchContent_MakeAvailable(libdatachannel)

# Keep upstream Opus tests out of our CTest suite without changing the
# project's BUILD_TESTING setting (Opus also consults that variable).
function(meetplace_add_opus)
    set(BUILD_TESTING OFF)
    set(BUILD_SHARED_LIBS OFF)
    set(OPUS_BUILD_PROGRAMS OFF)
    set(OPUS_BUILD_TESTING OFF)
    set(OPUS_BUILD_SHARED_LIBRARY OFF)
    # Avoid upstream ARM runtime-detection configuration failures for the PoC.
    set(OPUS_DISABLE_INTRINSICS ON)
    FetchContent_Declare(opus_source
        GIT_REPOSITORY https://github.com/xiph/opus.git
        GIT_TAG 5ec2f3c915d0529b94a3a302969c673531654824
    )
    FetchContent_MakeAvailable(opus_source)
endfunction()
meetplace_add_opus()

# OpenH264 has no upstream CMake build. This PoC builds its portable C++
# sources, without platform assembly, from the pinned upstream source lists.
FetchContent_Declare(openh264_source
    GIT_REPOSITORY https://github.com/cisco/openh264.git
    GIT_TAG 8c7008aeb6335e7d36ab0d9a023a63f82a8eaac0
)
FetchContent_MakeAvailable(openh264_source)
include(cmake/OpenH264.cmake)

# Project modules

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(importedcontent)
endif()

add_subdirectory(core)

if(BUILD_TESTING)
    find_package(Qt6 6.10 REQUIRED COMPONENTS Test)
    add_subdirectory(tests/unit)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/media-sandbox/CMakeLists.txt")
    add_subdirectory(tests/media-sandbox)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/call-sandbox/CMakeLists.txt")
    add_subdirectory(tests/call-sandbox)
endif()

add_subdirectory(app)
