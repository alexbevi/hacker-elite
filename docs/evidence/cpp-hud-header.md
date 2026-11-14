# C++ Desktop header (L1d1)

## Native/source contract

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, image base 0x08048000 and 6,710
analyzed functions. Project/open-program metadata, Program Information and PID
9614's Uplink.rep handles agree. Imported and disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads report saved revision 1792877132011:770c9b27:3, unsaved=false.
Manager status/instances/doctor respond; doctor retains the basename/qualified-
path mismatch while exact-path queries succeed. No mutation or native run.

| Fresh native read | Adopted header contract |
| --- | --- |
| HUDInterface::Create 0x0806b010 | Close at 3,4,13x13; invisible corner at 0,0,3x3; passive date at 20,3,147x15 and location at 170,3,90x15; speed 0..3 at 263+17*i,3,15x15 with three state bitmaps. Other toolbar/map construction remains outside this slice. |
| HUDInterface::Update 0x0806a710 | Copy Date::GetLongString and current remote-host address into captions. Other notification/task services remain separate. |
| HUDInterface::PauseButtonClick 0x0806bb50 | Select zero and show Message / Uplink is paused / Click Close to continue; both title and Close route to UnPauseClick. |
| HUDInterface::UnPauseClick 0x0806bbe0 | Remove pause and select one; dirty visible speed controls. |
| HUDInterface::SpeedButtonClick 0x0806bc40 / SpeedButtonDraw 0x0806bcb0 | Use the control's numeric index; selected speed forces the pressed bitmap independently of physical pointer state. |
| Game::SetGameSpeed 0x0805a570 | Write the speed field only. Do not reset the clock boundary or advance date/RNG. |
| HUDInterface::MainMenuClick 0x0806c910 / CloseGame 0x0806c7a0 | Close requests sound, disconnect/reset, remote reset, save, speed zero and login. Existing checked consumers retain those effects; this component emits intent only. |

[The original header evidence](hud-header.md) retains image drawing, centering
and calendar recovery. [The source comparison](../source-revisions/2026-11-07-cpp-hud-header.json)
records unchanged HUD/Desktop/session/date inputs. Source HUD selects 0..3,
resumes at one and emits Desktop::requestLogoff; source validation also permits
stored speed four without a visible button. No source implementation is copied.

## Standalone mapping

HudHeader now owns fixed Select/Resume/Logoff dispatch in C++, without a VM or
provider lookup. Visible controls capture their known indices. GameSession's
stable owner still holds state; its selected game-clock rule remains separate.
The header does not tick time, reset clock phase, consume RNG, save, disconnect
or execute logoff audio. Desktop/Frontend retain those checked consumers.

Pause resolves the fixed base-qualified hud.pause.title/body catalogs and prepares
the shared dialog/callbacks before committing speed zero. This retains the
standalone M11a1 atomic-failure adaptation; native selects zero before creating
its non-localized dialog. Both title and Close resume at one. Enter leaves pause
open. Saved zero selects its icon without opening a new modal; stored four selects
no visible icon. Other shared dialogs block direct header activation.

Image/date/location preparation, fixed clipping and English/Unicode rendering
retain their existing C++ paths. Calendar catalogs format dates; route addresses
remain protocol values. Long localized dates may still clip in native bounds.
Catalog contributions translate text/tooltips without changing dispatch or speed.

Late pause-text failure keeps accepted speed, shows common feedback and disables
further header actions for that owner, matching the prior terminal-error boundary.
Cancellation/destruction closes only owned dialogs and removes only owned control
identities. Weak callbacks cannot act after cancellation/destruction; replacement
registrations and unrelated dialogs survive. Shared UI animation remains the
Desktop owner's responsibility.

desktop.header, desktop-header-v1 and its select/resume/logoff hosts retire under
base 0.75.0/runtime v75. Twenty-four behaviors/modules remain: four game rules/data,
eighteen pending C++ controllers/services and two mixed cases. v74 sessions reject
unchanged without conversion or a wire/schema change. Catalog-only contributions
preserve current gameplay identity. No new rule or persistent Lua state is added.

## Verification boundary

The contract retains injected SDL events, speed/pause/resume, both logoff targets,
shared modal guards, clock/date/location checks, forced pressed/opaque pixels,
clip restoration, saved pause, preparation failure and stale cancellation.
French pause/pseudo-date catalogs, failed pause title/body and stored speed four replace
obsolete custom UI-routing tests. The Desktop integration uses fixed header
controls and its shared pause dialog rather than a Lua counter. The separate
selected game-clock invocation check remains.

[historical slice log](../STATUS.md#historical-checks) records exact builds, test results, install and
old-session checks. Synthetic SDL checks do not establish native interactive/
full-retail, physical input/IME/audio, whole-language or other-platform parity.
Recurring custom gameplay/save/reload acceptance remains separate and open.
