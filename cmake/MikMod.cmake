include(FetchContent)

# Only the library's no-sound software driver is used; SDL owns future device I/O.
function(hacker_elite_add_mikmod)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    foreach(option IN ITEMS ALSA OSS ESD PULSE SNDIO NAS COREAUDIO DSOUND WASAPI WINMM
            XAUDIO2 STDOUT PIPE AIX HPUX SUNAUDIO VITA OPENAL SDL AIFF WAV RAW DL THREADS
            SIMD RPATH SHARED)
        set(ENABLE_${option} OFF)
    endforeach()
    set(ENABLE_STATIC ON)
    set(DISABLE_DEPACKERS ON)
    set(DISABLE_HQMIXER ON)
    FetchContent_Declare(mikmod_source
        URL https://downloads.sourceforge.net/project/mikmod/libmikmod/3.3.16/libmikmod-3.3.16.tar.gz
        URL_HASH SHA256=7b24e41468b0dfe7fae1104ae6a0d7c52e04a65e1851b268c7074e4d06685a53
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(mikmod_source)
    if(NOT TARGET mikmod-static)
        message(FATAL_ERROR "Pinned MikMod source is unavailable; configure with FETCHCONTENT_FULLY_DISCONNECTED=OFF to fetch it")
    endif()
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/MikMod3316.cmake")
    hacker_elite_patch_mikmod("${mikmod_source_SOURCE_DIR}")
    target_include_directories(mikmod-static SYSTEM PUBLIC "${mikmod_source_SOURCE_DIR}/include")
    target_compile_definitions(mikmod-static PUBLIC MIKMOD_STATIC)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # glibc hides random() from upstream's player under strict C11.
        target_compile_definitions(mikmod-static PRIVATE _DEFAULT_SOURCE)
    endif()
    set_target_properties(mikmod-static PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
    set(mikmod_source_SOURCE_DIR "${mikmod_source_SOURCE_DIR}" PARENT_SCOPE)
endfunction()
hacker_elite_add_mikmod()
