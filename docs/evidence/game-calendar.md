# Game calendar and localizable dates

M9a1 supplies the calendar needed by session creation. It converts checked fields
to a standalone serial value and formats dates through selected catalogs. It does
not create a session, advance its clock or interpret an original save.

## Native and source evidence

Read-only manager status/instances/doctor and exact-path metadata/options/functions
verified `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default,
gcc, image base `0x08048000`, analyzed state and 6710 functions. Imported and
on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. PID 9614 holds
Uplink.rep files. Doctor retains the known basename/exact-path mismatch; exact
queries work. No Ghidra mutation or native executable run was performed.

| Native anchor | Address | Observed contract |
| --- | --- | --- |
| Date::AdvanceDay | `0x08121130` | Day carries/borrows at 30, independent of month. |
| Date::AdvanceMonth | `0x08121070` | Month carries/borrows at 12. |
| Date::AdvanceHour / AdvanceMinute / AdvanceSecond | `0x08121210` / `0x081212d0` / `0x081213b0` | Carry at 24 / 60 / 60. |
| Date::GetShortString | `0x08121b40` | Two-digit hour/minute, then unpadded day-month-year. |
| Date::GetLongString | `0x08121a00` | Two-digit hour/minute/second, then day, English month name and year. Seconds follow a period. |
| Date::GetMonthName | `0x081215b0` | Checks month 1..12 and indexes fixed 12-byte names. |
| Month table | `0x08205ca0` | 144 bytes contain January through December, NUL-padded. |
| Date::Date | `0x08121da0` | Initializes separate fields, including year 1000; no 1970 serial representation. |

The [five-path source record](../source-revisions/2026-11-03-game-calendar.json)
compares working-tree bytes with the original inventory. The source is clean at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. Its GameDate stores unsigned 32-bit
seconds from logical 1 January 1970 using this 360-day calendar. GameSession::create
uses that conversion for its February-to-March warmup; it is a real initialization
dependency. Source/native inspection does not establish equivalent RNG consumption
or world generation. Those remain later M9a work.

## Standalone ownership

[GameDate](../../src/game/game_date.h) adapts the source value/conversion contract
without Common or TimeDate. Fields use a full year and one-based month/day.
All uint32 serial values are representable, from 1970-01-01 00:00:00 through
2108-02-01 06:28:15. Field construction rejects invalid ranges and overflow with
no output object. February 30 is valid; every day 31 is invalid. No host timezone,
Gregorian leap rules or wall clock participates. Zero is a valid calendar value;
future session validity rules may impose a narrower range.

The native 30/12/24/60/60 calendar is a C++ representation mechanism, not a new
replaceable gameplay rule. Future Lua rules choose starting dates and clock inputs
through checked operations; no new script API or default rule is introduced here.
There is no native save import, persistence schema, date arithmetic API, speed,
saturation policy, session owner or UI consumer in this slice.

[formatGameDate](../../src/game/game_date_text.h) is a separate catalog adapter.
`org.hackerelite.base:calendar.short` takes integer hour/minute/day/month/year.
`calendar.long` takes integer hour/minute/second/day/year and string month_name.
`calendar.month.january` through `calendar.month.december` supply that name.
Names and patterns use normal owner/provider resolution and per-entry locale
fallback. Consequently an incomplete translation can combine a translated pattern
with an English month; the probe reports each provider/locale/fallback separately.
Translate the month form needed inside the long pattern. IDs are stable; display
wording and ordering are editable without changing serial dates or gameplay identity.

The formatter now accepts two exact number styles in addition to integer/percent:
`::precision-integer group-off` and
`::precision-integer group-off integer-width/*00`. These keep years ungrouped and
pad clock fields to at least two digits without truncation. Locale-specific digits
remain ICU's responsibility. The official
[MessageFormat guidance](https://unicode-org.github.io/icu/userguide/format_parse/messages/)
supports number skeletons; the
[skeleton reference](https://unicode-org.github.io/icu/userguide/format_parse/numbers/skeletons.html)
defines grouping and minimum integer width. Arbitrary skeletons, custom decimal
patterns, date/time and currency formats remain rejected. ICU never receives a
calendar timestamp, so it cannot normalize February 30 or convert a timezone.

Base 0.18.2 identifies the new required calendar catalogs. API 1, runtime v18,
Lua, host signatures, HEONBD01 and library/toolchain pins are unchanged. This
expands catalog presentation validation, not the exposed VM. Catalog bytes and
diagnostic release versions remain outside resolved gameplay identity.

## Reproduction and limits

`game-date-contract` checks explicit epoch/maximum/reference values, every
representable day's endpoints, all twelve month rollovers and invalid fields.
`game-date-probe` checks strict CLI parsing, independent numeric expectations,
native English formatting, all month names, pseudo text, reordered selected
French patterns, missing-month fallback and host-locale/timezone independence.
`message-probe` checks ungrouped/padded styles, explicit Arabic numbering-system
digits, nontruncation and continued rejection of unsupported styles. See
[historical slice log](../STATUS.md#historical-checks)
for final build/install counts and actual platforms tested.

The installed probe needs no retail files. Raw encode/decode needs no ICU data
file or pack; formatting takes explicit installed ICU data and enabled pack
directories. CI is configured to repeat that installed boundary on Linux, Windows
and macOS. Calendar checks prove neither live clock behavior nor native world,
raster, audio or whole-language parity.
