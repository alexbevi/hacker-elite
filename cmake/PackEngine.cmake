add_library(pack-files STATIC src/resources/detail.cpp)
target_include_directories(pack-files PUBLIC src)
target_compile_features(pack-files PUBLIC cxx_std_20)

add_library(pack-messages STATIC src/content/catalog.cpp src/i18n/icu_data.cpp src/i18n/message.cpp)
target_link_libraries(pack-messages PUBLIC pack-files PRIVATE nlohmann_json::nlohmann_json he-icu-i18n miniz)
target_compile_definitions(pack-messages PRIVATE U_HIDE_DRAFT_API)

add_library(pack-record STATIC src/engine/record_bindings.cpp)
target_include_directories(pack-record PUBLIC src)
target_compile_features(pack-record PUBLIC cxx_std_20)

add_library(pack-runtime STATIC
    src/engine/pack.cpp src/engine/application.cpp src/ui/font.cpp
    src/scripts/program.cpp src/scripts/detail/context.c
    src/content/json_detail.cpp src/content/sha256.cpp)
target_link_libraries(pack-runtime PUBLIC pack-record PRIVATE pack-messages he-lua nlohmann_json::nlohmann_json he-picosha2 freetype harfbuzz)
target_compile_definitions(pack-runtime PRIVATE PACK_VM_NO_DIAGNOSTICS PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS)
set_target_properties(pack-runtime PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)

add_executable(pack-engine src/engine/main.cpp src/ui/font_cascade.cpp src/ui/text_renderer.cpp
    src/ui/image_texture.cpp src/resources/image.cpp)
target_compile_definitions(pack-engine PRIVATE PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS)
target_link_libraries(pack-engine PRIVATE pack-runtime SDL3::SDL3-static)
add_custom_command(TARGET pack-engine POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:pack-engine>/icu"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${icu_data_file}" "$<TARGET_FILE_DIR:pack-engine>/icu"
    VERBATIM)
set(pack_engine_install_scope)
if(NOT PACK_ENGINE_ONLY)
    set(pack_engine_install_scope EXCLUDE_FROM_ALL)
endif()
install(TARGETS pack-engine RUNTIME DESTINATION bin COMPONENT pack-engine ${pack_engine_install_scope})
install(FILES "${icu_data_file}" DESTINATION share/hacker-elite/icu COMPONENT pack-engine ${pack_engine_install_scope})
install(FILES "${icu_source_SOURCE_DIR}/LICENSE" DESTINATION share/licenses/hacker-elite
    RENAME ICU-LICENSE.txt COMPONENT pack-engine ${pack_engine_install_scope})
install(FILES "${miniz_source_SOURCE_DIR}/LICENSE" DESTINATION share/licenses/hacker-elite
    RENAME miniz-LICENSE.txt COMPONENT pack-engine ${pack_engine_install_scope})
install(FILES LICENSES/FreeType-THIRD-PARTY.txt LICENSES/HarfBuzz-THIRD-PARTY.txt
    DESTINATION share/licenses/hacker-elite COMPONENT pack-engine ${pack_engine_install_scope})
install(FILES "${freetype_source_SOURCE_DIR}/docs/FTL.TXT"
    DESTINATION share/licenses/hacker-elite RENAME FreeType-FTL.txt COMPONENT pack-engine ${pack_engine_install_scope})
install(FILES "${freetype_source_SOURCE_DIR}/LICENSE.TXT"
    DESTINATION share/licenses/hacker-elite RENAME FreeType-LICENSE.txt COMPONENT pack-engine ${pack_engine_install_scope})
install(FILES "${harfbuzz_source_SOURCE_DIR}/COPYING"
    DESTINATION share/licenses/hacker-elite RENAME HarfBuzz-COPYING.txt COMPONENT pack-engine ${pack_engine_install_scope})
unset(pack_engine_install_scope)

if(BUILD_TESTING)
    add_executable(event-pump-contract tests/event_pump.cpp)
    target_include_directories(event-pump-contract PRIVATE src)
    target_compile_features(event-pump-contract PRIVATE cxx_std_20)
    target_link_libraries(event-pump-contract PRIVATE SDL3::SDL3-static)
    add_test(NAME event-pump-contract COMMAND event-pump-contract)
    set_tests_properties(event-pump-contract PROPERTIES TIMEOUT 15
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")

    add_test(NAME pack-engine-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/pack_engine.py"
        "$<TARGET_FILE:pack-engine>")
    set_tests_properties(pack-engine-contract PROPERTIES TIMEOUT 60
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
endif()
