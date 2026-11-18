# ALL file-theft delivery predicate

## Reference and boundary

Read-only recovery uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, image base `0x08048000`,
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The connection identity/readiness was verified before recovery. Returned revision
is `1792877132011:770c9b27:4`, unsaved false. Evidence is decompiled control flow,
setters proving field identity, and assembly for parsing, signed comparisons and
x87 conversion. No retail executable was run and the database was not mutated.

| Function | Address | Evidence |
| --- | --- | --- |
| MissionGenerator::IsMissionComplete_StealFile | 0x081323e0 | Exact ALL marker dispatch precedes attachment lookup. |
| MissionGenerator::IsMissionComplete_StealAllFiles | 0x08131cb0 | Delivery-bank scan, failure messages, partial payment and common completion. |
| Computer::SetCompanyName | 0x0810b4b0 | Raw company name at +0x54; strncpy zero-pads short names to 64 bytes. |
| Computer::SetName | 0x0810b400 | Display computer name is a separate field at +0x14. |
| ConsequenceGenerator::MissionCompleted_StealFile | 0x081226f0 | ALL news precedes Player/unconditional or NPC/30-percent investigation. |
| NewsGenerator::AllFilesStolen | 0x08142090 | Type 4 news, captured source/category/total and hack-count variants. |
| MissionGenerator::Generate_StealAllFiles | 0x0813dc10 | Captures delivery address, count, size and category; creates the delivery server. |

The standalone query implements the predicate and numeric result only. Its
[authoring contract](../content/file-tools.md#all-file-theft-delivery-query)
separates immutable observations from rule policy. Capturing/persisting the
objective, generation, live admission/claims, replies, payment application, news
and investigation publication remain gated. The existing named-file rule stays
independent. This is a prerequisite for the tracing plan's completed-theft caller.

## Native observations

Mission +0x184 identifies the source location. +0x1c4 is the exact ALL marker,
+0x204 the delivery computer, +0x244 raw count/total formatted as `%d %d`,
+0x284 the category and +0x2c4 current total payment. The predicate resolves the
source and delivery locations/computers with assertions. It scans the delivery
DataBank, not the current source bank, player bank or message attachment.

SCIENTIFIC and RESEARCH map to `rsrch`, CORPORATE to `corp`, CUSTOMER to `custmr`
and SOFTWARE to `softw`. Other categories abort natively. The case-sensitive
substring prefix is the first four raw bytes of the source company's name,
a hyphen and that suffix. It is not a computer display name or four Unicode
characters. With a shorter zero-padded company name, the first embedded NUL
terminates the effective prefix, so only the short company string is matched.
An empty company therefore matches every title. Matching does not require the
prefix at the beginning of the title.

Physical bank slots are visited in ascending order and holes skipped. A matching
file with nonzero encryption sets a flag regardless of its index or size and
cannot contribute. A decrypted match uses the last literal space, then
`sscanf(space, " %d.dat", &index)`. No space skips the row. The conversion return
is unchecked: any signed decimal prefix suffices even if the `.dat` literal or
remaining suffix differs. Assembly at 0x08131f09 immediately reads the stack
index at 0x08131f0e. The first decrypted occurrence of an index in `[0,count)`
contributes its signed size once. Even a zero-size copy marks the index seen;
later copies cannot replace it. Type, version and compression are not consulted.
The size addition at 0x08131f34 is signed-32 wrap.

A failed conversion retains the prior stack value. Following a successful
conversion this cannot add a new index: that value was already seen or was out
of range. Before any successful conversion, the value is uninitialized. Decimal
conversion overflow is also outside the recovered portable contract. Neither
case justifies inventing a successful index.

Zero accumulated size returns the encrypted-files message if the flag is set,
otherwise missing-files. Nonzero size below signed `total/2`, truncated toward
zero, returns insufficient-encrypted-data or insufficient-data. The shift/add
sequence at 0x08131fb7 proves the division. Equality with total completes without
changing payment. Every other value at or above half completes partially,
including over-delivery. There is no upper clamp at the original payment.

## Partial-payment arithmetic and output order

Assembly 0x08131fdb..0x0813201c loads signed payment, size and total with FILD,
divides size by total and multiplies by payment in x87 extended precision. There
is no intermediate binary32/binary64 store. FISTP uses an explicitly changed
control word to truncate toward zero. The signed result is divided by 100,
truncated toward zero, multiplied by 100, then raised to 100 if below 100.
With masked invalid conversion, integer indefinite is INT32_MIN; this includes
nonfinite or unrepresentable products, and the final minimum gives 100. The
standalone default handles total zero and out-of-range products before invoking
the bounded extended-math truncation helper, preserving that final result.

Partial completion changes the total payment field, sends the Player a notice
with subject `Your recent mission` and the reduced-payment body, then calls
MissionCompleted at 0x081320f3. This query returns the proposed payment and sends
nothing. The later caller must retain that notice before common completion and
must not confuse total payment with the remaining unpaid amount.

The common theft consequence returns immediately for named files. ALL publishes
AllFilesStolen news first, then calls Generate_TraceHacker unconditionally for
Player or after RandomNumber(100)<30 for another actor. This is the distinct
completed-mission gate, not breach-action eligibility or deduplication. News
uses type 4, source address as data1, null data2 and captured total rounded by
signed `/10*10`. Hack counts 0/1, 2, 3 and all other values select ordinary,
second, third and repeated wording. SCIENTIFIC/CORPORATE/CUSTOMER/SOFTWARE have
category text. RESEARCH is accepted by the predicate but has no corresponding
category-news branch. Do not silently substitute SCIENTIFIC news. Full text,
recipe IDs and live composition remain separate work.

## Deliberate adaptations and checks

The public query takes typed signed count/total/payment rather than parsing raw
mission bytes. Source and delivery availability are explicit outcomes instead of
native assertions. Unknown category and negative count are unsupported outcomes;
the latter avoids native unsigned allocation from a negative value. A sparse
seen table bounds memory by the 256-slot validated standalone bank, even with
INT32_MAX count. The valid bank's total capacity is 65536, so signed size overflow
is unreachable with current storage bounds. The Lua addition still retains the
native wrap operation.

A first failed index conversion or decimal overflow with positive count returns
indeterminate-index. With count zero no index can contribute, so these values
cannot affect the result. No address, title, company or provider payload is
logged. The query makes no committed trace claim and has no persistent effects.

[The synthetic check](../../tests/all_file_theft.py) independently scans byte
prefixes and uses rational binary80 rounding for each division/multiplication.
It covers sparse physical order, encrypted/zero-size duplicates, substring and
last-space parsing, signed/overflow/indeterminate indices, all categories,
short/empty/Unicode company bytes, half thresholds, exact/partial/over-delivery,
signed limits, masked-invalid results and binary64 disagreement vectors.
Selected replacements can change acceptance/payment without default fallback;
scoped hosts reject absent facts, holes, invalid indices and module-time calls.
Wrong signatures/results, duplicate/missing payment, budgets, heap, host-call
limits, cancellation and late failures preserve caller inputs. Repeated fresh
queries and tracing-off/on runs agree. These are synthetic rule checks, not
native runtime, live mail, saved objective or UI parity.
