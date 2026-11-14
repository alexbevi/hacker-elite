# C++ agent retirement

L1b4 moves login.retire-agent into [LoginRetirement](../../src/ui/login_retirement.cpp)
and retires login-retirement-v1, its Lua module and dry-run example. CatalogSet
supplies text directly. [Checked storage](profile-retirement.md) retains ownership
of opaque file copies, removal gates, session slots and path/integrity checks.

## Native and source evidence

Fresh read-only MCP queries verify project Uplink and exact `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, 6710 functions and 33 memory blocks.
Program Information reports analyzed=true and executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching
the disk binary. PID 9614 holds `/Users/alex/Uplink.rep` databases. Manager
status/instances identify the live instance; doctor retains its known basename/
qualified-program mismatch. Exact-path MCP reads succeed.

| Re-read anchor | Contract used here |
| --- | --- |
| LoginInterface::RetireAgentClick 0x080eb300 | Copies Name into a 256-byte buffer and terminates at byte 255. Nonempty exact membership in a fresh valid listing chooses confirmation; otherwise rejection. |
| LoginInterface::RetireAgentMsgboxClick 0x080ec090 | Removes the box first, rereads full current Name, skips empty Name, otherwise calls RetireGame then removes/rebuilds rows regardless of its result. No repeated membership check. |
| App::RetireGame 0x0804d2f0 | Attempts optional .tmp copy before required .usr copy. Required-copy failure stops removal; success removes companion/profile. |
| create_yesnomsgbox 0x08052280 | Rejects an already visible box. Title and null No callback dismiss; supplied Yes callback replaces default dismissal. |
| remove_msgbox 0x080521d0 | Removes visible box controls, including whichever response controls exist. |

Reads retain saved revision 1792877132011:770c9b27:3, unsaved=false. No annotation,
repair or native execution is performed. [The source comparison](../source-revisions/2026-11-06-cpp-login-retirement.json)
confirms unchanged login/Profiles/message-box inputs since the earlier recovery.
Source HEAD/status and all 153 captured hashes remain unchanged; no source code
is imported. [Earlier evidence](login-retirement.md) records the retired API and
checked-storage adapters. Native copy code is not a multi-file transaction.

## Ownership and compatibility

C++ owns the prompt, membership check, confirmation, current-Name reread and
storage/refresh order. The existing Unicode adapter clamps the prompt to a whole
grapheme within 255 bytes. Yes still uses full current Name rather than that
prefix or a frozen prompt. Keyboard editing and accepted field animation continue
under confirmation; Code and focus are unchanged. Empty Yes performs no storage
or refresh. No/title only dismiss. Nonempty Yes refreshes after storage failure
without adding a failure dialog. Missing explicit storage gets authored feedback;
directories are never inferred or created by this controller.

TextBuffer validates Name before publication or file work. Invalid text, scan or
presentation failure disables the owner and shows fixed action-failure text.
Storage failures retain their stage/code without disabling the controller.
Automatic logs use fixed wording and storage stage/error codes, never Name or
technical error detail. Weak callbacks and registered-control identity prevent
stale owners from following a replacement Name. Cancel/destruction closes only
the owner's current dialog, preserving another owner's box and bindings.

Base-qualified login.retire.title/confirm/impossible and ui.retirement/ui.action
feedback remain catalogs, including typed named agent arguments. Literal Name
is never used as a template or string ID. Catalog contributions change wording
without intercepting file operations or changing gameplay identity.

The prefix, agent_exists, retirement_available, show_message, show_prompt,
show_confirmation, retire_agent and refresh_roster VM hosts are removed with
their context. Packs cannot suppress/replace confirmation or redirect retirement.
The dry-run example and its install-only license rule are removed. Old feature
requirements and replacements of the missing target reject explicitly.

Base 0.63.0/runtime org.hackerelite.lua-5.5.1.v63 version this removal, leaving
36 behaviors/modules. v62 sessions reject unchanged as gameplay-mismatch; there
is no converter or saved schema/wire change.

## Checks and limits

[The C++ contract](../../tests/login_retirement.cpp) retains bounded/grapheme
prompts, fresh case-sensitive membership, No/title, editing under confirmation,
full live Name, empty Yes, failed-attempt refresh, opaque/session-byte copies,
ongoing field animation, missing configuration and owned-dialog/control lifetime.
It adds direct invalid-text/scan failure, disabled-owner, cancellation and
retired-API checks. Pseudo/French catalogs render; French Yes still retires the
full current Name through C++ instead of the former dry-run provider.
[Application checks](../../tests/login_retirement.py) retain directory-option and
opaque-profile smoke contracts, replacing provider initialization with explicit
retired feature/target rejection. All retired files are checked absent at install.

[historical slice log](../STATUS.md#historical-checks) records commands, terminal results, compatibility and
installed-input comparisons. Tests use disposable synthetic data. Cocoa/Metal
and dummy/software checks do not establish native interactive/full-retail parity.
Linux/GCC, Windows/MSVC and hosted CI remain unexecuted for this slice. Physical
input/audio, full localized journeys and recurring custom gameplay/save/reload
acceptance remain separate gates.
