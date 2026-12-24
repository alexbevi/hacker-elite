import os
from pathlib import Path
import subprocess
import sys

executable = Path(os.environ["INSTALL_PREFIX"]) / os.environ["APP_RELATIVE_PATH"]
subprocess.run([str(executable), "--smoke-test"], check=True, timeout=10)
probe_name = "hacker-elite-probe.exe" if os.name == "nt" else "hacker-elite-probe"
probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / probe_name
profile_name = "hacker-elite-profile-probe.exe" if os.name == "nt" else "hacker-elite-profile-probe"
profile_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / profile_name
profile_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "profile_directory.py"
subprocess.run([sys.executable, str(profile_checks), str(profile_probe)], check=True, timeout=40)
fixtures = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "archive_probe.py"
subprocess.run([sys.executable, str(fixtures), str(probe)], check=True, timeout=30)
datasets = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "resources_probe.py"
subprocess.run([sys.executable, str(datasets), str(probe)], check=True, timeout=30)
images = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "tiff_probe.py"
subprocess.run([sys.executable, str(images), str(probe)], check=True, timeout=30)
font_name = "hacker-elite-font-probe.exe" if os.name == "nt" else "hacker-elite-font-probe"
font_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / font_name
fonts = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "font_probe.py"
subprocess.run([sys.executable, str(fonts), str(font_probe)], check=True, timeout=30)
catalog_name = "hacker-elite-catalog-probe.exe" if os.name == "nt" else "hacker-elite-catalog-probe"
catalog_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / catalog_name
catalogs = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "catalog_probe.py"
subprocess.run([sys.executable, str(catalogs), str(catalog_probe)], check=True, timeout=30)
selection = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "catalog_selection.py"
subprocess.run([sys.executable, str(selection), str(catalog_probe)], check=True, timeout=30)
message_name = "hacker-elite-message-probe.exe" if os.name == "nt" else "hacker-elite-message-probe"
message_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / message_name
icu_data = Path(os.environ["INSTALL_PREFIX"]) / "share" / "hacker-elite" / "icu" / "icudt79l.dat"
messages = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "message_probe.py"
subprocess.run([sys.executable, str(messages), str(message_probe), str(icu_data)], check=True, timeout=120)
session_name = "hacker-elite-session-probe.exe" if os.name == "nt" else "hacker-elite-session-probe"
session_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / session_name
session_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_start_date.py"
session_base = Path(os.environ["INSTALL_PREFIX"]) / "share" / "hacker-elite" / "packs" / "hacker-elite"
subprocess.run([sys.executable, str(session_checks), str(session_probe), str(icu_data), str(session_base)], check=True, timeout=180)
date_name = "hacker-elite-date-probe.exe" if os.name == "nt" else "hacker-elite-date-probe"
date_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / date_name
date_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "game_date.py"
date_base = Path(os.environ["INSTALL_PREFIX"]) / "share" / "hacker-elite" / "packs" / "hacker-elite"
subprocess.run([sys.executable, str(date_checks), str(date_probe), str(icu_data), str(date_base)], check=True, timeout=120)
formatted = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "catalog_format.py"
subprocess.run([sys.executable, str(formatted), str(catalog_probe), str(icu_data)], check=True, timeout=180)
text_name = "hacker-elite-text-probe.exe" if os.name == "nt" else "hacker-elite-text-probe"
text_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / text_name
text_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "text_probe.py"
subprocess.run([sys.executable, str(text_checks), str(text_probe), str(icu_data)], check=True, timeout=90)
shape_name = "hacker-elite-shape-probe.exe" if os.name == "nt" else "hacker-elite-shape-probe"
shape_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / shape_name
shaping = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "shape_probe.py"
subprocess.run([sys.executable, str(shaping), str(shape_probe)], check=True, timeout=30)
paragraphs = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "paragraph_probe.py"
subprocess.run([sys.executable, str(paragraphs), str(shape_probe), str(icu_data)], check=True, timeout=30)
wrapping = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "wrap_probe.py"
subprocess.run([sys.executable, str(wrapping), str(shape_probe), str(icu_data)], check=True, timeout=45)
fallbacks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fallback_probe.py"
subprocess.run([sys.executable, str(fallbacks), str(shape_probe), str(icu_data)], check=True, timeout=45)
base_catalog = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "base_catalog.py"
base_pack = Path(os.environ["INSTALL_PREFIX"]) / "share" / "hacker-elite" / "packs" / "hacker-elite"
native_inventory = base_catalog.parent / "fixtures" / "login-strings.json"
subprocess.run([sys.executable, str(base_catalog), str(catalog_probe), str(icu_data), str(base_pack), str(native_inventory)], check=True, timeout=90)
login_window = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "catalog_login.py"
subprocess.run([sys.executable, str(login_window), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
script_name = "hacker-elite-script-probe.exe" if os.name == "nt" else "hacker-elite-script-probe"
script_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / script_name
script_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "script_probe.py"
subprocess.run([sys.executable, str(script_checks), str(script_probe)], check=True, timeout=60)
pack_name = "hacker-elite-pack-probe.exe" if os.name == "nt" else "hacker-elite-pack-probe"
pack_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / pack_name
creation_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_creation.py"
subprocess.run([sys.executable, str(creation_checks), str(session_probe), str(pack_probe), str(icu_data), str(session_base)], check=True, timeout=300)
record_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_record.py"
subprocess.run([sys.executable, str(record_checks), str(session_probe), str(pack_probe), str(icu_data), str(session_base)], check=True, timeout=1200)
storage_name = "hacker-elite-session-storage-probe.exe" if os.name == "nt" else "hacker-elite-session-storage-probe"
storage_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / storage_name
storage_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_storage.py"
subprocess.run([sys.executable, str(storage_checks), str(storage_probe), str(session_probe), str(pack_probe), str(icu_data), str(session_base)], check=True, timeout=1200)
opening_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_opening.py"
subprocess.run([sys.executable, str(opening_checks), str(storage_probe), str(session_probe), str(pack_probe), str(icu_data), str(session_base)], check=True, timeout=180)
pack_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gameplay_pack.py"
subprocess.run([sys.executable, str(pack_checks), str(pack_probe), str(icu_data)], check=True, timeout=180)
behaviors = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "behavior_selection.py"
subprocess.run([sys.executable, str(behaviors), str(pack_probe)], check=True, timeout=120)
help_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "login_help.py"
assert not (base_pack / "scripts" / "login_help.lua").exists()
subprocess.run([sys.executable, str(help_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
assert not (base_pack / "scripts" / "login_exit.lua").exists()
for script in ("login_proceed.lua", "login_new_user.lua", "login_options.lua"):
    assert not (base_pack / "scripts" / script).exists()
assert not (base_pack / "scripts" / "login_select_agent.lua").exists()
roster_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "login_roster.py"
subprocess.run([sys.executable, str(roster_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
assert not (base_pack / "scripts" / "login_retire_agent.lua").exists()
retirement_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "login_retirement.py"
subprocess.run([sys.executable, str(retirement_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
onboarding_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "onboarding_profile.py"
subprocess.run([sys.executable, str(onboarding_checks), str(profile_probe)], check=True, timeout=90)
assert not (base_pack / "scripts" / "login_load_feedback.lua").exists()
assert not (base_pack / "scripts" / "onboarding_startup.lua").exists()
loading_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "login_loading.py"
subprocess.run([sys.executable, str(loading_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
assert (base_pack / "src/ui/screens/initial_loading.lua").is_file()
intro_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "initial_loading.py"
subprocess.run([sys.executable, str(intro_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
assert (base_pack / "src/ui/screens/public_server_about.lua").is_file()
about_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "public_server_about.py"
subprocess.run([sys.executable, str(about_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
assert (base_pack / "src/ui/screens/public_server_menu.lua").is_file()
menu_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "public_server_menu.py"
subprocess.run([sys.executable, str(menu_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
assert (base_pack / "src/ui/screens/public_server_membership.lua").is_file()
member_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "public_server_membership.py"
subprocess.run([sys.executable, str(member_checks), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
contract_dir = Path(os.environ["GITHUB_WORKSPACE"]) / "build" / os.environ["BUILD_PRESET"]
if os.name == "nt":
    contract_dir /= os.environ.get("BUILD_CONFIG", "Debug")
launch_contract = contract_dir / ("default-launch-contract.exe" if os.name == "nt" else "default-launch-contract")
launch_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "default_launch.py"
subprocess.run([sys.executable, str(launch_checks), str(executable), str(launch_contract), str(base_pack)], check=True, timeout=120)
scrollbar_contract = contract_dir / ("scroll-bar-contract.exe" if os.name == "nt" else "scroll-bar-contract")
subprocess.run([str(scrollbar_contract)], check=True, timeout=60)
expanded_map_contract = contract_dir / ("expanded-map-contract.exe" if os.name == "nt" else "expanded-map-contract")
handoff_contract = contract_dir / ("map-handoff-contract.exe" if os.name == "nt" else "map-handoff-contract")
handoff_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "map_handoff.py"
subprocess.run([sys.executable, str(handoff_checks), str(handoff_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
desktop_scenario = contract_dir / ("desktop-scenario.exe" if os.name == "nt" else "desktop-scenario")
desktop_connection_contract = contract_dir / ("desktop-connection-contract.exe" if os.name == "nt" else "desktop-connection-contract")
desktop_connection_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "desktop_connection.py"
subprocess.run([sys.executable, str(desktop_connection_checks), str(desktop_connection_contract), str(icu_data), str(base_pack), str(desktop_scenario)], check=True, timeout=300)
quick_link_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "desktop_quick_link.py"
subprocess.run([sys.executable, str(quick_link_checks), str(desktop_connection_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
hardware_contract = contract_dir / ("hardware-contract.exe" if os.name == "nt" else "hardware-contract")
hardware_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "hardware.py"
subprocess.run([sys.executable, str(hardware_checks), str(hardware_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
layout_contract = contract_dir / ("gateway-layout-contract.exe" if os.name == "nt" else "gateway-layout-contract")
layout_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_layout.py"
subprocess.run([sys.executable, str(layout_checks), str(layout_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
memory_contract = contract_dir / ("memory-contract.exe" if os.name == "nt" else "memory-contract")
memory_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "memory.py"
subprocess.run([sys.executable, str(memory_checks), str(memory_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
status_contract = contract_dir / ("status-contract.exe" if os.name == "nt" else "status-contract")
status_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "status.py"
subprocess.run([sys.executable, str(status_checks), str(status_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
mail_contract = contract_dir / ("mail-reader-contract.exe" if os.name == "nt" else "mail-reader-contract")
mail_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "mail_reader.py"
subprocess.run([sys.executable, str(mail_checks), str(mail_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
notification_sound_contract = contract_dir / ("notification-sounds-contract.exe" if os.name == "nt" else "notification-sounds-contract")
notification_sound_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "notification_sounds.py"
subprocess.run([sys.executable, str(notification_sound_checks), str(notification_sound_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
files_contract = contract_dir / ("mail-files-contract.exe" if os.name == "nt" else "mail-files-contract")
files_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "mail_files.py"
subprocess.run([sys.executable, str(files_checks), str(files_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
address_contract = contract_dir / ("mail-address-book-contract.exe" if os.name == "nt" else "mail-address-book-contract")
address_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "mail_address_book.py"
subprocess.run([sys.executable, str(address_checks), str(address_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
composer_contract = contract_dir / ("mail-composer-contract.exe" if os.name == "nt" else "mail-composer-contract")
composer_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "mail_composer.py"
subprocess.run([sys.executable, str(composer_checks), str(composer_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
software_contract = contract_dir / ("software-launcher-contract.exe" if os.name == "nt" else "software-launcher-contract")
software_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "software_launcher.py"
subprocess.run([sys.executable, str(software_checks), str(software_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
finance_contract = contract_dir / ("finance-contract.exe" if os.name == "nt" else "finance-contract")
finance_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "finance.py"
subprocess.run([sys.executable, str(finance_checks), str(finance_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
account_contract = contract_dir / ("bank-account-contract.exe" if os.name == "nt" else "bank-account-contract")
account_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "bank_account.py"
subprocess.run([sys.executable, str(account_checks), str(account_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
bank_contract = contract_dir / ("bank-contract.exe" if os.name == "nt" else "bank-contract")
bank_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "bank.py"
subprocess.run([sys.executable, str(bank_checks), str(bank_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
desktop_dialler_contract = contract_dir / ("desktop-dialler-contract.exe" if os.name == "nt" else "desktop-dialler-contract")
desktop_dialler_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "desktop_dialler.py"
subprocess.run([sys.executable, str(desktop_dialler_checks), str(desktop_dialler_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=180)
disconnect_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "desktop_disconnect.py"
subprocess.run([sys.executable, str(disconnect_checks), str(handoff_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
expanded_map_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "expanded_map.py"
subprocess.run([sys.executable, str(expanded_map_checks), str(expanded_map_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=300)
route_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "route_edits.py"
subprocess.run([sys.executable, str(route_checks), str(expanded_map_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
music_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / ("hacker-elite-music-probe.exe" if os.name == "nt" else "hacker-elite-music-probe")
music_contract = contract_dir / ("un05-contract.exe" if os.name == "nt" else "un05-contract")
music_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "un05.py"
subprocess.run([sys.executable, str(music_checks), str(music_probe), str(music_contract)], check=True, timeout=100)
sound_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / ("hacker-elite-sound-probe.exe" if os.name == "nt" else "hacker-elite-sound-probe")
effect_contract = contract_dir / ("effect-voices-contract.exe" if os.name == "nt" else "effect-voices-contract")
effect_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "effect_voices.py"
subprocess.run([sys.executable, str(effect_checks), str(sound_probe), str(effect_contract)], check=True, timeout=150)
audio_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / ("hacker-elite-audio-probe.exe" if os.name == "nt" else "hacker-elite-audio-probe")
audio_contract = contract_dir / ("audio-output-contract.exe" if os.name == "nt" else "audio-output-contract")
audio_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "audio_output.py"
subprocess.run([sys.executable, str(audio_checks), str(audio_probe), str(audio_contract)], check=True, timeout=150)
menu_music_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / ("hacker-elite-menu-music-probe.exe" if os.name == "nt" else "hacker-elite-menu-music-probe")
menu_music_contract = contract_dir / ("menu-music-contract.exe" if os.name == "nt" else "menu-music-contract")
menu_music_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "menu_music.py"
subprocess.run([sys.executable, str(menu_music_checks), str(menu_music_contract), str(menu_music_probe)], check=True, timeout=150)
audio_preferences_contract = contract_dir / ("audio-preferences-contract.exe" if os.name == "nt" else "audio-preferences-contract")
audio_preferences_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / ("hacker-elite-preferences-probe.exe" if os.name == "nt" else "hacker-elite-preferences-probe")
audio_preferences_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "audio_preferences.py"
subprocess.run([sys.executable, str(audio_preferences_checks), str(audio_preferences_contract), str(audio_preferences_probe), str(executable), str(icu_data), str(base_pack)], check=True, timeout=210)
gateway_sounds_contract = contract_dir / ("gateway-sounds-contract.exe" if os.name == "nt" else "gateway-sounds-contract")
gateway_sounds_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_sounds.py"
subprocess.run([sys.executable, str(gateway_sounds_checks), str(gateway_sounds_contract), str(executable), str(icu_data), str(base_pack)], check=True, timeout=180)
loading_sounds_contract = contract_dir / ("loading-sounds-contract.exe" if os.name == "nt" else "loading-sounds-contract")
loading_sounds_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "loading_sounds.py"
subprocess.run([sys.executable, str(loading_sounds_checks), str(loading_sounds_contract), str(executable), str(icu_data), str(base_pack)], check=True, timeout=150)
click_contract = contract_dir / ("click-sound-contract.exe" if os.name == "nt" else "click-sound-contract")
click_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "click_sound.py"
subprocess.run([sys.executable, str(click_checks), str(click_contract), str(executable), str(icu_data), str(base_pack)], check=True, timeout=150)
frontend_music_contract = contract_dir / ("frontend-music-contract.exe" if os.name == "nt" else "frontend-music-contract")
frontend_music_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "frontend_music.py"
subprocess.run([sys.executable, str(frontend_music_checks), str(frontend_music_contract), str(executable), str(icu_data), str(base_pack)], check=True, timeout=120)
registration_contract = contract_dir / ("registration-contract.exe" if os.name == "nt" else "registration-contract")
assert (base_pack / "src/ui/screens/agent_registration.lua").is_file()
registration_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "registration.py"
subprocess.run([sys.executable, str(registration_checks), str(registration_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=120)
explanation_contract = contract_dir / ("gateway-explanation-contract.exe" if os.name == "nt" else "gateway-explanation-contract")
assert (base_pack / "src/ui/screens/gateway_explanation.lua").is_file()
explanation_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_explanation.py"
subprocess.run([sys.executable, str(explanation_checks), str(explanation_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=180)
gateway_contract = contract_dir / ("gateway-selection-contract.exe" if os.name == "nt" else "gateway-selection-contract")
assert (base_pack / "src/ui/screens/gateway_selection.lua").is_file()
gateway_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_selection.py"
subprocess.run([sys.executable, str(gateway_checks), str(gateway_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=180)
connection_contract = contract_dir / ("gateway-connection-contract.exe" if os.name == "nt" else "gateway-connection-contract")
assert (base_pack / "src/ui/screens/gateway_connection.lua").is_file()
assert (base_pack / "src/ui/screens/gateway_boot.lua").is_file()
assert not (base_pack / "scripts" / "desktop_header.lua").exists()
assert not (base_pack / "scripts" / "desktop_toolbar.lua").exists()
assert not (base_pack / "scripts" / "desktop_notifications.lua").exists()
assert not (base_pack / "scripts" / "desktop_compact_map.lua").exists()
assert not (base_pack / "scripts" / "desktop_expanded_map.lua").exists()
assert not (base_pack / "scripts" / "desktop_dialler.lua").exists()
assert not (base_pack / "scripts" / "gateway_layout.lua").exists()
assert not (base_pack / "scripts" / "desktop_hardware.lua").exists()
assert not (base_pack / "scripts" / "desktop_memory.lua").exists()
assert not (base_pack / "scripts" / "desktop_status.lua").exists()
assert not (base_pack / "scripts" / "desktop_software.lua").exists()
assert not (base_pack / "scripts" / "desktop_mail.lua").exists()
assert not (base_pack / "scripts" / "desktop_compose.lua").exists()
assert not (base_pack / "scripts" / "desktop_finance.lua").exists()
assert not (base_pack / "scripts" / "bank_menu.lua").exists()
assert not (base_pack / "scripts" / "desktop_navigation.lua").exists()
assert not (base_pack / "scripts" / "session_autosave.lua").exists()
assert not (base_pack / "scripts" / "menu_music.lua").exists()
assert not (base_pack / "scripts" / "click_sound.lua").exists()
assert not (base_pack / "scripts" / "bank_account.lua").exists()
assert (base_pack / "scripts" / "bank_loan_terms.lua").is_file()
assert (base_pack / "scripts" / "bank_loan_interest.lua").is_file()
assert not (base_pack / "scripts" / "desktop_links.lua").exists()
assert (base_pack / "scripts" / "world_link_policy.lua").is_file()
assert (base_pack / "scripts" / "tutorial.lua").is_file()
assert (base_pack / "scripts" / "task_cpu_policy.lua").is_file()
cpu_contract = contract_dir / ("task-cpu-policy-contract.exe" if os.name == "nt" else "task-cpu-policy-contract")
cpu_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "task_cpu_policy.py"
cpu_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.cpu-policy"
subprocess.run([sys.executable, str(cpu_checks), str(cpu_contract), str(icu_data), str(base_pack), "--rule-pack", str(cpu_example)], check=True, timeout=120)
code_contract = contract_dir / ("access-code-contract.exe" if os.name == "nt" else "access-code-contract")
subprocess.run([str(code_contract), str(icu_data), str(base_pack)], check=True, timeout=60)
security_owner_contract = contract_dir / ("session-security-contract.exe" if os.name == "nt" else "session-security-contract")
security_owner_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_security.py"
security_owner_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.security"
subprocess.run([sys.executable, str(security_owner_checks), str(security_owner_contract), str(icu_data), str(base_pack), "--rule-pack", str(security_owner_example)], check=True, timeout=180)
security_contract = contract_dir / ("world-security-contract.exe" if os.name == "nt" else "world-security-contract")
security_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "world_security.py"
security_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.security"
subprocess.run([sys.executable, str(security_checks), str(security_contract), str(icu_data), str(base_pack), "--rule-pack", str(security_example)], check=True, timeout=180)
breaker_contract = contract_dir / ("password-breaker-contract.exe" if os.name == "nt" else "password-breaker-contract")
breaker_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "password_breaker.py"
breaker_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.password-breaker"
subprocess.run([sys.executable, str(breaker_checks), str(breaker_contract), str(icu_data), str(base_pack), "--rule-pack", str(breaker_example)], check=True, timeout=180)
world_mail_contract = contract_dir / ("world-mail-contract.exe" if os.name == "nt" else "world-mail-contract")
world_mail_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "world_mail.py"
world_mail_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.mail"
subprocess.run([sys.executable, str(world_mail_checks), str(world_mail_contract), str(icu_data), str(base_pack), "--rule-pack", str(world_mail_example)], check=True, timeout=180)
session_mail_contract = contract_dir / ("session-mail-contract.exe" if os.name == "nt" else "session-mail-contract")
session_mail_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_mail.py"
subprocess.run([sys.executable, str(session_mail_checks), str(session_mail_contract), str(icu_data), str(base_pack), "--rule-pack", str(world_mail_example)], check=True, timeout=180)
computer_name_contract = contract_dir / ("computer-name-contract.exe" if os.name == "nt" else "computer-name-contract")
computer_name_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "computer_name.py"
subprocess.run([sys.executable, str(computer_name_checks), str(computer_name_contract), str(icu_data), str(base_pack)], check=True, timeout=120)
session_interest_contract = contract_dir / ("session-interest-contract.exe" if os.name == "nt" else "session-interest-contract")
session_interest_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_interest.py"
subprocess.run([sys.executable, str(session_interest_checks), str(session_interest_contract), str(icu_data), str(base_pack), "--rule-packs", str(Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs")], check=True, timeout=150)
recurring_interest_contract = contract_dir / ("recurring-interest-contract.exe" if os.name == "nt" else "recurring-interest-contract")
recurring_interest_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "recurring_interest.py"
subprocess.run([sys.executable, str(recurring_interest_checks), str(recurring_interest_contract), str(icu_data), str(base_pack), "--rule-pack", str(Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.loan-interest")], check=True, timeout=360)
desktop_world_contract = contract_dir / ("desktop-world-contract.exe" if os.name == "nt" else "desktop-world-contract")
desktop_world_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "desktop_world.py"
subprocess.run([sys.executable, str(desktop_world_checks), str(desktop_world_contract), str(icu_data), str(base_pack), "--rule-pack", str(world_mail_example)], check=True, timeout=210)
file_mission_contract = contract_dir / ("file-mission-contract.exe" if os.name == "nt" else "file-mission-contract")
file_mission_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "file_mission.py"
file_mission_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.file-mission"
subprocess.run([sys.executable, str(file_mission_checks), str(file_mission_contract), str(icu_data), str(base_pack), "--rule-pack", str(file_mission_example)], check=True, timeout=120)
copier_contract = contract_dir / ("file-copier-contract.exe" if os.name == "nt" else "file-copier-contract")
copier_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "file_copier.py"
copier_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.file-copier"
subprocess.run([sys.executable, str(copier_checks), str(copier_contract), str(icu_data), str(base_pack), "--rule-pack", str(copier_example)], check=True, timeout=180)
copier_task_contract = contract_dir / ("file-copier-task-contract.exe" if os.name == "nt" else "file-copier-task-contract")
copier_task_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "file_copier_task.py"
subprocess.run([sys.executable, str(copier_task_checks), str(copier_task_contract), str(icu_data), str(base_pack), "--rule-pack", str(copier_example)], check=True, timeout=210)
registry_contract = contract_dir / ("task-registry-contract.exe" if os.name == "nt" else "task-registry-contract")
registry_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "task_registry.py"
examples = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs"
subprocess.run([sys.executable, str(registry_checks), str(registry_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=120)
password_task_contract = contract_dir / ("password-task-contract.exe" if os.name == "nt" else "password-task-contract")
password_task_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "password_task.py"
subprocess.run([sys.executable, str(password_task_checks), str(password_task_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=180)
market_contract = contract_dir / ("software-market-contract.exe" if os.name == "nt" else "software-market-contract")
market_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "software_market.py"
subprocess.run([sys.executable, str(market_checks), str(market_contract), str(icu_data), str(base_pack), "--rule-pack", str(examples / "org.example.software-market")], check=True, timeout=180)
interest_contract = contract_dir / ("bank-loan-interest-contract.exe" if os.name == "nt" else "bank-loan-interest-contract")
interest_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "bank_loan_interest.py"
subprocess.run([sys.executable, str(interest_checks), str(interest_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=120)
gateway_contract = contract_dir / ("gateway-catalogue-contract.exe" if os.name == "nt" else "gateway-catalogue-contract")
gateway_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_catalogue.py"
subprocess.run([sys.executable, str(gateway_checks), str(gateway_contract), str(icu_data), str(base_pack), "--rule-pack", str(examples / "org.example.gateway-catalogue")], check=True, timeout=120)
gateway_page_contract = contract_dir / ("gateway-catalogue-page-contract.exe" if os.name == "nt" else "gateway-catalogue-page-contract")
gateway_page_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_catalogue_page.py"
subprocess.run([sys.executable, str(gateway_page_checks), str(gateway_page_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=300)
market_page_contract = contract_dir / ("software-market-page-contract.exe" if os.name == "nt" else "software-market-page-contract")
market_page_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "software_market_page.py"
subprocess.run([sys.executable, str(market_page_checks), str(market_page_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=180)
file_server_contract = contract_dir / ("file-server-page-contract.exe" if os.name == "nt" else "file-server-page-contract")
board_contract = contract_dir / ("mission-board-contract.exe" if os.name == "nt" else "mission-board-contract")
board_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "mission_board.py"
subprocess.run([sys.executable, str(board_checks), str(board_contract), str(icu_data), str(base_pack), "--rule-pack", str(examples / "org.example.mission-board")], check=True, timeout=120)
board_page_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "mission_board_page.py"
subprocess.run([sys.executable, str(board_page_checks), str(desktop_scenario), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=180)
help_page_contract = contract_dir / ("help-page-contract.exe" if os.name == "nt" else "help-page-contract")
help_page_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "help_page.py"
subprocess.run([sys.executable, str(help_page_checks), str(help_page_contract), str(icu_data), str(base_pack)], check=True, timeout=300)
file_server_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "file_server_page.py"
subprocess.run([sys.executable, str(file_server_checks), str(file_server_contract), str(icu_data), str(base_pack)], check=True, timeout=180)
authentication_contract = contract_dir / ("world-authentication-contract.exe" if os.name == "nt" else "world-authentication-contract")
authentication_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "world_authentication.py"
authentication_example = examples / "org.example.authentication"
subprocess.run([sys.executable, str(authentication_checks), str(authentication_contract), str(icu_data), str(base_pack), "--rule-pack", str(authentication_example)], check=True, timeout=150)
internal_contract = contract_dir / ("internal-services-contract.exe" if os.name == "nt" else "internal-services-contract")
internal_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "internal_services.py"
subprocess.run([sys.executable, str(internal_checks), str(internal_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=180)
subprocess.run([sys.executable, str(internal_checks), str(internal_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples), "--test-machine"], check=True, timeout=180)
replay_contract = contract_dir / ("tutorial-replay-contract.exe" if os.name == "nt" else "tutorial-replay-contract")
replay_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "tutorial_replay.py"
subprocess.run([sys.executable, str(replay_checks), str(replay_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=150)
hack_contract = contract_dir / ("tutorial-hack-contract.exe" if os.name == "nt" else "tutorial-hack-contract")
hack_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "tutorial_hack.py"
subprocess.run([sys.executable, str(hack_checks), str(hack_contract), str(icu_data), str(base_pack), "--rule-packs", str(examples)], check=True, timeout=650)
arithmetic_contract = contract_dir / ("extended-float-contract.exe" if os.name == "nt" else "extended-float-contract")
arithmetic_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "extended_float.py"
subprocess.run([sys.executable, str(arithmetic_checks), str(arithmetic_contract)], check=True, timeout=60)
assert (Path(os.environ["INSTALL_PREFIX"]) / "share" / "licenses" / "hacker-elite" / "SoftFloat-LICENSE.txt").is_file()
tutorial_contract = contract_dir / ("tutorial-progression-contract.exe" if os.name == "nt" else "tutorial-progression-contract")
tutorial_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "tutorial_progression.py"
tutorial_example = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "fixtures" / "rule-packs" / "org.example.tutorial"
subprocess.run([sys.executable, str(tutorial_checks), str(tutorial_contract), str(icu_data), str(base_pack), "--rule-pack", str(tutorial_example)], check=True, timeout=120)
connection_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_connection.py"
subprocess.run([sys.executable, str(connection_checks), str(connection_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=180)
startup_contract = contract_dir / ("session-startup-contract.exe" if os.name == "nt" else "session-startup-contract")
startup_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_startup.py"
subprocess.run([sys.executable, str(startup_checks), str(startup_contract), str(icu_data), str(base_pack)], check=True, timeout=930)
header_contract = contract_dir / ("hud-header-contract.exe" if os.name == "nt" else "hud-header-contract")
header_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "hud_header.py"
subprocess.run([sys.executable, str(header_checks), str(header_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=150)
startup_contract = contract_dir / ("startup-routing-contract.exe" if os.name == "nt" else "startup-routing-contract")
startup_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "startup_routing.py"
subprocess.run([sys.executable, str(startup_checks), str(startup_contract), str(icu_data), str(base_pack), str(executable)], check=True, timeout=330)
preferences_probe = Path(os.environ["INSTALL_PREFIX"]) / "bin" / ("hacker-elite-preferences-probe.exe" if os.name == "nt" else "hacker-elite-preferences-probe")
preferences_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "preferences.py"
subprocess.run([sys.executable, str(preferences_checks), str(preferences_probe)], check=True, timeout=40)
exit_contract = contract_dir / ("session-exit-contract.exe" if os.name == "nt" else "session-exit-contract")
exit_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_exit.py"
subprocess.run([sys.executable, str(exit_checks), str(exit_contract), str(icu_data), str(base_pack)], check=True, timeout=210)
autosave_contract = contract_dir / ("session-autosave-contract.exe" if os.name == "nt" else "session-autosave-contract")
autosave_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_autosave.py"
subprocess.run([sys.executable, str(autosave_checks), str(autosave_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=210)
desktop_contract = contract_dir / ("desktop-contract.exe" if os.name == "nt" else "desktop-contract")
desktop_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "desktop.py"
subprocess.run([sys.executable, str(desktop_checks), str(desktop_contract), str(icu_data), str(base_pack), "--runner", str(desktop_scenario), "--app", str(executable)], check=True, timeout=300)
links_contract = contract_dir / ("links-contract.exe" if os.name == "nt" else "links-contract")
links_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "links.py"
subprocess.run([sys.executable, str(links_checks), str(links_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=150)
subprocess.run([sys.executable, str(links_checks), str(links_contract), str(icu_data), str(base_pack), "--filter-only"], check=True, timeout=150)
map_contract = contract_dir / ("compact-map-contract.exe" if os.name == "nt" else "compact-map-contract")
map_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "compact_map.py"
subprocess.run([sys.executable, str(map_checks), str(map_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=150)
cpu_contract = contract_dir / ("hud-cpu-contract.exe" if os.name == "nt" else "hud-cpu-contract")
cpu_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "hud_cpu.py"
subprocess.run([sys.executable, str(cpu_checks), str(cpu_contract), str(icu_data), str(base_pack)], check=True, timeout=90)
notification_contract = contract_dir / ("hud-notifications-contract.exe" if os.name == "nt" else "hud-notifications-contract")
notification_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "hud_notifications.py"
subprocess.run([sys.executable, str(notification_checks), str(notification_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=150)
toolbar_contract = contract_dir / ("hud-toolbar-contract.exe" if os.name == "nt" else "hud-toolbar-contract")
toolbar_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "hud_toolbar.py"
subprocess.run([sys.executable, str(toolbar_checks), str(toolbar_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=150)
clock_contract = contract_dir / ("session-clock-contract.exe" if os.name == "nt" else "session-clock-contract")
clock_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "session_clock.py"
subprocess.run([sys.executable, str(clock_checks), str(clock_contract), str(icu_data), str(base_pack)], check=True, timeout=120)
restore_contract = contract_dir / ("login-restore-contract.exe" if os.name == "nt" else "login-restore-contract")
restore_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "login_restore.py"
subprocess.run([sys.executable, str(restore_checks), str(restore_contract), str(icu_data), str(base_pack)], check=True, timeout=210)
boot_contract = contract_dir / ("gateway-boot-contract.exe" if os.name == "nt" else "gateway-boot-contract")
boot_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_boot.py"
subprocess.run([sys.executable, str(boot_checks), str(boot_contract), str(icu_data), str(base_pack), "--app", str(executable)], check=True, timeout=150)
gateway_checks = Path(os.environ["GITHUB_WORKSPACE"]) / "tests" / "gateway_selection.py"
subprocess.run([sys.executable, str(gateway_checks), str(gateway_contract), str(icu_data), str(base_pack)], check=True, timeout=150)
