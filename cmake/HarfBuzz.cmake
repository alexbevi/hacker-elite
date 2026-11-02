include(FetchContent)

function(hacker_elite_add_harfbuzz)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
    set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)
    set(BUILD_SHARED_LIBS OFF)
    set(SKIP_INSTALL_ALL ON)
    set(HB_HAVE_FREETYPE ON)
    foreach(feature IN ITEMS CAIRO GRAPHITE2 GLIB ICU GOBJECT INTROSPECTION
            CORETEXT UNISCRIBE GDI DIRECTWRITE WASM)
        set(HB_HAVE_${feature} OFF)
    endforeach()
    foreach(component IN ITEMS UTILS SUBSET RASTER VECTOR GPU)
        set(HB_BUILD_${component} OFF)
    endforeach()
    set(HB_BUILD_GPU_DEMO OFF)
    FetchContent_Declare(harfbuzz_source
        URL https://github.com/harfbuzz/harfbuzz/releases/download/15.0.0/harfbuzz-15.0.0.tar.xz
        URL_HASH SHA256=968536e9abd782f07f7954044c0c4020199fcdd39b41d221ec42d2a3be4a44df
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(harfbuzz_source)
    if(NOT TARGET harfbuzz)
        message(FATAL_ERROR "Pinned HarfBuzz source is unavailable; configure with FETCHCONTENT_FULLY_DISCONNECTED=OFF to fetch it")
    endif()
    set(harfbuzz_source_SOURCE_DIR "${harfbuzz_source_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

hacker_elite_add_harfbuzz()
