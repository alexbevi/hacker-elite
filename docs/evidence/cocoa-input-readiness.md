# Cocoa input readiness

## Observation and delivery, 2026-11-13

L4b5a1 establishes that the installed macOS window can now be attached and
observed. It also isolates a pointer-coordinate mismatch before game-control
dispatch. The parent L4b5a walkthrough remains incomplete. No production code,
SDL pin, UI behavior, Lua API or saved contract changes.
[Metadata](cocoa-input-readiness.json) records the event pairs and log hash.

The exact installed bundle is out/dev/hacker-elite.app, runtime code 0559bcc,
base 0.124.0/runtime v123/body 9. Its executable SHA-256 is
ccefa4f867745edbda7cb03be9a1ecb196dab7c7f2761c8826e6eab7e710edac.
Both runs use Intel macOS 26.7.1, Cocoa/Metal/dummy audio, the macos retail layout,
original map, en-xa/localized mode and the explicit Arial Unicode/Apple Symbols
fallbacks from [font preparation](installed-localization.md). Each starts from
/tmp with empty disposable active/retired/preferences directories. Personal
profiles are not opened.

Exact-path computer-use attachment succeeds and shows the Hacker Elite login
window at 2048x1600 screenshot pixels. SDL reports a 1024x768 client surface.
The accessibility tree exposes native window chrome, not canvas controls.
Coordinate input produces a New User highlight and Create tooltip. Repeated
clicks, explicit press durations and window Raise do not advance onboarding.
Click/typeText and click/key checks do not show entered Name text. F12 reaches
the game and exits zero with an empty application log. These observations
supersede the earlier attachment timeout without proving a walkthrough.

A second run adds SDL's existing SDL_EVENT_LOGGING=1 environment option, without
rebuilding or adding engine diagnostics. It uses only the empty login case.
SDL logs the following client-coordinate pairs for New User input:

| Requested method | Press | Release |
| --- | --- | --- |
| 120-ms click | 975,448 | 644.467,515.394 |
| 0-ms click | 975,448 | 277.570,31.8253 |
| Two-pixel drag | 975,448 | 388.288,312.773 |

A fresh L4b5a2 run first sends Escape to activate the window. SDL logs focus
gained and the key before the click, with no intervening focus loss; the titlebar
is active in the observed frame. The same requested screenshot point intends
client 975,448, but both queued pointer events instead report 640.8,154.091.
Onboarding still does not advance. Initial window inactivity alone therefore
does not explain the failed input. F12 exits zero, with empty active/retired
directories. The private event-log hash and observations are in the metadata.

These coordinate mismatches already exist in the queued SDL events. The
[recovered pointer contract](login-pointer.md) and
[ButtonManager](../../src/ui/button_manager.cpp) dispatch by release position,
independently of the preceding press. A New User press therefore does not prove
its release callback ran. Changing the engine to activate the pressed control
would violate that contract and would not validate the intended input path.

The pinned SDL 3.4.18 Cocoa source contains global button-state reconciliation
and a macOS-26 global-position workaround for motion. Those are investigation
leads, not proof of which layer caused this mismatch. The exact interaction
between computer-use delivery, AppKit and SDL remains unresolved. No physical
mouse failure, text-input/IME defect or HiDPI scaling defect is established.

F12 also exits the diagnostic process zero. Both active/retired directories
remain empty and no game remains running. Event logging is confined to that
process; it is disabled by default and no persistent setting changes. Private
launch records and the diagnostic log remain outside Git. The source checkout
and original retail inputs are unchanged.

Continue with a usable input path or physical input before claiming the Cocoa
default/custom walkthrough, movement, cleanup or restoration. Listening/intro,
IME, the original Tutorial-row report and Windows/MSVC/hosted results remain
separate work. A successful screenshot and keyboard shutdown do not close them.

## Local keyboard entry, 2026-11-13

A fresh installed-app run uses the same executable hash, assets, en-xa locale,
fallback fonts and Cocoa/Metal/dummy-audio setup above. Raw SDL event logging is
disabled. The standard computer-use API attaches by exact bundle path and sends
keyboard input without pointer actions or the separately prepared CGEvent helper.

Tab focuses Name. Entering Caf and pressing Option+E shows an underlined acute
preedit beside the entered text. The first Escape attempt does not establish
clean cancellation: the following sequence leaves an extra accent visible.
After Tab cycles back to Name and Escape clears the field, a fresh Caf,
Option+E, E sequence visibly produces Café. Tab moves focus to Code and retains
Café in Name. No account is submitted or created. This checks generated native
keyboard entry, dead-key commit and field retention; it does not prove physical
input, cancellation, CJK candidate selection or general IME support.

F12 shuts down the app with exit code zero. The application log is empty and
both disposable profile directories remain empty. Launch/exit records are in
/tmp/he-local-tutorial-ntco_d0y outside Git. The source checkout is still clean.
No product code, dependency, pack, catalog or persisted contract changes. The
[local-only policy](../../ARCHITECTURE.md#development-verification) applies;
other-platform execution is deferred and does not block plan retirement.

## Composition event delivery, 2026-11-13

A temporary Cocoa probe links the existing pinned SDL static library, starts
text input and records event kinds without text payloads. Standard computer-use
keys generate nonempty editing for Option+E. Escape then generates empty editing
and text input, with no Escape key-down. A separate Option+E/Backspace sequence
also clears editing and emits text input without the requested key-down. The
probe does not inspect whether either text payload is empty.

SDL's Cocoa_HandleKeyEvent passes active text input through interpretKeyEvents.
SDL3TranslatorResponder clears its pending raw key when marked text is cleared;
insertText then sends a text-input event. This is consistent with the observed
sequence. LoginInput::event can cancel on Escape only when a key-down reaches
it. The generated sequence therefore does not establish a defect in that branch,
or prove which physical-keyboard behavior AppKit would select. No input workaround
or SDL patch is justified by this check. Physical composition/cancellation remains
open.

The probe builds without warnings using AppleClang 21/C++20 and exits zero through
F12. Source, build and filtered log remain in /tmp/he-ime-events-_s7m7y4e;
[metadata](cocoa-input-readiness.json) retains their hashes. No product or source
checkout changes, retail inputs, account submissions or other-platform tests.
