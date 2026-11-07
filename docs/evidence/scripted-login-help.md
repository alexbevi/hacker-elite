# Scripted login help

L1a retires this historical API. [C++ login help](cpp-login-help.md) records the
current controller, catalog-only translations and compatibility boundary.

M5c2 connects the recovered initial-help policy to the real SDL window through
[LoginHelp](../../src/ui/login_help.h), [ContentSet](../../src/content/content_set.h)
and the former `scripts/login_help.lua` module.
The existing fully revealed preview remains a separate presentation check.
Message boxes and their response path remain M5c3; controls/profile actions,
editing, audio and save compatibility retain their planned migration boundaries.

## Native mapping

Read-only Ghidra checks on 2026-11-03 reverified the M5c1 project/program identity,
imported SHA-256, executable bytes, gcc/x86 little-endian/base, completed analysis
and saved revision. The expected Linux retail program remains open in PID 9614;
manager doctor still reports its known qualified-path/basename mismatch.
[Native evidence](login-help.md) records the exact identity and instruction ranges.
Create `0x080eb6f0`, Remove `0x080eb1d0` and caption overload `0x08178780` were
rechecked. No Ghidra repair, annotation or database mutation was needed.
Source HEAD/status and the 149 C++/test hashes still match the M5c1 comparison;
no further source code was copied.

| Contract | Standalone owner |
| --- | --- |
| Screen setup triggers help once | Application creates one LoginHelp owner and invokes the resolved `login.help` start entry before its first frame. General screen/control registration guards follow in M6. |
| Initial text and 50-ms reading pace | Base Lua calls `host.reveal_caption` with the qualified `login.help.body` ID and pace 50, then explicitly returns nil. No C++ default help action or speed rule. |
| Empty caption until animation updates | LoginHelp prepares the full target/layout and commits an empty prefix before publication; CaptionReveal advances it using the caller's clock. |
| Float/truncation timing and full completion | M5c1 CaptionReveal; English still requests 6,100 ms. Frame checks compare completed English with the existing reference renderer. |
| Remove target cancels without callback | Window close cancels the behavior VM and pending caption; owner teardown removes both. No completion callback is registered by this flow. |
| Text identity and persistence | `org.hackerelite.base:login.help`, `start() -> nil`, `login.help.body`, stateless schema. M9 still owns persistence. |

The base pack is now `0.2.0`, with `behaviors-v1`, `login-help-v1`, script API 1
and Lua language 5.5. Its portable [provenance record](../../packs/org.hackerelite.base/provenance/login-help.json)
ships beside the script/catalogs. Exact-version dependencies must use 0.2.0.
The runtime-contract tag advances to `org.hackerelite.lua-5.5.1.v2` for the first
UI host surface. Lua/patch bytes are unchanged. This intentionally changes gameplay
fingerprints; it does not implement a persisted-state upgrade.

## Host and ownership

`login-help-v1` requires behaviors-v1. The selected provider must declare exactly
one public operation, `start` with no arguments and a nil result. Lua function
names may differ through the existing declaration mapping. The host supplies
only `reveal_caption(qualified_string_id, milliseconds_per_grapheme) -> nil`.
Initialization cannot call it; start may make zero or one request. No request
leaves help empty. Extra requests fail rather than causing hidden intermediate
UI changes. There is no arbitrary target/control name, time/RNG, filesystem,
module import, coroutine or mission API.

ContentSet resolves text in the actual provider's namespace or a direct declared
dependency, including intentional borrowing from base. An enabled but undeclared
namespace is inaccessible. Plain catalog entries only; dynamic formatting
arguments are outside this host version. Catalog fallback still uses that owner's
locale/default. The caption retains selected text/locale rather than looking up
base English after a custom-provider error.

Pace is an exact integer in 0..2147483647. Whole grapheme count times pace must
fit below 2^31 ms. Zero duration follows the existing one-ms clamp. Existing
catalog/path/UTF-8, shaping/glyph/ink and VM budgets still apply. Trusted layout
work is bounded by those inputs but is not preempted by Lua's instruction hook.

Construction stages the VM start, scoped text, complete layout and caption before
returning an owner. Failure after a request destroys that staged owner; assignment
leaves an existing owner unchanged. Runtime/type/limit errors never call the default
provider. Objects holding host callbacks cannot move. The application keeps the
selection at a stable const address and destroys help before fonts/content.

## Rendering and event loop

CatalogLogin accepts one behavior-selected help message and prepares its full
layout. Prefix updates require a target grapheme boundary. English uses the
reference renderer's three help lines. Other layouts reshape/wrap the visible
prefix at the full target's selected font role and fixed baseline/line height;
static captions stay cached. Overflow rejects. This avoids exposing unrevealed
letters through a full-target ligature or shifting the block as lines appear.
Bidi text shaping remains distinct from full RTL panel mirroring/language coverage.

`--login` uses the existing explicit dataset/ICU/pack/locale/font options. It
activates Lua after SDL renderer creation, services events, then updates captions
before the next draw. SDL_WaitEventTimeout uses a 16-ms wake request only while
reveal is pending; the loop returns to blocking waits when idle. This is render
scheduling, not a guaranteed frame interval or a new script speed rule. The pinned
SDL3 header documents that system scheduling may extend its wait. Actual timestamps
come from SDL_GetTicks, reduced to the M5c1 uint32 clock model.

In live mode `--smoke-test` waits until the startup caption completes, presents
that frame and queues the normal window-close event. Other smoke modes keep their
existing first-frame close. The no-argument shell remains asset-free.

## Checks and limits

The C++ window contract checks blank/first/full frame output, completed English
pixel equality, custom Lua/own strings, Unicode prefixes, stable baselines,
namespace denial, retained source, staged failure preserving a live frame and
owner cancellation. Python runs the actual application event loop through
base/custom/pseudo completion/close, invalid policies and errors after a request.
The configured CI runs these and installed checks; PROGRESS records actual hosts.

The original [example pack](../../examples/packs/org.example.help/manifest.json)
ships with English/French text and uses the same API as base. No retail assets
are distributed. These checks establish this help flow, not native executable
interaction, full login, mission authoring, universal language support or save
compatibility. Native-window presentation and retail-resource checks, when run,
are recorded separately from deterministic frame/clock assertions.
