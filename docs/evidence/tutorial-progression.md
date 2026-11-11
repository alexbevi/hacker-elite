# Tutorial chapter-1 rule

T5a field-layout correction is pending: the native first-mail comparison reads
the sender at offset 0x90, not the subject. The current binding/provider below
still use subject.key. [The correction record](tutorial-chapter-one.md#sender-mapping-correction-required)
identifies the setters, required regression and versioned follow-up. Earlier
claims about a native subject comparison are superseded by that finding.

## Native basis, 2026-11-10

Read-only MCP inspection reverified project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, analyzed with
6710 functions. Program Information gives SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances identify the ready Uplink GUI on port 8089. Doctor
retains its basename/full-path mismatch; exact-path MCP reads work. No program,
annotation, type or source-checkout mutation occurred. This is not native execution.

Fresh RunTutorial1, HasCompletedCurrentSection, Tick, NextClick and RunMenu reads
agree with the [T1a ledger](tutorial-steps.json) and [transition index](tutorial-transitions.md).
CreateInterface and [T1b](tutorial-task-lifecycle.md) establish restart/lifetime.
The standalone baseline is edfe0a0. The source still reports Tutorial unavailable;
its desktop/launcher paths were
compared [read-only](../source-revisions/2026-11-10-tutorial-progression.json).
No ScummVM tutorial implementation was imported.

| Native function | Address | Rule/mechanism mapping |
| --- | --- | --- |
| Tutorial::RunTutorial1 | 0x080e14f0 | Lua owns all 29 entry branches, flag inheritance, redirects and semantic lesson/narrative selection. |
| Tutorial::HasCompletedCurrentSection | 0x080ddd40 | Lua compares pane/map observations or its Next latch. Native numeric screen IDs are absent from the public API. |
| Tutorial::Tick | 0x080e2000 | Outside menu mode, at most one successful transition per call. No elapsed-time loop or catch-up is added here. |
| Tutorial::NextClick | 0x080e2e80 | Only allowed Next sets a latch; it does not advance immediately. Caption completion is not a gate. |
| Tutorial::RunMenu | 0x080dfc50 | Clears Next eligibility/cursor, retains the latch and suspends progression. C++ will present the chapter picker in T3b. |
| Tutorial::CreateInterface | 0x080e2850 | Start/recreate begins 1.1. The standalone rule explicitly clears menu mode, avoiding the native recreation inconsistency described in T1b. |

The native pane predicates are Hardware=3, Memory=6, Status=7, Finance=9,
Mail=8, Mission=10 and closed pane=0. Map open requires visibility 2; close
requires 1, not merely anything except 2. Lua receives their semantic names.

Entry 1.22 checks the first mail's literal subject and either keeps disabled
Next with the read-mail narrative, or enables Next with the generic narrative.
Its completion is Mail OR latch. Entry 1.23 skips directly to 1.24 only if no
mail remains. Entry 1.25 requires the first mission's employer to be Uplink;
otherwise it enters 1.28 with that destination's flags/predicate. The default
Lua rule preserves these branches and list order. It does not require that an
arbitrary remaining mail actually be the original welcome message at 1.23.

## Standalone contract

[The pack guide](../CONTENT_PACKS.md#tutorial-progression-chapter-1) defines
`org.hackerelite.base:tutorial.progression`, tutorial-progression-v1, the exact
primitive advance export and lesson/suspend outcome hosts. [TutorialProgression](../../src/game/tutorial_progression.cpp)
owns staging, selected-provider/catalog authority, cancellation and borrowed
session revision. [Base Lua](../../packs/org.hackerelite.base/scripts/tutorial.lua)
owns policy. An opaque nonnegative int64 token carries transient rule state;
C++ never decodes the default cursor/eligibility/latch packing. Outcome revision
changes only when a semantic outcome is emitted. Failing invocations cannot
publish a token, lesson or suspension, and retire without fallback.

The native English comparisons become qualified SessionText references in Lua:
`session.mail.welcome.subject` and `session.owner.uplink` in the base namespace.
This explicit adapter makes game decisions independent of localization. No
localized caption is an identity, and C++ does not classify mail or missions
for the rule. Custom initializers can retain those references or replace the rule.

The 29 chapter-1 narrative catalog entries are exact ledger English bytes,
including original spelling and newlines, plus authored en-xa entries. Semantic
lesson IDs use the ledger's desktop IDs; narrative IDs append `.prompt`, with
the extra generic-mail variant. [Pack provenance](../../packs/org.hackerelite.base/provenance/tutorial-progression.json)
records this mapping. Original Introversion text is not re-licensed. The ledger's
reveal durations and widget hints remain evidence for C++ T3b, not Lua hosts.

The [custom example](../../examples/packs/org.example.tutorial/manifest.json)
deliberately uses a Finance objective and its own narrative. It receives the
same observations and hosts. Its completion is a distinct rule result, not
native behavior, a view replacement or the L3 recurring-gameplay proof.

Save preserves a live context. Session reset/republication retires it, even
when restored data has the same profile/content. The unchanged record format
contains no tutorial token. Fresh relaunch starts 1.1; no saved bookmark is
invented. Actual task registry ownership and automatic destruction on reload
remain T3a. This context is not yet reachable from the live Tutorial launcher.

## Verification and limits

The headless tutorial-progression-contract passes on macOS/AppleClang with
synthetic session/storage fixtures and no retail resources. It checks all
chapter-1 objectives through the semantic contract, one-transition Tick,
disabled/repeated Next, inherited flags, hidden versus compact map, absent or
changed mail/mission and deletion during the mail lesson, final suspension,
Skip/reselect/recreate, real selected custom objective/text, translated identity
and en-xa narration. It also checks rejected declarations/module calls, bounded
IDs, inaccessible/formatted text, staged failure/type/budget/duplicate outcomes,
latched cancellation, identity mismatch and invalid typed caller inputs.
World/RNG/profile bytes and storage remain unchanged by rule execution/failure.
Ordinary save preserves the context, restore retires it without rewriting
storage, and a new context starts 1.1. These are context contracts, not a test
of a live task registry that has yet to be implemented.

Base 0.96.0/runtime v96 add one game rule and its API; no saved fields, record
schema/wire format or six existing rule signatures change. Incompatible v95
sessions reject unchanged. Translation-only changes remain gameplay-compatible.
The first chapter is headless only. Scheduling, daemon input/reveal/movement,
hint cleanup, mission pane, chapters 2/3 and underlying hacking/copy/mission
mechanics remain later slices. No visual, audible, physical-input, native-save,
native-runtime, Linux/GCC, Windows/MSVC or hosted-CI parity is established here.
