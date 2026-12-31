# ICU's supported builds use Autoconf or MSBuild. Keep this static adapter tied
# to the release's own source lists rather than maintaining a parallel file list.
hacker_elite_declare_dependency(icu_source
    URL https://github.com/unicode-org/icu/releases/download/release-79.1/icu4c-79.1-sources.tgz
    URL_HASH SHA256=06fa63ecb521048f8082f12ad988f6b678d90cbd88aafce24cbc94902b191d99
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(icu_source)
if(NOT EXISTS "${icu_source_SOURCE_DIR}/source/common/sources.txt")
    message(FATAL_ERROR "Pinned ICU source is unavailable; configure with FETCHCONTENT_FULLY_DISCONNECTED=OFF to fetch it")
endif()

include(TestBigEndian)
test_big_endian(icu_big_endian)
if(icu_big_endian)
    message(FATAL_ERROR "The pinned ICU data package supports little-endian targets only")
endif()
find_package(Threads REQUIRED)
foreach(component IN ITEMS common i18n)
    file(STRINGS "${icu_source_SOURCE_DIR}/source/${component}/sources.txt" component_sources)
    list(TRANSFORM component_sources PREPEND "${icu_source_SOURCE_DIR}/source/${component}/")
    add_library(he-icu-${component} STATIC ${component_sources})
    target_compile_features(he-icu-${component} PRIVATE cxx_std_17)
    target_include_directories(he-icu-${component} SYSTEM PUBLIC
        "${icu_source_SOURCE_DIR}/source/common" "${icu_source_SOURCE_DIR}/source/i18n")
    target_compile_definitions(he-icu-${component} PUBLIC U_STATIC_IMPLEMENTATION
        UCONFIG_NO_FILE_IO=1 U_ENABLE_DYLOAD=0 U_CHARSET_IS_UTF8=1)
    # Upstream calls its own deprecated compatibility APIs internally.
    target_compile_definitions(he-icu-${component} PRIVATE U_ATTRIBUTE_DEPRECATED=)
    if(MSVC)
        target_compile_options(he-icu-${component} PRIVATE /utf-8)
    endif()
endforeach()
target_sources(he-icu-common PRIVATE "${icu_source_SOURCE_DIR}/source/stubdata/stubdata.cpp")
target_compile_definitions(he-icu-common PRIVATE U_COMMON_IMPLEMENTATION)
target_compile_definitions(he-icu-i18n PRIVATE U_I18N_IMPLEMENTATION)
target_link_libraries(he-icu-common PRIVATE Threads::Threads)
if(WIN32)
    target_link_libraries(he-icu-common PRIVATE advapi32)
endif()
target_link_libraries(he-icu-i18n PUBLIC he-icu-common)

set(icu_data_file "${icu_source_SOURCE_DIR}/source/data/in/icudt79l.dat")
file(SHA256 "${icu_data_file}" icu_data_hash)
if(NOT icu_data_hash STREQUAL "208a8392975e81a351fd9e3759f7a2c7a5659c97ef258c7a7435e2d9c31a61ce")
    message(FATAL_ERROR "Pinned ICU data package has changed")
endif()
if(NOT PACK_ENGINE_ONLY)
    install(FILES "${icu_data_file}" DESTINATION share/hacker-elite/icu)
    install(FILES "${icu_source_SOURCE_DIR}/LICENSE"
        DESTINATION share/licenses/hacker-elite RENAME ICU-LICENSE.txt)
endif()
