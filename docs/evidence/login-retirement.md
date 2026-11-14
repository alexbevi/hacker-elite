# Selected retirement flow

L1b4 retires this historical UI API and example. [C++ agent retirement](cpp-login-retirement.md)
records the current owner, catalog contributions and compatibility.

M7b2 binds Retire through one selected base/custom Lua instance. The
[storage dependency](profile-retirement.md) supplies checked opaque copies and
deletion gates; this slice supplies prompt/response policy, formatted catalogs
and roster refresh. Only disposable profiles were retired during verification.

## Native evidence

Read-only queries verified `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, gcc, base `0x08048000`, 6,710 analyzed functions and imported
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The functions retain saved revision `1792877132011:770c9b27:3`, with no unsaved
changes. Manager status/instances worked; doctor retains its basename/path mismatch.
Exact-path metadata/options/decompilation verified the correct analyzed program.
No Ghidra mutation was made.

| Anchor | Address | Reverified contract |
| --- | --- | --- |
| `LoginInterface::RetireAgentClick` | `0x080eb300` | Bounded Name copy, exact membership in a fresh listing, confirmation/rejection and native catalog wording. |
| `LoginInterface::RetireAgentMsgboxClick` | `0x080ec090` | Closes box first, rereads full current Name, skips empty Name, otherwise attempts retirement then rebuilds rows regardless of result. |
| `App::RetireGame` | `0x0804d2f0` | Optional companion then required profile copy; profile-copy success gates removal. M7b1 adds checked I/O and source-derived session protection. |
| `create_yesnomsgbox` / `remove_msgbox` | `0x08052280` / `0x080521d0` | Title and null No callback dismiss; supplied Yes callback replaces dismissal and must close first. Existing visible boxes reject a new request. |

The [source comparison](../source-revisions/2026-11-03-login-retirement.json)
reviews login, Profiles and message-box boundaries. Later source save-error
helpers and codecs remain excluded. Existing keyboard/edit/reveal contracts stay
active under the box; this is mouse blocking, not focus capture.

## Default rule and ownership

Base `0.6.0` adds `org.hackerelite.base:login.retire-agent`, feature
`login-retirement-v1`, exactly `activate(string) -> nil` and `confirm(string) -> nil`,
with null base state schema. Runtime contract advances to
`org.hackerelite.lua-5.5.1.v6`; Lua/numeric patches and script API 1 are unchanged.
Gameplay identity changes; no save format or persistence transport is added.

The former `scripts/login_retire_agent.lua` rule
owns the 255-byte prompt limit, nonempty/exact-membership choice, catalog IDs,
empty Yes skip and retire-before-refresh requests. Reference ASCII matches the
native bound. Unicode clamps to a complete grapheme within that byte budget,
instead of producing an invalid UTF-8 prefix. Yes receives the full current Name,
not the prompted value, and does not repeat membership. No/title do no file work.
Code is never passed. Name/Code values, focus and accepted animation are retained.

[LoginRetirement](../../src/ui/login_retirement.h) activates ContentSet before
publishing icon/label bindings. Its callbacks retain weak state/control identities.
The owner closes only its own dialog on cancel/destruction; stale owners cannot
close a newer box or follow a replacement Name control. The same VM survives
confirmation and later attempts, retaining transient custom state. All borrowed
content, controls, messages, roster and storage outlive it.

## Scoped host contract

All operations require an exported invocation; module-time queries/requests fail.

| Operation | Result and contract |
| --- | --- |
| `prefix(text: string, bytes: integer)` | String; nonnegative byte budget, clamped at a grapheme boundary. |
| `agent_exists(name: string)` | Boolean; fresh exact comparison against discovery names. Scan errors fail explicitly. |
| `retirement_available()` | Boolean; explicit active/storage selections exist in the adapter. This is configuration, not a filesystem health check. |
| `show_message(title_id: string, body_id: string)` | Nil; stage a plain Close box. |
| `show_prompt(title_id: string, body_id: string, agent: string)` | Nil; plain title and formatted body with named string argument `agent`. |
| `show_confirmation(title_id: string, body_id: string, agent: string)` | Nil; the same formatting in a Yes/No box; Yes closes before invoking `confirm` with live Name. |
| `retire_agent(name: string)` | Nil; stage one checked bundle retirement in the selected directories. |
| `refresh_roster()` | Nil; stage one fresh roster snapshot. If paired, it must follow retirement. |

Catalog IDs must belong to the provider or a direct dependency.
ContentSet::format applies the same scope as plain lookup and uses existing
typed ICU formatting. Name remains literal argument data, never a template/key.
Existing `login.retire.title`, `.confirm` and `.impossible` own native text.
Authored `ui.retirement.unavailable.title`/`.body` cover missing storage selections.

Each call returns one explicit nil and stages either one dialog or one retirement,
one refresh, or retirement followed by refresh. Duplicate/reversed/mixed requests
reject. Zero requests suppress. Queries execute during Lua; dialogs and file/
refresh effects publish only after successful return and cancellation checks.
Script/type/scope/budget failures discard staged work, disable that context and
show fixed action-error feedback without fallback. Earlier committed work is not
rolled back. Cancellation shows no error; committed synchronous I/O completes.

M7b1 integrity cannot be bypassed by a pack. A storage failure returns its stage/
code to the adapter without disabling Lua or adding a dialog. The default still
refreshes. Scan/text preparation failure during refresh uses the roster's existing
fixed feedback. Automatic logs contain provider identity and storage stage/code,
not Name or diagnostic detail; an explicit caller may take owned technical errors.

Custom providers may suppress, change the target Name, replace confirmation/text,
or request retirement directly from `activate`. The latter deliberately changes
default confirmation policy; paths and arbitrary filesystem access remain absent.
The installed English/French dry-run example, retired in L1b4,
replaces Yes with a message and performs no file work. Directory sharing retains
manifest/scripts/catalogs/license notices; edits apply after restart.

## Application and checks

Live login accepts one `--retired-profiles DIRECTORY` alongside `--profiles`, in
either order. The retired option alone, duplicates and static-preview use reject.
Neither directory is inferred or created. Without storage, a matching default
Name shows authored unavailable feedback; ordinary missing/mistyped names still
use native rejection. Supplied but unusable directories fail on the checked
operation. Smoke may select a roster row and exercise Exit; it never clicks Retire
or Yes, even when storage is configured.

[Contract checks](../../tests/login_retirement.cpp) exercise queued SDL releases,
native text/255-byte bounds, grapheme prefixes, fresh/case-sensitive membership,
live keyboard edits, No/title/empty Yes, opaque/session bytes, failed-attempt
refresh, retained caption animation, scoped formatting, cancellation and handover.
Custom checks cover suppression, redirection/direct requests, frozen scripts/VM
state, staging rollback, bad results, scope/budget failures and no fallback.
Pseudo and shipped French dry-run dialogs use explicit synthetic fallback fonts;
they establish layout/data flow, not readable typography or complete language
coverage. [App cases](../../tests/login_retirement.py) cover configuration and
read-only smoke. Executed presets, installed results and platform limits are in
[historical slice log](../STATUS.md#historical-checks). Native interactive parity, profile loading,
concurrent storage/crash recovery and other-platform execution remain unverified.
