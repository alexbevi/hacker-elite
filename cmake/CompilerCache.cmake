option(HACKER_ELITE_COMPILER_CACHE "Use ccache for local compilation when available" ON)

if(HACKER_ELITE_COMPILER_CACHE AND CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
    find_program(HACKER_ELITE_CCACHE_PROGRAM NAMES ccache)
    if(HACKER_ELITE_CCACHE_PROGRAM)
        cmake_path(IS_PREFIX CMAKE_SOURCE_DIR "${CMAKE_BINARY_DIR}" NORMALIZE build_in_checkout)
        foreach(language IN ITEMS C CXX)
            # An explicit launcher, including an empty one, belongs to the caller.
            if(NOT DEFINED CMAKE_${language}_COMPILER_LAUNCHER)
                set(CMAKE_${language}_COMPILER_LAUNCHER "${HACKER_ELITE_CCACHE_PROGRAM}")
                if(build_in_checkout
                   AND CMAKE_${language}_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$"
                   AND NOT CMAKE_${language}_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
                    # Matching layouts produce the same relative source and debug paths.
                    set(CMAKE_${language}_COMPILER_LAUNCHER
                        "${CMAKE_COMMAND}" -E env "CCACHE_BASEDIR=${CMAKE_SOURCE_DIR}"
                        "${HACKER_ELITE_CCACHE_PROGRAM}")
                    add_compile_options(
                        "$<$<COMPILE_LANGUAGE:${language}>:-fdebug-prefix-map=${CMAKE_BINARY_DIR}=.>")
                endif()
            endif()
        endforeach()
    endif()
endif()
