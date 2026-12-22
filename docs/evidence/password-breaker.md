# Password Breaker

T8a1 recovers the native tool and adds the binary32 storage primitive its Lua
rule needs. T8a2 now implements that selected rule and a shared credential query.
T8a3 now adds live task/discovery publication. T8a4 supplies the C++ tool in
[the tutorial plan](../STATUS.md); tracing remains T8b.

## Reference

Read-only Ghidra inspection on 2026-11-11 identifies `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, 6,710
functions and analyzed true. Imported and disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision is `1792877132011:770c9b27:3`, unsaved false. Manager status and
instances identify ready PID 9614; its open files include Uplink.rep. Doctor
retains the known basename/exact-path mismatch; exact MCP program reads succeed.
No Ghidra mutation or retail process execution occurred.

Decompiler control flow, vtable bytes, full Tick/SetTarget and numeric disassembly
establish the contract below. The ELF symbol gives HACKDIFFICULTY_SECURITYMODIFIER
address `0x081a3f20` and size 44. Those 44 bytes and the five numeric constants
below match MCP reads byte-for-byte through ELF32 PT_LOAD mapping.

## Launch and target

| Native anchor | Contract |
| --- | --- |
| TaskManager::RunSoftware, 0x080dbd50 | Password_Breaker constructs a 0x40-byte instance, stores the selected installed version, registers it and selects its PID for targeting. No deduplication. The existing SoftwareClick path performs installed title/version admission. |
| PasswordBreaker constructor/Initialise, 0x080d7150/0x080d67a0 | Start with length, nominal difficulty and locked cursor zero. Initialise allocates the text Select target. |
| PasswordBreaker::PasswordClick, 0x080d6330 | Clicking the tool body selects its PID again. It does not enable pointer following. |
| UserIDScreenInterface::CodeButtonClick, 0x080b7020 | The image, name and code controls all route the selected task to the current UserID screen, field identity useridscreen_code and data index -1. |
| PasswordScreenInterface::PasswordClick, 0x080a9bb0 | The separate password-only screen routes its screen and clicked field identity. [Retained log-server, modem and terminal prompts](ordinary-missions.md#retained-welcome-controls) keep that target through a page-less hop. |
| TaskManager::SetProgramTarget, 0x080dbce0 | Dispatch the selected task's SetTarget through vtable +0x20, then clear current selection and retain its PID as the last target. No selected task means no task callback. |
| PasswordBreaker::SetTarget, 0x080d6810 | Capture the screen/control identity. Accept PasswordScreen object type 0x20 or UserIDScreen 0x25, then obtain the secret/difficulty as described below. |

Other object types return after replacing the base target/control metadata,
leaving prior cracking state intact. The typed standalone API must reject an
unsupported kind before publication rather than point an old secret at a new
unrelated control. This is another deliberate integrity adapter.

A password-only screen supplies its stored password and difficulty directly.
For UserID, SetTarget reads the current name field; an empty name is immediately
replaced with the protocol identity admin. It captures that name and looks up the
record by name, requiring Password and Security fields. A missing record or either
missing field removes the task, without success, a fallback account or a modal.

The UserID nominal difficulty is trunc(screen difficulty * security modifier),
using the table's binary32 value in extended arithmetic. It is not multiplied by
the installed program version. No PasswordBreaker work path reads that version.
The test-machine generator at `0x0815efb0` supplies difficulty 30 and the
admin/rosebud record with security 1, giving nominal difficulty 60. This follows
the account and screen data, not the tutorial's narration. A fresh read of
GenerateUplinkInternalServicesSystem at `0x0815f5e0` confirms its UserID
SetDifficulty(300). The selected account adapter uses that value for Internal
Services. The generic company-machine generator is a different path and does
not supply this named host's difficulty.

| Record security | Modifier | Binary32 bits |
| --- | --- | --- |
| 0 | 0 | 00000000 |
| 1 | 2 | 40000000 |
| 2 | 1.5 | 3fc00000 |
| 3 | 1.2 rounded to binary32 | 3f99999a |
| 4, 5 | 1 | 3f800000 |
| 6 | 0.9 rounded to binary32 | 3f666666 |
| 7 | 0.7 rounded to binary32 | 3f333333 |
| 8, 9, 10 | 0.5 | 3f000000 |

Targeting copies the secret, allocates a same-length x mask and zeroed flag array,
resizes the tool and initializes its current character threshold through
ApplyVariance(nominal, 15). A nominal -1 bypasses that initial variance call and
sets threshold -1. The work counter resets to zero. The locked cursor does not
reset: the constructor initializes it, but SetTarget leaves it unchanged on
retarget. Do not silently restart all progress or fabricate newly locked prefix
characters when retargeting. The tool's visible caption is not replaced in this
handler; Tick supplies its first working caption.

Finally, Security::IsRunning_Monitor at `0x0811e3a0` gates a call to
Connection::BeginTrace at `0x0811fe60`. This is a real security dependency,
separate from UserID Proceed's admin-login trace path. T8b must implement the
shared trace and test-machine exception; a tutorial timer cannot substitute.

## Work and completion

PasswordBreaker::Tick at `0x080d64e0` runs only when its own interface is visible,
the captured password length is positive and supplied work units are positive.
It uses the existing shared CPU allocation/cadence, not calendar time. For each
work unit, in order:

1. Look up the target field. If absent, remove the task immediately.
2. If the locked cursor already reaches the length, request a caption reveal of
   the full captured secret into that field, generate its protocol access code,
   give that code to the player, then remove the task and return.
3. Otherwise increment the character counter. If threshold is not -1 and the
   counter reaches it, copy exactly one secret byte at the current cursor, mark
   its flag, increment the cursor, request done.wav, draw another threshold with
   ApplyVariance(nominal, 15), then reset the counter.
4. In ascending byte order, replace every still-unlocked character with a random
   lowercase ASCII letter. Each replacement consumes one rand call.
5. Replace the tool caption and request redisplay, then continue to the next unit.

Completing the last character still draws another 12-number variance, even
though there are no remaining letters to randomize. Completion happens at the
start of the next work unit. That unit can occur in the same Tick if work remains.
Thresholds zero or below other than -1 lock a character on the first unit, because
increment precedes the comparison. The flag array is written but PasswordDraw
does not read it. There is no extra completion sound. SgPlaySound at 0x08173680
sets the chunk volume to 32 of 128 and plays once, establishing the quarter-gain
character cue; its third boolean does not request looping.

Computer::GenerateAccessCode at `0x08109bd0` produces `NAME:'name', CODE:'secret'`;
its password-only overload at `0x08109c70` produces `CODE:'secret'`. These are
protocol values, not localizable captions. Agent::GiveCode at `0x08101540` uses
the currently connected host, ignores an identical host/code entry and replaces
a same-host entry when ParseAccessCode resolves the same account name. Otherwise
it inserts another code. Native supports multiple accounts/codes per host.

Completion does not authenticate, change the entered name or open the next
screen. The player must click Proceed. EclRegisterCaptionChange at 0x08178780
uses the secret's byte length times 50 ms for the target-field reveal. Editing the
name after targeting does not change the captured record; completion writes only
the code field. The known-code list remains prefill data, never account authority.

Native field lookup is by string ID alone. A different page can reuse that ID;
the completion path also reads the current host rather than retaining its
original address. Standalone target handles must instead validate connection,
session, screen/control lifetime and authoritative credential snapshot. Reject
stale completion across a same-named replacement. This is a deliberate integrity
adapter, not evidence that native performs those checks.

## Numeric and RNG ledger

Use the existing [binary80 numeric profile](task-arithmetic.md): each arithmetic
operation has a 64-bit significand with nearest-even rounding. This models the
recovered instructions under control word 0x037f. The retail process's ambient
FPU mode has not been observed. FISTP paths explicitly select truncation toward
zero and restore the prior mode.

NumberGenerator::RandomNormalNumber at `0x08143d90` consumes 12 rand results.
Let E denote one binary80 arithmetic operation and F a nearest-even binary32
store. Start a binary32 sum s=0. For each draw r, compute
`v = E(E(r * 2^-31) + s)`, then store `s = F(v)`. For draws 1 through 11 the next
iteration reloads s. On draw 12, FST stores s without popping v; the remaining
formula uses the live v, not the stored sum:

```text
n = E(E(E(spread / 3) * E(v - 6)) + mean)
n = clamp(n, E(mean - spread), E(mean + spread))
```

mean and spread are binary32 parameters. RandomNormalNumber returns the selected
live x87 value; the decompiler's void return and float temporaries obscure this.
ApplyVariance at `0x08143e10` calls it with mean 0 and the requested percentage
converted to binary32, then returns
`trunc(E(base * E(E(n + 100) / 100)))` without storing n to float first.

The random-letter instructions at `0x080d6568..0x080d65a2` perform
`trunc(E(E(r * 2^-31) * 26))`. FILD loads the signed integer directly; there is no
initial float cast, despite the decompilation. For rand's 0..2147483647 domain,
indices are 0..25. Within that domain, the product r*26 needs at most 36 integer
bits and both extended operations are exact. Lua's signed-64 integer expression
`(r * 26) // 2147483648` is therefore equivalent; jitter does not need to allocate
extended-number handles. Keep its draw count/order unchanged. Numeric constant
bytes are:

