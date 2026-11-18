# File-server rows and targeting

## Native reference

Read-only recovery uses /Users/alex/Uplink.gpr, exact /Linux/uplink.bin.x86,
x86:LE:32:default/gcc, base 0x08048000, 6,710 analyzed functions and saved
revision 1792877132011:770c9b27:3, unsaved false. Imported/disk SHA-256 is
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances/doctor, PID 9614's Uplink.rep handles and exact MCP
metadata identify the reference; doctor retains its basename/path mismatch.
No annotations or native execution were performed.

| Qualified function | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateUplinkTestMachine | 0x0815efb0 | Screen 4 is GenericScreen subtype 6, title Uplink Test Machine, subtitle File Server, next page 2. The owned bank has capacity 20 and the three files below. |
| FileServerScreenInterface::Create | 0x0809aa30 | Register headings, fifteen rows, optional scrollbar and Close; reset base offset to zero; append Accessed fileserver to the access log. |
| FileServerScreenInterface::GetInfoRowDisplayDataBank | 0x0809a110 | Project memory order into file rows and free runs; return total rows and optional file/size/memory-start outputs for the requested row. |
| FileServerScreenInterface::GetNbRowsDisplayDataBank | 0x0809a880 | Return the preceding routine's count in EAX. The decompiler's void is incorrect; CALL/LEAVE/RET preserves EAX. |
| FileServerScreenInterface::FileDraw | 0x0809a2a0 | Draw file metadata or free space; alternate gradients by absolute row; border a hovered valid row. |
| FileServerScreenInterface::FileClick | 0x0809af70 | Running firewall denies access. Otherwise target this bank at the row's memory start and write the appropriate access log; invalid rows do nothing. |
| Security::IsRunning_Firewall / IsRunning | 0x0811e3e0 / 0x0811e310 | Find a nonnull valid type-2 system whose enabled byte is set and bypassed byte is clear. |
| FileServerScreenInterface::CreateScrollBar / ScrollChange / Update | 0x0809a080 / 0x08099df0 / 0x0809a8b0 | Fifteen-row viewport; offset changes dirty all rows; update scrollbar when row count changes. |
| FileServerScreenInterface::CloseClick / EscapeKeyPressed / Remove | 0x0809b360 / 0x0809b450 / 0x08099ec0 | Close to the declared next page, Escape invokes Close, remove only this page's controls/scrollbar. |
| RemoteInterface::RunScreen | 0x080ae120 | Reject a mismatched remote computer, replace the page and collapse an expanded map; GenericScreen subtype 6 constructs this interface. |
| TaskManager::SetProgramTarget | 0x080dbce0 | Forward bank/object, control ID and memory position to the selected task; remember and deselect it. No selected task means no task callback. |

## Rows are memory intervals

GetInfoRowDisplayDataBank scans memory slots, resolves their sparse file indices,
emits each newly encountered Data object and inserts leading/intermediate/trailing
free intervals. Rows are not sorted by title or file-array index. A positive
capacity empty bank has one free row; zero capacity has no rows. Zero-sized
unmapped metadata has no file row. Invalid display indices return null file,
zero size and memory start -1 while retaining the total count.

The initialized test bank produces:

| Display row | Memory start | Size | File | Encryption / compression |
| --- | --- | --- | --- | --- |
| 0 | 0 | 6 | Uplink test data | 0 / 0 |
| 1 | 6 | 3 | Random file | 4 / 1 |
| 2 | 9 | 2 | Sample program | 0 / 0 |
| 3 | 11 | 9 | Free space | No file |

These Data values are metadata, not invented byte payloads. The
[file-bank evidence](file-banks.md) records their placement, copy and save
contracts. Standalone banks require each ordinary file to occupy one contiguous
run, so a single scan of the validated memory map produces the same rows.

## Presentation and click contract

Main/subtitle boxes are 80,60,350x25 and 80,80,350x20. Headers have y=120,
height 15, with x/width pairs Filename 15/144, Size 162/96, Encryption 261/76
and Compression 340/75.
Rows occupy 15,140+15*i,400x14 for i=0..14. Text baselines are row y+10;
size/encryption/compression start at x+150/+250/+330. Native templates are
%d GigaQuads and Level %d; zero encryption/compression draws no level.
Free rows clear their background and show Free space plus size. File gradients
alternate opposing RGB 8,20,0 and 8,20,80 corners by absolute display index.
FileDraw does not add a text scissor; Button::Draw at 0x08176fb0 only forwards
the draw callback. Existing EclDrawButton recovery at 0x08179350 establishes
highlighted/clicked argument order. FileDraw's border is hover-only, not a saved
selection or pressed palette.

