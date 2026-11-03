# Login help and caption timing

M5c1 establishes the native help trigger and adds the shared
[CaptionReveal](../../src/ui/caption_reveal.h) mechanism. M5c2 now connects the base/custom rule through the real UI;
[scripted-help evidence](scripted-login-help.md) records that implementation.
The message-box path remains M5c3. The preview still draws fully revealed text.

## Verified reference

Read-only Ghidra checks on 2026-11-03 used project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`.
The imported Program Information SHA-256 and executable bytes both matched
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis was complete with 6,710 functions. Bundles reported saved revision
`1792877132011:770c9b27:3`, with no unsaved changes. PID 9614 served the expected
Uplink project and exact program. Manager doctor still reports a basename/path
mismatch; MCP identity was checked independently. No repair or Ghidra mutation.
These findings cover the Linux retail executable, not other executable variants.

The [dated source record](../source-revisions/2026-11-03-caption.json) compares
inspected ScummVM revision `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` with the
original inventory. Caption arithmetic/tests and login source are unchanged.
Animation-manager drift only adds `isAnimating`; it is excluded. Later save-error
message-box work is also excluded. Source remained clean and read-only. Adapted
implementation/tests retain their GPL notices; the upstream developer notice is
preserved in [ScummVM-COPYRIGHT.txt](../../LICENSES/ScummVM-COPYRIGHT.txt).

| Native anchor | Verified contract |
| --- | --- |
| `LoginInterface::Create` `0x080eb6f0` | Visibility guards duplicate setup. Registers empty `texthelp` with null input callbacks, then requests the help caption with no completion callback. This precedes roster creation and editable-field registration. |
| Help call `0x080ebe01..0x080ebe18` | Disassembly passes null completion, body `0x081a9704` and target `0x08199da6` to the default caption overload. ReadMemory verified all 122 body bytes plus NUL. |
| `EclRegisterCaptionChange` `0x08178780`, `0x08178710` | Default duration is `strlen(target) * 50`; explicit overload rejects a missing button and delegates to animation registration. The English help requests 6,100 ms. |
| `EclRegisterAnimation` `0x08178450` | Copies target bytes, removes prior caption work for the same name, stores integer endpoints and a float rate, and ensures nonzero elapsed span. Does not assign the visible caption at registration. |
| `EclUpdateAllAnimations` `0x08178a20` | While enabled and before the endpoint, updates prefixes. Completion assigns a nonempty full target before calling completion, then removes the slot. Empty targets have zero rate, preserve current text and still finish. |
| Caption arithmetic `0x08178cd0..0x08178cf6` | Stores current clock as float, subtracts integer start, multiplies stored float rate, then sets x87 truncation before integer conversion. The first byte of `abcd` over 200 ms appears at 51 ms, not 50. |
| `EclGetAccurateTime` `0x08177bb0` | Fractional gettimeofday milliseconds with a process-relative origin. Registration samples start/end separately. |
| `LoginInterface::Remove` `0x080eb1d0`, `EclRemoveButton` `0x081790e0` | Login teardown removes the message box and `texthelp`; button removal cancels matching animations without completing them. |
| `idle` `0x08050d10` | Caption/other animation updates precede audio and application updates. |

Registration disassembly at `0x0817850d..0x08178552` confirms truncation to
integer endpoints and the equal-endpoint guard. At `0x08178644..0x08178662`, the
byte-count/span division is stored as float. These instructions resolve the
decompiler's misleading `ROUND` notation; it does not mean round-to-nearest.

Message boxes are separate from initial help. `create_msgbox` `0x08052570` and
`create_yesnomsgbox` `0x08052280` reject a second visible box, register an invisible
full-screen input blocker, center a 200/300-by-140 panel, animate its body, and
install title/Close/Yes/No actions. `closeclick_msgbox` `0x08052270` calls
`remove_msgbox` `0x080521d0`, whose removals cancel body reveal. A supplied response
callback replaces default dismissal; it does not implicitly close first.
`draw_msgboxbackground` `0x08052080` draws nothing. `draw_msgboxbox` `0x08052a20`
uses themed corner colors and border. Retire `0x080eb300` demonstrates native
Close versus Yes/No callers; profile/retirement policy stays M7. These paths were
inspected to bound M5c3, not implemented or advertised by M5c1.

## Standalone boundary

CaptionReveal owns visible UTF-8 text and one replaceable request. It retains
ICU data and segments the complete target once with TextBuffer. It accepts an
explicit duration and caller-owned integer millisecond clock. It has no default
reading-speed policy, string IDs, catalog lookup, Lua, SDL or callbacks.

`start` stages validation before replacing pending work and leaves text unchanged
until `update`. A completed update publishes text, removes pending work and
returns true once. Consumers can then dispatch completion without an active
request being erased afterward. `cancel`, replacement and destruction never
publish completion. Empty requests preserve visible text. Disabled updates snap
to completion; zero duration becomes one millisecond.

The rate/current-clock rounding and truncation follow the recovered arithmetic.
Units are whole extended grapheme clusters, preserving the ASCII help timing
without splitting UTF-8, combining sequences, emoji, flags or CRLF. That unit
change is deliberate localization support, not native Unicode behavior. The
future base Lua provider owns the reading pace; a host operation computes a
duration from its requested pace and validated cluster count.

The integer uint32 clock, one timestamp per update, future-start guard and wrap
handling follow the existing ScummVM adaptation. Durations and observation gaps
must stay below 2^31 ms. This does not reproduce native fractional clock origins,
separate clock samples or all signed-overflow cases. Absolute float-clock rounding
remains significant at large uptimes; reducing to elapsed integer time first
would change it. There is no generic scheduler/slot traversal or callback registry.

The policy mapping remains `org.hackerelite.base:login.help`, public start entry,
`login.help.body` catalog and stateless schema. M5c2 must freeze its narrow host
operations, create it through ContentSet, bind the real caption owner and compare
default/custom results. No host API/feature or gameplay fingerprint changed here.
M5c3 must complete the message-box mechanism before M6 uses it.

## Checks

`ctest --preset dev -R '^caption-reveal-contract$|^text-buffer-contract$'` checks
timing, native catalog completion, atomic grapheme prefixes, empty/zero/disabled
requests, replacement/cancellation, completion-time replacement, rejected-input
preservation, pre-start updates, wrap and large-clock rounding. Existing static
login rendering/lifecycle checks ensure this UI target change preserves its
current presentation. PROGRESS records exact executed presets and limits.
These are recovered-contract checks, not interactive native or cross-platform parity.
