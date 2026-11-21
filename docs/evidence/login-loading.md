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

[LoginScreen](../../src/app/login_screen.cpp) uses the mounted default graphics
list. It samples once per Proceed using UI randomness independently of the
session RNG, applies the Linux exclusion to the list, and draws the image with
a caption strip using `org.hackerelite.base:ui.load.progress`. A missing list or
unreadable image leaves the caption on a solid background. No artwork is bundled.
[Frontend](../../src/app/frontend.cpp) presents the frame before reading the
profile, so it remains visible during synchronous restore. The next normal frame
shows the prepared destination or Login with its existing feedback. There is no
minimum wait. This changes presentation only and uses the existing save checks.

The [login restore check](../../tests/login_restore.cpp) samples the rendered
background from synthetic fixtures, checks the missing-art fallback and exercises
restore and failure with no personal saves. It checks presentation before session
loading. Native runtime timing and other executable variants remain unverified.

## Historical feedback and restore API

L1b5 retired the Lua feedback and restore API discussed below.

M7c2 replaces blanket Load-unavailable feedback with fresh read-only validation
and selected Lua status/stage messages. It does not restore state. M7c3 depends
on M8/M9 destinations and an explicit legacy/content-identity transition.

## Native and source boundary

Read-only Ghidra queries verified project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 analyzed
functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded. Doctor retains its basename/path mismatch; exact-path
metadata/options/function queries verified the correct program. No mutation was made.

| Native anchor | Address | Reverified behavior |
| --- | --- | --- |
| `LoginInterface::ProceedClick` | `0x080eaf30` | Reads Name without Code, asserts for names exceeding its 255-byte budget, switches to Loading, owns the pending name and schedules script 91 after 1 ms. |
| `ScriptLibrary::Script91` | `0x0805ce10` | Calls no-argument App::LoadGame. |
| `App::LoadGame()` | `0x0804e450` | Uses, frees and clears the owned pending name. |
| `App::LoadGame(char *)` | `0x0804de90` | Selects native save streams; failed open returns to login. Failed Game loading rebuilds Game; success restores world/dynamics/connections. |

Login validates temporary decoded state/completion and prepares the destination
before publishing a replacement. Loading failure retains the accepted screen
and explicit feedback.

The source-owned `UPLKONBD` schema is distinct from native world saves. The
[M7c1 reader](onboarding-reader.md) defines its supported bytes and transport.
The historical slice read synchronously after dispatch and left Login visible.
All new feedback text is authored project content, not recovered native wording.

## Standalone and pack mapping

`--profiles` constructs discovery and onboarding readers for one explicit
directory. Selected Proceed still publishes an owned Name independently of Code.
The app consumes it once through [LoginLoading](../../src/ui/login_loading.h).
C++ validates a fresh record/completion into temporary owned values; it never
updates fields, writes files or publishes session state. Corrected files can be
retried without restarting a healthy feedback VM.

Base `0.7.0` adds `org.hackerelite.base:login.load-feedback`, required feature
`login-load-feedback-v1` and `report(string, integer) -> nil`, with null state
schema. Its former `scripts/login_load_feedback.lua` rule
owns mapping from codec status/stage to authored `ui.load.*` messages. A ready
stage 1/2 means decoded setup/session state whose resume destination remains
unavailable. Failures distinguish configuration, name, I/O, unsupported format,
version and corruption/inconsistency. No password, Code, Name, path or gateway
location enters the feedback VM. Provenance installs with the base pack in
[login-loading evidence](login-loading.md).

The [pack guide](../script-boundary.md#accepted-ownership)
defines exact statuses and scoped `show_message`. The host stages at most one
plain message until explicit successful nil return. Errors discard it, disable
the selected context and use common engine feedback without calling the default
rule. A custom provider may suppress/change messages while validation still runs.
It receives no file or restoration API. The old blanket Load consumer/body is
removed; New User/Options temporary feedback remains separate.

The adapter tracks dialog identity, replacing or closing only its own box.
Other dialogs survive both reporting and teardown. Cancellation discards pending
effects/results. Technical VM detail is explicit-only; automatic app logs contain
provider identity. Storage outcomes remain independently inspectable typed results.
The shared error-code function keeps probe and Lua status names consistent.
Runtime tag advances to v7 for this invocation/host contract; dependencies,
toolchains, Lua/numeric patches and script API 1 are unchanged.

Legacy records have no gameplay identity. `ready` does not authorize restoring
default providers or replace compatibility checks. The accepted state is discarded
after feedback until destinations and an explicit legacy transition exist.

## Validation and limits

The C++ contract uses queued SDL Return plus the actual input/action/load adapters
to check owned Name and Code independence. Independent Python-generated records
exercise both valid stages, corrupt/opaque/future/malformed records, companion
failures, missing storage/files, retry and unchanged fields/data. Custom cases
check retained source/VM state, French catalogs, suppression, scope/type/result/
budget failures, module-time calls, unavailable file APIs and cancellation. A
missing-glyph case checks explicit failure with the synthetic test fonts; successful
French wording uses their supported glyphs. Pseudo and French dialogs are drawn
through SDL. These are contract/layout checks, not whole-language typography.

The app driver checks provider startup failures and unchanged disposable profile
files during smoke. Smoke still selects a row and exits without activating Proceed.
It does not establish an end-to-end app load click. Native installed contract
execution exercises that input/consumer path separately. Exact commands, results
and platform boundaries are in [historical slice log](../STATUS.md#historical-checks).

No native world-save import, loading timer/presentation parity, gameplay identity
validation, actual restoration, concurrent file access or interactive native
comparison is claimed. Retail checks read resources only, without personal saves.