At least fifteen rows creates a scrollbar at 420,140,15x225, viewport 15,
index 0. Update removes it and resets offset below fifteen; otherwise it updates
the count or creates the missing scrollbar. Close is 421,121,13x13 with native
close bitmaps, next page 2 for the test machine. Each row's tooltip is Select
this file; Close uses Close the File Server Screen.

FileClick resolves the row again. The firewall predicate is type 2, enabled at
SecuritySystem +0xc and not bypassed at +0xd. A file row targets its starting memory slot;
a free row targets the start of that free interval. It does not copy data or
install a persistent selected-file highlight. Firewall denial precedes row
lookup and uses Error / Denied access by Firewall. A file access logs Accessed
file `<title>` before targeting; a free-memory access targets before logging
Accessed memory file index `<display index>`. Page creation logs Accessed
fileserver. These are native access logs with Date, connection ghost, PLAYER,
type 1 and suspicious 0, not purchase-account log records. Fresh SetProperties
recovery at 0x0811aef0 proves the final argument is type and the preceding one is
suspicion; the earlier interpretation of those two arguments was reversed.

## Standalone mapping and remaining work

T9a1 implements only [fileServerRows](../../src/ui/file_server_rows.h), a pure
C++ presentation projection of the existing owned FileBank. Each result carries
an optional stable FileId, memory start and size. Rebuild after bank changes
before targeting; a displayed row/title is never identity. The function stores
no borrowed pointers and changes no bank, RNG, rule state or save field. It does
not expose a Lua UI host or require a new provider, catalog or runtime version.

The authorized page, native graphics/scrolling and captions are T9a2, under a
planned remote.files catalog family. Use the existing selected files.list
permission rather than a C++ duplicate. Default file contents remain in selected
session initialization. Future targeting must bind host/bank/session identity,
FileId or free-memory position and validate again at publication. Firewall
eligibility is game policy; split that decision from C++ target integrity and
the refusal dialog when implementing the mixed click path. Define the selected
permission interface and recover selected-tool target errors before enabling
that path. Keep copy progress/outcomes in selected Lua for T9b and placement
integrity in C++ for T9c, using the existing banks and owned Data metadata.

