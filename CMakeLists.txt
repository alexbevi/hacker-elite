cmake_minimum_required(VERSION 3.28)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS version")
endif()

project(HackerElite VERSION 0.1.0 LANGUAGES C CXX)

include(cmake/CompilerCache.cmake)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(minimum_compiler_version 12)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$")
    set(minimum_compiler_version 15)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(minimum_compiler_version 19.36)
else()
    message(FATAL_ERROR "Unsupported C++ compiler: ${CMAKE_CXX_COMPILER_ID}")
endif()
if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS minimum_compiler_version)
    message(FATAL_ERROR "${CMAKE_CXX_COMPILER_ID} ${minimum_compiler_version} or newer is required")
endif()

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(cmake/SDL.cmake)
include(cmake/Miniz.cmake)
include(cmake/TIFF.cmake)
include(cmake/FreeType.cmake)
include(cmake/HarfBuzz.cmake)
include(cmake/JSON.cmake)
include(cmake/PicoSHA2.cmake)
include(cmake/ICU.cmake)
include(cmake/Lua.cmake)
include(cmake/MikMod.cmake)
include(cmake/SoftFloat.cmake)
include(CTest)
if(BUILD_TESTING)
    find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
    add_test(NAME developer-check-tooling COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/developer_check.py")
    add_test(NAME opening-trace-tooling COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/opening_trace.py")
    if(UNIX)
        add_test(NAME replay-job-tooling COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/replay_job.py")
        set_tests_properties(replay-job-tooling PROPERTIES TIMEOUT 60)
    endif()
    add_test(NAME compiler-cache-tooling COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/compiler_cache.py")
    add_test(NAME audit-coverage COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/audit_coverage.py")
    add_test(NAME audit-coverage-tooling COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/audit_coverage.py")
    add_test(NAME comment-ratchet COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/comment_ratchet.py")
    add_test(NAME comment-ratchet-tooling COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/comment_ratchet.py")
endif()

add_library(hacker-elite-frontend STATIC src/app/options_screen.cpp src/app/console_page.cpp src/app/voice_analysis_page.cpp src/app/company_contact_page.cpp src/app/voice_phone_page.cpp src/app/password_screen_page.cpp src/app/bank_transfer_form.cpp src/app/bank_transfer_page.cpp src/app/host_record_page.cpp src/app/stock_market_page.cpp src/app/account_registration_page.cpp src/app/high_security_page.cpp src/app/public_service_page.cpp src/app/mission_contact_page.cpp src/app/gateway_catalogue_page.cpp src/app/hardware_market_page.cpp src/app/help_page.cpp src/app/news_page.cpp src/app/mission_board_page.cpp src/app/file_server_page.cpp src/app/log_screen_page.cpp src/app/software_market_page.cpp src/app/person_record_page.cpp src/app/criminal_record_page.cpp src/app/remote_computer.cpp src/app/startup_policy.cpp src/app/desktop.cpp src/app/registration_screen.cpp src/app/login_screen.cpp src/app/catalog_login_options.cpp src/app/frontend.cpp src/app/obituary_screen.cpp src/app/makers_screen.cpp src/app/disavowed_screen.cpp src/app/quicksave_bar.cpp src/app/connection_analysis_pane.cpp)
target_include_directories(hacker-elite-frontend PUBLIC src)
target_link_libraries(hacker-elite-frontend PUBLIC hacker-elite-login PRIVATE hacker-elite-session hacker-elite-preferences hacker-elite-debug PUBLIC hacker-elite-audio-content)
add_executable(hacker-elite WIN32 MACOSX_BUNDLE src/app/main.cpp)
add_library(hacker-elite-debug STATIC src/debug/log.cpp src/debug/error_report.cpp)
target_include_directories(hacker-elite-debug PUBLIC src)
add_library(hacker-elite-launch STATIC src/app/default_launch.cpp)
target_include_directories(hacker-elite-launch PUBLIC src)
target_link_libraries(hacker-elite-launch PUBLIC hacker-elite-resources SDL3::SDL3-static)
add_library(hacker-elite-resources STATIC
    src/resources/archive.cpp src/resources/detail.cpp src/resources/resources.cpp src/resources/gateway_definitions.cpp
    src/resources/lan_definition.cpp
    src/resources/image.cpp src/resources/scale.cpp src/resources/tiff.cpp)
if(MSVC)
    set_source_files_properties(src/resources/scale.cpp PROPERTIES COMPILE_OPTIONS /fp:strict)
else()
    set_source_files_properties(src/resources/scale.cpp PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
endif()
target_include_directories(hacker-elite-resources PUBLIC src)
target_link_libraries(hacker-elite-resources PRIVATE miniz TIFF::tiff hacker-elite-debug)
add_library(hacker-elite-fonts STATIC src/ui/font.cpp src/ui/font_set.cpp src/ui/font_cascade.cpp)
target_include_directories(hacker-elite-fonts PUBLIC src)
target_link_libraries(hacker-elite-fonts PRIVATE freetype harfbuzz hacker-elite-debug)
add_library(hacker-elite-ui STATIC src/ui/image_texture.cpp src/ui/text_renderer.cpp src/ui/cypher_grid.cpp
    src/ui/theme.cpp src/ui/login_preview.cpp src/ui/caption_reveal.cpp src/ui/button_manager.cpp src/ui/button_flash.cpp
    src/ui/tooltip.cpp src/ui/text_box.cpp src/ui/legacy_text.cpp src/ui/button_background.cpp
    src/ui/world_map_viewport.cpp src/ui/world_map_layout.cpp src/ui/map_route.cpp src/ui/scroll_bar.cpp)
if(MSVC)
    set_source_files_properties(src/ui/theme.cpp src/ui/world_map_viewport.cpp src/ui/world_map_layout.cpp src/ui/expanded_map.cpp src/ui/gateway_layout.cpp src/ui/memory_pane.cpp src/ui/scroll_bar.cpp PROPERTIES COMPILE_OPTIONS /fp:strict)
else()
    set_source_files_properties(src/ui/theme.cpp src/ui/world_map_viewport.cpp src/ui/world_map_layout.cpp src/ui/expanded_map.cpp src/ui/gateway_layout.cpp src/ui/memory_pane.cpp src/ui/scroll_bar.cpp PROPERTIES COMPILE_OPTIONS -ffp-contract=off)
endif()
target_include_directories(hacker-elite-ui PUBLIC src)
target_link_libraries(hacker-elite-ui PUBLIC hacker-elite-resources hacker-elite-fonts SDL3::SDL3-static)
target_link_libraries(hacker-elite-ui PRIVATE hacker-elite-i18n hacker-elite-layout hacker-elite-debug)
add_executable(hacker-elite-probe tools/asset_probe.cpp)
target_link_libraries(hacker-elite-probe PRIVATE hacker-elite-resources miniz nlohmann_json::nlohmann_json)
add_library(hacker-elite-profiles STATIC src/profiles/profile_directory.cpp src/profiles/profile_name.cpp
    src/profiles/profile_retirement.cpp src/profiles/onboarding_profile.cpp src/profiles/standalone_onboarding.cpp src/profiles/onboarding_identity.cpp)
target_include_directories(hacker-elite-profiles PUBLIC src)
target_link_libraries(hacker-elite-profiles PRIVATE miniz hacker-elite-content-runtime nlohmann_json::nlohmann_json hacker-elite-debug)
add_executable(hacker-elite-profile-probe tools/profile_probe.cpp)
target_link_libraries(hacker-elite-profile-probe PRIVATE hacker-elite-profiles nlohmann_json::nlohmann_json)
add_executable(hacker-elite-font-probe tools/font_probe.cpp)
target_link_libraries(hacker-elite-font-probe PRIVATE hacker-elite-fonts hacker-elite-resources miniz)
add_executable(hacker-elite-shape-probe tools/shape_probe.cpp)
target_link_libraries(hacker-elite-shape-probe PRIVATE hacker-elite-layout hacker-elite-fonts
    hacker-elite-i18n hacker-elite-resources miniz nlohmann_json::nlohmann_json)
add_library(hacker-elite-content STATIC src/content/content_pack.cpp src/content/catalog_set.cpp
    src/content/json_detail.cpp src/content/sha256.cpp)
target_include_directories(hacker-elite-content PUBLIC src)
target_link_libraries(hacker-elite-content PRIVATE hacker-elite-resources hacker-elite-i18n nlohmann_json::nlohmann_json he-picosha2 hacker-elite-debug)
add_executable(hacker-elite-catalog-probe tools/catalog_probe.cpp)
target_link_libraries(hacker-elite-catalog-probe PRIVATE hacker-elite-content nlohmann_json::nlohmann_json)
add_library(hacker-elite-i18n STATIC src/i18n/icu_data.cpp src/i18n/message.cpp
    src/i18n/text_buffer.cpp src/i18n/utf8.cpp)
target_include_directories(hacker-elite-i18n PUBLIC src)
target_compile_definitions(hacker-elite-i18n PRIVATE U_HIDE_DRAFT_API)
target_link_libraries(hacker-elite-i18n PRIVATE he-icu-i18n hacker-elite-resources miniz)
add_library(hacker-elite-layout STATIC src/ui/text_paragraph.cpp src/ui/detail/font_resolver.cpp)
target_include_directories(hacker-elite-layout PUBLIC src)
target_compile_definitions(hacker-elite-layout PRIVATE U_HIDE_DRAFT_API)
target_link_libraries(hacker-elite-layout PRIVATE hacker-elite-fonts hacker-elite-i18n he-icu-common)
add_library(hacker-elite-login STATIC src/ui/voice_analyser_window.cpp src/ui/decypher_window.cpp src/ui/ip_lookup_window.cpp src/ui/agent_directory_window.cpp src/ui/revelation_tracker_window.cpp src/ui/progress_tool_window.cpp src/ui/security_bypass_window.cpp src/ui/file_tool_window.cpp src/ui/file_server_rows.cpp src/ui/access_log_rows.cpp src/ui/trace_tracker_window.cpp src/ui/gateway_device_window.cpp src/ui/password_breaker_window.cpp src/ui/tutorial_daemon.cpp src/ui/mail_picker.cpp src/ui/mail_composer.cpp src/ui/text_input_owner.cpp src/ui/wrapped_text.cpp src/ui/document_pane.cpp src/ui/mail_reader.cpp src/ui/mission_pane.cpp src/ui/scroll_text.cpp src/ui/software_launcher.cpp src/ui/status_pane.cpp src/ui/memory_pane.cpp src/ui/gateway_layout.cpp src/ui/hardware_pane.cpp src/ui/bank_account.cpp src/ui/bank_menu.cpp src/ui/finance_pane.cpp src/ui/desktop_dialler.cpp src/ui/expanded_map.cpp src/ui/links.cpp src/ui/compact_map.cpp src/ui/hud_cpu.cpp src/ui/hud_notifications.cpp src/ui/hud_toolbar.cpp src/ui/hud_header.cpp src/ui/gateway_boot.cpp src/ui/gateway_explanation.cpp src/ui/nearest_gateway.cpp src/ui/catalog_login.cpp src/ui/login_help.cpp src/ui/login_exit.cpp src/ui/login_actions.cpp src/ui/login_roster.cpp src/ui/login_retirement.cpp src/ui/login_loading.cpp src/ui/public_server_membership.cpp src/ui/public_server_menu.cpp src/ui/remote_text.cpp src/ui/public_server_about.cpp src/ui/loading_sequence.cpp src/ui/loading_scene.cpp src/ui/phone_dialler.cpp src/ui/message_box.cpp src/ui/login_controls.cpp src/ui/login_input.cpp)
target_include_directories(hacker-elite-login PUBLIC src)
target_link_libraries(hacker-elite-login PUBLIC hacker-elite-profiles hacker-elite-content hacker-elite-layout hacker-elite-ui)
target_link_libraries(hacker-elite-login PRIVATE hacker-elite-content-runtime hacker-elite-session hacker-elite-debug)
add_library(hacker-elite-scripts STATIC src/scripts/extended_math.cpp src/scripts/program.cpp src/scripts/detail/context.c)
target_include_directories(hacker-elite-scripts PUBLIC src)
target_link_libraries(hacker-elite-scripts PRIVATE he-lua hacker-elite-math hacker-elite-debug)
set_target_properties(hacker-elite-scripts PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS OFF)
add_executable(hacker-elite-pack-probe tools/pack_probe.cpp)
add_library(hacker-elite-content-runtime STATIC src/content/content_set.cpp src/content/mission_offer.cpp)
target_include_directories(hacker-elite-content-runtime PUBLIC src)
target_link_libraries(hacker-elite-content-runtime PRIVATE hacker-elite-content hacker-elite-scripts nlohmann_json::nlohmann_json hacker-elite-debug)
target_link_libraries(hacker-elite-pack-probe PRIVATE hacker-elite-content-runtime nlohmann_json::nlohmann_json)
add_executable(hacker-elite-script-probe tools/script_probe.cpp)
target_link_libraries(hacker-elite-script-probe PRIVATE hacker-elite-scripts hacker-elite-content nlohmann_json::nlohmann_json)
add_executable(hacker-elite-message-probe tools/message_probe.cpp)
target_link_libraries(hacker-elite-message-probe PRIVATE hacker-elite-i18n hacker-elite-resources)
add_executable(hacker-elite-text-probe tools/text_probe.cpp)
target_link_libraries(hacker-elite-text-probe PRIVATE hacker-elite-i18n hacker-elite-resources nlohmann_json::nlohmann_json)

add_library(hacker-elite-math STATIC src/math/extended_float.cpp)
target_include_directories(hacker-elite-math PUBLIC src)
target_link_libraries(hacker-elite-math PRIVATE he-softfloat)

add_library(hacker-elite-calendar STATIC src/game/game_date.cpp src/game/game_date_text.cpp)
target_include_directories(hacker-elite-calendar PUBLIC src)
target_link_libraries(hacker-elite-calendar PRIVATE hacker-elite-content)
add_executable(hacker-elite-date-probe tools/date_probe.cpp)
target_link_libraries(hacker-elite-date-probe PRIVATE hacker-elite-calendar nlohmann_json::nlohmann_json)

add_library(hacker-elite-session STATIC src/game/console_operation.cpp src/game/player_balance_change.cpp src/game/voice_analyser.cpp src/game/voice_transfer.cpp src/game/session_company_contacts.cpp src/game/account_registration.cpp src/game/stock_market_trade.cpp src/game/host_records.cpp src/game/bank_transfer_access.cpp src/game/session_bank_transfer.cpp src/game/account_change_mission.cpp src/game/remove_computer_mission.cpp src/game/trace_user_mission.cpp src/game/financial_mission.cpp src/game/bank_transfer.cpp src/game/bank_robbery.cpp src/game/bank_transfer_submission.cpp src/game/bank_robbery_admission.cpp src/game/bank_robbery_outcome.cpp src/game/criminal_edit.cpp src/game/session_criminal_edit.cpp src/game/decypher_task.cpp src/game/decypher.cpp src/game/cypher_target.cpp src/game/high_security.cpp src/game/initialized_computers.cpp src/game/security_disable_task.cpp src/game/security_bypass_task.cpp src/game/lan_discovery.cpp src/game/lan_pursuit.cpp src/game/security_reset.cpp src/game/security_disable.cpp src/game/record_change_mission.cpp src/game/record_edit_access.cpp src/game/social_security_access.cpp src/game/social_security_edit.cpp src/game/academic_access.cpp src/game/academic_edit.cpp src/game/academic_record.cpp src/game/person_record.cpp src/game/social_security_record.cpp src/game/criminal_record.cpp src/game/decrypter_task.cpp src/game/decrypter.cpp src/game/file_delete_mission.cpp src/game/file_deleter_task.cpp src/game/file_deleter.cpp src/game/log_deleter.cpp src/game/log_undeleter.cpp src/game/log_modifier.cpp src/game/ip_lookup.cpp src/game/agent_directory.cpp src/game/log_trace.cpp src/game/npc_mission_dispatch.cpp src/game/npc_mission_attempt.cpp src/game/npc_connection.cpp src/game/log_tool_task.cpp src/game/session_log_target.cpp src/game/mission_contact.cpp src/game/mission_contact_facts.cpp src/game/world_schedule.cpp src/game/mission_expiry.cpp src/game/fine_generation.cpp src/game/fine_assignment.cpp src/game/fine_payment.cpp src/game/fine_expiry.cpp src/game/fine_failure.cpp src/game/mission_generation.cpp src/game/company_world.cpp src/game/company_stock.cpp src/game/computer_activity.cpp src/game/company_administrators.cpp src/game/bank_loan_interest.cpp src/game/membership_fee.cpp src/game/gateway_catalogue.cpp src/game/gateway_exchange.cpp src/game/hardware_market.cpp src/game/gateway_device.cpp src/game/mission_board.cpp src/game/session_mail.cpp src/game/mail_rule.cpp src/game/mail_response.cpp src/game/all_deletion_news.cpp src/game/computer_destruction_news.cpp src/game/all_file_generation.cpp src/game/all_file_theft.cpp src/game/file_mission.cpp src/game/file_copier_task.cpp src/game/file_copier.cpp src/game/session_file_target.cpp src/game/trace_tracker.cpp src/game/session_security.cpp src/game/scheduled_world_dispatch.cpp src/game/world_security.cpp src/game/password_task.cpp src/game/access_codes.cpp src/game/password_breaker.cpp src/game/software_market.cpp src/game/session_files.cpp src/game/file_bank.cpp src/game/record_bank.cpp src/game/access_log.cpp src/game/access_log_rule.cpp src/game/financial_bank.cpp src/game/session_financial.cpp src/game/task_registry.cpp src/game/task_cpu_policy.cpp src/game/tutorial_progression.cpp src/game/world_link_policy.cpp src/game/world_authentication.cpp src/game/bank_loan_terms.cpp src/game/session_autosave.cpp src/game/session_random.cpp src/game/session_start_date.cpp
    src/game/session_command.cpp src/game/session_world_updates.cpp src/game/session_file_tool.cpp src/game/session_hud_state.cpp src/game/gateway_locations.cpp src/game/gateway_seizure.cpp src/game/obituary.cpp src/game/player_runtime.cpp src/game/player_financial.cpp src/game/session_account.cpp src/game/session_state.cpp src/game/session_actors.cpp src/game/actor_world.cpp src/game/actor_history.cpp src/game/actor_ratings.cpp src/game/actor_connections.cpp src/game/incoming_mail.cpp src/game/rating_change.cpp src/game/caught_immediate.cpp src/game/caught_response.cpp src/game/caught_legal.cpp src/game/person_legal.cpp src/game/session_creation.cpp src/game/session_record.cpp src/game/session_record_schedule.cpp src/game/session_storage.cpp src/game/game_session.cpp src/game/session_clock.cpp src/game/plot.cpp src/game/terminal_session.cpp)
target_include_directories(hacker-elite-session PUBLIC src)
target_link_libraries(hacker-elite-session PRIVATE hacker-elite-calendar hacker-elite-content-runtime hacker-elite-profiles hacker-elite-math miniz nlohmann_json::nlohmann_json hacker-elite-debug)
add_executable(hacker-elite-session-probe tools/session_probe.cpp)
target_link_libraries(hacker-elite-session-probe PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
add_executable(hacker-elite-session-storage-probe tools/session_storage_probe.cpp)
target_link_libraries(hacker-elite-session-storage-probe PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)

add_library(hacker-elite-preferences STATIC src/config/preferences.cpp)
target_include_directories(hacker-elite-preferences PUBLIC src)
target_link_libraries(hacker-elite-preferences PRIVATE hacker-elite-content nlohmann_json::nlohmann_json)
add_executable(hacker-elite-preferences-probe tools/preferences_probe.cpp)
target_link_libraries(hacker-elite-preferences-probe PRIVATE hacker-elite-preferences nlohmann_json::nlohmann_json)

add_library(hacker-elite-audio STATIC src/audio/un05_decoder.cpp src/audio/wave_sample.cpp src/audio/effect_voices.cpp src/audio/audio_output.cpp)
find_package(Threads REQUIRED)
target_link_libraries(hacker-elite-debug PUBLIC Threads::Threads)
target_include_directories(hacker-elite-audio PUBLIC src)
target_link_libraries(hacker-elite-audio PRIVATE mikmod-static SDL3::SDL3-static Threads::Threads hacker-elite-debug)

add_executable(hacker-elite-music-probe tools/music_probe.cpp)
target_link_libraries(hacker-elite-music-probe PRIVATE hacker-elite-audio hacker-elite-content nlohmann_json::nlohmann_json)

add_executable(hacker-elite-sound-probe tools/sound_probe.cpp)
target_link_libraries(hacker-elite-sound-probe PRIVATE hacker-elite-audio hacker-elite-content nlohmann_json::nlohmann_json)

add_library(hacker-elite-audio-content STATIC src/audio/menu_music.cpp src/audio/click_sound.cpp src/audio/effect_playback.cpp)
target_include_directories(hacker-elite-audio-content PUBLIC src)
target_link_libraries(hacker-elite-audio-content PUBLIC hacker-elite-audio hacker-elite-resources SDL3::SDL3-static PRIVATE hacker-elite-debug)

add_executable(hacker-elite-menu-music-probe tools/menu_music_probe.cpp)
target_link_libraries(hacker-elite-menu-music-probe PRIVATE hacker-elite-audio-content nlohmann_json::nlohmann_json)

add_executable(hacker-elite-audio-probe tools/audio_probe.cpp)
target_link_libraries(hacker-elite-audio-probe PRIVATE hacker-elite-audio hacker-elite-resources SDL3::SDL3-static nlohmann_json::nlohmann_json)

set(project_targets hacker-elite-math hacker-elite hacker-elite-resources hacker-elite-ui hacker-elite-probe
    hacker-elite-fonts hacker-elite-font-probe hacker-elite-content hacker-elite-catalog-probe
    hacker-elite-i18n hacker-elite-message-probe hacker-elite-text-probe hacker-elite-shape-probe hacker-elite-layout hacker-elite-login hacker-elite-scripts hacker-elite-script-probe hacker-elite-pack-probe)
list(APPEND project_targets hacker-elite-audio-content hacker-elite-menu-music-probe hacker-elite-audio hacker-elite-music-probe hacker-elite-sound-probe hacker-elite-audio-probe)
list(APPEND project_targets hacker-elite-preferences hacker-elite-preferences-probe)
list(APPEND project_targets hacker-elite-content-runtime hacker-elite-calendar hacker-elite-date-probe)
list(APPEND project_targets hacker-elite-session hacker-elite-session-probe)
list(APPEND project_targets hacker-elite-session-storage-probe)
list(APPEND project_targets hacker-elite-profiles hacker-elite-profile-probe hacker-elite-frontend)
list(APPEND project_targets hacker-elite-launch hacker-elite-debug)
if(BUILD_TESTING)
    add_executable(debug-log-contract tests/debug_log.cpp)
    target_link_libraries(debug-log-contract PRIVATE hacker-elite-debug)
    list(APPEND project_targets debug-log-contract)
    add_test(NAME debug-log-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/debug_log.py"
        "$<TARGET_FILE:debug-log-contract>")
    set_tests_properties(debug-log-contract PROPERTIES TIMEOUT 30)
    add_executable(script-debug-contract tests/script_debug.cpp)
    target_link_libraries(script-debug-contract PRIVATE hacker-elite-content-runtime)
    list(APPEND project_targets script-debug-contract)
    add_test(NAME script-debug-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/script_debug.py"
        "$<TARGET_FILE:script-debug-contract>")
    set_tests_properties(script-debug-contract PROPERTIES TIMEOUT 60)
    add_test(NAME debug-cli-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/debug_cli.py"
        "$<TARGET_FILE:hacker-elite>")
    set_tests_properties(debug-cli-contract PROPERTIES TIMEOUT 90
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(all-theft-consequence-contract tests/all_theft_consequence.cpp)
    target_link_libraries(all-theft-consequence-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets all-theft-consequence-contract)
    add_test(NAME all-theft-consequence-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_consequence.py" "$<TARGET_FILE:all-theft-consequence-contract>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-theft-consequence-contract PROPERTIES TIMEOUT 300)
    add_executable(trace-admission-contract tests/trace_admission.cpp)
    target_link_libraries(trace-admission-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets trace-admission-contract)
    add_test(NAME trace-admission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/trace_admission.py"
        "$<TARGET_FILE:trace-admission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(trace-admission-contract PROPERTIES TIMEOUT 420)
    add_test(NAME computer-hacked-news-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/computer_hacked_news.py"
        "$<TARGET_FILE:trace-admission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(computer-hacked-news-contract PROPERTIES TIMEOUT 240)

    add_executable(caught-immediate-contract tests/caught_immediate.cpp)
    target_link_libraries(caught-immediate-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets caught-immediate-contract)
    add_test(NAME caught-immediate-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/caught_immediate.py"
        "$<TARGET_FILE:caught-immediate-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(caught-immediate-contract PROPERTIES TIMEOUT 240)

    add_executable(caught-response-contract tests/caught_response.cpp)
    target_link_libraries(caught-response-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets caught-response-contract)
    add_test(NAME caught-response-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/caught_response.py"
        "$<TARGET_FILE:caught-response-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(caught-response-contract PROPERTIES TIMEOUT 420)
    add_test(NAME caught-connection-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/caught_connection.py"
        "$<TARGET_FILE:caught-response-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(caught-connection-contract PROPERTIES TIMEOUT 300)

    add_executable(caught-legal-contract tests/caught_legal.cpp)
    target_link_libraries(caught-legal-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets caught-legal-contract)
    add_test(NAME caught-legal-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/caught_legal.py"
        "$<TARGET_FILE:caught-legal-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(caught-legal-contract PROPERTIES TIMEOUT 240)

    add_executable(scheduled-legal-contract tests/scheduled_legal.cpp)
    target_link_libraries(scheduled-legal-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets scheduled-legal-contract)
    add_test(NAME scheduled-legal-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/scheduled_legal.py"
        "$<TARGET_FILE:scheduled-legal-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(scheduled-legal-contract PROPERTIES TIMEOUT 240)

    add_executable(person-legal-contract tests/person_legal.cpp)
    target_link_libraries(person-legal-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets person-legal-contract)
    add_test(NAME person-legal-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/person_legal.py"
        "$<TARGET_FILE:person-legal-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(person-legal-contract PROPERTIES TIMEOUT 240)

    add_executable(incoming-mail-contract tests/incoming_mail.cpp)
    target_link_libraries(incoming-mail-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets incoming-mail-contract)
    add_test(NAME incoming-mail-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/incoming_mail.py"
        "$<TARGET_FILE:incoming-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(incoming-mail-contract PROPERTIES TIMEOUT 180)

    add_executable(actor-connections-contract tests/actor_connections.cpp)
    target_link_libraries(actor-connections-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets actor-connections-contract)
    add_test(NAME actor-connections-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/actor_connections.py"
        "$<TARGET_FILE:actor-connections-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(actor-connections-contract PROPERTIES TIMEOUT 240)

    add_executable(actor-ratings-contract tests/actor_ratings.cpp)
    target_link_libraries(actor-ratings-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets actor-ratings-contract)
    add_test(NAME actor-ratings-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/actor_ratings.py"
        "$<TARGET_FILE:actor-ratings-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(actor-ratings-contract PROPERTIES TIMEOUT 180)

    add_executable(utf8-validation-contract tests/utf8_validation.cpp)
    target_link_libraries(utf8-validation-contract PRIVATE hacker-elite-i18n nlohmann_json::nlohmann_json)
    list(APPEND project_targets utf8-validation-contract)
    add_test(NAME utf8-validation-contract COMMAND utf8-validation-contract)

    add_executable(actor-history-contract tests/actor_history.cpp)
    target_link_libraries(actor-history-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets actor-history-contract)
    add_test(NAME actor-history-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/actor_history.py"
        "$<TARGET_FILE:actor-history-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(actor-history-contract PROPERTIES TIMEOUT 150)

    add_executable(actor-world-contract tests/actor_world.cpp)
    target_link_libraries(actor-world-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets actor-world-contract)
    add_test(NAME actor-world-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/actor_world.py"
        "$<TARGET_FILE:actor-world-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(actor-world-contract PROPERTIES TIMEOUT 180)

    add_executable(player-financial-contract tests/player_financial.cpp)
    target_link_libraries(player-financial-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets player-financial-contract)
    add_test(NAME player-financial-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/player_financial.py"
        "$<TARGET_FILE:player-financial-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(player-financial-contract PROPERTIES TIMEOUT 120)

    add_executable(player-runtime-contract tests/player_runtime.cpp)
    target_link_libraries(player-runtime-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets player-runtime-contract)
    add_test(NAME player-runtime-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/player_runtime.py"
        "$<TARGET_FILE:player-runtime-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(player-runtime-contract PROPERTIES TIMEOUT 120)

    add_executable(obituary-contract tests/obituary.cpp)
    target_link_libraries(obituary-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets obituary-contract)
    add_test(NAME obituary-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/obituary.py"
        "$<TARGET_FILE:obituary-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(obituary-contract PROPERTIES TIMEOUT 120)

    add_executable(obituary-capture-contract tests/obituary_capture.cpp)
    target_link_libraries(obituary-capture-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets obituary-capture-contract)
    add_test(NAME obituary-capture-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/obituary_capture.py"
        "$<TARGET_FILE:obituary-capture-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(obituary-capture-contract PROPERTIES TIMEOUT 120)

    add_executable(gateway-seizure-contract tests/gateway_seizure.cpp)
    target_link_libraries(gateway-seizure-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets gateway-seizure-contract)
    add_test(NAME gateway-seizure-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_seizure.py"
        "$<TARGET_FILE:gateway-seizure-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-seizure-contract PROPERTIES TIMEOUT 120)

    add_executable(fine-generation-contract tests/fine_generation.cpp)
    target_link_libraries(fine-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-generation-contract)
    add_test(NAME fine-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_generation.py"
        "$<TARGET_FILE:fine-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-generation-contract PROPERTIES TIMEOUT 240)

    add_executable(player-balance-change-contract tests/player_balance_change.cpp)
    target_link_libraries(player-balance-change-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets player-balance-change-contract)
    add_test(NAME player-balance-change-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/player_balance_change.py"
        "$<TARGET_FILE:player-balance-change-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(player-balance-change-contract PROPERTIES TIMEOUT 300)

    add_executable(mission-advance-balance-contract tests/mission_advance_balance.cpp)
    target_link_libraries(mission-advance-balance-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets mission-advance-balance-contract)
    add_test(NAME mission-advance-balance-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_advance_balance.py"
        "$<TARGET_FILE:mission-advance-balance-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-advance-balance-contract PROPERTIES TIMEOUT 300)

    add_executable(mission-reward-balance-contract tests/mission_reward_balance.cpp)
    target_link_libraries(mission-reward-balance-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets mission-reward-balance-contract)
    add_test(NAME mission-reward-balance-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_reward_balance.py"
        "$<TARGET_FILE:mission-reward-balance-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-reward-balance-contract PROPERTIES TIMEOUT 300)

    add_executable(fine-assignment-contract tests/fine_assignment.cpp)
    target_link_libraries(fine-assignment-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-assignment-contract)
    add_test(NAME fine-assignment-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_assignment.py"
        "$<TARGET_FILE:fine-assignment-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-assignment-contract PROPERTIES TIMEOUT 300)

    add_test(NAME fine-advance-balance-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_advance_balance.py"
        "$<TARGET_FILE:fine-assignment-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-advance-balance-contract PROPERTIES TIMEOUT 300)

    add_executable(bank-robbery-contract tests/bank_robbery.cpp)
    target_link_libraries(bank-robbery-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets bank-robbery-contract)
    add_test(NAME bank-robbery-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_robbery.py"
        "$<TARGET_FILE:bank-robbery-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-robbery-contract PROPERTIES TIMEOUT 180)
    add_executable(bank-robbery-admission-contract tests/bank_robbery_admission.cpp)
    target_link_libraries(bank-robbery-admission-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets bank-robbery-admission-contract)
    add_test(NAME bank-robbery-admission-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_robbery_admission.py" "$<TARGET_FILE:bank-robbery-admission-contract>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-robbery-admission-contract PROPERTIES TIMEOUT 300)

    add_executable(bank-robbery-outcome-contract tests/bank_robbery_outcome.cpp)
    target_link_libraries(bank-robbery-outcome-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets bank-robbery-outcome-contract)
    add_test(NAME bank-robbery-outcome-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_robbery_outcome.py" "$<TARGET_FILE:bank-robbery-outcome-contract>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-robbery-outcome-contract PROPERTIES TIMEOUT 300)

    add_executable(bank-robbery-dispatch-contract tests/bank_robbery_dispatch.cpp)
    target_link_libraries(bank-robbery-dispatch-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets bank-robbery-dispatch-contract)
    add_test(NAME bank-robbery-dispatch-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_robbery_dispatch.py" "$<TARGET_FILE:bank-robbery-dispatch-contract>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-robbery-dispatch-contract PROPERTIES TIMEOUT 240)

    add_executable(player-bank-transfer-contract tests/player_bank_transfer.cpp)
    target_link_libraries(player-bank-transfer-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets player-bank-transfer-contract)
    add_test(NAME player-bank-transfer-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/player_bank_transfer.py" "$<TARGET_FILE:player-bank-transfer-contract>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(player-bank-transfer-contract PROPERTIES TIMEOUT 300)

    add_executable(fine-payment-contract tests/fine_payment.cpp)
    target_link_libraries(fine-payment-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-payment-contract)
    add_test(NAME fine-payment-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_payment.py"
        "$<TARGET_FILE:fine-payment-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-payment-contract PROPERTIES TIMEOUT 300)
    add_executable(fine-due-dispatch-contract tests/fine_due_dispatch.cpp)
    target_link_libraries(fine-due-dispatch-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-due-dispatch-contract)
    add_test(NAME fine-due-dispatch-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_due_dispatch.py"
        "$<TARGET_FILE:fine-due-dispatch-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-due-dispatch-contract PROPERTIES TIMEOUT 300)
    add_executable(fine-schedule-contract tests/fine_schedule.cpp)
    target_link_libraries(fine-schedule-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-schedule-contract)
    add_test(NAME fine-schedule-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_schedule.py"
        "$<TARGET_FILE:fine-schedule-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-schedule-contract PROPERTIES TIMEOUT 300)
    add_executable(fine-expiry-contract tests/fine_expiry.cpp)
    target_link_libraries(fine-expiry-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-expiry-contract)
    add_test(NAME fine-expiry-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_expiry.py"
        "$<TARGET_FILE:fine-expiry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-expiry-contract PROPERTIES TIMEOUT 300)
    add_executable(fine-failure-contract tests/fine_failure.cpp)
    target_link_libraries(fine-failure-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-failure-contract)
    add_test(NAME fine-failure-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_failure.py"
        "$<TARGET_FILE:fine-failure-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-failure-contract PROPERTIES TIMEOUT 240)

    add_executable(fine-abandonment-contract tests/fine_abandonment.cpp)
    target_link_libraries(fine-abandonment-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-abandonment-contract)
    add_test(NAME fine-abandonment-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_abandonment.py"
        "$<TARGET_FILE:fine-abandonment-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-abandonment-contract PROPERTIES TIMEOUT 300)

    add_executable(fine-confirmation-contract tests/fine_confirmation.cpp)
    target_link_libraries(fine-confirmation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-confirmation-contract)
    add_test(NAME fine-confirmation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_confirmation.py"
        "$<TARGET_FILE:fine-confirmation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-confirmation-contract PROPERTIES TIMEOUT 240)

    add_executable(money-transfer-investigation-contract tests/money_transfer_investigation.cpp)
    target_link_libraries(money-transfer-investigation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets money-transfer-investigation-contract)
    add_test(NAME money-transfer-investigation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/money_transfer_investigation.py"
        "$<TARGET_FILE:money-transfer-investigation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(money-transfer-investigation-contract PROPERTIES TIMEOUT 180)

    add_executable(remove-computer-generation-contract tests/remove_computer_generation.cpp)
    target_link_libraries(remove-computer-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets remove-computer-generation-contract)
    add_test(NAME remove-computer-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/remove_computer_generation.py"
        "$<TARGET_FILE:remove-computer-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(remove-computer-generation-contract PROPERTIES TIMEOUT 420)
    add_test(NAME remove-user-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/remove_user_generation.py"
        "$<TARGET_FILE:remove-computer-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(remove-user-generation-contract PROPERTIES TIMEOUT 360)
    add_test(NAME frame-user-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_user_generation.py"
        "$<TARGET_FILE:remove-computer-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(frame-user-generation-contract PROPERTIES TIMEOUT 360)
    add_executable(account-change-generation-contract tests/account_change_generation.cpp)
    target_link_libraries(account-change-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets account-change-generation-contract)
    add_test(NAME account-change-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/account_change_generation.py"
        "$<TARGET_FILE:account-change-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(account-change-generation-contract PROPERTIES TIMEOUT 240)

    add_executable(financial-mission-generation-contract tests/financial_mission_generation.cpp)
    target_link_libraries(financial-mission-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets financial-mission-generation-contract)
    add_test(NAME financial-mission-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/financial_mission_generation.py"
        "$<TARGET_FILE:financial-mission-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(financial-mission-generation-contract PROPERTIES TIMEOUT 180)

    add_executable(bank-transfer-access-contract tests/bank_transfer_access.cpp)
    target_link_libraries(bank-transfer-access-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets bank-transfer-access-contract)
    add_test(NAME bank-transfer-access-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_transfer_access.py"
        "$<TARGET_FILE:bank-transfer-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-transfer-access-contract PROPERTIES TIMEOUT 180)

    add_executable(bank-transfer-contract tests/bank_transfer.cpp)
    target_link_libraries(bank-transfer-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets bank-transfer-contract)
    add_test(NAME bank-transfer-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_transfer.py"
        "$<TARGET_FILE:bank-transfer-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-transfer-contract PROPERTIES TIMEOUT 120)

    add_executable(financial-mission-contract tests/financial_mission.cpp)
    target_link_libraries(financial-mission-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets financial-mission-contract)
    add_test(NAME financial-mission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/financial_mission.py"
        "$<TARGET_FILE:financial-mission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(financial-mission-contract PROPERTIES TIMEOUT 300)

    add_executable(account-change-mission-contract tests/account_change_mission.cpp)
    target_link_libraries(account-change-mission-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets account-change-mission-contract)
    add_test(NAME account-change-mission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/account_change_mission.py"
        "$<TARGET_FILE:account-change-mission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(account-change-mission-contract PROPERTIES TIMEOUT 180)

    add_executable(remove-computer-mission-contract tests/remove_computer_mission.cpp)
    target_link_libraries(remove-computer-mission-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets remove-computer-mission-contract)
    add_test(NAME remove-computer-mission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/remove_computer_mission.py"
        "$<TARGET_FILE:remove-computer-mission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(remove-computer-mission-contract PROPERTIES TIMEOUT 180)

    add_executable(remove-computer-mail-contract tests/remove_computer_mail.cpp)
    target_link_libraries(remove-computer-mail-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets remove-computer-mail-contract)
    add_test(NAME remove-computer-mail-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/remove_computer_mail.py"
        "$<TARGET_FILE:remove-computer-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(remove-computer-mail-contract PROPERTIES TIMEOUT 600)

    add_executable(trace-user-mission-contract tests/trace_user_mission.cpp)
    target_link_libraries(trace-user-mission-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets trace-user-mission-contract)
    add_test(NAME trace-user-mission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/trace_user_mission.py"
        "$<TARGET_FILE:trace-user-mission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(trace-user-mission-contract PROPERTIES TIMEOUT 180)

    add_executable(trace-user-mail-contract tests/trace_user_mail.cpp)
    target_link_libraries(trace-user-mail-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets trace-user-mail-contract)
    add_test(NAME trace-user-mail-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/trace_user_mail.py"
        "$<TARGET_FILE:trace-user-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(trace-user-mail-contract PROPERTIES TIMEOUT 600)

    add_executable(record-change-mission-contract tests/record_change_mission.cpp)
    target_link_libraries(record-change-mission-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets record-change-mission-contract)
    add_test(NAME record-change-mission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/record_change_mission.py"
        "$<TARGET_FILE:record-change-mission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(record-change-mission-contract PROPERTIES TIMEOUT 120)
    add_executable(record-mission-contract tests/record_mission.cpp)
    target_link_libraries(record-mission-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets record-mission-contract)
    add_test(NAME record-mission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/record_mission.py"
        "$<TARGET_FILE:record-mission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(record-mission-contract PROPERTIES TIMEOUT 300)
    add_executable(company-admin-replacement-contract tests/company_admin_replacement.cpp)
    target_link_libraries(company-admin-replacement-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets company-admin-replacement-contract)
    add_test(NAME company-admin-replacement-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/company_admin_replacement.py"
        "$<TARGET_FILE:company-admin-replacement-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(company-admin-replacement-contract PROPERTIES TIMEOUT 180)
    add_executable(company-administrators-contract tests/company_administrators.cpp)
    target_link_libraries(company-administrators-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets company-administrators-contract)
    add_test(NAME company-administrators-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/company_administrators.py"
        "$<TARGET_FILE:company-administrators-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(company-administrators-contract PROPERTIES TIMEOUT 180)
    add_executable(person-factory-contract tests/person_factory.cpp)
    target_link_libraries(person-factory-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets person-factory-contract)
    add_test(NAME person-factory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/person_factory.py"
        "$<TARGET_FILE:person-factory-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(person-factory-contract PROPERTIES TIMEOUT 180)
    add_executable(world-population-contract tests/world_population.cpp)
    target_link_libraries(world-population-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets world-population-contract)
    add_test(NAME world-population-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_population.py"
        "$<TARGET_FILE:world-population-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(world-population-contract PROPERTIES TIMEOUT 180)
    add_executable(social-security-world-contract tests/social_security_world.cpp)
    target_link_libraries(social-security-world-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets social-security-world-contract)
    add_test(NAME social-security-world-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/social_security_world.py"
        "$<TARGET_FILE:social-security-world-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(social-security-world-contract PROPERTIES TIMEOUT 300)
    add_executable(high-security-authority-contract tests/high_security_authority.cpp)
    target_link_libraries(high-security-authority-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets high-security-authority-contract)
    add_test(NAME high-security-authority-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/high_security_authority.py"
        "$<TARGET_FILE:high-security-authority-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(high-security-authority-contract PROPERTIES TIMEOUT 240)
    add_executable(high-security-contract tests/high_security.cpp)
    target_link_libraries(high-security-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets high-security-contract)
    add_test(NAME high-security-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/high_security.py"
        "$<TARGET_FILE:high-security-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(high-security-contract PROPERTIES TIMEOUT 90)
    add_executable(financial-world-contract tests/financial_world.cpp)
    target_link_libraries(financial-world-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets financial-world-contract)
    add_test(NAME financial-world-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/financial_world.py"
        "$<TARGET_FILE:financial-world-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(financial-world-contract PROPERTIES TIMEOUT 180)

    add_executable(criminal-world-contract tests/criminal_world.cpp)
    target_link_libraries(criminal-world-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets criminal-world-contract)
    add_test(NAME criminal-world-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/criminal_world.py"
        "$<TARGET_FILE:criminal-world-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(criminal-world-contract PROPERTIES TIMEOUT 180)
    add_executable(bank-transfer-page-contract tests/bank_transfer_page.cpp)
    target_link_libraries(bank-transfer-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets bank-transfer-page-contract)
    add_test(NAME bank-transfer-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_transfer_page.py"
        "$<TARGET_FILE:bank-transfer-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-transfer-page-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")

    add_executable(financial-customer-contract tests/financial_customer.cpp)
    target_link_libraries(financial-customer-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets financial-customer-contract)
    add_test(NAME financial-customer-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/financial_customer.py"
        "$<TARGET_FILE:financial-customer-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(financial-customer-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")

    add_executable(financial-access-contract tests/financial_access.cpp)
    target_link_libraries(financial-access-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets financial-access-contract)
    add_test(NAME financial-access-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/financial_access.py"
        "$<TARGET_FILE:financial-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(financial-access-contract PROPERTIES TIMEOUT 120)

    add_executable(financial-opening-contract tests/financial_opening.cpp)
    target_link_libraries(financial-opening-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets financial-opening-contract)
    add_test(NAME financial-opening-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/financial_opening.py"
        "$<TARGET_FILE:financial-opening-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(financial-opening-contract PROPERTIES TIMEOUT 600)

    add_executable(criminal-opening-contract tests/criminal_opening.cpp)
    target_link_libraries(criminal-opening-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets criminal-opening-contract)
    add_test(NAME criminal-opening-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/criminal_opening.py"
        "$<TARGET_FILE:criminal-opening-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(criminal-opening-contract PROPERTIES TIMEOUT 600)
    add_executable(initialized-authority-contract tests/initialized_authority.cpp)
    target_link_libraries(initialized-authority-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets initialized-authority-contract)
    add_test(NAME initialized-authority-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/initialized_authority.py"
        "$<TARGET_FILE:initialized-authority-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(initialized-authority-contract PROPERTIES TIMEOUT 180)
    add_executable(public-service-entry-contract tests/public_service_entry.cpp)
    target_link_libraries(public-service-entry-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets public-service-entry-contract)
    add_test(NAME public-service-entry-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_service_entry.py"
        "$<TARGET_FILE:public-service-entry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    add_test(NAME bank-account-opening-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_service_entry.py"
        "$<TARGET_FILE:public-service-entry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --bank-opening)
    add_test(NAME stock-market-browsing-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_service_entry.py"
        "$<TARGET_FILE:public-service-entry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --stock-market)
    add_test(NAME lan-router-entry-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_service_entry.py"
        "$<TARGET_FILE:public-service-entry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan)
    add_test(NAME lan-scan-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_service_entry.py"
        "$<TARGET_FILE:public-service-entry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-scan)
    add_test(NAME lan-probe-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_service_entry.py"
        "$<TARGET_FILE:public-service-entry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-probe)
    set_tests_properties(public-service-entry-contract bank-account-opening-contract stock-market-browsing-contract lan-router-entry-contract lan-scan-task-contract lan-probe-task-contract PROPERTIES TIMEOUT 240
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(password-challenges-contract tests/password_challenges.cpp)
    target_link_libraries(password-challenges-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets password-challenges-contract)
    add_test(NAME password-challenges-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/password_challenges.py"
        "$<TARGET_FILE:password-challenges-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(password-challenges-contract PROPERTIES TIMEOUT 240)
    add_executable(password-authority-contract tests/password_authority.cpp)
    target_link_libraries(password-authority-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets password-authority-contract)
    add_test(NAME password-authority-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/password_authority.py"
        "$<TARGET_FILE:password-authority-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(password-authority-contract PROPERTIES TIMEOUT 480)
    add_executable(initialized-computers-contract tests/initialized_computers.cpp)
    target_link_libraries(initialized-computers-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets initialized-computers-contract)
    add_test(NAME initialized-computers-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/initialized_computers.py"
        "$<TARGET_FILE:initialized-computers-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(initialized-computers-contract PROPERTIES TIMEOUT 180)
    add_executable(company-world-contract tests/company_world.cpp)
    target_link_libraries(company-world-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets company-world-contract)
    add_test(NAME company-world-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/company_world.py"
        "$<TARGET_FILE:company-world-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(company-world-contract PROPERTIES TIMEOUT 180)
    add_executable(delivery-server-contract tests/delivery_server.cpp)
    target_link_libraries(delivery-server-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets delivery-server-contract)
    add_test(NAME delivery-server-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/delivery_server.py"
        "$<TARGET_FILE:delivery-server-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(delivery-server-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
    add_executable(file-server-factory-contract tests/file_server_factory.cpp)
    target_link_libraries(file-server-factory-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets file-server-factory-contract)
    add_test(NAME file-server-factory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_server_factory.py"
        "$<TARGET_FILE:file-server-factory-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(file-server-factory-contract PROPERTIES TIMEOUT 300)
    add_executable(internal-services-factory-contract tests/internal_services_factory.cpp)
    target_link_libraries(internal-services-factory-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets internal-services-factory-contract)
    add_test(NAME internal-services-factory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/internal_services_factory.py"
        "$<TARGET_FILE:internal-services-factory-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(internal-services-factory-contract PROPERTIES TIMEOUT 300)
    add_test(NAME central-mainframe-factory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/central_mainframe_factory.py"
        "$<TARGET_FILE:internal-services-factory-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(central-mainframe-factory-contract PROPERTIES TIMEOUT 300)
    add_test(NAME lan-factory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/lan_factory.py"
        "$<TARGET_FILE:internal-services-factory-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(lan-factory-contract PROPERTIES TIMEOUT 300)
    add_executable(all-theft-birth-contract tests/all_theft_birth.cpp)
    target_link_libraries(all-theft-birth-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets all-theft-birth-contract)
    add_test(NAME all-theft-birth-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_birth.py"
        "$<TARGET_FILE:all-theft-birth-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-theft-birth-contract PROPERTIES TIMEOUT 300)
    add_test(NAME all-deletion-birth-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_birth.py"
        "$<TARGET_FILE:all-theft-birth-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-deletion-birth-contract PROPERTIES TIMEOUT 300)
    add_executable(academic-mission-generation-contract tests/academic_mission_generation.cpp)
    target_link_libraries(academic-mission-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets academic-mission-generation-contract)
    add_test(NAME academic-mission-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/academic_mission_generation.py"
        "$<TARGET_FILE:academic-mission-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(academic-mission-generation-contract PROPERTIES TIMEOUT 240)
    add_executable(social-mission-generation-contract tests/social_mission_generation.cpp)
    target_link_libraries(social-mission-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets social-mission-generation-contract)
    add_test(NAME social-mission-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/social_mission_generation.py"
        "$<TARGET_FILE:social-mission-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(social-mission-generation-contract PROPERTIES TIMEOUT 240)
    add_executable(criminal-mission-generation-contract tests/criminal_mission_generation.cpp)
    target_link_libraries(criminal-mission-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets criminal-mission-generation-contract)
    add_test(NAME criminal-mission-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/criminal_mission_generation.py"
        "$<TARGET_FILE:criminal-mission-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(criminal-mission-generation-contract PROPERTIES TIMEOUT 180)
    add_executable(mission-generation-contract tests/mission_generation.cpp)
    target_link_libraries(mission-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets mission-generation-contract)
    add_test(NAME mission-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_generation.py"
        "$<TARGET_FILE:mission-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        "$<TARGET_FILE:hacker-elite-session-probe>")
    set_tests_properties(mission-generation-contract PROPERTIES TIMEOUT 360)
    add_test(NAME all-theft-dispatch-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_dispatch.py"
        "$<TARGET_FILE:mission-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-theft-dispatch-contract PROPERTIES TIMEOUT 600)
    add_test(NAME all-deletion-dispatch-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_dispatch.py"
        "$<TARGET_FILE:mission-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-deletion-dispatch-contract PROPERTIES TIMEOUT 600)
    add_executable(mission-expiry-contract tests/mission_expiry.cpp)
    target_link_libraries(mission-expiry-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets mission-expiry-contract)
    add_test(NAME mission-expiry-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_expiry.py"
        "$<TARGET_FILE:mission-expiry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-expiry-contract PROPERTIES TIMEOUT 180)
    add_executable(mission-contact-facts-contract tests/mission_contact_facts.cpp)
    target_link_libraries(mission-contact-facts-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets mission-contact-facts-contract)
    add_test(NAME mission-contact-facts-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_contact_facts.py"
        "$<TARGET_FILE:mission-contact-facts-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-contact-facts-contract PROPERTIES TIMEOUT 180)
    add_executable(mission-contact-contract tests/mission_contact.cpp)
    target_link_libraries(mission-contact-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets mission-contact-contract)
    add_test(NAME mission-contact-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_contact.py"
        "$<TARGET_FILE:mission-contact-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-contact-contract PROPERTIES TIMEOUT 240)
    add_executable(mission-board-contract tests/mission_board.cpp)
    target_link_libraries(mission-board-contract PRIVATE hacker-elite-session miniz nlohmann_json::nlohmann_json)
    list(APPEND project_targets mission-board-contract)
    add_test(NAME mission-board-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_board.py"
        "$<TARGET_FILE:mission-board-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-board-contract PROPERTIES TIMEOUT 120)
    add_executable(default-launch-contract tests/default_launch.cpp)
    target_link_libraries(default-launch-contract PRIVATE hacker-elite-launch)
    list(APPEND project_targets default-launch-contract)
    add_executable(notification-sounds-contract tests/notification_sounds.cpp)
    target_link_libraries(notification-sounds-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets notification-sounds-contract)
    add_executable(mail-files-contract tests/mail_files.cpp)
    target_link_libraries(mail-files-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mail-files-contract)
    add_executable(mail-address-book-contract tests/mail_address_book.cpp)
    target_link_libraries(mail-address-book-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mail-address-book-contract)
    add_executable(mail-composer-contract tests/mail_composer.cpp)
    target_link_libraries(mail-composer-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mail-composer-contract)
    add_executable(mail-reader-contract tests/mail_reader.cpp)
    target_link_libraries(mail-reader-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mail-reader-contract)
    add_executable(mission-pane-contract tests/mission_pane.cpp)
    target_link_libraries(mission-pane-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mission-pane-contract)
    add_executable(software-launcher-contract tests/software_launcher.cpp)
    target_link_libraries(software-launcher-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets software-launcher-contract)
    add_executable(status-contract tests/status.cpp)
    target_link_libraries(status-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets status-contract)
    add_executable(memory-contract tests/memory.cpp)
    target_link_libraries(memory-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets memory-contract)
    add_executable(gateway-layout-contract tests/gateway_layout.cpp)
    target_link_libraries(gateway-layout-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets gateway-layout-contract)
    add_executable(hardware-contract tests/hardware.cpp)
    target_link_libraries(hardware-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets hardware-contract)
    add_executable(gateway-definitions-contract tests/gateway_definitions.cpp)
    target_link_libraries(gateway-definitions-contract PRIVATE hacker-elite-resources)
    list(APPEND project_targets gateway-definitions-contract)
    add_executable(bank-loan-interest-contract tests/bank_loan_interest.cpp)
    target_link_libraries(bank-loan-interest-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets bank-loan-interest-contract)
    add_test(NAME bank-loan-interest-contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_loan_interest.py"
        "$<TARGET_FILE:bank-loan-interest-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-loan-interest-contract PROPERTIES TIMEOUT 120)
    add_executable(gateway-catalogue-contract tests/gateway_catalogue.cpp)
    target_link_libraries(gateway-catalogue-contract PRIVATE hacker-elite-session hacker-elite-resources nlohmann_json::nlohmann_json)
    list(APPEND project_targets gateway-catalogue-contract)
    add_test(NAME gateway-catalogue-contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_catalogue.py"
        "$<TARGET_FILE:gateway-catalogue-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-catalogue-contract PROPERTIES TIMEOUT 120)
    add_executable(gateway-catalogue-page-contract tests/gateway_catalogue_page.cpp)
    target_link_libraries(gateway-catalogue-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets gateway-catalogue-page-contract)
    add_test(NAME gateway-catalogue-page-contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_catalogue_page.py"
        "$<TARGET_FILE:gateway-catalogue-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-catalogue-page-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(audio-preferences-contract tests/audio_preferences.cpp)
    target_link_libraries(audio-preferences-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets audio-preferences-contract)
    add_executable(gateway-sounds-contract tests/gateway_sounds.cpp)
    target_link_libraries(gateway-sounds-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets gateway-sounds-contract)
    add_executable(loading-sounds-contract tests/loading_sounds.cpp)
    target_link_libraries(loading-sounds-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets loading-sounds-contract)
    add_executable(click-sound-contract tests/click_sound.cpp)
    target_link_libraries(click-sound-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets click-sound-contract)
    add_executable(frontend-music-contract tests/frontend_music.cpp)
    target_link_libraries(frontend-music-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets frontend-music-contract)
    add_executable(menu-music-contract tests/menu_music.cpp)
    target_link_libraries(menu-music-contract PRIVATE hacker-elite-audio-content)
    list(APPEND project_targets menu-music-contract)
    add_executable(audio-output-contract tests/audio_output.cpp)
    target_link_libraries(audio-output-contract PRIVATE hacker-elite-audio hacker-elite-resources SDL3::SDL3-static)
    list(APPEND project_targets audio-output-contract)
    add_executable(effect-voices-contract tests/effect_voices.cpp)
    target_link_libraries(effect-voices-contract PRIVATE hacker-elite-audio hacker-elite-resources)
    list(APPEND project_targets effect-voices-contract)
    add_executable(un05-contract tests/un05.cpp)
    target_link_libraries(un05-contract PRIVATE hacker-elite-audio hacker-elite-resources)
    list(APPEND project_targets un05-contract)
    add_executable(startup-routing-contract tests/startup_routing.cpp)
    target_link_libraries(startup-routing-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets startup-routing-contract)
    add_executable(session-exit-contract tests/session_exit.cpp)
    target_link_libraries(session-exit-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets session-exit-contract)
    add_executable(session-autosave-contract tests/session_autosave.cpp)
    target_link_libraries(session-autosave-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets session-autosave-contract)
    add_executable(scroll-bar-contract tests/scroll_bar.cpp)
    target_link_libraries(scroll-bar-contract PRIVATE hacker-elite-ui)
    list(APPEND project_targets scroll-bar-contract)
    add_executable(bank-account-contract tests/bank_account.cpp)
    target_link_libraries(bank-account-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets bank-account-contract)
    add_executable(bank-contract tests/bank.cpp)
    target_link_libraries(bank-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets bank-contract)
    add_executable(finance-contract tests/finance.cpp)
    target_link_libraries(finance-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets finance-contract)
    add_executable(desktop-connection-contract tests/desktop_connection.cpp)
    target_link_libraries(desktop-connection-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets desktop-connection-contract)
    add_executable(desktop-dialler-contract tests/desktop_dialler.cpp)
    target_link_libraries(desktop-dialler-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets desktop-dialler-contract)
    add_executable(desktop-contract tests/desktop.cpp)
    target_link_libraries(desktop-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets desktop-contract)
    add_executable(links-contract tests/links.cpp)
    target_link_libraries(links-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets links-contract)
    add_executable(compact-map-contract tests/compact_map.cpp)
    target_link_libraries(compact-map-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets compact-map-contract)
    add_executable(map-handoff-contract tests/map_handoff.cpp)
    target_link_libraries(map-handoff-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets map-handoff-contract)
    add_executable(tracing-journey-contract tests/tracing_journey.cpp)
    target_link_libraries(tracing-journey-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets tracing-journey-contract)
    add_test(NAME tracing-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/tracing_journey.py"
        "$<TARGET_FILE:tracing-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(tracing-journey-contract PROPERTIES TIMEOUT 900
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(expanded-map-contract tests/expanded_map.cpp)
    target_link_libraries(expanded-map-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets expanded-map-contract)
    add_executable(hud-cpu-contract tests/hud_cpu.cpp)
    target_link_libraries(hud-cpu-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets hud-cpu-contract)
    add_executable(hud-notifications-contract tests/hud_notifications.cpp)
    target_link_libraries(hud-notifications-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets hud-notifications-contract)
    add_executable(hud-toolbar-contract tests/hud_toolbar.cpp)
    target_link_libraries(hud-toolbar-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets hud-toolbar-contract)
    add_executable(hud-header-contract tests/hud_header.cpp)
    target_link_libraries(hud-header-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets hud-header-contract)
    add_executable(task-cpu-policy-contract tests/task_cpu_policy.cpp)
    target_link_libraries(task-cpu-policy-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets task-cpu-policy-contract)
    add_executable(world-authentication-contract tests/world_authentication.cpp)
    target_link_libraries(world-authentication-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets world-authentication-contract)
    add_executable(company-contact-contract tests/company_contact.cpp)
    target_link_libraries(company-contact-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets company-contact-contract)
    add_test(NAME company-contact-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/company_contact.py"
        "$<TARGET_FILE:company-contact-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(company-contact-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(voice-phone-contract tests/voice_phone.cpp)
    target_link_libraries(voice-phone-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets voice-phone-contract)
    add_test(NAME voice-phone-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/voice_phone.py"
        "$<TARGET_FILE:voice-phone-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(voice-phone-contract PROPERTIES TIMEOUT 180)
    add_executable(voice-identification-contract tests/voice_identification.cpp)
    target_link_libraries(voice-identification-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets voice-identification-contract)
    add_test(NAME voice-identification-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/voice_identification.py"
        "$<TARGET_FILE:voice-identification-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(voice-identification-contract PROPERTIES TIMEOUT 150)
    add_executable(access-code-contract tests/access_codes.cpp)
    target_link_libraries(access-code-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    target_include_directories(access-code-contract SYSTEM PRIVATE $<TARGET_PROPERTY:miniz,INTERFACE_INCLUDE_DIRECTORIES>)
    list(APPEND project_targets access-code-contract)
    add_test(NAME access-code-contract COMMAND access-code-contract "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(access-code-contract PROPERTIES TIMEOUT 60)
    add_executable(password-task-contract tests/password_task.cpp)
    target_link_libraries(password-task-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets password-task-contract)
    add_test(NAME password-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/password_task.py"
        "$<TARGET_FILE:password-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(password-task-contract PROPERTIES TIMEOUT 180)
    add_executable(password-screen-task-contract tests/password_screen_task.cpp)
    target_link_libraries(password-screen-task-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets password-screen-task-contract)
    add_test(NAME password-screen-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/password_screen_task.py"
        "$<TARGET_FILE:password-screen-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(password-screen-task-contract PROPERTIES TIMEOUT 480)
    add_executable(trace-tracker-contract tests/trace_tracker.cpp)
    target_link_libraries(trace-tracker-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets trace-tracker-contract)
    add_test(NAME trace-tracker-contract COMMAND trace-tracker-contract)
    add_executable(file-server-rows-contract tests/file_server_rows.cpp)
    target_link_libraries(file-server-rows-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets file-server-rows-contract)
    add_test(NAME file-server-rows-contract COMMAND file-server-rows-contract)
    add_executable(session-security-reset-contract tests/session_security_reset.cpp)
    target_link_libraries(session-security-reset-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets session-security-reset-contract)
    add_test(NAME session-security-reset-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_security_reset.py"
        "$<TARGET_FILE:session-security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-security-reset-contract PROPERTIES TIMEOUT 240)
    add_test(NAME trace-breach-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/trace_breach.py"
        "$<TARGET_FILE:session-security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(trace-breach-contract PROPERTIES TIMEOUT 360)
    add_test(NAME console-operations-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/console_operations.py"
        "$<TARGET_FILE:session-security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(console-operations-contract PROPERTIES TIMEOUT 180)
    add_test(NAME offline-recovery-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/offline_recovery.py"
        "$<TARGET_FILE:session-security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(offline-recovery-contract PROPERTIES TIMEOUT 360)
    add_test(NAME all-deletion-news-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_news.py"
        "$<TARGET_FILE:session-security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-deletion-news-contract PROPERTIES TIMEOUT 300)
    add_test(NAME security-reset-schedule-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_security_reset.py"
        "$<TARGET_FILE:session-security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --schedule)
    set_tests_properties(security-reset-schedule-contract PROPERTIES TIMEOUT 240)
    add_test(NAME recent-hacks-schedule-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_security_reset.py"
        "$<TARGET_FILE:session-security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --recent-hacks)
    set_tests_properties(recent-hacks-schedule-contract PROPERTIES TIMEOUT 240)
    add_executable(session-system-security-contract tests/session_system_security.cpp)
    target_link_libraries(session-system-security-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-system-security-contract)
    add_test(NAME session-system-security-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_system_security.py"
        "$<TARGET_FILE:session-system-security-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-system-security-contract PROPERTIES TIMEOUT 240)
    add_test(NAME remote-logs-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/remote_logs.py"
        "$<TARGET_FILE:internal-services-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(remote-logs-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")

    add_executable(session-access-logs-contract tests/session_access_logs.cpp)
    target_link_libraries(session-access-logs-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-access-logs-contract)
    add_test(NAME session-access-logs-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_access_logs.py"
        "$<TARGET_FILE:session-access-logs-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-access-logs-contract PROPERTIES TIMEOUT 240)

    add_executable(session-security-contract tests/session_security.cpp)
    target_link_libraries(session-security-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-security-contract)
    add_test(NAME session-security-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_security.py"
        "$<TARGET_FILE:session-security-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-security-contract PROPERTIES TIMEOUT 180)
    add_executable(world-security-contract tests/world_security.cpp)
    target_link_libraries(world-security-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets world-security-contract)
    add_test(NAME world-security-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_security.py"
        "$<TARGET_FILE:world-security-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(world-security-contract PROPERTIES TIMEOUT 180)
    add_executable(password-breaker-contract tests/password_breaker.cpp)
    target_link_libraries(password-breaker-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets password-breaker-contract)
    add_test(NAME password-breaker-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/password_breaker.py"
        "$<TARGET_FILE:password-breaker-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(password-breaker-contract PROPERTIES TIMEOUT 180)
    add_executable(internal-services-contract tests/internal_services.cpp)
    target_link_libraries(internal-services-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets internal-services-contract)
    add_executable(ordinary-target-contract tests/ordinary_target.cpp)
    target_link_libraries(ordinary-target-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets ordinary-target-contract)
    add_executable(session-mail-contract tests/session_mail.cpp)
    target_link_libraries(session-mail-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-mail-contract)
    add_test(NAME session-mail-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_mail.py"
        "$<TARGET_FILE:session-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-mail-contract PROPERTIES TIMEOUT 360)
    add_test(NAME account-change-mail-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/account_change_mail.py"
        "$<TARGET_FILE:session-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(account-change-mail-contract PROPERTIES TIMEOUT 900)
    add_test(NAME all-deletion-completion-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_completion.py"
        "$<TARGET_FILE:session-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-deletion-completion-contract PROPERTIES TIMEOUT 360)
    add_test(NAME all-theft-completion-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_completion.py"
        "$<TARGET_FILE:session-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-theft-completion-contract PROPERTIES TIMEOUT 600)
    add_executable(desktop-world-contract tests/desktop_world.cpp)
    target_link_libraries(desktop-world-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets desktop-world-contract)
    add_test(NAME desktop-world-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop_world.py"
        "$<TARGET_FILE:desktop-world-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(desktop-world-contract PROPERTIES TIMEOUT 210
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME desktop-npc-trace-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop_world.py"
        "$<TARGET_FILE:desktop-world-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --npc)
    set_tests_properties(desktop-npc-trace-contract PROPERTIES TIMEOUT 210
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(recurring-interest-contract tests/recurring_interest.cpp)
    target_link_libraries(recurring-interest-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets recurring-interest-contract)
    add_test(NAME recurring-interest-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/recurring_interest.py"
        "$<TARGET_FILE:recurring-interest-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(recurring-interest-contract PROPERTIES TIMEOUT 2100
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME editable-pack-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/editable_pack.py"
        "$<TARGET_FILE:recurring-interest-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(editable-pack-contract PROPERTIES TIMEOUT 240
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME membership-fee-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/membership_fee.py"
        "$<TARGET_FILE:recurring-interest-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(membership-fee-contract PROPERTIES TIMEOUT 240
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME monthly-company-growth-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/monthly_company_growth.py"
        "$<TARGET_FILE:recurring-interest-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(monthly-company-growth-contract PROPERTIES TIMEOUT 300
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(world-mail-contract tests/world_mail.cpp)
    target_link_libraries(world-mail-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets world-mail-contract)
    add_test(NAME world-mail-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_mail.py"
        "$<TARGET_FILE:world-mail-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(world-mail-contract PROPERTIES TIMEOUT 180)
    add_executable(all-theft-generation-contract tests/all_theft_generation.cpp)
    target_link_libraries(all-theft-generation-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets all-theft-generation-contract)
    add_test(NAME all-theft-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_generation.py"
        "$<TARGET_FILE:all-theft-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-theft-generation-contract PROPERTIES TIMEOUT 300)
    add_test(NAME all-deletion-generation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_generation.py"
        "$<TARGET_FILE:all-theft-generation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-deletion-generation-contract PROPERTIES TIMEOUT 300)
    add_executable(all-file-theft-contract tests/all_file_theft.cpp)
    target_link_libraries(all-file-theft-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets all-file-theft-contract)
    add_test(NAME all-file-theft-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_file_theft.py"
        "$<TARGET_FILE:all-file-theft-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-file-theft-contract PROPERTIES TIMEOUT 120)
    add_executable(file-mission-contract tests/file_mission.cpp)
    target_link_libraries(file-mission-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets file-mission-contract)
    add_test(NAME file-mission-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_mission.py"
        "$<TARGET_FILE:file-mission-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(file-mission-contract PROPERTIES TIMEOUT 120)
    add_executable(security-reset-contract tests/security_reset.cpp)
    target_link_libraries(security-reset-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets security-reset-contract)
    add_test(NAME security-reset-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/security_reset.py"
        "$<TARGET_FILE:security-reset-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(security-reset-contract PROPERTIES TIMEOUT 180)
    add_executable(proxy-disable-contract tests/proxy_disable.cpp)
    target_link_libraries(proxy-disable-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets proxy-disable-contract)
    add_test(NAME proxy-disable-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/proxy_disable.py"
        "$<TARGET_FILE:proxy-disable-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(proxy-disable-contract PROPERTIES TIMEOUT 120)
    add_test(NAME firewall-disable-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/proxy_disable.py"
        "$<TARGET_FILE:proxy-disable-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --firewall)
    set_tests_properties(firewall-disable-contract PROPERTIES TIMEOUT 120)
    add_executable(decypher-contract tests/decypher.cpp)
    target_link_libraries(decypher-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets decypher-contract)
    add_test(NAME decypher-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/decypher.py"
        "$<TARGET_FILE:decypher-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(decypher-contract PROPERTIES TIMEOUT 120)
    add_executable(decrypter-contract tests/decrypter.cpp)
    target_link_libraries(decrypter-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets decrypter-contract)
    add_test(NAME decrypter-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/decrypter.py"
        "$<TARGET_FILE:decrypter-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(decrypter-contract PROPERTIES TIMEOUT 120)
    add_executable(file-deleter-contract tests/file_deleter.cpp)
    target_link_libraries(file-deleter-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets file-deleter-contract)
    add_test(NAME file-deleter-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_deleter.py"
        "$<TARGET_FILE:file-deleter-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(file-deleter-contract PROPERTIES TIMEOUT 120)
    add_executable(active-caught-contract tests/active_caught.cpp)
    target_link_libraries(active-caught-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets active-caught-contract)
    add_test(NAME active-caught-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/active_caught.py"
        "$<TARGET_FILE:active-caught-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(active-caught-contract PROPERTIES TIMEOUT 900)
    add_executable(npc-mission-attempt-contract tests/npc_mission_attempt.cpp)
    target_link_libraries(npc-mission-attempt-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets npc-mission-attempt-contract)
    add_test(NAME npc-mission-attempt-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/npc_mission_attempt.py"
        "$<TARGET_FILE:npc-mission-attempt-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(npc-mission-attempt-contract PROPERTIES TIMEOUT 600)
    add_executable(npc-mission-dispatch-contract tests/npc_mission_dispatch.cpp)
    target_link_libraries(npc-mission-dispatch-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets npc-mission-dispatch-contract)
    add_test(NAME npc-mission-dispatch-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/npc_mission_dispatch.py"
        "$<TARGET_FILE:npc-mission-dispatch-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(npc-mission-dispatch-contract PROPERTIES TIMEOUT 180)
    add_executable(npc-mission-uptake-contract tests/npc_mission_uptake.cpp)
    target_link_libraries(npc-mission-uptake-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets npc-mission-uptake-contract)
    add_test(NAME npc-mission-uptake-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/npc_mission_uptake.py"
        "$<TARGET_FILE:npc-mission-uptake-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/calendar-fallback.ttf")
    set_tests_properties(npc-mission-uptake-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(console-page-contract tests/console_page.cpp)
    target_link_libraries(console-page-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets console-page-contract)
    add_test(NAME console-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/console_page.py"
        "$<TARGET_FILE:console-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/calendar-fallback.ttf")
    set_tests_properties(console-page-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(npc-shutdown-attempt-contract tests/npc_shutdown_attempt.cpp)
    target_link_libraries(npc-shutdown-attempt-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets npc-shutdown-attempt-contract)
    add_test(NAME npc-shutdown-attempt-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/npc_shutdown_attempt.py"
        "$<TARGET_FILE:npc-shutdown-attempt-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/calendar-fallback.ttf")
    set_tests_properties(npc-shutdown-attempt-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(npc-transfer-attempt-contract tests/npc_transfer_attempt.cpp)
    target_link_libraries(npc-transfer-attempt-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets npc-transfer-attempt-contract)
    add_test(NAME npc-transfer-attempt-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/npc_transfer_attempt.py"
        "$<TARGET_FILE:npc-transfer-attempt-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/calendar-fallback.ttf")
    set_tests_properties(npc-transfer-attempt-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(npc-file-attempt-contract tests/npc_file_attempt.cpp)
    target_link_libraries(npc-file-attempt-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets npc-file-attempt-contract)
    add_test(NAME npc-file-attempt-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/npc_file_attempt.py"
        "$<TARGET_FILE:npc-file-attempt-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/calendar-fallback.ttf")
    set_tests_properties(npc-file-attempt-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(log-trace-contract tests/log_trace.cpp)
    target_link_libraries(log-trace-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets log-trace-contract)
    add_test(NAME log-trace-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_trace.py"
        "$<TARGET_FILE:log-trace-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-trace-contract PROPERTIES TIMEOUT 180)
    add_executable(log-deleter-contract tests/log_deleter.cpp)
    target_link_libraries(log-deleter-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets log-deleter-contract)
    add_test(NAME log-deleter-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_deleter.py"
        "$<TARGET_FILE:log-deleter-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-deleter-contract PROPERTIES TIMEOUT 120)
    add_executable(log-undeleter-contract tests/log_undeleter.cpp)
    target_link_libraries(log-undeleter-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets log-undeleter-contract)
    add_test(NAME log-undeleter-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_undeleter.py"
        "$<TARGET_FILE:log-undeleter-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-undeleter-contract PROPERTIES TIMEOUT 120)
    add_executable(log-modifier-contract tests/log_modifier.cpp)
    target_link_libraries(log-modifier-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets log-modifier-contract)
    add_test(NAME log-modifier-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_modifier.py"
        "$<TARGET_FILE:log-modifier-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-modifier-contract PROPERTIES TIMEOUT 120)
    add_executable(log-deleter-task-contract tests/log_deleter_task.cpp)
    target_link_libraries(log-deleter-task-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets log-deleter-task-contract)
    add_test(NAME log-deleter-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_deleter_task.py"
        "$<TARGET_FILE:log-deleter-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-deleter-task-contract PROPERTIES TIMEOUT 420)
    add_test(NAME log-deleter-ui-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_deleter_ui.py"
        "$<TARGET_FILE:internal-services-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-deleter-ui-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(ip-lookup-contract tests/ip_lookup.cpp)
    target_link_libraries(ip-lookup-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets ip-lookup-contract)
    add_test(NAME ip-lookup-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/ip_lookup.py"
        "$<TARGET_FILE:ip-lookup-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(ip-lookup-contract PROPERTIES TIMEOUT 420)
    add_executable(log-undeleter-task-contract tests/log_undeleter_task.cpp)
    target_link_libraries(log-undeleter-task-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets log-undeleter-task-contract)
    add_test(NAME log-undeleter-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_undeleter_task.py"
        "$<TARGET_FILE:log-undeleter-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-undeleter-task-contract PROPERTIES TIMEOUT 420)
    add_test(NAME log-undeleter-ui-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_undeleter_ui.py"
        "$<TARGET_FILE:internal-services-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-undeleter-ui-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME log-modifier-ui-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/log_modifier_ui.py"
        "$<TARGET_FILE:internal-services-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(log-modifier-ui-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(mainframe-access-contract tests/mainframe_access.cpp)
    target_link_libraries(mainframe-access-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mainframe-access-contract)
    add_test(NAME mainframe-access-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    add_test(NAME agent-directory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --agent-directory)
    set_tests_properties(agent-directory-contract PROPERTIES TIMEOUT 120 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME lan-main-server-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan)
    add_test(NAME lan-pursuit-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-pursuit)
    add_test(NAME lan-force-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-force)
    set_tests_properties(lan-force-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME lan-log-server-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-log-server)
    set_tests_properties(lan-log-server-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME lan-status-nodes-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-status-nodes)
    set_tests_properties(lan-status-nodes-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME lan-modem-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-modem)
    add_test(NAME lan-terminal-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-terminal)
    add_test(NAME lan-generated-entry-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-generated)
    add_test(NAME lan-locks-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-locks)
    add_test(NAME lan-bridge-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-bridge)
    add_test(NAME lan-subnet-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-subnet)
    add_test(NAME lan-radio-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-radio)
    add_test(NAME lan-main-server-guard-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mainframe_access.py"
        "$<TARGET_FILE:mainframe-access-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan-main-server-guard)
    set_tests_properties(mainframe-access-contract lan-main-server-contract lan-pursuit-contract lan-modem-contract lan-terminal-contract lan-generated-entry-contract lan-locks-contract lan-bridge-contract lan-subnet-contract lan-radio-contract lan-main-server-guard-contract PROPERTIES TIMEOUT 420 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(bank-administration-contract tests/bank_administration.cpp)
    target_link_libraries(bank-administration-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets bank-administration-contract)
    add_test(NAME bank-administration-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_administration.py"
        "$<TARGET_FILE:bank-administration-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-administration-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(voice-analyser-contract tests/voice_analyser.cpp)
    target_link_libraries(voice-analyser-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets voice-analyser-contract)
    add_test(NAME voice-analyser-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/voice_analyser.py"
        "$<TARGET_FILE:voice-analyser-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(voice-analyser-contract PROPERTIES TIMEOUT 420 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(voice-transfer-contract tests/voice_transfer.cpp)
    target_link_libraries(voice-transfer-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets voice-transfer-contract)
    add_test(NAME voice-transfer-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/voice_transfer.py"
        "$<TARGET_FILE:voice-transfer-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(voice-transfer-contract PROPERTIES TIMEOUT 180)

    add_executable(file-copier-contract tests/file_copier.cpp)
    target_link_libraries(file-copier-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets file-copier-contract)
    add_test(NAME file-copier-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_copier.py"
        "$<TARGET_FILE:file-copier-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(file-copier-contract PROPERTIES TIMEOUT 180)
    add_executable(decypher-task-contract tests/decypher_task.cpp)
    target_link_libraries(decypher-task-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets decypher-task-contract)
    add_test(NAME decypher-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/decypher_task.py"
        "$<TARGET_FILE:decypher-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(decypher-task-contract PROPERTIES TIMEOUT 600 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(proxy-disable-task-contract tests/proxy_disable_task.cpp)
    target_link_libraries(proxy-disable-task-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets proxy-disable-task-contract)
    add_test(NAME proxy-disable-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/proxy_disable_task.py"
        "$<TARGET_FILE:proxy-disable-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(proxy-disable-task-contract PROPERTIES TIMEOUT 420
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME firewall-disable-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/proxy_disable_task.py"
        "$<TARGET_FILE:proxy-disable-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --firewall)
    set_tests_properties(firewall-disable-task-contract PROPERTIES TIMEOUT 420
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(decrypter-task-contract tests/decrypter_task.cpp)
    target_link_libraries(decrypter-task-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets decrypter-task-contract)
    add_test(NAME decrypter-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/decrypter_task.py"
        "$<TARGET_FILE:decrypter-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(decrypter-task-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(file-deleter-task-contract tests/file_deleter_task.cpp)
    target_link_libraries(file-deleter-task-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets file-deleter-task-contract)
    add_test(NAME file-deleter-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_deleter_task.py"
        "$<TARGET_FILE:file-deleter-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(file-deleter-task-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(file-copier-task-contract tests/file_copier_task.cpp)
    target_link_libraries(file-copier-task-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets file-copier-task-contract)
    add_test(NAME file-copier-task-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_copier_task.py"
        "$<TARGET_FILE:file-copier-task-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(file-copier-task-contract PROPERTIES TIMEOUT 210
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(criminal-entry-contract tests/criminal_entry.cpp)
    target_link_libraries(criminal-entry-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets criminal-entry-contract)
    add_test(NAME criminal-entry-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/criminal_entry.py"
        "$<TARGET_FILE:criminal-entry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(criminal-entry-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(criminal-record-page-contract tests/criminal_record_page.cpp)
    target_link_libraries(criminal-record-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets criminal-record-page-contract)
    add_test(NAME criminal-record-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/criminal_record_page.py"
        "$<TARGET_FILE:criminal-record-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(criminal-record-page-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(academic-page-contract tests/academic_page.cpp)
    target_link_libraries(academic-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets academic-page-contract)
    add_test(NAME academic-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/academic_page.py"
        "$<TARGET_FILE:academic-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(academic-page-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(social-security-page-contract tests/social_security_page.cpp)
    target_link_libraries(social-security-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets social-security-page-contract)
    add_test(NAME social-security-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/social_security_page.py"
        "$<TARGET_FILE:social-security-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(social-security-page-contract PROPERTIES TIMEOUT 360 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(help-page-contract tests/help_page.cpp)
    target_link_libraries(help-page-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets help-page-contract)
    add_test(NAME help-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/help_page.py"
        "$<TARGET_FILE:help-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(help-page-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME news-reader-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/help_page.py"
        "$<TARGET_FILE:help-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --news)
    set_tests_properties(news-reader-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(mission-journey-contract tests/mission_journey.cpp)
    target_link_libraries(mission-journey-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets mission-journey-contract)
    add_test(NAME mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-journey-contract PROPERTIES TIMEOUT 1000 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME mission-packs-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_packs.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-packs-journey-contract PROPERTIES TIMEOUT 1200 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME all-theft-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-theft-journey-contract PROPERTIES TIMEOUT 2700 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME all-theft-protected-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --protected)
    set_tests_properties(all-theft-protected-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME all-theft-mainframe-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --mainframe)
    set_tests_properties(all-theft-mainframe-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME all-theft-lan-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_theft_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan)
    set_tests_properties(all-theft-lan-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME all-deletion-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(all-deletion-journey-contract PROPERTIES TIMEOUT 1200 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME all-deletion-mainframe-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --mainframe)
    set_tests_properties(all-deletion-mainframe-journey-contract PROPERTIES TIMEOUT 1200 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME all-deletion-lan-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/all_deletion_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --lan)
    set_tests_properties(all-deletion-lan-journey-contract PROPERTIES TIMEOUT 1200 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME trace-user-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/trace_user_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(trace-user-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME remove-user-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/remove_user_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(remove-user-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME frame-hacking-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_user_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(frame-hacking-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME frame-destruction-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_user_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --crime destruction)
    set_tests_properties(frame-destruction-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME frame-financial-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_user_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --crime financial)
    set_tests_properties(frame-financial-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME account-change-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/account_change_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(account-change-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME remove-computer-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/remove_computer_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(remove-computer-journey-contract PROPERTIES TIMEOUT 1800 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-payment-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-payment-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-additional-payment-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --additional)
    set_tests_properties(fine-additional-payment-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-payment-reselection-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --additional --reselected)
    set_tests_properties(fine-payment-reselection-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(fine-failure-journey-contract tests/fine_failure_journey.cpp)
    target_link_libraries(fine-failure-journey-contract PRIVATE hacker-elite-frontend nlohmann_json::nlohmann_json)
    list(APPEND project_targets fine-failure-journey-contract)
    add_test(NAME fine-expiry-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_failure_journey.py"
        "$<TARGET_FILE:fine-failure-journey-contract>" "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(fine-expiry-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-abandonment-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_failure_journey.py"
        "$<TARGET_FILE:fine-failure-journey-contract>" "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --abandon)
    set_tests_properties(fine-abandonment-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME deletion-mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --deletion)
    set_tests_properties(deletion-mission-journey-contract PROPERTIES TIMEOUT 1000 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME encrypted-mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --encrypted)
    set_tests_properties(encrypted-mission-journey-contract PROPERTIES TIMEOUT 2300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME academic-mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --academic)
    set_tests_properties(academic-mission-journey-contract PROPERTIES TIMEOUT 2700 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME social-mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --social)
    set_tests_properties(social-mission-journey-contract PROPERTIES TIMEOUT 2700 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME criminal-mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --criminal)
    set_tests_properties(criminal-mission-journey-contract PROPERTIES TIMEOUT 2700 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-additional-expiry-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_failure_journey.py"
        "$<TARGET_FILE:fine-failure-journey-contract>" "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --additional)
    set_tests_properties(fine-additional-expiry-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-additional-abandonment-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_failure_journey.py"
        "$<TARGET_FILE:fine-failure-journey-contract>" "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --additional --abandon)
    set_tests_properties(fine-additional-abandonment-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-expiry-reselection-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_failure_journey.py"
        "$<TARGET_FILE:fine-failure-journey-contract>" "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --additional --reselected)
    set_tests_properties(fine-expiry-reselection-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME fine-abandonment-reselection-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fine_failure_journey.py"
        "$<TARGET_FILE:fine-failure-journey-contract>" "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --additional --reselected --abandon)
    set_tests_properties(fine-abandonment-reselection-journey-contract PROPERTIES TIMEOUT 900 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME financial-mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --financial)
    set_tests_properties(financial-mission-journey-contract PROPERTIES TIMEOUT 4000 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME skilled-career-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --career)
    set_tests_properties(skilled-career-journey-contract PROPERTIES TIMEOUT 5100 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME financial-trace-mission-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --financial-trace)
    set_tests_properties(financial-trace-mission-journey-contract PROPERTIES TIMEOUT 4000 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME security-reset-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --reset-schedule)
    set_tests_properties(security-reset-journey-contract PROPERTIES TIMEOUT 2700 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME initialized-service-journey-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_journey.py"
        "$<TARGET_FILE:mission-journey-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --initialized)
    set_tests_properties(initialized-service-journey-contract PROPERTIES TIMEOUT 2700 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(mission-board-page-contract tests/mission_board_page.cpp)
    target_link_libraries(mission-board-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mission-board-page-contract)
    add_test(NAME mission-board-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_board_page.py"
        "$<TARGET_FILE:mission-board-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-board-page-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(mission-contact-page-contract tests/mission_contact_page.cpp)
    target_link_libraries(mission-contact-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets mission-contact-page-contract)
    add_test(NAME mission-contact-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_contact_page.py"
        "$<TARGET_FILE:mission-contact-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-contact-page-contract PROPERTIES TIMEOUT 240 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(file-server-page-contract tests/file_server_page.cpp)
    target_link_libraries(file-server-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets file-server-page-contract)
    add_test(NAME file-server-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_server_page.py"
        "$<TARGET_FILE:file-server-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(file-server-page-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(hardware-market-page-contract tests/hardware_market_page.cpp)
    target_link_libraries(hardware-market-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets hardware-market-page-contract)
    add_test(NAME hardware-market-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/hardware_market_page.py"
        "$<TARGET_FILE:hardware-market-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(hardware-market-page-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(software-market-page-contract tests/software_market_page.cpp)
    target_link_libraries(software-market-page-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets software-market-page-contract)
    add_test(NAME software-market-page-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/software_market_page.py"
        "$<TARGET_FILE:software-market-page-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(software-market-page-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(software-market-contract tests/software_market.cpp)
    target_link_libraries(software-market-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets software-market-contract)
    add_test(NAME software-market-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/software_market.py"
        "$<TARGET_FILE:software-market-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(software-market-contract PROPERTIES TIMEOUT 180)
    add_executable(session-files-contract tests/session_files.cpp)
    target_link_libraries(session-files-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-files-contract)
    add_test(NAME session-files-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_files.py"
        "$<TARGET_FILE:session-files-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-files-contract PROPERTIES TIMEOUT 150)
    add_executable(criminal-edit-contract tests/criminal_edit.cpp)
    target_link_libraries(criminal-edit-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets criminal-edit-contract)
    add_test(NAME criminal-edit-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/criminal_edit.py"
        "$<TARGET_FILE:criminal-edit-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(criminal-edit-contract PROPERTIES TIMEOUT 600)
    add_executable(academic-edit-contract tests/academic_edit.cpp)
    target_link_libraries(academic-edit-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets academic-edit-contract)
    add_test(NAME academic-edit-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/academic_edit.py"
        "$<TARGET_FILE:academic-edit-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(academic-edit-contract PROPERTIES TIMEOUT 180)
    add_executable(social-security-edit-contract tests/social_security_edit.cpp)
    target_link_libraries(social-security-edit-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets social-security-edit-contract)
    add_test(NAME social-security-edit-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/social_security_edit.py"
        "$<TARGET_FILE:social-security-edit-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(social-security-edit-contract PROPERTIES TIMEOUT 180)
    add_executable(academic-record-contract tests/academic_record.cpp)
    target_link_libraries(academic-record-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets academic-record-contract)
    add_test(NAME academic-record-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/academic_record.py"
        "$<TARGET_FILE:academic-record-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(academic-record-contract PROPERTIES TIMEOUT 180)
    add_executable(social-security-record-contract tests/social_security_record.cpp)
    target_link_libraries(social-security-record-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets social-security-record-contract)
    add_test(NAME social-security-record-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/social_security_record.py"
        "$<TARGET_FILE:social-security-record-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(social-security-record-contract PROPERTIES TIMEOUT 180)
    add_executable(criminal-record-contract tests/criminal_record.cpp)
    target_link_libraries(criminal-record-contract PRIVATE hacker-elite-session nlohmann_json::nlohmann_json)
    list(APPEND project_targets criminal-record-contract)
    add_test(NAME criminal-record-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/criminal_record.py"
        "$<TARGET_FILE:criminal-record-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(criminal-record-contract PROPERTIES TIMEOUT 180)
    add_executable(record-bank-contract tests/record_bank.cpp)
    target_link_libraries(record-bank-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets record-bank-contract)
    add_test(NAME record-bank-contract COMMAND record-bank-contract)
    add_executable(financial-bank-contract tests/financial_bank.cpp)
    target_link_libraries(financial-bank-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets financial-bank-contract)
    add_test(NAME financial-bank-contract COMMAND financial-bank-contract)
    add_executable(file-bank-contract tests/file_bank.cpp)
    target_link_libraries(file-bank-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets file-bank-contract)
    add_test(NAME file-bank-contract COMMAND file-bank-contract)
    add_executable(task-registry-contract tests/task_registry.cpp)
    target_link_libraries(task-registry-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets task-registry-contract)
    add_executable(tutorial-replay-contract tests/tutorial_replay.cpp)
    target_link_libraries(tutorial-replay-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets tutorial-replay-contract)
    add_executable(tutorial-hack-contract tests/tutorial_hack.cpp)
    target_link_libraries(tutorial-hack-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets tutorial-hack-contract)
    add_test(NAME tutorial-hack-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/tutorial_hack.py"
        "$<TARGET_FILE:tutorial-hack-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(tutorial-hack-contract PROPERTIES TIMEOUT 650 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(extended-float-contract tests/extended_float.cpp)
    target_link_libraries(extended-float-contract PRIVATE hacker-elite-math nlohmann_json::nlohmann_json Threads::Threads)
    list(APPEND project_targets extended-float-contract)
    add_executable(tutorial-progression-contract tests/tutorial_progression.cpp)
    target_link_libraries(tutorial-progression-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets tutorial-progression-contract)
    add_executable(session-clock-contract tests/session_clock.cpp)
    target_link_libraries(session-clock-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-clock-contract)
    add_executable(seizure-ending-contract tests/seizure_ending.cpp)
    target_link_libraries(seizure-ending-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets seizure-ending-contract)
    add_test(NAME seizure-ending-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/seizure_ending.py"
        "$<TARGET_FILE:seizure-ending-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(seizure-ending-contract PROPERTIES TIMEOUT 360 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_executable(obituary-screen-contract tests/obituary_screen.cpp)
    target_link_libraries(obituary-screen-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets obituary-screen-contract)
    add_test(NAME obituary-screen-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/obituary_screen.py"
        "$<TARGET_FILE:obituary-screen-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(obituary-screen-contract PROPERTIES TIMEOUT 120 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_executable(login-restore-contract tests/login_restore.cpp)
    target_link_libraries(login-restore-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets login-restore-contract)
    add_executable(session-startup-contract
        tests/session_startup.cpp
        tests/session_startup_campaign_endings.cpp)
    target_link_libraries(session-startup-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets session-startup-contract)
    add_executable(gateway-boot-contract tests/gateway_boot.cpp)
    target_link_libraries(gateway-boot-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets gateway-boot-contract)
    add_executable(session-opening-contract tests/session_opening.cpp)
    target_link_libraries(session-opening-contract PRIVATE hacker-elite-session)
    add_dependencies(session-opening-contract hacker-elite-pack-probe)
    list(APPEND project_targets session-opening-contract)
    add_executable(session-storage-contract tests/session_storage.cpp)
    target_link_libraries(session-storage-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-storage-contract)
    add_executable(session-record-contract tests/session_record.cpp)
    target_link_libraries(session-record-contract PRIVATE hacker-elite-session miniz nlohmann_json::nlohmann_json)
    list(APPEND project_targets session-record-contract)
    add_executable(session-creation-contract tests/session_creation.cpp)
    target_link_libraries(session-creation-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-creation-contract)
    add_executable(computer-name-contract tests/computer_name.cpp)
    target_link_libraries(computer-name-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets computer-name-contract)
    add_executable(session-interest-contract tests/session_interest.cpp)
    target_link_libraries(session-interest-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-interest-contract)
    add_executable(session-start-date-contract tests/session_start_date.cpp)
    target_link_libraries(session-start-date-contract PRIVATE hacker-elite-session)
    list(APPEND project_targets session-start-date-contract)
    add_executable(game-date-contract tests/game_date.cpp)
    target_link_libraries(game-date-contract PRIVATE hacker-elite-calendar)
    list(APPEND project_targets game-date-contract)
    add_executable(gateway-connection-contract tests/gateway_connection.cpp)
    target_link_libraries(gateway-connection-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets gateway-connection-contract)
    add_executable(gateway-explanation-contract tests/gateway_explanation.cpp)
    target_link_libraries(gateway-explanation-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets gateway-explanation-contract)
    add_executable(gateway-selection-contract tests/gateway_selection.cpp)
    target_link_libraries(gateway-selection-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets gateway-selection-contract)
    add_executable(registration-contract tests/registration.cpp)
    target_link_libraries(registration-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets registration-contract)
    add_executable(public-server-membership-contract tests/public_server_membership.cpp)
    target_link_libraries(public-server-membership-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets public-server-membership-contract)
    add_executable(public-server-menu-contract tests/public_server_menu.cpp)
    target_link_libraries(public-server-menu-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets public-server-menu-contract)
    add_executable(public-server-about-contract tests/public_server_about.cpp)
    target_link_libraries(public-server-about-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets public-server-about-contract)
    add_executable(initial-loading-contract tests/initial_loading.cpp)
    target_link_libraries(initial-loading-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets initial-loading-contract)
    add_executable(login-screen-contract tests/login_screen.cpp)
    target_link_libraries(login-screen-contract PRIVATE hacker-elite-frontend)
    list(APPEND project_targets login-screen-contract)
    add_executable(login-loading-contract tests/login_loading.cpp)
    target_link_libraries(login-loading-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-loading-contract)
    add_executable(onboarding-profile-contract tests/onboarding_profile.cpp)
    target_link_libraries(onboarding-profile-contract PRIVATE hacker-elite-profiles Threads::Threads)
    list(APPEND project_targets onboarding-profile-contract)
    add_executable(login-retirement-contract tests/login_retirement.cpp)
    target_link_libraries(login-retirement-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-retirement-contract)
    add_executable(profile-retirement-contract tests/profile_retirement.cpp)
    target_link_libraries(profile-retirement-contract PRIVATE hacker-elite-profiles nlohmann_json::nlohmann_json)
    list(APPEND project_targets profile-retirement-contract)
    add_executable(login-roster-contract tests/login_roster.cpp)
    target_link_libraries(login-roster-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-roster-contract)
    add_executable(field-captions-contract tests/field_captions.cpp)
    target_link_libraries(field-captions-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets field-captions-contract)
    add_executable(profile-directory-contract tests/profile_directory.cpp)
    target_link_libraries(profile-directory-contract PRIVATE hacker-elite-profiles nlohmann_json::nlohmann_json)
    target_include_directories(profile-directory-contract PRIVATE tools)
    list(APPEND project_targets profile-directory-contract)
    add_executable(login-actions-contract tests/login_actions.cpp)
    target_link_libraries(login-actions-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-actions-contract)
    add_executable(login-exit-contract tests/login_exit.cpp)
    target_link_libraries(login-exit-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-exit-contract)
    add_executable(tooltip-contract tests/tooltip.cpp)
    target_link_libraries(tooltip-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets tooltip-contract)
    add_executable(configured-input-contract tests/configured_input.cpp)
    target_link_libraries(configured-input-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets configured-input-contract)
    add_executable(login-input-contract tests/login_input.cpp)
    target_link_libraries(login-input-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-input-contract)
    add_executable(login-pointer-contract tests/login_pointer.cpp)
    target_link_libraries(login-pointer-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-pointer-contract)
    add_executable(message-box-contract tests/message_box.cpp)
    target_link_libraries(message-box-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets message-box-contract)
    add_executable(login-help-contract tests/login_help.cpp)
    target_link_libraries(login-help-contract PRIVATE hacker-elite-login)
    list(APPEND project_targets login-help-contract)
    add_executable(caption-reveal-contract tests/caption_reveal.cpp)
    target_link_libraries(caption-reveal-contract PRIVATE hacker-elite-ui hacker-elite-content)
    list(APPEND project_targets caption-reveal-contract)
    add_executable(behavior-lifecycle tests/behavior_lifecycle.cpp)
    target_link_libraries(behavior-lifecycle PRIVATE hacker-elite-content-runtime)
    list(APPEND project_targets behavior-lifecycle)
    add_executable(gameplay-pack-contract tests/gameplay_pack.cpp)
    target_link_libraries(gameplay-pack-contract PRIVATE hacker-elite-content-runtime Threads::Threads)
    list(APPEND project_targets gameplay-pack-contract)
    add_executable(script-program-contract tests/script_program.cpp)
    target_link_libraries(script-program-contract PRIVATE hacker-elite-scripts)
    list(APPEND project_targets script-program-contract)
    add_executable(resources-lifecycle tests/resources_lifecycle.cpp)
    target_link_libraries(resources-lifecycle PRIVATE hacker-elite-resources)
    list(APPEND project_targets resources-lifecycle)
    add_executable(image-rendering tests/image_rendering.cpp)
    target_link_libraries(image-rendering PRIVATE hacker-elite-ui)
    list(APPEND project_targets image-rendering)
    add_executable(world-map-viewport-contract tests/world_map_viewport.cpp)
    target_link_libraries(world-map-viewport-contract PRIVATE hacker-elite-ui)
    list(APPEND project_targets world-map-viewport-contract)
    add_executable(world-map-layout-contract tests/world_map_layout.cpp)
    target_link_libraries(world-map-layout-contract PRIVATE hacker-elite-ui)
    list(APPEND project_targets world-map-layout-contract)
    add_executable(cypher-grid-contract tests/cypher_grid.cpp)
    target_link_libraries(cypher-grid-contract PRIVATE hacker-elite-ui)
    list(APPEND project_targets cypher-grid-contract)
    add_executable(image-transforms tests/image_transforms.cpp)
    target_link_libraries(image-transforms PRIVATE hacker-elite-resources)
    list(APPEND project_targets image-transforms)
    add_executable(font-contract tests/font_contract.cpp)
    target_link_libraries(font-contract PRIVATE hacker-elite-fonts hacker-elite-resources)
    list(APPEND project_targets font-contract)
    add_executable(text-rendering tests/text_rendering.cpp)
    target_link_libraries(text-rendering PRIVATE hacker-elite-ui)
    list(APPEND project_targets text-rendering)
    add_executable(remote-text-rendering tests/remote_text_rendering.cpp)
    target_link_libraries(remote-text-rendering PRIVATE hacker-elite-login)
    list(APPEND project_targets remote-text-rendering)
    add_executable(theme-contract tests/theme.cpp)
    target_link_libraries(theme-contract PRIVATE hacker-elite-ui)
    list(APPEND project_targets theme-contract)
    add_executable(login-rendering tests/login_rendering.cpp)
    target_link_libraries(login-rendering PRIVATE hacker-elite-ui)
    list(APPEND project_targets login-rendering)
    add_executable(catalog-lifecycle tests/catalog_lifecycle.cpp)
    target_link_libraries(catalog-lifecycle PRIVATE hacker-elite-content)
    list(APPEND project_targets catalog-lifecycle)
    add_executable(catalog-selection-lifecycle tests/catalog_selection_lifecycle.cpp)
    target_link_libraries(catalog-selection-lifecycle PRIVATE hacker-elite-content)
    list(APPEND project_targets catalog-selection-lifecycle)
    add_executable(message-contract tests/message_contract.cpp)
    target_link_libraries(message-contract PRIVATE hacker-elite-i18n Threads::Threads)
    list(APPEND project_targets message-contract)
    add_executable(catalog-format-lifecycle tests/catalog_format_lifecycle.cpp)
    target_link_libraries(catalog-format-lifecycle PRIVATE hacker-elite-content)
    list(APPEND project_targets catalog-format-lifecycle)
    add_executable(text-buffer-contract tests/text_buffer.cpp)
    target_link_libraries(text-buffer-contract PRIVATE hacker-elite-i18n)
    list(APPEND project_targets text-buffer-contract)
    add_executable(shaping-contract tests/shaping.cpp)
    target_link_libraries(shaping-contract PRIVATE hacker-elite-fonts hacker-elite-resources)
    list(APPEND project_targets shaping-contract)
    add_executable(paragraph-contract tests/paragraph.cpp)
    target_link_libraries(paragraph-contract PRIVATE hacker-elite-layout hacker-elite-fonts
        hacker-elite-i18n hacker-elite-resources)
    list(APPEND project_targets paragraph-contract)
    add_executable(wrapping-contract tests/wrapping.cpp)
    target_link_libraries(wrapping-contract PRIVATE hacker-elite-layout hacker-elite-fonts
        hacker-elite-i18n hacker-elite-resources)
    list(APPEND project_targets wrapping-contract)
    add_executable(font-fallback-contract tests/font_fallback.cpp)
    target_link_libraries(font-fallback-contract PRIVATE hacker-elite-layout hacker-elite-fonts
        hacker-elite-i18n hacker-elite-resources)
    list(APPEND project_targets font-fallback-contract)
    add_executable(unicode-rendering tests/unicode_rendering.cpp)
    target_link_libraries(unicode-rendering PRIVATE hacker-elite-ui hacker-elite-layout)
    list(APPEND project_targets unicode-rendering)
    add_executable(catalog-login-rendering tests/catalog_login_rendering.cpp)
    target_link_libraries(catalog-login-rendering PRIVATE hacker-elite-login)
    list(APPEND project_targets catalog-login-rendering)
    add_executable(base-catalog-contract tests/base_catalog.cpp)
    target_link_libraries(base-catalog-contract PRIVATE hacker-elite-content nlohmann_json::nlohmann_json)
    list(APPEND project_targets base-catalog-contract)
endif()

if(UNIX)
    add_executable(hacker-elite-played-save-benchmark EXCLUDE_FROM_ALL tools/played_save_benchmark.cpp)
    target_link_libraries(hacker-elite-played-save-benchmark PRIVATE hacker-elite-session)
    list(APPEND project_targets hacker-elite-played-save-benchmark)
endif()

foreach(target IN LISTS project_targets)
    target_compile_features(${target} PRIVATE cxx_std_20)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

set_target_properties(hacker-elite PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER org.hackerelite.app
    MACOSX_BUNDLE_BUNDLE_NAME "Hacker Elite"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)
target_link_libraries(hacker-elite PRIVATE hacker-elite-frontend hacker-elite-launch)

add_custom_target(hacker-elite-runtime-data
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/share/hacker-elite/icu"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${icu_data_file}" "${CMAKE_CURRENT_BINARY_DIR}/share/hacker-elite/icu/"
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${CMAKE_CURRENT_BINARY_DIR}/share/hacker-elite/packs/org.hackerelite.base"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/share/hacker-elite/packs/org.hackerelite.base"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base/manifest.json"
        "${CMAKE_CURRENT_BINARY_DIR}/share/hacker-elite/packs/org.hackerelite.base/manifest.json"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base/scripts"
        "${CMAKE_CURRENT_BINARY_DIR}/share/hacker-elite/packs/org.hackerelite.base/scripts"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base/locales"
        "${CMAKE_CURRENT_BINARY_DIR}/share/hacker-elite/packs/org.hackerelite.base/locales"
    VERBATIM)
add_dependencies(hacker-elite hacker-elite-runtime-data)
if(APPLE)
    add_custom_command(TARGET hacker-elite POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_CONTENT_DIR:hacker-elite>/Resources"
        VERBATIM)
endif()

option(HACKER_ELITE_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)
if(HACKER_ELITE_SANITIZERS)
    if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang|GNU)$")
        message(FATAL_ERROR "Sanitizers require GCC or Clang")
    endif()
    foreach(target IN ITEMS ${project_targets} miniz tiff freetype harfbuzz he-icu-common he-icu-i18n he-lua mikmod-static he-softfloat)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endforeach()
endif()

install(TARGETS hacker-elite BUNDLE DESTINATION . RUNTIME DESTINATION bin)
install(TARGETS hacker-elite-probe hacker-elite-font-probe hacker-elite-catalog-probe RUNTIME DESTINATION bin)
install(TARGETS hacker-elite-pack-probe hacker-elite-preferences-probe hacker-elite-music-probe hacker-elite-sound-probe hacker-elite-audio-probe hacker-elite-menu-music-probe RUNTIME DESTINATION bin)
install(TARGETS hacker-elite-profile-probe hacker-elite-date-probe hacker-elite-session-probe hacker-elite-session-storage-probe RUNTIME DESTINATION bin)
install(TARGETS hacker-elite-script-probe RUNTIME DESTINATION bin)
install(TARGETS hacker-elite-message-probe RUNTIME DESTINATION bin)
install(TARGETS hacker-elite-text-probe RUNTIME DESTINATION bin)
install(TARGETS hacker-elite-shape-probe RUNTIME DESTINATION bin)
set(base_pack_destination share/hacker-elite/packs/org.hackerelite.base)
install(FILES packs/org.hackerelite.base/manifest.json DESTINATION "${base_pack_destination}")
install(DIRECTORY packs/org.hackerelite.base/scripts packs/org.hackerelite.base/locales
    DESTINATION "${base_pack_destination}")
install(FILES COPYING NOTICE DESTINATION "${base_pack_destination}/licenses")
if(APPLE)
    set(license_directory "hacker-elite.app/Contents/Resources/licenses")
else()
    set(license_directory "share/licenses/hacker-elite")
endif()
install(FILES COPYING NOTICE DESTINATION "${license_directory}")
set(mikmod_license_directories share/licenses/hacker-elite)
if(APPLE)
    list(APPEND mikmod_license_directories "${license_directory}")
endif()
foreach(directory IN LISTS mikmod_license_directories)
    install(FILES LICENSES/MikMod-NOTICES.txt DESTINATION "${directory}")
    install(FILES "${mikmod_source_SOURCE_DIR}/COPYING.LESSER"
        DESTINATION "${directory}" RENAME MikMod-COPYING.LESSER)
    install(FILES "${mikmod_source_SOURCE_DIR}/AUTHORS"
        DESTINATION "${directory}" RENAME MikMod-AUTHORS.txt)
endforeach()

install(FILES "${softfloat_source_SOURCE_DIR}/COPYING.txt"
    DESTINATION share/licenses/hacker-elite RENAME SoftFloat-LICENSE.txt)
if(APPLE)
    install(FILES "${softfloat_source_SOURCE_DIR}/COPYING.txt"
        DESTINATION "${license_directory}" RENAME SoftFloat-LICENSE.txt)
endif()
install(FILES LICENSES/ScummVM-COPYRIGHT.txt DESTINATION share/licenses/hacker-elite)
install(FILES LICENSES/SGI-B-2.0.txt DESTINATION "${license_directory}")
install(FILES "${picosha2_source_SOURCE_DIR}/LICENSE" DESTINATION share/licenses/hacker-elite RENAME PicoSHA2-LICENSE.txt)
install(FILES LICENSES/Lua-NOTICES.txt DESTINATION share/licenses/hacker-elite)
install(FILES "${lua_source_SOURCE_DIR}/doc/readme.html"
    DESTINATION share/licenses/hacker-elite RENAME Lua-README.html)
install(FILES "${sdl3_SOURCE_DIR}/LICENSE.txt"
    DESTINATION "${license_directory}" RENAME SDL3-LICENSE.txt)
install(FILES "${miniz_source_SOURCE_DIR}/LICENSE"
    DESTINATION share/licenses/hacker-elite RENAME miniz-LICENSE.txt)
install(FILES "${libtiff_SOURCE_DIR}/LICENSE.md"
    DESTINATION share/licenses/hacker-elite RENAME libtiff-LICENSE.md)
install(FILES "${freetype_source_SOURCE_DIR}/docs/FTL.TXT"
    DESTINATION share/licenses/hacker-elite RENAME FreeType-FTL.txt)
install(FILES "${freetype_source_SOURCE_DIR}/LICENSE.TXT"
    DESTINATION share/licenses/hacker-elite RENAME FreeType-LICENSE.txt)
install(FILES LICENSES/FreeType-THIRD-PARTY.txt DESTINATION share/licenses/hacker-elite)
install(FILES "${harfbuzz_source_SOURCE_DIR}/COPYING"
    DESTINATION share/licenses/hacker-elite RENAME HarfBuzz-COPYING.txt)
install(FILES LICENSES/HarfBuzz-THIRD-PARTY.txt DESTINATION share/licenses/hacker-elite)
install(FILES "${json_source_SOURCE_DIR}/LICENSE.MIT"
    DESTINATION share/licenses/hacker-elite RENAME nlohmann-json-LICENSE.MIT)
install(FILES LICENSES/nlohmann-json-NOTICES.txt DESTINATION share/licenses/hacker-elite)
if(APPLE)
    install(FILES LICENSES/ScummVM-COPYRIGHT.txt DESTINATION "${license_directory}")
    install(FILES "${picosha2_source_SOURCE_DIR}/LICENSE" DESTINATION "${license_directory}" RENAME PicoSHA2-LICENSE.txt)
    install(FILES LICENSES/Lua-NOTICES.txt DESTINATION "${license_directory}")
    install(FILES "${lua_source_SOURCE_DIR}/doc/readme.html" DESTINATION "${license_directory}" RENAME Lua-README.html)
    install(FILES "${icu_source_SOURCE_DIR}/LICENSE" DESTINATION "${license_directory}" RENAME ICU-LICENSE.txt)
    install(FILES "${harfbuzz_source_SOURCE_DIR}/COPYING" DESTINATION "${license_directory}" RENAME HarfBuzz-COPYING.txt)
    install(FILES LICENSES/HarfBuzz-THIRD-PARTY.txt DESTINATION "${license_directory}")
    install(FILES "${libtiff_SOURCE_DIR}/LICENSE.md" DESTINATION "${license_directory}" RENAME libtiff-LICENSE.md)
    install(FILES "${miniz_source_SOURCE_DIR}/LICENSE" DESTINATION "${license_directory}" RENAME miniz-LICENSE.txt)
    install(FILES COPYING NOTICE DESTINATION share/licenses/hacker-elite)
    install(FILES LICENSES/SGI-B-2.0.txt DESTINATION share/licenses/hacker-elite)
    install(FILES "${freetype_source_SOURCE_DIR}/docs/FTL.TXT" DESTINATION "${license_directory}" RENAME FreeType-FTL.txt)
    install(FILES "${freetype_source_SOURCE_DIR}/LICENSE.TXT" DESTINATION "${license_directory}" RENAME FreeType-LICENSE.txt)
    install(FILES LICENSES/FreeType-THIRD-PARTY.txt DESTINATION "${license_directory}")
    install(FILES "${json_source_SOURCE_DIR}/LICENSE.MIT"
        DESTINATION "${license_directory}" RENAME nlohmann-json-LICENSE.MIT)
    install(FILES LICENSES/nlohmann-json-NOTICES.txt DESTINATION "${license_directory}")
endif()

if(BUILD_TESTING)
    add_test(NAME audio-preferences-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_preferences.py"
        "$<TARGET_FILE:audio-preferences-contract>" "$<TARGET_FILE:hacker-elite-preferences-probe>" "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(audio-preferences-contract PROPERTIES TIMEOUT 210
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME gateway-sounds-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_sounds.py"
        "$<TARGET_FILE:gateway-sounds-contract>" "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-sounds-contract PROPERTIES TIMEOUT 180
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME loading-sounds-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/loading_sounds.py"
        "$<TARGET_FILE:loading-sounds-contract>" "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(loading-sounds-contract PROPERTIES TIMEOUT 150
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME click-sound-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/click_sound.py"
        "$<TARGET_FILE:click-sound-contract>" "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(click-sound-contract PROPERTIES TIMEOUT 150
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME frontend-music-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/frontend_music.py"
        "$<TARGET_FILE:frontend-music-contract>" "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(frontend-music-contract PROPERTIES TIMEOUT 120
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME menu-music-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/menu_music.py"
        "$<TARGET_FILE:menu-music-contract>" "$<TARGET_FILE:hacker-elite-menu-music-probe>")
    set_tests_properties(menu-music-contract PROPERTIES TIMEOUT 150
        ENVIRONMENT "UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME audio-output-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/audio_output.py"
        "$<TARGET_FILE:hacker-elite-audio-probe>" "$<TARGET_FILE:audio-output-contract>")
    set_tests_properties(audio-output-contract PROPERTIES TIMEOUT 150
        ENVIRONMENT "UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME effect-voices-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/effect_voices.py"
        "$<TARGET_FILE:hacker-elite-sound-probe>" "$<TARGET_FILE:effect-voices-contract>")
    set_tests_properties(effect-voices-contract PROPERTIES TIMEOUT 150
        ENVIRONMENT "UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME un05-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/un05.py"
        "$<TARGET_FILE:hacker-elite-music-probe>" "$<TARGET_FILE:un05-contract>")
    set_tests_properties(un05-contract PROPERTIES TIMEOUT 100
        ENVIRONMENT "UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME startup-routing-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/startup_routing.py"
        "$<TARGET_FILE:startup-routing-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" "$<TARGET_FILE:hacker-elite>")
    set_tests_properties(startup-routing-contract PROPERTIES TIMEOUT 330 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME preferences-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/preferences.py"
        "$<TARGET_FILE:hacker-elite-preferences-probe>")
    set_tests_properties(preferences-contract PROPERTIES TIMEOUT 40)
    add_test(NAME session-exit-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_exit.py"
        "$<TARGET_FILE:session-exit-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-exit-contract PROPERTIES TIMEOUT 210 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME session-autosave-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_autosave.py"
        "$<TARGET_FILE:session-autosave-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-autosave-contract PROPERTIES TIMEOUT 210 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME desktop-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop.py"
        "$<TARGET_FILE:desktop-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --core)
    add_test(NAME desktop-recovery-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop.py"
        "$<TARGET_FILE:desktop-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --recovery)
    add_test(NAME desktop-gateway-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop.py"
        "$<TARGET_FILE:desktop-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --gateway)
    add_test(NAME desktop-clock-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop.py"
        "$<TARGET_FILE:desktop-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --clock)
    set_tests_properties(desktop-contract desktop-recovery-contract desktop-gateway-contract desktop-clock-contract
        PROPERTIES TIMEOUT 450 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME links-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/links.py"
        "$<TARGET_FILE:links-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(links-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME links-filter-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/links.py"
        "$<TARGET_FILE:links-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --filter-only)
    set_tests_properties(links-filter-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME compact-map-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/compact_map.py"
        "$<TARGET_FILE:compact-map-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(compact-map-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME map-handoff-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/map_handoff.py"
        "$<TARGET_FILE:map-handoff-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(map-handoff-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME scroll-bar-contract COMMAND scroll-bar-contract)
    set_tests_properties(scroll-bar-contract PROPERTIES TIMEOUT 60 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME bank-account-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank_account.py"
        "$<TARGET_FILE:bank-account-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-account-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME bank-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bank.py"
        "$<TARGET_FILE:bank-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(bank-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME finance-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/finance.py"
        "$<TARGET_FILE:finance-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(finance-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME hardware-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/hardware.py"
        "$<TARGET_FILE:hardware-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(hardware-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME notification-sounds-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/notification_sounds.py"
        "$<TARGET_FILE:notification-sounds-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(notification-sounds-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME mail-files-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mail_files.py"
        "$<TARGET_FILE:mail-files-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mail-files-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME mail-address-book-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mail_address_book.py"
        "$<TARGET_FILE:mail-address-book-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mail-address-book-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME mail-composer-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mail_composer.py"
        "$<TARGET_FILE:mail-composer-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mail-composer-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME mail-reader-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mail_reader.py"
        "$<TARGET_FILE:mail-reader-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mail-reader-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME mission-pane-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/mission_pane.py"
        "$<TARGET_FILE:mission-pane-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(mission-pane-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME software-launcher-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/software_launcher.py"
        "$<TARGET_FILE:software-launcher-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(software-launcher-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME status-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/status.py"
        "$<TARGET_FILE:status-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(status-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME memory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/memory.py"
        "$<TARGET_FILE:memory-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(memory-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME gateway-layout-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_layout.py"
        "$<TARGET_FILE:gateway-layout-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-layout-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    add_test(NAME desktop-quick-link-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop_quick_link.py"
        "$<TARGET_FILE:desktop-connection-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(desktop-quick-link-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME desktop-connection-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop_connection.py"
        "$<TARGET_FILE:desktop-connection-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(desktop-connection-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME desktop-dialler-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop_dialler.py"
        "$<TARGET_FILE:desktop-dialler-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(desktop-dialler-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME desktop-disconnect-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/desktop_disconnect.py"
        "$<TARGET_FILE:map-handoff-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(desktop-disconnect-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME expanded-map-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/expanded_map.py"
        "$<TARGET_FILE:expanded-map-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(expanded-map-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME route-edit-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/route_edits.py"
        "$<TARGET_FILE:expanded-map-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(route-edit-contract PROPERTIES TIMEOUT 300 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1;ASAN_OPTIONS=halt_on_error=1")
    add_test(NAME hud-cpu-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/hud_cpu.py"
        "$<TARGET_FILE:hud-cpu-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(hud-cpu-contract PROPERTIES TIMEOUT 90 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME hud-notifications-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/hud_notifications.py"
        "$<TARGET_FILE:hud-notifications-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(hud-notifications-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME hud-toolbar-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/hud_toolbar.py"
        "$<TARGET_FILE:hud-toolbar-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(hud-toolbar-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME hud-header-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/hud_header.py"
        "$<TARGET_FILE:hud-header-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(hud-header-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME task-cpu-policy-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/task_cpu_policy.py"
        "$<TARGET_FILE:task-cpu-policy-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(task-cpu-policy-contract PROPERTIES TIMEOUT 120)
    add_test(NAME world-authentication-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_authentication.py"
        "$<TARGET_FILE:world-authentication-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(world-authentication-contract PROPERTIES TIMEOUT 150)
    add_test(NAME internal-services-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/internal_services.py"
        "$<TARGET_FILE:internal-services-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(internal-services-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME uplink-administration-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/uplink_administration.py"
        "$<TARGET_FILE:internal-services-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(uplink-administration-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME test-machine-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/internal_services.py"
        "$<TARGET_FILE:internal-services-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --test-machine)
    set_tests_properties(test-machine-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME ordinary-target-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/ordinary_target.py"
        "$<TARGET_FILE:ordinary-target-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(ordinary-target-contract PROPERTIES TIMEOUT 260 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME task-registry-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/task_registry.py"
        "$<TARGET_FILE:task-registry-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(task-registry-contract PROPERTIES TIMEOUT 120)
    add_test(NAME tutorial-replay-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/tutorial_replay.py"
        "$<TARGET_FILE:tutorial-replay-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(tutorial-replay-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME extended-float-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extended_float.py"
        "$<TARGET_FILE:extended-float-contract>")
    set_tests_properties(extended-float-contract PROPERTIES TIMEOUT 60)
    add_test(NAME tutorial-progression-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/tutorial_progression.py"
        "$<TARGET_FILE:tutorial-progression-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(tutorial-progression-contract PROPERTIES TIMEOUT 120)
    add_test(NAME session-clock-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_clock.py"
        "$<TARGET_FILE:session-clock-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-clock-contract PROPERTIES TIMEOUT 120)
    add_test(NAME gateway-connection-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_connection.py"
        "$<TARGET_FILE:gateway-connection-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-connection-contract PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-restore-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_restore.py"
        "$<TARGET_FILE:login-restore-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-restore-contract PROPERTIES TIMEOUT 390 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME quicksave-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_restore.py"
        "$<TARGET_FILE:login-restore-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --quicksaves)
    set_tests_properties(quicksave-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME session-startup-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_startup.py"
        "$<TARGET_FILE:session-startup-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-startup-contract PROPERTIES TIMEOUT 450 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME campaign-startup-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_startup.py"
        "$<TARGET_FILE:session-startup-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" --campaign)
    set_tests_properties(campaign-startup-contract PROPERTIES TIMEOUT 1350 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME gateway-boot-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_boot.py"
        "$<TARGET_FILE:gateway-boot-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-boot-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME gateway-explanation-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_explanation.py"
        "$<TARGET_FILE:gateway-explanation-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-explanation-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME gateway-selection-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_selection.py"
        "$<TARGET_FILE:gateway-selection-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(gateway-selection-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME registration-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/registration.py"
        "$<TARGET_FILE:registration-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(registration-contract PROPERTIES TIMEOUT 120 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME public-server-membership-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_server_membership.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:public-server-membership-contract>")
    add_test(NAME public-server-membership-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_server_membership.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(public-server-membership-contract public-server-membership-window PROPERTIES TIMEOUT 120
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME public-server-menu-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_server_menu.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:public-server-menu-contract>")
    add_test(NAME public-server-menu-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_server_menu.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(public-server-menu-contract public-server-menu-window PROPERTIES TIMEOUT 120
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME public-server-about-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_server_about.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:public-server-about-contract>")
    add_test(NAME public-server-about-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/public_server_about.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(public-server-about-contract public-server-about-window PROPERTIES TIMEOUT 120
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME initial-loading-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/initial_loading.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:initial-loading-contract>")
    add_test(NAME initial-loading-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/initial_loading.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(initial-loading-contract initial-loading-window PROPERTIES TIMEOUT 120
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-screen-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_screen.py"
        "$<TARGET_FILE:login-screen-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/pseudo-fallback.ttf")
    set_tests_properties(login-screen-contract PROPERTIES TIMEOUT 90
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-loading-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_loading.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:login-loading-contract>")
    add_test(NAME login-loading-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_loading.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-loading-contract login-loading-window PROPERTIES TIMEOUT 90
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME onboarding-profile-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/onboarding_profile.py"
        "$<TARGET_FILE:hacker-elite-profile-probe>" --contract "$<TARGET_FILE:onboarding-profile-contract>")
    add_test(NAME onboarding-profile-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/onboarding_profile.py"
        "$<TARGET_FILE:hacker-elite-profile-probe>")
    set_tests_properties(onboarding-profile-contract onboarding-profile-probe PROPERTIES TIMEOUT 60)
    add_test(NAME login-retirement-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_retirement.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:login-retirement-contract>")
    add_test(NAME login-retirement-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_retirement.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-retirement-contract login-retirement-window PROPERTIES TIMEOUT 120 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME profile-retirement-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile_retirement.py"
        "$<TARGET_FILE:profile-retirement-contract>")
    set_tests_properties(profile-retirement-contract PROPERTIES TIMEOUT 60)
    add_test(NAME profile-directory-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile_directory.py"
        "$<TARGET_FILE:hacker-elite-profile-probe>" --contract "$<TARGET_FILE:profile-directory-contract>")
    add_test(NAME profile-directory-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile_directory.py"
        "$<TARGET_FILE:hacker-elite-profile-probe>")
    set_tests_properties(profile-directory-contract profile-directory-probe PROPERTIES TIMEOUT 30)
    add_test(NAME behavior-selection COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/behavior_selection.py"
        "$<TARGET_FILE:hacker-elite-pack-probe>")
    set_tests_properties(behavior-selection PROPERTIES TIMEOUT 120)
    add_test(NAME behavior-lifecycle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/behavior_selection.py"
        "$<TARGET_FILE:hacker-elite-pack-probe>" --lifecycle "$<TARGET_FILE:behavior-lifecycle>")
    set_tests_properties(behavior-lifecycle PROPERTIES TIMEOUT 40)
    add_test(NAME gameplay-pack-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_pack.py"
        "$<TARGET_FILE:hacker-elite-pack-probe>" "${icu_data_file}")
    set_tests_properties(gameplay-pack-probe PROPERTIES TIMEOUT 180)
    add_test(NAME gameplay-pack-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gameplay_pack.py"
        "$<TARGET_FILE:hacker-elite-pack-probe>" --lifecycle "$<TARGET_FILE:gameplay-pack-contract>")
    set_tests_properties(gameplay-pack-contract PROPERTIES TIMEOUT 40)
    add_test(NAME script-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/script_probe.py"
        "$<TARGET_FILE:hacker-elite-script-probe>")
    set_tests_properties(script-probe PROPERTIES TIMEOUT 60)
    add_test(NAME script-program-contract COMMAND script-program-contract)
    set_tests_properties(script-program-contract PROPERTIES TIMEOUT 30)
    add_test(NAME window-lifecycle COMMAND hacker-elite --smoke-test)
    set_tests_properties(window-lifecycle PROPERTIES
        TIMEOUT 10
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software"
    )
    add_test(NAME default-launch-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/default_launch.py"
        "$<TARGET_FILE:hacker-elite>" "$<TARGET_FILE:default-launch-contract>" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(default-launch-contract PROPERTIES TIMEOUT 120
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")
    add_test(NAME archive-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/archive_probe.py"
            "$<TARGET_FILE:hacker-elite-probe>")
    set_tests_properties(archive-probe PROPERTIES TIMEOUT 30)
    add_test(NAME gateway-definitions-contract COMMAND gateway-definitions-contract)
    set_tests_properties(gateway-definitions-contract PROPERTIES TIMEOUT 10)
    add_test(NAME gateway-definitions-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/gateway_definitions_probe.py"
            "$<TARGET_FILE:hacker-elite-probe>")
    set_tests_properties(gateway-definitions-probe PROPERTIES TIMEOUT 30)
    add_test(NAME resources-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/resources_probe.py"
            "$<TARGET_FILE:hacker-elite-probe>")
    set_tests_properties(resources-probe PROPERTIES TIMEOUT 30)
    add_test(NAME tiff-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/tiff_probe.py"
            "$<TARGET_FILE:hacker-elite-probe>")
    set_tests_properties(tiff-probe PROPERTIES TIMEOUT 30)
    add_test(NAME resources-lifecycle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/resources_lifecycle.py"
        "$<TARGET_FILE:resources-lifecycle>")
    set_tests_properties(resources-lifecycle PROPERTIES TIMEOUT 10)
    add_test(NAME image-rendering COMMAND image-rendering)
    set_tests_properties(image-rendering PROPERTIES TIMEOUT 10)
    add_test(NAME world-map-viewport-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_map_viewport.py"
        "$<TARGET_FILE:world-map-viewport-contract>")
    set_tests_properties(world-map-viewport-contract PROPERTIES TIMEOUT 150 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME world-map-layout-contract COMMAND world-map-layout-contract)
    set_tests_properties(world-map-layout-contract PROPERTIES TIMEOUT 30)
    add_test(NAME cypher-grid-contract COMMAND cypher-grid-contract)
    set_tests_properties(cypher-grid-contract PROPERTIES TIMEOUT 10)
    add_test(NAME image-transforms COMMAND image-transforms)
    set_tests_properties(image-transforms PROPERTIES TIMEOUT 10)
    add_test(NAME font-contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/font_probe.py"
            "$<TARGET_FILE:hacker-elite-font-probe>" "$<TARGET_FILE:font-contract>")
    set_tests_properties(font-contract PROPERTIES TIMEOUT 30)
    add_test(NAME text-rendering
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/text_rendering.py"
            "$<TARGET_FILE:text-rendering>")
    set_tests_properties(text-rendering PROPERTIES TIMEOUT 15)
    add_test(NAME remote-text-rendering COMMAND remote-text-rendering "${icu_data_file}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/calendar-fallback.ttf")
    set_tests_properties(remote-text-rendering PROPERTIES TIMEOUT 15)
    add_test(NAME theme-contract COMMAND theme-contract)
    set_tests_properties(theme-contract PROPERTIES TIMEOUT 10)
    add_test(NAME login-rendering
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_rendering.py"
            "$<TARGET_FILE:login-rendering>")
    set_tests_properties(login-rendering PROPERTIES TIMEOUT 20)
    add_test(NAME catalog-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/catalog_probe.py"
            "$<TARGET_FILE:hacker-elite-catalog-probe>" "$<TARGET_FILE:catalog-lifecycle>")
    set_tests_properties(catalog-probe PROPERTIES TIMEOUT 30)
    add_test(NAME catalog-selection
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/catalog_selection.py"
            "$<TARGET_FILE:hacker-elite-catalog-probe>" "$<TARGET_FILE:catalog-selection-lifecycle>")
    set_tests_properties(catalog-selection PROPERTIES TIMEOUT 45)
    foreach(check IN ITEMS session-opening-contract session-opening-probe session-storage-contract session-storage-probe session-record-contract session-record-probe session-creation-contract session-creation-probe)
        set(creation_arguments)
        if(check MATCHES "-contract$")
            list(APPEND creation_arguments --contract "$<TARGET_FILE:${check}>")
        endif()
        if(check MATCHES "^session-opening-")
            set(creation_driver session_opening.py)
            set(storage_probe_argument "$<TARGET_FILE:hacker-elite-session-storage-probe>")
        elseif(check MATCHES "^session-storage-")
            set(creation_driver session_storage.py)
            set(storage_probe_argument "$<TARGET_FILE:hacker-elite-session-storage-probe>")
        elseif(check MATCHES "^session-record-")
            set(creation_driver session_record.py)
            set(storage_probe_argument)
        else()
            set(creation_driver session_creation.py)
            set(storage_probe_argument)
        endif()
        add_test(NAME ${check} COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/${creation_driver}"
            ${storage_probe_argument} "$<TARGET_FILE:hacker-elite-session-probe>" "$<TARGET_FILE:hacker-elite-pack-probe>" "${icu_data_file}"
            "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" ${creation_arguments})
        set_tests_properties(${check} PROPERTIES TIMEOUT 300)
    endforeach()
    add_test(NAME all-file-theft-record-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_record.py" "$<TARGET_FILE:hacker-elite-session-probe>"
        "$<TARGET_FILE:hacker-elite-pack-probe>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:session-record-contract>" --all-file-theft)
    set_tests_properties(all-file-theft-record-contract PROPERTIES TIMEOUT 180)
    add_test(NAME financial-record-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_record.py" "$<TARGET_FILE:hacker-elite-session-probe>"
        "$<TARGET_FILE:hacker-elite-pack-probe>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:session-record-contract>" --financial-records)
    set_tests_properties(financial-record-contract PROPERTIES TIMEOUT 180)
    add_test(NAME file-server-layout-record-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_record.py" "$<TARGET_FILE:hacker-elite-session-probe>"
        "$<TARGET_FILE:hacker-elite-pack-probe>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        SessionRecord.test_file_server_layout_and_body_51_boundary)
    add_test(NAME file-server-layout-storage-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_storage.py" "$<TARGET_FILE:hacker-elite-session-storage-probe>"
        "$<TARGET_FILE:hacker-elite-session-probe>" "$<TARGET_FILE:hacker-elite-pack-probe>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        SessionStorage.test_file_server_layout_survives_quiescent_reselection_and_saves)
    set_tests_properties(file-server-layout-record-contract file-server-layout-storage-contract PROPERTIES TIMEOUT 300)
    add_test(NAME world-capacity-record-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_record.py" "$<TARGET_FILE:hacker-elite-session-probe>"
        "$<TARGET_FILE:hacker-elite-pack-probe>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        SessionRecord.test_world_host_capacity_and_body_52_boundary)
    add_test(NAME world-capacity-storage-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_storage.py" "$<TARGET_FILE:hacker-elite-session-storage-probe>"
        "$<TARGET_FILE:hacker-elite-session-probe>" "$<TARGET_FILE:hacker-elite-pack-probe>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        SessionStorage.test_world_capacity_survives_inspection_and_saves)
    set_tests_properties(world-capacity-record-contract world-capacity-storage-contract PROPERTIES TIMEOUT 300)
    add_test(NAME bank-robbery-record-contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_storage.py" "$<TARGET_FILE:hacker-elite-session-storage-probe>"
        "$<TARGET_FILE:hacker-elite-session-probe>" "$<TARGET_FILE:hacker-elite-pack-probe>"
        "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        SessionStorage.test_saved_bank_robbery_events)
    set_tests_properties(bank-robbery-record-contract PROPERTIES TIMEOUT 300)
    # Both matrices inspect and save complete worlds through fresh processes.
    set_tests_properties(session-record-probe PROPERTIES TIMEOUT 1200)
    set_tests_properties(session-storage-probe PROPERTIES TIMEOUT 1200)
    add_test(NAME computer-name-contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/computer_name.py"
            "$<TARGET_FILE:computer-name-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(computer-name-contract PROPERTIES TIMEOUT 120)
    add_test(NAME session-interest-contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_interest.py"
            "$<TARGET_FILE:session-interest-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-interest-contract PROPERTIES TIMEOUT 150)
    add_test(NAME session-start-date-contract
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_start_date.py"
            "$<TARGET_FILE:hacker-elite-session-probe>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
            --contract "$<TARGET_FILE:session-start-date-contract>")
    set_tests_properties(session-start-date-contract PROPERTIES TIMEOUT 180)
    add_test(NAME session-start-date-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/session_start_date.py"
            "$<TARGET_FILE:hacker-elite-session-probe>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(session-start-date-probe PROPERTIES TIMEOUT 180)
    add_test(NAME game-date-contract COMMAND game-date-contract)
    set_tests_properties(game-date-contract PROPERTIES TIMEOUT 20)
    add_test(NAME game-date-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/game_date.py"
            "$<TARGET_FILE:hacker-elite-date-probe>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(game-date-probe PROPERTIES TIMEOUT 120)
    add_test(NAME message-contract COMMAND message-contract "${icu_data_file}")
    set_tests_properties(message-contract PROPERTIES TIMEOUT 20)
    add_test(NAME message-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/message_probe.py"
            "$<TARGET_FILE:hacker-elite-message-probe>" "${icu_data_file}")
    set_tests_properties(message-probe PROPERTIES TIMEOUT 120)
    add_test(NAME catalog-format
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/catalog_format.py"
            "$<TARGET_FILE:hacker-elite-catalog-probe>" "${icu_data_file}"
            "$<TARGET_FILE:catalog-format-lifecycle>")
    set_tests_properties(catalog-format PROPERTIES TIMEOUT 180)
    add_test(NAME text-buffer-contract COMMAND text-buffer-contract "${icu_data_file}"
        "${icu_source_SOURCE_DIR}/source/test/testdata/GraphemeBreakTest.txt")
    set_tests_properties(text-buffer-contract PROPERTIES TIMEOUT 30)
    add_test(NAME caption-reveal-contract COMMAND caption-reveal-contract "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(caption-reveal-contract PROPERTIES TIMEOUT 30)
    add_test(NAME text-probe
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/text_probe.py"
            "$<TARGET_FILE:hacker-elite-text-probe>" "${icu_data_file}")
    set_tests_properties(text-probe PROPERTIES TIMEOUT 90)
    add_test(NAME shaping-contract COMMAND shaping-contract "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/shaping.ttf")
    set_tests_properties(shaping-contract PROPERTIES TIMEOUT 20)
    add_test(NAME shape-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/shape_probe.py"
        "$<TARGET_FILE:hacker-elite-shape-probe>")
    set_tests_properties(shape-probe PROPERTIES TIMEOUT 30)
    add_test(NAME paragraph-contract COMMAND paragraph-contract "${icu_data_file}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/shaping.ttf"
        "${icu_source_SOURCE_DIR}/source/test/testdata/BidiCharacterTest.txt")
    set_tests_properties(paragraph-contract PROPERTIES TIMEOUT 120)
    add_test(NAME paragraph-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/paragraph_probe.py"
        "$<TARGET_FILE:hacker-elite-shape-probe>" "${icu_data_file}")
    set_tests_properties(paragraph-probe PROPERTIES TIMEOUT 30)
    add_test(NAME wrapping-contract COMMAND wrapping-contract "${icu_data_file}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/shaping.ttf")
    set_tests_properties(wrapping-contract PROPERTIES TIMEOUT 60)
    add_test(NAME wrap-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/wrap_probe.py"
        "$<TARGET_FILE:hacker-elite-shape-probe>" "${icu_data_file}")
    set_tests_properties(wrap-probe PROPERTIES TIMEOUT 45)
    add_test(NAME font-fallback-contract COMMAND font-fallback-contract "${icu_data_file}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    set_tests_properties(font-fallback-contract PROPERTIES TIMEOUT 30)
    add_test(NAME fallback-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fallback_probe.py"
        "$<TARGET_FILE:hacker-elite-shape-probe>" "${icu_data_file}")
    set_tests_properties(fallback-probe PROPERTIES TIMEOUT 45)
    add_test(NAME unicode-rendering COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/unicode_rendering.py"
        "$<TARGET_FILE:unicode-rendering>" "${icu_data_file}")
    set_tests_properties(unicode-rendering PROPERTIES TIMEOUT 30)
    add_test(NAME catalog-login-rendering COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/catalog_login.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --render "$<TARGET_FILE:catalog-login-rendering>")
    set_tests_properties(catalog-login-rendering PROPERTIES TIMEOUT 45
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME catalog-login-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/catalog_login.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(catalog-login-window PROPERTIES TIMEOUT 180
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-help-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_help.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:login-help-contract>")
    set_tests_properties(login-help-contract PROPERTIES TIMEOUT 60 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-help-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_help.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-help-window PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-roster-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_roster.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base"
        --contract "$<TARGET_FILE:login-roster-contract>")
    add_test(NAME login-roster-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_roster.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-roster-contract login-roster-window PROPERTIES TIMEOUT 120 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME field-captions-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_pointer.py"
        "$<TARGET_FILE:field-captions-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(field-captions-contract PROPERTIES TIMEOUT 90 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-actions-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_actions.py"
        "$<TARGET_FILE:login-actions-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-actions-contract PROPERTIES TIMEOUT 120 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-exit-contract COMMAND "$<TARGET_FILE:login-exit-contract>")
    set_tests_properties(login-exit-contract PROPERTIES TIMEOUT 90)
    add_test(NAME login-exit-window COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_exit.py"
        "$<TARGET_FILE:hacker-elite>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-exit-window PROPERTIES TIMEOUT 180 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME tooltip-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_pointer.py"
        "$<TARGET_FILE:tooltip-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(tooltip-contract PROPERTIES TIMEOUT 90 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME configured-input-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_pointer.py"
        "$<TARGET_FILE:configured-input-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(configured-input-contract PROPERTIES TIMEOUT 90 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-input-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_pointer.py"
        "$<TARGET_FILE:login-input-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-input-contract PROPERTIES TIMEOUT 90 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME login-pointer-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/login_pointer.py"
        "$<TARGET_FILE:login-pointer-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(login-pointer-contract PROPERTIES TIMEOUT 90 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME message-box-contract COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/message_box.py"
        "$<TARGET_FILE:message-box-contract>" "${icu_data_file}" "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base")
    set_tests_properties(message-box-contract PROPERTIES TIMEOUT 45 ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME base-catalog-contract COMMAND base-catalog-contract "${icu_data_file}"
        "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/login-strings.json")
    set_tests_properties(base-catalog-contract PROPERTIES TIMEOUT 30)
    add_test(NAME base-catalog-probe COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/base_catalog.py"
        "$<TARGET_FILE:hacker-elite-catalog-probe>" "${icu_data_file}"
        "${CMAKE_CURRENT_SOURCE_DIR}/packs/org.hackerelite.base" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/login-strings.json")
    set_tests_properties(base-catalog-probe PROPERTIES TIMEOUT 90)
endif()

if(BUILD_TESTING)
    get_property(contract_tests DIRECTORY PROPERTY TESTS)
    set_property(TEST ${contract_tests} APPEND PROPERTY ENVIRONMENT "SDL_AUDIO_DRIVER=dummy")
    include(cmake/TestLabels.cmake)
endif()
