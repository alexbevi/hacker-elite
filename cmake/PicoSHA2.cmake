include(FetchContent)

# v1.0.1, immutable commit; use only the header, not upstream examples/tests.
FetchContent_Declare(picosha2_source
    URL https://codeload.github.com/okdshin/PicoSHA2/tar.gz/161cb3fc4170fa7a3eca9e582cebd27cc4d1fe29
    URL_HASH SHA256=6cf473a00c98298d3ddee0aed853e3c799791f49dbc01c996ea46cb248e85802
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR hacker-elite-header-only
)
FetchContent_MakeAvailable(picosha2_source)
if(NOT EXISTS "${picosha2_source_SOURCE_DIR}/picosha2.h")
    message(FATAL_ERROR "Pinned PicoSHA2 source is unavailable; configure with FETCHCONTENT_FULLY_DISCONNECTED=OFF to fetch it")
endif()
add_library(he-picosha2 INTERFACE)
target_include_directories(he-picosha2 SYSTEM INTERFACE "${picosha2_source_SOURCE_DIR}")
