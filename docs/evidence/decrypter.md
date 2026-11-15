# Decrypter work and task contract

## Reference

Read-only recovery uses project `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base `0x08048000`,
6,710 functions, analyzed true and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Fresh metadata/options and decompilation/disassembly retain revision
`1792877132011:770c9b27:4`, unsaved false. Manager status reports Ghidra 12.2/MCP
7.0.0. No project changes, native execution or source imports are made.

## Native work and outcomes

Decrypter::SetTarget `0x080bb880` accepts a DataBank object with a live entry
while in its target phase. It captures the bank/index, clears completed work and
sets required work to file size*90. It marks a remote source from the file-server
control identity and moves below the clicked row. Assembly at
`0x080bb91f..94c` proves x, y+height+1 and a 1000-ms MoveTo call; the decompiler
cannot recover that tail-call signature by itself.

The constructor at `0x080bbd10` installs the table at `0x081a20a8`. Its
slot +0x1c points to Decrypter::IsInterfaceVisible `0x080ba4d0`, which checks
for decrypter_border PID. Decrypter::Tick `0x080bafc0` first calls that visibility
predicate. Its first visible
bound target tick enters decrypting with Decrypting... and spends no units.
While decrypting, a lost remote connection removes the task. Missing source Data
sets the progress width to 120, enters the terminal phase and selects Failed.
A present source with allocation below one returns without work.

For each positive allocation unit, native compares the signed encryption level
with the task's binary32 version. When version is higher it adds trunc(version -
encrypted), otherwise it adds one. Assembly `0x080bb0f0..120` uses x87 subtraction
and FISTP under toward-zero control, then adds that integer to completed work.
The counter is not clamped. Native updates the ratio-times-120 progress width,
then compares completed against required at `0x080bb176..188`. It stops on the
first crossing unit and discards the rest of that allocation.

At the boundary, `0x080bb256..295` succeeds only if version >= encrypted,
selects Finished and writes zero to Data's encryption field. A weaker tool spends
the full work but selects Failed without changing encryption. No file bytes are
transformed by this path; the native Data value carries metadata. Zero-size files
still require a positive allocation. For a positive fractional version difference
below one, the increment is zero: positive required work stalls, while zero
required work completes on the first allocated unit. Retail versions are 1..7;
the standalone FileData bound also admits authored binary32 versions up to 1000.

A later visible terminal tick clears source/index and work fields, then returns
to targeting. Decrypter_ReSetTargetProgram `0x080bad20` only reselects the task
when it is still the last target program, removing its four movement animations
first. Task/UI integration must preserve these guards separately from work policy.
Native bank/index pointers can resolve a replacement entry; standalone typed
identity must prevent a replacement file inheriting a prepared transform.

## Presentation findings for task integration

CreateInterface `0x080ba9a0` registers title at 265,450,20x15; border at
285,450,120x15; progress at 285,450,120x13; close at 405,450,13x13. It uses
software/dec.tif and the three standard close bitmaps. Native strings are
Decrypter, Select target, Shows the progress of the decryption, Close the
Decrypter (and stop decrypting), Decrypting..., Finished and Failed. RemoveInterface
`0x080ba780` removes those four controls. C++ owns captions, motion, visibility,
selection and task lifetime. The callbacks and presentation order are mapped below.

## Selected work rule

MS8b1 adds `org.hackerelite.base:tasks.decrypter` through ContentSet::activate.
DecrypterRule supplies bounded work/version/encryption observations and validates
one progress/outcome candidate. Lua owns the factor, arithmetic, crossing test
and version-based success/failure. C++ does not infer an outcome from the count
or level. Fresh VMs prevent hidden locals from changing later calls. There is no
bank, file, task phase, UI, clock, RNG or storage host. Provider errors,
cancellation, invalid output or budget exhaustion retire the owner without
fallback; caller validation does not poison a healthy owner.

The default uses bulk arithmetic equivalent to the native per-unit loop,
retaining overshoot and zero-increment behavior. Native source costs fit within
5,898,240 units under the standalone bank-size bound. The public counter bound
is nonnegative signed 32-bit; an out-of-range custom/default result fails rather
than publishing a wrapped negative count. The API is a standalone authoring
contract, not a recovered native script interface. See
[the public contract](../CONTENT_PACKS.md#decrypter-work-rule).

Base 0.143.0/runtime v139 add one behavior and two exports, for 26/55, all null
schemas. Catalogs and body 14 do not change. The kernel adds no task or bank mutation; MS8b2 below connects them. Encrypted
theft generation and a paid default/custom UI/restart journey remain MS8b3.

Local macOS `decrypter-contract` passes 1134 independent per-unit vectors plus
fractional/zero-increment, overshoot, large-allocation and caller-bound cases.
Custom cost/eligibility, early completion, suppressed completion beyond required,
explicit failure and fresh-export checks use the public replacement API. Invalid
features/signatures/schema, malformed or out-of-phase publication, provider
errors, budgets and cancellation fail without fallback or private diagnostics.
The application builds, shipped staged pack files match source, and changed
documentation links/JSON/diffs are checked. These are synthetic rule checks,
without a bank, task/window, native execution, visual/audio or full gameplay
parity result.

## MS8b2 task and window

Additional decompilation of Decrypter::ShowInterface `0x080ba560`, BorderClick
`0x080bb310`, CloseClick `0x080bb370`, ProgressDraw `0x080bb3b0`, BorderDraw
`0x080bb570` and MoveTo `0x080bb9b0` uses the same program/revision above.
ShowInterface creates missing controls and raises all four. Border/progress clicks
select this PID; Close removes it. MoveTo places the title at x,y, the border at
x+20,y, progress at x+20,y+1 and close at x+140,y+1, registers movements and raises
them. Draw callbacks use the same hover/press border and width-derived cyan/blue
progress colors as the shared file-tool renderer.

Tick's phase-zero bound branch returns immediately after selecting Decrypting....
Phase one checks remote connection before resolving Data; a missing source selects
Failed with width 120, while disconnect removes the task. A positive work tick
updates width before choosing the outcome. Phase two clears source/index/counters
and phase, then invokes the guarded reselection helper. It makes no caption or
width change: Finished/Failed remains visible until another work attempt. Hidden
controls return before every phase, including terminal reset. Encryption is read
from the current Data on each work tick, not frozen at initial targeting.

[DecrypterTask](../../src/game/decrypter_task.cpp) maps those mechanical phases,
visibility, target selection and cancellation in C++. It retains host/memory/file
ID, initial required work, current counters and installed binary32 version.
A different file at the captured interval is treated as missing, preventing a
replacement inheriting work. The same identity may have its encryption changed
between dispatches; the selected rule observes its current level. This typed
identity check is a deliberate standalone guard over native bank/index pointers.

Only a selected decrypted candidate requests a copied world's encryption-field
change. FileBank::setEncryption preserves ID, slots, other metadata and the next-ID
counter. C++ validates the candidate and preflights task captions and affected
Memory/File Server rows. Publication rechecks session/access revision, source
observation, selected/last-target handles, view and complete world bytes. A save's
generation advance is allowed during preparation; unrelated world/source changes
reject. Cancellation or provider/view/publication failure retires the task without
publishing encryption or substituting default policy. No operation implicitly
saves. Canonical file encryption already persists in body 14; transient tasks,
views, source bindings and Lua locals do not.

The shared FileToolWindow now selects explicit per-tool control/catalog/asset
profiles. Decrypter uses software/dec.tif and seven new English IDs under
`decrypter.ui`: title, progress.tooltip, close.tooltip and
status.target/decrypting/finished/failed. Base 0.144.0 has 1,230 messages (1,133
plain, 97 ICU), 26 behaviors/55 exports and unchanged runtime v139/body 14.
Progress accepts crossing-unit overshoot and the native masked FISTP
integer-indefinite for zero/overflow. Existing memory-interval rows do not expose
zero-size entries; their work arithmetic is checked separately in MS8b1.
Generated encrypted theft remains gated until MS8b3's generation/paid journey.

Local macOS checks pass: decrypter-task-contract covers default/custom work and
level outcomes, weak-tool full-cost failure, hidden first/terminal phases,
source loss/replacement, live same-ID level changes, disconnected/other-route
work, last-target selection, dropped/stale/reset bindings, cancellation and
caption/world/source preflight rejection. A generation advance during preflight
is accepted. Real C++ Memory and File Server controllers launch the installed
tool, publish metadata/row changes, cancel on Close and reject a bad terminal
caption without changing encryption. Default and custom saved bank bytes restore
exactly in fresh processes, with no task, implicit save or UI reopening write.
The synthetic Memory capture is inspected; it does not establish retail-font
layout or native visual parity.

The unchanged Decrypter work contract and affected shared Copier/Deleter task
contracts pass; base-catalog-contract passes and the application builds. All 28
shipped pack files match staging. These checks use synthetic local macOS inputs;
there is no native execution, audible check, paid encrypted-theft journey or
full gameplay parity claim.
