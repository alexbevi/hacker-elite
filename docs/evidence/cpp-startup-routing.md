# C++ startup routing

L1b6 moves onboarding.startup into [startup_policy](../../src/app/startup_policy.cpp)
and retires onboarding-startup-v1. Startup choice and transition flags use C++
without ContentSet, a VM or host grants. [Frontend](../../src/app/frontend.cpp)
retains checked preferences, destination publication and explicit settings retry.

## Native and source evidence

Fresh read-only MCP queries verify project Uplink, exact `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, 6710 functions and 33 memory blocks.
Program Information reports analyzed=true and executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching
the disk binary. PID 9614 holds `/Users/alex/Uplink.rep` databases. Manager
status/instances identify the live instance; doctor retains the known basename/
qualified-program mismatch. Exact-path MCP reads succeed.

| Re-read anchor | Contract used here |
| --- | --- |
| Options::CreateDefaultOptions 0x080fb980 | Only an absent game_firsttime uses ListExistingGames: empty sets 1, nonempty sets 0. Missing version is seeded separately from 1.55. |
| Run_MainMenu 0x080fda70 | Current-version flag 1 runs screen 3 and schedules Script30 after 2000 ms. Otherwise enters login or handles older patches; no roster bootstrap here. |
| LoginInterface::NewGameClick 0x080ec110 | Sets first-time true, enters screen 3 and schedules its timer; enabled music remains a separate dependency. |
| ScriptLibrary::Script42 0x0805fd80 | Ensures the local HUD exists, clears first-time and enters remote page 6. |

Reads retain revision 1792877132011:770c9b27:3, unsaved=false. No annotation,
repair or native execution is performed. [Source comparison](../source-revisions/2026-11-06-cpp-startup-routing.json)
confirms unchanged controller inputs since earlier recovery. Source HEAD/status
and all 153 captured hashes remain intact; no source implementation is imported.

The source engine also clears first-time on explicit return, successful resume,
connection and logoff. Those existing adapters remain distinct from the proven
native Script42 boundary. No native options/version/patch conversion is added.
[Earlier evidence](startup-routing.md) records the retired API and source mapping.

## Ownership and compatibility

chooseFirstTime accepts either a saved flag or a fresh roster count. Both/neither
reject. Saved false is distinct from absence; observed count uses size_t without
the former Lua integer-range conversion. firstTimeAfter handles known enum
transitions: New User true, return/resume/connected/booted/logoff false. Invalid
enum values reject; there are no public string events or policy contexts.

Frontend still reads checked settings and applies audio preferences before
startup selection. An absent flag needs fresh listing; a saved flag needs no
bootstrap scan. Visible login roster preparation remains separate. Explicit
login override, isolated/default directory selection and storage-free developer
views retain their existing contracts.

Destinations prepare/publish before settings updates. A failed settings write
retains the computed bool and published screen/world for explicit settings-only
retry. The pending event slot and policy-error reevaluation are removed. A newer
transition supersedes pending settings. Read/roster failure retains login and
offers Yes to reread or No to stay without defaulting/writing. Failed destination
preparation leaves settings unchanged. Quit/session-save guards are unchanged.

Packs cannot invert startup or override transition flags. Catalog IDs remain
preferences.startup.failed/update.failed; English and pseudo startup feedback
now name settings/roster rather than a selected rule. Feedback exposes no paths,
entered data or raw errors. Catalog-only changes preserve gameplay identity.
No distribution example existed. Base 0.65.0/runtime org.hackerelite.lua-5.5.1.v65
leave 34 behaviors/modules; v64 identities reject unchanged without conversion.
Preferences v1 and checkpoint/session wire formats remain fixed.

## Checks and limits

[The startup contract](../../tests/startup_routing.cpp) retains native saved/
roster choices and source transition mapping. It checks malformed observation
pairs/enum, removed feature/target, saved-flag precedence, restart/explicit login,
opaque profiles, settings/roster failure with retry, No dismissal, destination
failure, write failure/No/Yes/supersession and contained feedback-glyph failure.
Onboarding through boot/logoff and fresh-process selected/completed restoration
preserve agent/session bytes and mtimes. Settings-only retry preserves the same
restored world and UI owner. Retired inversion/script-error fixtures are removed;
the separate loading-provider failure fixture remains for destination rollback.

[historical slice log](../STATUS.md#historical-checks) records commands/results, installed-input comparisons
and older-session rejection. Synthetic Cocoa/Metal and dummy/software checks do
not prove native interactive/full-retail parity. Linux/GCC, Windows/MSVC and hosted
CI are configured but unexecuted for this slice. Physical input/audio, full
localized journeys and recurring custom gameplay/save/reload remain open. The
preferences store still has no cross-file transaction or cross-process lock.
