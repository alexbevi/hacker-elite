include(FetchContent)

FetchContent_Declare(lua_source
    URL https://www.lua.org/ftp/lua-5.5.1.tar.gz
    URL_HASH SHA256=1c4b4068d67061f2a2231ad2b5422e77acea1487ea9890f6320af614f4373dce
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(lua_source)
include("${CMAKE_CURRENT_LIST_DIR}/patches/Lua551Numeric.cmake")
hacker_elite_patch_lua("${lua_source_SOURCE_DIR}")

# Embed the core and selected libraries, without standalone tools or module loaders.
set(lua_files lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject
    lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib
    lbaselib lmathlib lstrlib ltablib lutf8lib)
set(lua_sources)
foreach(file IN LISTS lua_files)
    list(APPEND lua_sources "${lua_source_SOURCE_DIR}/src/${file}.c")
endforeach()
add_library(he-lua STATIC ${lua_sources})
target_include_directories(he-lua SYSTEM PUBLIC "${lua_source_SOURCE_DIR}/src")
set_target_properties(he-lua PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
if(UNIX AND NOT APPLE)
    target_link_libraries(he-lua PRIVATE m)
endif()
