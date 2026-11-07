# Agent status inspection

Historical M12b API. [L1d10](cpp-status-pane.md) replaces the Lua controller
with C++ and preserves the native/source contracts below.

M12b migrates the source's read-only status snapshot through a selected provider.
[Source comparison](../source-revisions/2026-11-06-status-pane.json) records the
status/local/Desktop, caption service and session inputs. Later mail, mission,
autosave and exit changes in consulted files are excluded.

## Native reference

Fresh read-only recovery on 2026-11-06 used `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions.
Metadata, function/table reads and existing caption instructions retain saved
revision 1792877132011:770c9b27:3, unsaved false. Disk SHA-256 is
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances and PID 9614's open Uplink.rep files identify the project.
Doctor retains its basename/qualified-program mismatch; exact-path MCP queries
work. No annotations or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| HUDInterface::StatusClick 0x0806c350 | Selected button closes through local none; otherwise opens local screen 7. |
| LocalInterface::RunScreen 0x08079ad0 | Retires the previous local pane, changes selector and constructs status. Screen 7 preserves an expanded map; local none plays close.wav. |
| StatusInterface::Create 0x0807ed80 | Snapshots two ratings, grade, convictions and special-mission awards during construction. Registers title, section headings and revealed passive text. |
| StatusInterface::Update 0x0807ebe0 | No-op. Reopening is required to read changed status. |
| StatusInterface::MiniTitleDraw 0x0807f550 | TitleText, font 7, x+10/y+10 without an input-bound scissor. |
| StatusInterface::TitleClick 0x0807f5a0 | Unconditionally selects local none. |
| Rating::GetUplinkRatingString 0x08166800 / GetNeuromancerRatingString 0x08166790 | Assert outside 0..16 / 0..10, then directly index pointer/score table entries. |
| Rating::GetUplinkRating 0x08166850 / GetNeuromancerRating 0x081667e0 | Read the player rating indices and delegate to the getters. |
| UPLINKRATING 0x0818fac0 / NEUROMANCERRATING 0x0818fb60 | All 28 label pointers and their NUL-terminated strings were read. Grade is 17 minus the Uplink index. English retains Veteren and TERMINAL. |
| RecordGenerator::GetCriminal 0x08152800 / Record::GetField 0x0811c6c0 | Resolves PLAYER to the accepted player name and reads Convictions. Missing record or field falls back to None. |
| EclRegisterCaptionChange 0x08178780 / 0x08178710 | Default duration is strlen(text)*50 ms, routed through EclRegisterAnimation. |
| EclRegisterAnimation 0x08178450 / EclUpdateAllAnimations 0x08178a20 | Stores a float byte rate and copies caption targets. Existing instructions 0x08178cd0..0x08178cf6 store the current clock as float, multiply in x87 precision and truncate. A nominal 50 ms step first reveals at 51 ms. |

The 1024x768 source geometry uses panel 725,187,296,480 and title
728,190,289,15. Ratings heading is 778,227,80,20, drawing at 788,237. Uplink and
Neuromancer bodies are 728,257/307,291,30. Criminal heading is 778,377,80,20,
drawing at 788,387; legal body is 733,407,281,60. Passive text uses the existing
DefaultText word-wrap/baseline rules, leaving the panel gradient visible.

Native creation also reads the player's convictions and loops sixteen special
mission flags for award icons/tooltips. The migrated SessionState has neither
criminal records nor award flags. This slice preserves the source adapter's
initial legal None and no awards. It does not add fake record/award hosts or
simulate rating progression. These native branches remain explicit future work.

## Standalone and pack mapping

[StatusPane](../../src/ui/status_pane.h) activates selected
org.hackerelite.base:desktop.status through ContentSet. C++ captures the two
existing saved indices and owns bounded reads, formatting, scoped controls and
the shared CaptionReveal/RemoteText mechanisms. Lua owns the label tables,
supported default ranges, grade rule, initial legal caption and reveal rates.
Thirty-five catalog IDs contain all new static text, templates and rating labels.
The [pack guide](../CONTENT_PACKS.md#implemented-m12b-status-inspection) defines
the authoring API; [provenance](../../packs/org.hackerelite.base/provenance/status-pane.json)
maps individual native string addresses to catalog IDs.

The default provider rejects unsupported rating indices before publication,
replacing the native assertion/source Desktop guard with existing selected
navigation failure handling. C++ keeps the source model's wider validated integer
range, permitting replacement providers to define additional presentation.
Replacements use the same lookup/activation path and may change text/grade/rates
or suppress close. There is no fallback after a custom-provider error.

All caption targets and font/layout checks prepare before controls publish.
Reveals follow UI time, including during pause and beneath dialogs. Native ASCII
duration and stored-float arithmetic remain intact; Unicode counts complete
graphemes rather than partial UTF-8 bytes. Each update prepares all changed
prefixes before publishing any. Runtime failure freezes accepted captions,
discards close intent, cancels once and owns its failure dialog.

Status uses the existing reversible local replacement transaction. Remote pages,
expanded maps, layout overlays and pending diallers remain independent. Map
expansion/layout entry retires status; closing preserves newer siblings and
publishes the selected quarter-gain cue after success. Teardown emits no cue and
removes only owned controls. No view/reveal state is saved.

Base 0.51.0/runtime v51 version the new hosts and selected rule. Saved fields,
wire versions, Lua numeric patches and dependencies stay fixed. v50 records need
their previous content/runtime; translation-only changes retain gameplay identity.

## Checks and limits

[Synthetic contracts](../../tests/status.cpp) check all native labels/grades,
float-rate boundaries, no-op snapshot updates, paused reveals, read-only records,
local/map/overlay/dialler lifetime, invalid indices, provider/type/budget failures,
custom replacement/suppression, combining text and cancellation/stale controls.
The frontend driver enters and closes status through the real Desktop.
[PROGRESS.md](../../PROGRESS.md) records exact build, sanitizer and installation
results. These are not native visual/audio comparisons, a retail playthrough,
conviction/award simulation or runtime proof on untested platforms.
