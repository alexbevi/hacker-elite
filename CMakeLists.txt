cmake_minimum_required(VERSION 3.28)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS version")
endif()

project(HackerElite VERSION 0.1.0 LANGUAGES C CXX)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(minimum_compiler_version 12)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$")
    set(minimum_compiler_version 15)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(minimum_compiler_version 19.36)
else()
    message(FATAL_ERROR "Unsupported C++ compiler: ${CMAKE_CXX_COMPILER_ID}")
endif()
if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS minimum_compiler_version)
    message(FATAL_ERROR "${CMAKE_CXX_COMPILER_ID} ${minimum_compiler_version} or newer is required")
endif()

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(cmake/SDL.cmake)

add_executable(hacker-elite WIN32 MACOSX_BUNDLE src/app/main.cpp)
target_compile_features(hacker-elite PRIVATE cxx_std_20)
set_target_properties(hacker-elite PROPERTIES
    CXX_EXTENSIONS OFF
    MACOSX_BUNDLE_GUI_IDENTIFIER org.hackerelite.app
    MACOSX_BUNDLE_BUNDLE_NAME "Hacker Elite"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)
target_link_libraries(hacker-elite PRIVATE SDL3::SDL3-static)

if(MSVC)
    target_compile_options(hacker-elite PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(hacker-elite PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(HACKER_ELITE_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)
if(HACKER_ELITE_SANITIZERS)
    if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang|GNU)$")
        message(FATAL_ERROR "Sanitizers require GCC or Clang")
    endif()
    target_compile_options(hacker-elite PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(hacker-elite PRIVATE -fsanitize=address,undefined)
endif()

install(TARGETS hacker-elite BUNDLE DESTINATION . RUNTIME DESTINATION bin)
if(APPLE)
    set(license_directory "hacker-elite.app/Contents/Resources/licenses")
else()
    set(license_directory "share/licenses/hacker-elite")
endif()
install(FILES COPYING NOTICE DESTINATION "${license_directory}")
install(FILES "${sdl3_SOURCE_DIR}/LICENSE.txt"
    DESTINATION "${license_directory}" RENAME SDL3-LICENSE.txt)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME window-lifecycle COMMAND hacker-elite --smoke-test)
    set_tests_properties(window-lifecycle PROPERTIES
        TIMEOUT 10
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software"
    )
endif()