| Address | Binary32 bits | Value |
| --- | --- | --- |
| 0x0818eae4 | 30000000 | 2^-31 |
| 0x0818eae8 | 42c80000 | 100 |
| 0x081bd890 | 40c00000 | 6 |
| 0x0819a0b4 | 40400000 | 3 |
| 0x081a3e88 | 41d00000 | 26 |

The standalone SessionRandom algorithm differs from libc rand, as already
recorded in its source. Preserve its saved session state and make that difference
explicit. Rules must consume one staged session draw per native draw, including
visual jitter and the final unused variance, in the recovered order. C++ must
not draw random characters during painting. Numeric comparison on a supplied
draw tape does not establish identical retail RNG sequences.

## C++ presentation and lifecycle

CreateInterface at `0x080d5f30` registers the body at 245,375,130x30, a passive
Password Breaker title at 245,360,116x15 and close bitmap at 362,361,13x13.
Names are passwordbreaker PID, passwordbreaker_fill PID and passwordbreaker_close
PID. Target length L changes body width to 26*L, title width to 26*L-14 and close
x to body.x+26*L-13. The body remains 30 pixels high. Native does not guard the
invalid zero-length title geometry; standalone bounds must be explicit.

PasswordDraw at `0x080d6390` draws Select target with font 6 at body.x+10,y+18.
Working bytes use font 2, starting at the same point and advancing 25 pixels each.
Fresh Init_Fonts/GciDrawText/GciFallbackDrawText reads at
`0x080fdd70/0x081742c0/0x08176630` confirm that unloaded font 2 falls back to
font 5. No new large cracker font is needed. The callback requests white at alpha
0.8; this is not a listening/raster comparison or proof of effective GL blending.
BackgroundDraw at `0x080d61e0` uses opposed (8,20,0)/(8,20,124) corners and
border (81,138,215). Base catalog IDs are password-breaker.ui.title,
.waiting, .body.tooltip and .close.tooltip, for Password Breaker, Select target, Password Breaker and
Close the password breaker respectively. password-breaker.ui.task.title keeps
the compact native Password_Breaker CPU caption separately translatable.
Canonical task/file identities stay
independent.

