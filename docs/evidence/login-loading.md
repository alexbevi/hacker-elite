# Profile loading

## Loading frame

Reference `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86 ELF,
`x86:LE:32:default`, base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Read-only Ghidra revision `1792877132011:57ded7a6:3`.

| Native entry | Address | Observation |
| --- | --- | --- |
| `LoginInterface::ProceedClick` | `0x080eaf30` | Opens menu screen 2, stores the selected name and schedules script 91 for 1 ms later. |
| `MainMenu::RunScreen` | `0x080ec430` | Screen 2 constructs and creates `LoadingInterface`. |
| `LoadingInterface::Create` | `0x080ea520` | Resolves `loading/filenames.txt` through the selected theme, reads whitespace-delimited image names and skips `loading/kris.tif`. Uses `rand()` scaled by the list length and truncated to an integer index. Draws the chosen image as a full-screen background after resizing to 512×512. Adds the gateway connection caption. |
| `button_assignbitmap` | `0x08053020` | Resolves the chosen image through `Options::ThemeFilename` (`0x080fb4a0`) and decodes its TIFF. |
| `ScriptLibrary::Script91` | `0x0805ce10` | Calls `App::LoadGame()` (`0x0804e450`) with the previously stored name. |
| `App::LoadGame(char *)` | `0x0804de90` | Returns to Login if opening the save fails. Removes the main menu before decoding an open save. |
| `LoadingInterface::Remove` | `0x080ea4f0` | Removes the background and caption controls with the screen. |

The retail `loading.dat` lists five images. After the Linux exclusion, the four
eligible TIFFs are `bluedive.tif`, `eye2.tif`, `eye.tif` and `loading.tif`.
All four decode through the existing mounted-resource reader and TIFF decoder.

The [loading view](../../packs/hacker-elite/src/ui/screens/profile_loading.lua)
selects the default graphics list, excludes `loading/kris.tif` and samples
once per Proceed with [presentation randomness](../content/runtime.md#profile-loading-frame).
It scales the TIFF directly to the full canvas and places the authored
`hacker-elite:ui.load.progress` caption on a solid strip. Missing or invalid
art leaves the caption on the same solid background. No artwork is bundled.

[Frontend](../../src/app/frontend.cpp) presents the frame before reading the
profile. It stays visible during synchronous restore until the next normal
draw of the destination or Login. There is no minimum delay.

The [screen journey](../../tests/lua/scenarios/login.lua) samples the default
and replacement layouts with synthetic TIFFs and reads the caption area
after missing, corrupt or excluded artwork. The [restore check](../../tests/login_restore.py)
checks presentation before session storage preparation with disposable saves.
Native runtime timing and other executable variants remain unverified.

## Standalone and pack mapping

The native [Proceed and load path](login-restore.md#native-and-source-evidence)
reads Name independently of Code. The standalone reader checks a fresh
[onboarding record](onboarding-reader.md) in the selected profile directory.
The engine supplies only the origin and failure code to the
[feedback view](../content/runtime.md#profile-feedback). The messages describe
standalone storage and session errors in project-authored English.

[LoginLoading](../../src/ui/login_loading.cpp) owns the pending restore request
and its dialog. A new read or failure clears the previous request. Cancellation
also closes the owned dialog. An unrelated modal prevents publication and
survives teardown. The engine attaches a diagnostic reference after message
selection when one is available.

## Validation and limits

The [reader contract](../../tests/login_loading.cpp) uses synthetic records
for malformed input, completion mismatches, missing storage, corrected files
and translation errors. The [Login journey](../../tests/lua/scenarios/login.lua)
checks replacement messages, invalid results, preserved fields and references.
The [gateway contract](../../tests/gateway_connection.cpp) exercises the same
replacement during startup and checks that Retry survives a broken view.
See [restore acceptance](login-restore.md#validation-boundary) for destination
publication. These checks use disposable profiles and do not cover concurrent
file access, native save import or interactive timing.
