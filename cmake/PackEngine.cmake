add_library(pack-record STATIC src/engine/record_bindings.cpp)
target_include_directories(pack-record PUBLIC src)
target_compile_features(pack-record PUBLIC cxx_std_20)

add_library(pack-runtime STATIC
    src/engine/pack.cpp src/engine/application.cpp
    src/scripts/program.cpp src/scripts/detail/context.c
    src/content/json_detail.cpp src/content/sha256.cpp)
target_link_libraries(pack-runtime PUBLIC pack-record PRIVATE he-lua nlohmann_json::nlohmann_json he-picosha2)
target_compile_definitions(pack-runtime PRIVATE PACK_VM_NO_DIAGNOSTICS)
set_target_properties(pack-runtime PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)

add_executable(pack-engine src/engine/main.cpp)
target_link_libraries(pack-engine PRIVATE pack-runtime SDL3::SDL3-static)
if(PACK_ENGINE_ONLY)
    install(TARGETS pack-engine RUNTIME DESTINATION bin COMPONENT pack-engine)
else()
    install(TARGETS pack-engine RUNTIME DESTINATION bin COMPONENT pack-engine EXCLUDE_FROM_ALL)
endif()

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