CloseClick at `0x080d62f0` removes the task. RemoveInterface/ShowInterface/
IsInterfaceVisible at `0x080d5da0/0x080d5c00/0x080d5b70` use scoped controls;
Show recreates missing controls and raises all three without reinitializing work.
The inherited UplinkTask::MoveTo at `0x080e52b0` is a no-op. This tool is not a
native draggable window. The body selects a target rather than dragging it.
Existing transient task save/load teardown still applies; discovery and RNG state
are durable world data, while active cracking state is dropped on restore.

## Standalone mapping and delivered prerequisite

T8a2 declares `org.hackerelite.base:tasks.password-breaker` and
scripts/password_breaker.lua under password-breaker-v1, base 0.105.0/runtime v105.
[The public API](../content/tasks.md#password-breaker-rule) defines the selected
rule, separate from these native function names. PasswordBreakerRule stages
progress and copied RNG; it does not own a live task or publish discovered codes.
The current arithmetic arena allows 16,384 scratch values per invocation;
large CPU budgets and long secrets can require more operations than a normal
Tutorial tick. Define bounded work transport/scratch lifetime and publication
before exposing the new rule, rather than silently losing units or random draws.

- Lua owns nominal difficulty/security modifiers, variance/distribution, work
  counters, retarget progress and completion/retirement decisions. The default
  preserves byte/order/RNG semantics above. Unicode credential bounds and safe
  visual revelation need an explicit authoring contract; partial UTF-8 captions
  cannot be emitted to the renderer.
- Extend the selected authentication authority to query target credentials and
  screen difficulty from its existing account adapter. Reuse the same account
  definitions as login, including custom replacements; do not duplicate rosebud
  or grant success from a known-code string. A future mutable record model must
  replace that adapter, not coexist with another authority.
- C++ owns stable target handles, registry admission/dispatch, scoped views,
  numeric primitives, validated discovery/RNG publication, field reveal and cues.
  A character-lock outcome produces the quarter-gain done.wav cue in C++; no Lua
  UI/audio host is needed. Completion preflights before durable code publication
  and never publishes an authentication grant. Test custom/default independently.
- SessionCode currently permits one entry per host. Define its supported account
  scope or widen/version that contract before claiming native multi-account code
  insertion. Password-only screens, general account banks, trace/security,
  chapters 2/3 and L3 recurring-rule persistence remain unfinished.

T8a1 adds ExtendedFloat::toFloat using direct SoftFloat extF80_to_f32. It preserves
binary32 signed zero, gradual underflow and ties-to-even, rejects overflow and
leaves the source value intact. Conversion never goes through binary64 or changes
host FPU mode. Four additional unmodified sources from the same pinned 3e archive
bring the subset to 47 C files; licenses and toolchain floors stay unchanged.
No Lua binding, default rule, gameplay digest, runtime version or save schema
changes in this slice. The exact rational and x87 checks are in
[extended_float](../../tests/extended_float.cpp); [historical slice log](../STATUS.md#historical-checks) records executed
checks and remaining platform/runtime limits.

<a id="t8a2-implementation-and-checks"></a>

## Rule checks

MS2b1 extends this authority to canonical accounts and corrects name lookup's
semicolon sanitization. See [the current native mapping](ordinary-missions.md#canonical-target-authority).
The T8a2 results below describe the earlier initialized-host subset.

world-authentication-v2 adds a credential query to the selected account authority.
Default/custom authentication and credential exports share one account function.
The default test-machine account has difficulty 30 and Internal Services 300.
No query grants access. C++ validates phase, field bounds and a single outcome.
Unknown records deny; malformed/error outcomes retire the rule without fallback.

Lua computes nominal work, variance, byte locking/randomization, retarget cursor
retention and completion. ScriptExtendedMath adds ext_store_float only to this
context, preserving direct binary32 stores. A work call transports signed-32 units
in consecutive quanta up to 128 with fresh scratch/budgets, without interleaving
other tasks. IDs remain unique across invocations. Native signed counter wrap is
explicit. Final-character variance still draws before next-unit completion.
No Lua UI/audio host or additional account authority is introduced.

The working guess is raw bytes and may contain partial UTF-8. It never becomes
a caption in this slice. The later view must project whole graphemes; completion
uses the captured secret, including after retargeting with an old cursor. Native
libc RNG identity, ambient retail FPU mode, arbitrary account banks and actual
field/code publication are not established by these checks.

The independent Fraction reference in tests/password_breaker.py checks numeric
rounding/store boundaries and complete progress/RNG outcomes. It includes all
security modifiers, negative/zero/-1 work thresholds, counter wrap, byte-order
Unicode work, hidden/missing fields and last-byte completion. C++ compares
partitioned work, discarded candidates, custom replacement and error/cancellation
retirement. A late-quantum failure preserves caller progress/RNG. VM heap rollback
is not promised; providers keep authoritative progress in supplied values, and
failed or abandoned custom contexts cannot be retried as if they never ran.
The two-unit custom example deliberately changes cracking speed and consumes
no random values.

<a id="t8a3b-task-ownership-and-checked-discovery"></a>

## Task ownership and checked discovery

Fresh read-only Tick/SetTarget reads at the reference revision above confirm
visibility gating, missing-field retirement, retained retarget cursor, next-unit
completion, field reveal, GiveCode and removal. The work path does not call
UserID Proceed or authenticate. C++ PasswordTask now consumes the selected
cracking result through the shared registry; it creates no second game rule.

Actual installed title/version admission produces independent selected tasks.
A C++ UserID form owns a scoped token; the task borrows its original presentation
and captures the queried account. Session registry, access epoch, full route,
registration and original controls must still match after preparation. These
stronger lifetime checks deliberately reject native-style field-name reuse.
Missing account removes the task. Empty-name fallback prepares admin first.
Retarget creates a fresh selected context with the accepted locked cursor.
Hidden views do not evaluate cracking; stale visible targets retire without RNG.

Prepared C++ publication commands separate fallible presentation work from accepted
progress/RNG/code swaps. Complete prepares full-secret reveal and code insertion,
then task removal through selected CPU policy, before publishing values. This
also handles custom complete/retired target outcomes. Cleanup failure cancels the
old registry while preserving the original work failure; restored owners are not
touched. Other preflight failures retire the one task if CPU policy stays usable.
These are standalone integrity/extension choices, not new native Lua APIs.

The asset-free password-task contract purchases the installed tool through the
real market, compares dispatched default progress/RNG with the selected rule,
checks independent task instances, hiding/reattachment, retargeting, missing
accounts, connection/form/profile/session lifetimes, presentation failures,
custom account/work providers, immediate terminal targets and CPU cleanup errors.
Save/failed-save/failed-restore retain live work; successful restore drops it
while preserving durable codes/RNG. Reset/logoff and owner replacement during
preflight are checked. Independent rational native arithmetic remains covered by
the separate password-breaker contract; the integration test does not establish
native RNG identity or raster/audio parity.

No task window, actual UserID click routing, launcher capability, character-lock
sound or trace is exposed here. T8a4 supplies the C++ presentation/route; T8b
supplies security. Password-only screens and mutable account banks remain
unsupported. Base/runtime v106 and body-5 storage stay unchanged.

<a id="t8a4-c-tool-and-userid-route"></a>

## C++ tool and UserID route

Fresh CreateInterface/PasswordDraw/BackgroundDraw/CloseClick reads confirm the
geometry, font fallback, colors, text, cell advance and Close operation above.
The filename overload of button_assignbitmaps at 0x08053400 applies 0.85 alpha
to all three Close images; the Image-pointer overload is a separate path.
ShowInterface/RemoveInterface and UserID CodeButtonClick confirm ownership and
the shared useridscreen_code target. SetTargetProgram (0x080dba10) only updates
selection; it does not call ShowInterface. SvbShowTask (0x0817aea0) only calls
CreateInterface, which returns for an already-visible Password Breaker. Body or
visible-row clicks therefore do not raise this tool. Tutorial's own movement
continues to raise its view. Desktop uses the same order for drawing and hit
registration. Native retail execution has not been used to compare pixels.

PasswordBreakerWindow and RemoteComputerPage now implement those C++ routes.
Launch uses the actual installed title/version, creates the window and CPU row,
and preloads done.wav. Body selects without dragging. All three UserID controls
route a current task to the scoped original form. Target resizes while retaining
the previous caption; accepted work updates it. Close removes the task. Window
teardown hides controls; CPU-row recreation preserves progress. Character locks
publish one quarter-gain cue per native byte, including the last-byte batch before
completion removes the window.

Completion prepares a Code-only CaptionReveal of secret-byte-length times 50 ms.
LoginInput validates all reveal prefixes and warms glyphs before its prepared
publication starts the owned animation. Empty-name targeting separately prepares
admin. Name/focus and authentication are not changed by completion. Per-field pending
reveal ownership preserves an unrelated Name animation or IME composition; the
older prefill guard cannot cancel the newer Code request. A separate
Proceed click authenticates through the same selected account provider.

Standalone adapters: complete grapheme cells replace unsafe partial UTF-8 byte
captions. A pending grapheme uses an unlocked ASCII working byte or x; it reveals
the captured grapheme only when the complete bytes match. At most 29 cells fit
one row at the native origin; longer secrets continue in 30-pixel rows so Close
stays inside the 1024x768 logical viewport. Localized headings can widen a short
window. ASCII secrets up to 29 characters retain native work geometry. These are
presentation differences, not changed cracking work/RNG semantics.

Synthetic contracts cover real market purchase/launch, default/custom accounts
and rules, three target controls, retained waiting text, Code reveal timing,
63-byte and combining-character secrets, hidden recreation, replaced field IDs,
Close, visible body glyphs/bitmap pixels, prepared-input failure/lifetime and
mixed task stacking. The pixel check catches a title clip left active across
body/Close drawing. The missing-art route verifies failed-window cleanup and
retry. Shared trace/security remains T8b;
password-only screens, mutable account banks and native raster/audio parity stay
unsupported or unverified. No Lua UI host or VM/save identity change is added.

## Dictionary Hacker

Read-only Ghidra inspection of the Linux x86 executable identified above used
revision `1792877132011:0c9fe5fc:47`. `TaskManager::RunSoftware` at `0x080dbd50`
dispatches the installed version as `Dictionary_Hacker`.
`DictionaryHacker::CreateInterface` at `0x080bf3f0` registers the task window,
target selector and Close action.

`DictionaryHacker::SetTarget` at `0x080bf8a0` accepts the simulated UserID
and password-only forms. On UserID, an empty name becomes admin and an unknown
account retires the task. Accepted targeting requests a trace when the
connected simulated Monitor is running. It retains the task's word-list cursor.
`World::World` at `0x081715f0` populates the game list from whitespace tokens
in `data/wordlist.txt`, in file order.

`DictionaryHacker::Tick` at `0x080bfdf0` works only while the task is visible.
Each supplied CPU unit checks for a live target field and an unexhausted cursor
before advancing four list positions. Linux x86 divides one by the stored
binary32 0.2 in extended precision and truncates. The first matched game value
fills the target field, stores a code for the connected game host and retires
the task. The task invokes no login action. A missing target field or exhausted
cursor retires the task without saving a code.
