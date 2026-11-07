# New User entry and initial loading

Historical implementation record: L1c8 [moves this flow into C++](cpp-initial-loading.md)
and retires the UI Lua API. Versioned contracts below describe the earlier slice.

M8a2 makes selected New User navigation enter the initial loading view and lets
the player return to fresh login state. It stops after the first status caption.
Diagrams/movement, dialling/acknowledgement and public-server pages remain later
slices; no preference, profile, world or session is created.

## Native evidence

Read-only Ghidra queries verified project `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 analyzed
functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded. Doctor retains its basename/path mismatch; exact-path
metadata/options/function queries verified identity/control flow. No mutation was made.

| Native anchor | Address | Adopted observation |
| --- | --- | --- |
| `LoginInterface::NewGameClick` | `0x080ec110` | Clears tooltip with one space, sets first-time option, runs screen 3, schedules script 30 after 2000 ms and conditionally requests music. Preferences/music remain deferred. |
| `FirstTimeLoadingInterface::Create` | `0x080e90f0` | Blank text button at width-370, height-30, size 370x20. All three mouse callbacks are null; no login art/logo is inherited. |
| `ScriptLibrary::Script30` | `0x0805cc30` | Reveals the connection caption over 1500 ms, then schedules script 31 after 1500 ms. Script31 continuation is not implemented here. |
| `GciTimerFunc` / `GciMainLoop` | `0x08176570` / `0x08176200` | Store tick+delay and dispatch strictly after the deadline, after queued input and before idle work. |
| `textbutton_draw` | `0x080554b0` | Clips, clears the control, calls text drawing, then adds hover/press border when applicable. |
| `text_draw(Button*, bool, bool)` | `0x08054f10` | Default text color, byte wrapping, x+10/y+10 baseline and 15-pixel line step under the control clip. |

The overloaded text_draw name was resolved by address, separating it from the
coordinate/string overload at `0x080555c0`. Native status wording is
`Establishing connection to UPLINK public access server...`.

The [source comparison](../source-revisions/2026-11-03-initial-loading.json)
reviews first-loading, login/menu/controller and button drawing. Its return-to-login
helper supplies the label/tooltip and navigation extension; those words are not
recovered native UI. Standalone code keeps candidate preparation before replacement
without importing the source hierarchy, global timers, preferences, audio or world.

## Ownership and content contract

[Frontend](../../src/app/frontend.h) owns either the existing LoginScreen or a
[LoadingSequence](../../src/ui/loading_sequence.h) plus its view. New User comes from the
same selected `login.new-user` rule as before. Module/start/view preparation must
succeed before old login is destroyed. Failure keeps login and its fields usable
with common feedback. Return prepares fresh login before dropping loading, sharing
ICU/content/assets/storage while recreating VMs, fields/help and roster rows.
The app delegates live input/draw/update to this controller; it still owns SDL
quit/window-close processing and presentation. Accepted Exit stops later dispatch.

Base `0.8.0` adds `org.hackerelite.base:onboarding.initial-loading`, feature
`initial-loading-v1` and exactly `start/advance() -> nil`, with null state schema.
Its former Lua rule owned
the 2000-ms wait, native caption ID and 1500-ms reveal. Runtime v8 records the new
host/invocation contract; Lua/numeric patches, API 1 and dependency pins stay fixed.
Current examples/fixtures depend on base `0.8.0`. Provenance installs in
[initial-loading.json](../../packs/org.hackerelite.base/provenance/initial-loading.json).

`wait` and `reveal_status` stage at most one of each per exported call. A successful
explicit nil return commits them; failed calls discard them and cancel that VM's
timer/caption work. Scoped catalog lookup, typed integer ranges, UTF-8/glyph/layout
validation and a 65536-byte rendering limit remain C++ integrity checks. Previously
accepted visible state is retained with common failure feedback; no default rule
runs after custom failure. The [pack guide](../CONTENT_PACKS.md#implemented-m8a2-initial-loading-flow)
specifies signatures, ranges and authoring examples.

There is one owned timer, no global callback registry. Strict elapsed comparison
does not fire at equality. Each update advances at most one timer; late frames
start a new reveal/wait at actual dispatch, without catch-up/backdating. Unsigned
elapsed guards handle uint32 wrap for durations/observation gaps below 2^31 ms.
The wait ceiling leaves room for strict dispatch within that range. Owner
cancellation and destruction cannot call into a replacement screen.

Return is a C++ engine navigation control, like shared dialog Close. It remains
available after a custom loading failure; this initial-loading API cannot remove
it or request arbitrary navigation. Its source-derived label/tooltip are normal
translatable base catalog IDs. This is an explicit API design choice, not a new
native rule. Return and scene entry write no profile or first-time preference.

## Rendering and continuation boundary

The view clears the themed background and draws no login logo, fields or images.
Reference English preserves 654,738,370x20 status geometry, native wrapping,
baseline and clipping. Unicode/custom text uses the 1004x20 footer at 10,738 with
measured shaping/fallback and whole-grapheme reveal. Unusable glyphs/layout reject.
Return uses native-style default-button drawing. The existing source-derived
gradient cache moved to [ButtonBackgrounds](../../src/ui/button_background.h),
shared with message boxes without changing sampling; its source notice remains.

The completed first caption stays visible until Return or window close. There is
no invented successful connection, generated world or public-server handoff.
First-time startup/persistence, audio, diagram/movement and dialling remain
explicit migration work. No native executable rendering/timing comparison is
claimed from this host implementation.

## Checks and limits

The contract uses the app's real frontend/controller and queued SDL releases.
It checks icon/label entry, blank/native geometry, exact timer equality, delayed
dispatch, intermediate/full reveal, Return, fresh fields/help/roster, cancellation
of discarded work, repeated entry and Exit dispatch termination. Synthetic
active/retired profiles verify unchanged bytes and no retirement side effects.
Direct clock cases include uint32 wrap and the maximum supported wait.

Custom checks cover suppression, successive invocations, frozen source/VM state,
French catalogs, combining graphemes, owner cancellation, metadata/module errors,
scope/type/result/duplicate/budget failures, missing navigation capability, layout
failure and rollback of a staged replacement. Return remains usable after failure.
Failed/suppressed New User requests preserve login. The app driver separately
checks that unused loading modules do not execute during ordinary login smoke.

Installed/native checks, captures, exact matrix results and remaining platform
limits are recorded in [PROGRESS.md](../../PROGRESS.md). These contracts do not
establish whole-language typography, native interactive parity, audible behavior,
preferences, world/session creation, save compatibility or full onboarding.
