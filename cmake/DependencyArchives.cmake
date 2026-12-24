include(FetchContent)

set(HACKER_ELITE_DEPENDENCY_CACHE "" CACHE PATH "Directory for reusing pinned dependency archives")

function(hacker_elite_declare_dependency name)
    if(HACKER_ELITE_DEPENDENCY_CACHE)
        set(download_directory DOWNLOAD_DIR "${HACKER_ELITE_DEPENDENCY_CACHE}/${name}")
    endif()
    FetchContent_Declare(${name} ${download_directory} ${ARGN})
endfunction()
