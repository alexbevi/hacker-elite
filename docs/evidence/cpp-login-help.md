# C++ login help

L1a retires the `login.help` Lua behavior and `login-help-v1` host. The C++
[LoginHelp](../../src/ui/login_help.cpp) controller takes CatalogSet and fonts,
prepares the existing CatalogLogin/CaptionReveal owners and selects the fixed
qualified UI ID `org.hackerelite.base:login.help.body`. Other controllers and
game rules remain unchanged.

## Native and source evidence

Fresh read-only Ghidra calls verify project Uplink, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions
and 33 memory blocks. Program Information reports analyzed=true and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching
the disk binary. PID 9614 holds `/Users/alex/Uplink.rep` database files, proving
the `/Users/alex/Uplink.gpr` project. Manager doctor retains the known
basename/qualified-program mismatch; exact-path MCP reads work.

| Re-read anchor | Contract used here |
| --- | --- |
| LoginInterface::Create 0x080eb6f0 | Registers empty texthelp with null input/completion callbacks and requests the initial help caption directly. |
| EclRegisterCaptionChange 0x08178780 | Calls the explicit overload with strlen(target) * 50 milliseconds. The 122-byte English text takes 6100 ms. |
| LoginInterface::Remove 0x080eb1d0 | Removes texthelp on teardown. The existing caption evidence records removal/cancellation semantics. |

The responding decompilations retain saved revision 1792877132011:770c9b27:3,
unsaved=false. No annotation, repair or native execution is performed.
[Earlier caption evidence](login-help.md) retains float/truncation, strict first
prefix, integer-clock and Unicode adaptation details; this slice leaves that
mechanism unchanged. The [source check](../source-revisions/2026-11-06-cpp-login-help.json)
confirms unchanged reference login/caption inputs and no new source-code import.
All 153 captured source hashes and source HEAD/status remain unchanged.

## Ownership and compatibility

C++ owns the trigger, catalog lookup and fixed 50-ms-per-grapheme adapter to
native byte timing. Whole graphemes retain the localization extension. A plain
translation changes text through the existing explicit namespace/replacement
rules and does not alter gameplay identity. An empty help translation creates
no pending animation. This supplies the quiet fixtures without another script
controller. Failed text/layout preparation retains the previous owner; explicit
cancel stops reveal without completing it.

The help example becomes catalog-only version 2.0.0 with English/French entries.
It has no Lua source, behaviors or script API fields. The remaining custom UX
fixtures keep their own current APIs, with exact dependencies updated to base
0.59.0. No replacement UI scripting layer is introduced.

Base 0.59.0/runtime `org.hackerelite.lua-5.5.1.v59` version the removed capability
and behavior. There are 42 declared behaviors/modules. Old login-help-v1 packs
and replacements of the missing target reject explicitly. Prior v58 checkpoint/
session identities are incompatible and must remain untouched; no converter,
wire/schema change or world regeneration is introduced. UI catalog IDs remain.

## Checks and limits

[The frame contract](../../tests/login_help.cpp) preserves the first-prefix
boundary at 51 ms, the 6100-ms English completion and equality with the static
reference frame. It checks translated whole-grapheme frames at the fixed C++
cadence, stable baseline, failed preparation retaining the previous frame,
empty text, cancellation and unchanged gameplay identity for translation-only
contributions. [The window driver](../../tests/login_help.py) checks default,
translated, pseudo and example English/French startup/close, required assets and
rejection of the retired capability/target. Live checks use isolated state paths.

Local Debug validation covers all 139 checks across two runs: 135 pass in the
full invocation, while four deadlines expire during verified macOS clamshell/
maintenance sleep. Those four pass serially after wake with unchanged code and
limits. Cocoa/Metal help frames and the fresh installed dummy/software driver
also pass. These are actual x86_64 macOS results; configured Linux/Windows CI is
not execution evidence for this revision.

CI's installed-content driver selects the installed translation example and
checks that neither the base nor example installs the retired Lua module.
Use a fresh install prefix to verify the distribution; CMake does not prune
files left by older installations. [historical slice log](../STATUS.md#historical-checks) records actual
commands, terminal results, current gameplay digest and platform scope.

This is one C++ controller migration, not completion of the Lua ownership plan.
Other UX providers, the recurring custom-gameplay proof, native interactive
parity, localized full journeys, Windows/MSVC, hosted CI and physical/audible
acceptance retain their own gates.
