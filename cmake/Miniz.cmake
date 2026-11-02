include(FetchContent)

FetchContent_Declare(miniz_source
    URL https://github.com/richgel999/miniz/releases/download/3.1.2/miniz-3.1.2.zip
    URL_HASH SHA256=f0446d863f9c19926ad9483c523fdc42e42b8d4a6a431d27e09d49c79a140d9a
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(miniz_source)

add_library(miniz STATIC "${miniz_source_SOURCE_DIR}/miniz.c")
target_include_directories(miniz SYSTEM PUBLIC "${miniz_source_SOURCE_DIR}")
target_compile_definitions(miniz PUBLIC MINIZ_NO_ARCHIVE_WRITING_APIS MINIZ_NO_ZLIB_COMPATIBLE_NAMES)
