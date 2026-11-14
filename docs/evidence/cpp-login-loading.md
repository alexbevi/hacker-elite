# C++ load feedback and restore intent

L1b5 moves login.load-feedback into [LoginLoading](../../src/ui/login_loading.cpp)
and retires login-load-feedback-v1, login-restore-v1 and their show_message/
request_restore hosts. C++ reads fresh records and chooses fixed catalog feedback
or one owned compatible checkpoint. Frontend retains destination preparation,
publication, stored-session protection and explicit retry.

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
| LoginInterface::ProceedClick 0x080eaf30 | Reads Name only, enforces 255-byte native budget, switches to Loading, owns the next load name and schedules script 91 after 1 ms. Requests enabled main music. |
| ScriptLibrary::Script91 0x0805ce10 | Calls no-argument App::LoadGame. |
| App::LoadGame() 0x0804e450 | Consumes, frees and clears the pending name once. |
| App::LoadGame(char *) 0x0804de90 | Opens native save streams; failed open returns to login, failed Game load rebuilds Game, ordinary success restores dynamics, disconnects/resets and routes by player flags. |

Reads retain revision 1792877132011:770c9b27:3, unsaved=false. No annotation,
repair or native execution is performed. [Source comparison](../source-revisions/2026-11-06-cpp-login-loading.json)
confirms unchanged login/Profiles/menu inputs since earlier recovery. Source
HEAD/status and all 153 captured hashes remain intact. No source code is imported.

Standalone HEONBD01/HESESS01 and source-owned UPLKONBD are not native world saves.
Synchronous loading and authored error feedback retain the source-engine adapter;
this slice does not implement native Loading/timer parity or world import.
[Earlier loading](login-loading.md) and [restoration](login-restore.md) record the
historical APIs, resource preparation and persisted-state boundaries.

## Ownership and compatibility

LoginLoading takes CatalogSet plus an owned OnboardingIdentity captured from the
active content selection. It owns no ContentSet, BehaviorInstance or VM context.
Typed read errors map to fixed ui.load IDs. Legacy identity, gameplay mismatch
and unsupported required provider state produce their existing authored feedback.
Only compatible selected/connected checkpoints produce a one-shot owned restore
candidate. Required provider state is never discarded or silently initialized.
Code is ignored and private values never appear in feedback.

Every attempt clears earlier pending intent and reads again. A later failed read
cannot expose a previous candidate. An unrelated modal prevents publication;
repeat attempts replace only this owner's box. Cancellation/destruction clears
pending/result/error state and closes only the owned dialog. Ordinary validation
and compatibility failures remain retryable. Catalog/glyph preparation failure
disables further reads and shows fixed action-error feedback without logging
private data. Frontend still prepares destinations and publishes state only after
checked success, with retained candidates for explicit retry.

Packs cannot suppress/defer/redirect load behavior or select decode-only mode.
Base-qualified feedback remains available to catalog contributions, preserving
gameplay identity. Old requirements for either capability and replacements of
the removed target reject explicitly. No distribution example existed for this
API. Base 0.64.0/runtime org.hackerelite.lua-5.5.1.v64 leave 35 behaviors/modules;
v63 identities reject unchanged, without a converter or saved schema/wire change.

## Checks and limits

[Loading checks](../../tests/login_loading.cpp) retain Code independence, owned
Name, fresh reads, codec/error mapping, completion consistency, unavailable paths,
modal identity and cancellation. French/pseudo feedback renders; catalog-only
identity stays equal. Glyph failure shows fixed feedback and stops later reads.
Retired-API fixtures replace Lua interception cases. The screen lifetime test
uses missing catalog text to retain failed-construction preservation coverage.

[Restoration checks](../../tests/login_restore.cpp) retain destination rollback/
retry, save-byte/mtime preservation, saved credentials/RNG, completed Desktop
entry and remaining Desktop-provider checks. A selected game clock fixture gives
distinct gameplay identity or a required schema to test rejection without the
retired UI provider. It is a compatibility fixture, not recurring-gameplay
acceptance. One-shot/cancel/modal checks now call C++ directly and verify that a
failed later read clears pending restoration.

[historical slice log](../STATUS.md#historical-checks) records terminal commands/results, installation and
older-session rejection. Synthetic Cocoa/Metal and dummy/software checks do not
prove native interactive/full-retail parity. Linux/GCC, Windows/MSVC and hosted
CI are configured but unexecuted for this slice. Physical input/audio, full
localized journeys and recurring custom gameplay/save/reload remain open.
