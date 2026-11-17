option(HACKER_ELITE_COMPILER_CACHE "Use ccache for local compilation when available" ON)

if(HACKER_ELITE_COMPILER_CACHE AND CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
    find_program(HACKER_ELITE_CCACHE_PROGRAM NAMES ccache)
    if(HACKER_ELITE_CCACHE_PROGRAM)
        foreach(language IN ITEMS C CXX)
            # An explicit launcher, including an empty one, belongs to the caller.
            if(NOT DEFINED CMAKE_${language}_COMPILER_LAUNCHER)
                set(CMAKE_${language}_COMPILER_LAUNCHER "${HACKER_ELITE_CCACHE_PROGRAM}")
            endif()
        endforeach()
    endif()
endif()
