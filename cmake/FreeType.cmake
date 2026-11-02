include(FetchContent)

function(hacker_elite_add_freetype)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(BUILD_SHARED_LIBS OFF)
    set(SKIP_INSTALL_ALL ON)
    foreach(dependency IN ITEMS ZLIB BZIP2 PNG HARFBUZZ BROTLI HVF)
        set(FT_DISABLE_${dependency} ON)
    endforeach()
    set(FT_ENABLE_ERROR_STRINGS ON)
    FetchContent_Declare(freetype_source
        URL https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz
        URL_HASH SHA256=93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(freetype_source)
    if(NOT TARGET freetype)
        message(FATAL_ERROR "Pinned FreeType source is unavailable; configure with FETCHCONTENT_FULLY_DISCONNECTED=OFF to fetch it")
    endif()
    set(freetype_source_SOURCE_DIR "${freetype_source_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

hacker_elite_add_freetype()
