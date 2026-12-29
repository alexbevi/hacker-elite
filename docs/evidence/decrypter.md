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
`0x080ba780` removes those four controls. The standalone pack selects captions
and progress actions. C++ validates the choices and owns rendering, motion,
visibility, selection and task lifetime. See the [view contract](../content/file-tools.md#decrypter-view).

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
[the public contract](../content/file-tools.md#decrypter-work-rule).

Base 0.143.0/runtime v139 add one behavior and two exports, for 26/55, all null
schemas. Catalogs and body 14 do not change. The kernel adds no task or bank mutation; MS8b2 below connects them. Encrypted
theft generation and a paid default/custom UI/restart journey remain MS8b3.

The [Lua suite](../../tests/lua/game/software/decrypter_test.lua) retains the
1,134 per-unit reference vectors plus fractional, overshoot and large-allocation
cases. `decrypter-contract` exercises the native caller and provider boundary.
Custom cost/eligibility, early completion, suppressed completion beyond required,
explicit failure and fresh-export checks use the public replacement API. Invalid
features/signatures/schema, malformed or out-of-phase publication, provider
errors, budgets and cancellation fail without fallback or private diagnostics.
The application builds, shipped staged pack files match source, and changed
documentation links/JSON/diffs are checked. These are synthetic rule checks,
without a bank, task/window, native execution, visual/audio or full gameplay
parity result.

<a id="ms8b2-task-and-window"></a>

## Task and window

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

The [Decrypter flow](../content/file-tools.md#decrypter-work-rule) maps those
phases into Lua actions. [DecrypterTask](../../src/game/decrypter_task.cpp)
checks visibility, target identity and cancellation. It retains host/memory/file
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

<a id="ms8b3-generated-encrypted-theft"></a>

## Generated encrypted theft

Fresh decompilation and assembly of MissionGenerator::Generate_StealSingleFile
`0x0813cfb0` retain the exact program/revision above. The filename call precedes
its encryption decision. At `0x0813d0f4..0x0813d107`, difficulty 2 skips the normal draw
and retains level zero. Otherwise `0x0813d109..0x0813d142` uses arithmetic shift-right
for difficulty/2, stores that argument as binary32, calls normal with the
binary32 difficulty mean, then FISTP under toward-zero control directly from
the extended result. There is no intervening binary32 result store.
`0x0813d14e..0x0813d155` caps values above 7. SetDetails receives this encryption field,
compression zero, version 1 and category zero before placement, insertion and
conditional shuffling. The subsequent description/backdating draw order remains
unchanged. This expands the supported branch; it does not change SessionRandom
into native libc RNG or restore omitted family/population/warm-up draws.

The native full brief adds exactly `The file will be encrypted.` for levels
1..4 and `The file will be heavily encrypted.` above 4. Level zero adds neither.
The two new ICU recipes are missions.theft.details.encrypted and
missions.theft.details.heavy-encryption, with the existing employer/location/
address/target_file/storage/contact arguments and native blank-line placement.
Lua chooses the recipe alongside the authored encryption value; C++ validates
text authority and formatting without imposing that choice on replacements.

mission-generation-v4 inserts required encrypted after size in file_offer.
C++ accepts the FileData nonnegative signed-32 field; the default Lua provider
owns its cap, native normal expression and encrypted/plain branch. v3 is retired,
and an old-arity call under v4 fails. The copied-world transaction still publishes
Data, offer, IDs, text, Contact facts and RNG together; late/provider/validation
failure publishes nothing. Known saved files/offers and deadlines restore as-is.
The current selection governs subsequent live attempts. There is no new record
field or provider-state schema: body 14 already retains encryption metadata.

Base 0.145.0/runtime v140 retain 26 behaviors/55 exports, all null schemas, and
add two ICU messages for 1,232 entries (1,133 plain, 99 ICU). The runtime identity
changes for the exposed host signature; Lua numeric semantics are unchanged.
The generation contract passes 34 independent rational/binary32 vectors covering
plain/encrypted/heavily encrypted Data, initial/live/connected/sparse placement,
terms, RNG state and ordering. Authored level 17 survives record roundtrip,
independently of the default cap. Negative/overflow metadata, retired feature,
old arity and transaction failures reject. The affected expiry contract and
base catalog check pass; the application builds.

This integration also narrows File Deleter's between-tick guard to FileId: a
legitimate decryption of that identity no longer cancels deletion. Full current
metadata is still frozen across publication preflight. Fresh native Tick recovery
and [the focused contract](file-deleter.md#ms8b3-encryption-changes-during-deletion)
cover that distinction.

Paid default/custom UI/restart acceptance passes. The default path earns rank
and funds through actual theft/deletion jobs, buys native Decrypter v3 for 1600,
copies a level-3 objective, receives the encrypted-attachment retry, decrypts the
local copy through Memory and resubmits it. The original remote bank remains
encrypted. It receives 2800 credits, balance 6200, six bank logs and Uplink score
9/rank 3; the earlier deletion leaves Neuromancer score 5/rank 5. The custom
provider changes generated terms, work/eligibility, cadence and rewards: a paid
theft earns access, native shop v1 costs 800, Lua permits that weaker tool to
transform level 3 at size*3 work, and the job pays 794 credits. Its final balance
is 2288, five bank logs and Uplink score 15/rank 4, with unchanged neutral
Neuromancer score zero. No C++ game rule or UI changes select those custom
outcomes. Both use real board acceptance, hacked target banks, owned copied Data,
Memory cleanup, deferred mail and the existing Finance/Status/reply controllers.

The encrypted retry keeps the assignment, balance and ratings while reporting
the actual level. Successful resubmission removes it once and presents a newly
created paid reply. Default and custom records restore exactly in fresh
processes, without tasks or remote grants. The active selected cadence continues
producing offers through the reopened board, and storage bytes/mtimes remain
unchanged during restart checks. Synthetic decrypted/paid captures are inspected;
they do not establish retail-font or native visual parity.

The combined journey run completed its default path and restart. After correcting
the custom fixture's warm-up selection to require viewing rank as well as
acceptance, only encrypted-custom was rerun with --scenario and passed. The
preserved default record/UI/recurring check also passes against the current
build. These are case-wise acceptance results, not a new full combined CTest
run. The affected deletion-task contract passes its level-3-to-zero between-tick
and stale-preflight cases. Generation/expiry/catalog results remain applicable;
no related production inputs changed afterward. The application builds and all
28 shipped pack files match staging. No native executable, audible, retail-font
or full gameplay parity check is claimed.