Remote mutable access logs and relay account records remain unsupported. The
future page/target slice must retain that limit explicitly rather than reuse
purchase logs or fabricate entries. Projection checks cover native default
intervals, sparse/reversed file order, free-run merging, duplicate titles,
replacement IDs, formatting, zero-sized entries and maximum capacity, without
retail assets or a window. [historical slice log](../STATUS.md#historical-checks) records executed builds/checks. No
file-server UI, task targeting, visual/audio or native runtime parity is claimed.

## T9a2a selected file-target permission

Fresh exact-path Ghidra reads retain the identity/revision above. FileClick
calls IsRunning_Firewall before row lookup or TaskManager::SetProgramTarget.
IsRunning_Firewall delegates to IsRunning(2). The latter scans valid, nonnull
systems for type 2, enabled != 0 and bypassed == 0. Type 1 alone is not a
firewall. No match permits the remaining click path; denial returns immediately
with Error / Denied access by Firewall. This decision does not change tracing.

The existing selected org.hackerelite.base:world.security now exposes
file_target_allowed() -> boolean under world-security-v4, base 0.110.0/runtime
v110. WorldSecurity::fileTargetAllowed validates a copied SecurityComputer and
makes its scalar/system getters available for this invocation only. Default Lua
uses the recovered active type-2 predicate; the practice replacement always
allows targeting. Both activate through ContentSet::activate. No new provider,
UI host, catalog text or saved field is introduced. Other hosts reject this
phase, including route/account lookup, publication, RNG and extended arithmetic.
An invalid result/error/budget/cancellation retires the selected instance without
fallback. Caller validation failures leave it usable. The public contract is in
[CONTENT_PACKS.md](../content/security.md#file-target-permission).

Further target recovery establishes TaskManager::SetProgramTarget at 0x080dbce0
forwards bank/object, control ID and memory position to the selected task, then
remembers/deselects it. PasswordBreaker::SetTarget at 0x080d6810 writes raw target
fields before testing object type; unsupported types return before timer, RNG
or tracing setup. Supported password/UserID types are 0x20/0x25. C++ must retain
typed lifetime checks rather than copying unsafe raw-pointer storage. The bank
click does not itself start copying. Checked session dispatch and the authorized
file-server page remain T9a2b, followed by the Lua File Copier phases in T9b.
Remote access logs remain an explicit unsupported effect.

Synthetic default checks cover system types, enabled/bypassed combinations,
later matches, empty/maximum system lists and unchanged input/RNG behavior.
Custom checks prove replacement and immutable input access, plus wrong types,
forbidden hosts, bad extents/declarations, retired-v3 feature rejection, script
errors, exhausted budget and cancellation. Existing trace/account/work vectors
remain regressions, not native execution or visual/gameplay parity. Executed
checks and older-save inspection are recorded in [historical slice log](../STATUS.md#historical-checks).

## T9a2b authorized page and targeting

Fresh reads retain the reference identity/revision above. Create and FileDraw
confirm the headings, fifteen rows, absolute-index gradient parity and unchanged
row text baselines. CreateScrollBar at 0x0809a080 registers fileserverscreen_scroll
at 420,140,15x225. EclRegisterButton at 0x08179710 inherits default callbacks;
opengl_initialise at 0x08051970 sets button_draw, null release, button_click and
button_highlight through EclRegisterDefaultButtonCallbacks at 0x081776f0. Thus the
four headings use centered button captions and normal hover/press feedback.
They have no navigation action. English row glyphs remain unclipped.

TraceTracker's constructor at 0x080dd6a0 assigns vtable 0x081a4b28. Its +0x20
SetTarget slot at 0x081a4b48 contains 0x080e52a0, the empty UplinkTask::SetTarget.
Tutorial's inherited handler is documented in the task-lifecycle evidence.
Password Breaker's bank-type rejection is recorded above. No current supported
non-file tool can turn a bank click into copying or a new trace.

FileServerPage owns the C++ view, weak callbacks, transient display generations,
scrollbar and Close/Escape return. It reads the actual authorized host FileBank,
with no duplicate content list or fake persistent selection. Replacing rows on
bank/offset changes invalidates retained controls. A changed display refreshes
without dispatch; the firewall query still runs first. SessionFileTarget binds
the current session, route, grant epoch/principal/registration, security epoch,
bank contents and selected TaskHandle before publication. It validates FileId
and starting memory interval, including free intervals, then rechecks after
presentation preflight. Consumed, stale, foreign or retired-task commands reject.
Typed C++ checks replace native untyped object pointers.

Selected files.list permission guards entry/targeting; world.security's v4 query
owns firewall eligibility. Default/custom providers use the same public path.
Known non-file tools ignore the bank and end selection; unknown payloads reject
explicitly. No tool starts work, consumes RNG or invents a copied file here.
The page does not cancel/pause shared security. Current system descriptors remain
owned by SessionSecurity; mutable security/bypass tools are not added.

Sixteen remote.files caption IDs map headings, size/level templates, tooltips,
refusal and native filename display aliases to the C++ owner. Named integers
replace printf formats without digit grouping. Localized text is shaped as a
complete line and clipped to each column. File IDs, canonical names, memory
positions and control/resource identities remain independent of translations.
[Provenance](content-origins.json) records
native wording. No Lua export/host/provider, base/runtime version or save field
changes from v110/body 6. Remote access logs, File Copier/storage and mission
submission remain separate unsupported operations.

The public page contract uses real link/welcome/UserID/menu input, selected
permissions and owned native bank data. It checks default/custom firewall,
invalid-row ordering, custom files.list denial, translated/pseudo captions,
null/empty/zero-capacity banks, sparse/duplicate file rows, scrolling at/above/
below fifteen rows, changed FileIds, moved/consumed commands, retired tasks,
reconnect/grant epochs and failed page/modal preparation. Real market rules
purchase the ignored tools used by its target checks. Disposable profile bytes
and times stay unchanged. Renderer captures/checks establish the implemented
layout only; native execution/raster, physical input and listening remain
unverified. [historical slice log](../STATUS.md#historical-checks) records exact executed checks and platform scope.
