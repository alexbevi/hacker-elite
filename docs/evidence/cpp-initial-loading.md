# C++ initial-loading choreography (L1c8)

## Evidence and boundary

Read-only Ghidra checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact
program `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and
6,710 functions. Imported and disk SHA-256 agree:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The program is analyzed; function reads report saved revision
1792877132011:770c9b27:3 with no unsaved changes. Manager status/doctor respond;
doctor retains the known basename/qualified-path mismatch. Exact-path MCP
metadata/options and functions establish the responding binary. No mutation or
native executable run was made.

| Fresh native read | Observation |
| --- | --- |
| LoginInterface::NewGameClick 0x080ec110 / FirstTimeLoadingInterface::Create 0x080e90f0 | New User runs screen 3, schedules Script30 after 2000 ms; blank passive footer is width-370,height-30,370x20. |
| ScriptLibrary::Script30 0x0805cc30 | Connection caption/reveal and next wait are 1500 ms. |
| ScriptLibrary::Script31 0x080609d0 | Missing local computer creates local/key/link, then waits 800 ms. Missing target creates server/lock/link and registers 500-ms leftward movements before newmail and another 800-ms wait. The next branch dials 234.773.0.666 at 400,170. |
| PhoneDialler::DialNumber 0x0807d460 / UpdateSpecial 0x0807cfa0 / UpdateDisplay 0x0807cc60 | Index/last-update start at zero. One accepted digit 1..9 per eligible pass; punctuation/zero remain in the displayed prefix. Repeated digits sound again. An extra eligible pass runs Script92 before widget removal. |
| App::Update 0x0804dad0 | Calls UpdateSpecial before unregistering the completed dialler; Script92 effects precede widget removal. |
| ScriptLibrary::Script92 0x0805cc80 | Link geometry derives from current key/lock bounds; acknowledgement reveals over 800 ms, ringout plays and Script32 waits 900 ms. |
| ScriptLibrary::Script32 0x0805fce0 | Native creates a game before pickup and menu removal. That world mutation is outside this UI ownership change. |
| GciTimerFunc 0x08176570 / GciMainLoop 0x08176200 | Deadline is dispatch tick+delay; queued input precedes strict deadline comparison, then idle animation work. |
| SgPlaySound 0x08173680 | Filename cache, failed-load skip, gain 32/128 and zero loops. Ringout's bool argument does not make it loop. |

Fresh UpdateSpecial disassembly sets x87 rounding bits to 0xc at 0x0807cfbb,
uses FISTP at 0x0807cfc4 and CMP 0x6d/JLE at 0x0807cfcd/0x0807cfd0:
truncation toward zero and strictly more than 109 ms. The existing integer-clock,
wrap-safe mapping remains. Earlier [scene](loading-scene.md) and
[dialler](loading-dialler.md) records establish rendering/interpolation details.

[The source comparison](../source-revisions/2026-11-07-cpp-initial-loading.json)
records unchanged source inputs. The checkout remains read-only; no source
implementation is imported. Source FirstTimeLoadingInterface already requests
About after pickup, with session/world publication deferred until gateway
selection. Standalone keeps that established adaptation, checked preferences,
music and later storage/game owners. It does not move native Game::NewGame into
this UI controller or introduce a new game rule.

## Standalone ownership

LoadingSequence now owns both Initial and Gateway choreography in C++.
The Initial phases retain strict waits, dispatch-time caption/movement origins,
one timer transition per update, nine accepted digits, extra completion pass,
quarter-gain cues and pickup/public-server intent. Initial entry caches twelve
samples. Gateway keeps its distinct number, timings and silent acknowledgement.
A shared digit mechanism retains these explicit differences.

Scene, caption, dialler and cues stage before publication. Resource/catalog
failure discards staged effects, stops future work and keeps accepted controls,
feedback and Return. Candidate preparation failure keeps active Login fields
and input. Destruction/cancellation prevents later work and drains no cues.
Frontend owns audio execution and checked About publication. No world/profile
mutation or persisted Lua state is added by the sequence.

`onboarding.loading.connecting` and `onboarding.loading.acknowledging` remain
base-qualified catalog IDs. Reference English geometry/wrapping and measured
Unicode/grapheme reveal retain their existing paths. Translations cannot change
the number, timing, scene, cue selection or navigation.

The onboarding.initial-loading behavior/module and all five initial-loading
feature flags/hosts retire under base 0.73.0/runtime v73. There is no LoadingSequence
VM or provider lookup. Twenty-six behaviors/modules remain: four game rules/data,
twenty pending C++ controllers/services and two mixed cases. Old v72 session
identities reject unchanged; no conversion or wire/schema change. Catalog-only
contributions preserve the current gameplay identity.

## Verification boundary

Tests retain real scene/digit/caption/cue timing, equality, late frames, rollover,
startup-origin gating, resource variants, Return/cancellation and About handoff.
French/pseudo captions, retained catalog data, late caption/resource failure and
retired-feature/target rejection replace obsolete Lua UI customization checks.
Downstream fixtures drive the real Initial prelude, starting it earlier so later
screen/session clocks keep their epoch without a runtime shortcut. The previous
Gateway prelude remains independently checked. Checkpoint compatibility uses a
selected gateway-coordinate rule rather than a retired UI shortcut. Failed-restore
tests check state disposal on Loading entry before driving the real About handoff.

[historical slice log](../STATUS.md#historical-checks) records exact executed checks and their limits.
Synthetic SDL checks do not prove native interactive/full-retail, physical input,
audible or whole-language parity. Linux/Windows/hosted CI and recurring custom
gameplay/save/reload acceptance remain separate gates.
