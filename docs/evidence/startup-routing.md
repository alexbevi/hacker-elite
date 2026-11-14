# Selected first-time startup

L1b6 retires this historical startup API. [C++ startup routing](cpp-startup-routing.md)
records the current owner, settings-only retry and compatibility.


M8c2 connects the checked preference store to live startup and successful screen
transitions. Recovered policy is selected Lua; directory selection, checked I/O,
UI ownership and settings-only retry remain C++.

## Native and source evidence

Fresh read-only Ghidra queries identify /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000 and 6,710 functions.
Analysis is complete and idle. Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision 1792877132011:770c9b27:3 reports unsaved false. Manager status,
instances, metadata, Program Information and PID 9614 project handles establish
selection. Doctor retains its basename/program-path mismatch; other checks pass.
No native runtime execution or Ghidra mutation was performed.

| Anchor | Observed contract |
| --- | --- |
| Options::CreateDefaultOptions, 0x080fb980 | Bootstrap absent game_firsttime from ListExistingGames: true for an empty roster, false otherwise. Seed missing version 155 separately. |
| Run_MainMenu, 0x080fda70 | For current version and flag 1, run screen 3 and schedule Script30 after 2000 ms. Other paths enter login or handle older patches. No roster scan occurs here. |
| LoginInterface::NewGameClick, 0x080ec110 | Set true, enter screen 3 and start its timer; music is a separate dependency. |
| ScriptLibrary::Script42, 0x0805fd80 | Ensure the local HUD exists, clear first-time, then enter remote page 6. |

The [two-path source comparison](../source-revisions/2026-11-04-startup-routing.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. MenuController scopes
preferences to its explicit target. An absent flag uses the active roster;
listing failure prevents selection. Writes follow screen installation. New User
sets true; explicit return, successful resume, gateway completion, boot completion
and logoff clear false. These extra return/resume/connected boundaries are deliberate
source policy differences from the proven native Script42 boundary. The void
ConfigManager flush does not provide checked publication or recoverable I/O errors.
No configuration backend is copied.

## Standalone ownership

[Startup policy](../../src/app/startup_policy.h) uses selected
org.hackerelite.base:onboarding.startup through ContentSet::activate. Fresh transient
contexts receive no hosts. choose(saved,count) returns a boolean destination;
after(event) returns the flag to persist for one successful transition. C++ supplies
validated saved/roster observations and known event names. The default Lua preserves
native bootstrap/saved selection and the source's transition mapping. Custom rules
use the same APIs; errors never fall back. Exact signatures and events are in the
[content guide](../CONTENT_PACKS.md#implemented-m8c2-startup-routing).

Main selects SDL_GetPrefPath("HackerElite", "HackerElite") for configured live
launches with --profiles. SDL's [official contract](https://wiki.libsdl.org/SDL3/SDL_GetPrefPath)
returns an application/user-specific UTF-8 directory, creates it when needed and
requires SDL_free. --preferences DIRECTORY overrides it with an existing isolated
directory. --startup login skips selection and default-directory discovery; if an
explicit store exists, later navigation still updates it. Unconfigured developer
login, static previews and the asset-free shell do not discover/write preferences.
There is no retail options-file, version or patch conversion.

Frontend prepares login before selection. An unset flag triggers a fresh bootstrap
scan; a saved flag needs no bootstrap scan. Login preparation separately scans its
visible roster. Read, bootstrap or rule errors retain login and queue a Yes/No retry
behind existing dialogs. Yes rereads disk/roster and reruns the selected rule once;
No stays at login without changing the flag. Failed destination preparation does
not write preferences or replace the old screen.

Successful destinations publish first, then selected after computes the flag and
Preferences writes it. Session/boot/logoff commits are not rolled back if this
separate settings write fails. The active destination/world remain live; feedback
explains that restarting may use the older flag. An I/O failure retains the computed
value for explicit settings-only retry, without rerunning Lua or reconstructing the
world. Feedback layout/glyph errors are contained after publication and report one
fixed diagnostic while retaining the destination. A policy failure retains the
event for explicit reevaluation. No dismisses
feedback without retry. Later successful transitions supersede pending intent.
The storage remains single-writer; there is no cross-file atomic transaction,
cross-process lock or power-loss guarantee.

The two failure captions are authored English and en-xa in the base catalog.
No paths, raw JSON, entered fields or custom Lua errors are included in automatic
feedback. Platform quit/F12 still guards required session saving and does not
implicitly retry pending preference writes.

## Compatibility and validation

Base 0.31.0/runtime v31 add onboarding-startup-v1, two exports and no new hosts.
Earlier v30 gameplay records reject unchanged before resource generation/seed work.
Existing preference v1, checkpoint/session wire formats, API 1, Lua/numeric patches
and dependency pins remain fixed. Catalog-only changes remain gameplay-compatible.

The synthetic startup contract checks native default choice/mapping separately
from custom inversion and errors. It exercises fresh/restarted frontend owners,
explicit login, opaque roster preservation, corrupted settings/failed roster with
retry, failed destination preparation, preference failure/No/explicit retry,
transition supersession, onboarding through session/boot/logoff, and settings-only
retry of a restored world without changing its saved records. It also renders
en-xa feedback and rejects an unrenderable feedback translation without discarding
the published destination. Contract, feature,
state, wrong-result, cancellation, no-host and budget failures reject without a
fallback. Application subprocesses independently check written JSON and that an
explicit login override preserves its bytes/timestamps. All profiles/settings are
disposable; no retail assets or personal configuration are used.

Exact build, installed-content/backend and CI results are in
[historical slice log](../STATUS.md#historical-checks). Default OS directory lookup is compiled but not
executed against personal configuration during local checks. Injected SDL events,
synthetic art and authored text do not establish native executable, audible,
interactive OS or visual parity. Linux/Windows jobs are configured separately from
local macOS execution. Options, native patch paths, full simulation and required
provider-state transport remain unsupported.
