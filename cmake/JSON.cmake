include(FetchContent)

function(hacker_elite_add_json)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(JSON_BuildTests OFF)
    set(JSON_Install OFF)
    set(JSON_SystemInclude ON)
    set(JSON_ImplicitConversions OFF)
    FetchContent_Declare(json_source
        URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
        URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(json_source)
    if(NOT TARGET nlohmann_json::nlohmann_json)
        message(FATAL_ERROR "Pinned JSON source is unavailable; configure with FETCHCONTENT_FULLY_DISCONNECTED=OFF to fetch it")
    endif()
    set(json_source_SOURCE_DIR "${json_source_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

hacker_elite_add_json()
