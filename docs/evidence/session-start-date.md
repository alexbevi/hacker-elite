# Selected session starting date and owned RNG

M9a2 extracts the supported source engine's date warmup into selected Lua and
supplies a portable generator owned by the candidate. An explicit input state
produces a checked date and final RNG state. It does not create a complete session,
advance live time, save state or select boot.

## Native evidence

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact
metadata/options/functions verify `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default, gcc, base `0x08048000`, analyzed state and 6710 functions.
Imported and on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
the known basename/path mismatch; exact queries work. No program mutation or
native executable run was performed.

| Anchor | Address | Observed contract |
| --- | --- | --- |
| World::World | `0x08171c30` | Initializes active world date to midnight, 24 February 2010. NewGame's callee list identifies this constructor; the equivalent `0x081715f0` constructor was also read. |
| Game::NewGame | `0x0805b6f0` | Sets a 24 March 2010 midnight target. Each do/while iteration updates the world, advances one day, draws RandomNumber(12)-6 hours, then RandomNumber(60) minutes. Two subsequent RandomNumber(5) gates can generate missions before Date::Before checks the target. |
| Date::SetDate / Before | `0x08121490` / `0x08120f30` | SetDate stores second/minute/hour/day/month/year and normalizes through AdvanceSecond(0). Before compares those fields lexically with strict less-than, so equality ends warmup. |
| NumberGenerator::RandomNumber | `0x08143e80` | Calls libc rand, scales through floating point and clamps the result below the supplied positive upper bound. It is not the source engine's integer generator. |

The [five-path source record](../source-revisions/2026-11-03-session-start-date.json)
compares session implementation/tests and records Common RNG inputs separately.
The checkout remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
Common files were outside the original inventory and have no baseline hash.

Source GameSession::create generates its supported hosts/account first, then
advances from 24 February until at least 24 March with daily + hour + minute
increments. It omits world simulation, mission generation and their RNG draws.
M9a2 preserves that supported subset, with hours-before-minutes order explicit
in Lua as in native control flow. There is no claim of native RNG sequence,
distribution, exact timestamp or complete-world parity.

## Mechanism, policy and publication

[SessionRandom](../../src/game/session_random.h) adapts only Common's portable
32-bit transition: xor right 13, xor left 21, xor right 11; multiply by 0xDEADBF03
with uint32 wrap for the output, then modulo the inclusive range width. Stored
state is the scrambled value before multiplication. A zero constructor seed
normalizes to one, matching source construction. This is not a saved-state reader;
future persistence must reject invalid zero state before construction.

Signed int32 bounds use a 64-bit difference/width, including the full signed range.
Reversed bounds throw before drawing. A singleton interval still consumes a draw.
The modulo mapping retains source bias; no std::random distribution, libc global
state, Lua math.random, wall clock, OSystem or recorder participates. Cross-platform
sequence stability is a defined contract, with actual platform execution reported
separately. Changing game-visible RNG semantics requires a new runtime contract.

[chooseSessionStartDate](../../src/game/session_start_date.h) takes a generator by
value, resolves `org.hackerelite.base:session.start-date`, validates its capability/
export and creates it through ContentSet::activate. The transient context exposes
only checked random/date operations, only while choose is active. Top-level host
calls are rejected. Its scope guard clears activation before error unwinding or
VM destruction; the synchronous instance cannot outlive borrowed locals.

Successful choice returns GameDate, the copied generator's final state and provider
metadata. Zero and values beyond uint32 are invalid session dates, even though
calendar zero is valid. Bad dates/ranges, wrong types, script errors, cancellation
or limits publish no result and leave the caller's RNG unchanged. There is no
fallback to a base rule, live model, filesystem write or automatic retry. Future
session creation must pass the generator after its earlier world draws and publish
both returned values only with the fully validated candidate.

Base [session_start_date.lua](../../packs/org.hackerelite.base/scripts/session_start_date.lua)
owns dates, daily/hour/minute rules and termination. C++ has no duplicate warmup
constants or loop. No display strings are added; the existing calendar catalogs
remain presentation-only. Custom providers can change policy through exactly the
same host API and cannot bypass result validation.

## Pack and compatibility contract

`session-start-date-v1` requires behaviors-v1. The selected behavior exports exactly
`choose() -> integer` and has null base state_schema. Hosts are
`random(minimum: integer, maximum: integer) -> integer` and
`date(year, month, day, hour, minute, second: integer) -> integer`.
Date fields use the M9a1 full-year, one-based calendar contract. Both hosts reject
arguments outside int32, and calendar construction also checks representability.
The script has no reseed, raw state, wall-clock or live clock operation.

Base 0.19.0 and runtime `org.hackerelite.lua-5.5.1.v19` identify the new behavior,
portable draw semantics and hosts. API 1, Lua/numeric patches and HEONBD01 stay
fixed. Current examples/fixtures update exact base dependencies. The new behavior
and runtime change gameplay identity; existing v18 checkpoints are not automatically
compatible or relabeled. M9b owns any explicit migration. Catalog-only edits still
preserve gameplay identity, dates and draws.

## Checks and limits

`session-start-date-contract` checks independent RNG vectors, singleton/full signed
ranges, zero-seed normalization, failed-range preservation, deterministic choice,
pre-cancellation and failure after a draw without caller mutation. The probe driver
compares six seeds with an independent Python expectation, checks native date bounds,
custom policy, February 30, selected-provider errors, eager host restrictions,
types/ranges, resource limits, capability/export rejection and translation-only
invariance. CI runs the same driver against installed ICU/base and the installed
session probe. See [historical slice log](../STATUS.md#historical-checks) for final counts/platforms.

The input seed is explicit; production seed acquisition remains for complete session
creation. No retail assets or personal profiles are used. Hosts/accounts, welcome
mail/test mission, complete candidate validation, clock/speed, persistence and boot
remain subsequent work. Native runtime, raster/audio and whole-language parity are
not established by these checks.
