# Combined tutorial sequence

## Scope

T13a extends the existing tutorial-hack contract to complete the desktop tour,
real test hack and Internal Services tour on one live Tutorial task and session.
It uses public controls and the shared session clock. It does not inject a step
cursor or replace a mechanic with a scripted success.

The independent native references are the [transition ledger](tutorial-transitions.md),
[task lifetime](tutorial-task-lifecycle.md), [chapter-two predicates](tutorial-chapter-two.md)
and [chapter-three predicates](tutorial-chapter-three.md). The default native
contract and its uncertainty are unchanged. No additional native behavior is
inferred from a passing standalone test.

## Sequence and observations

Chapter one visits Hardware, Memory, Status, Finance, the expanded map, welcome
mail and mission details, then returns to the real chapter picker. The CPU
lesson checks the Tutorial title, full allocation bar and owned first-row hint.
A final-frame readback checks the white name and blue bar below CPU usage while
Finance is open. Optional HE_TUTORIAL_SEQUENCE_CAPTURE writes CPU-lesson BMPs
outside the repository. T13c1 leaves Software closed in the default case and
checks it open in the other cases. Captures include software-open/closed in
the filename.

Chapter two uses the same task and retained views. Software can already be open
from chapter one; the native objective accepts that fact. Category availability
was captured before the purchase, so Crackers remains unavailable until the
player closes and reopens Software. Retained-menu cases check that state and
refresh through the toolbar; the closed-menu case opens it fresh. All retain
the actual direct-caught attempt, three-relay hack, copy-to-Memory and deferred
mission-result checks. Chapter three then visits the empty board, exact Help
root and catalogue. Chapter entry clears the previous Next latch; each welcome
must survive an eligible Tick before another click.
The final chapter menu still belongs to the original Tutorial handle.

No chapter implicitly saves. The explicit final save/restart preserves purchases,
files, mission/score/mail/log results and RNG, while dropping all transient tasks
and starting a fresh Tutorial. Default English, pseudo-localized and selected
custom-market cases use the same controls. Custom market prices do not satisfy
T13b's separate cracking/copy/mission-consequence proof or L3's recurring-state
proof.

## Retained Software menu recovery

Fresh read-only Ghidra reads use the existing verified Linux program and saved
revision from [the launcher evidence](software-launcher.md): Uplink.gpr,
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000,
SHA-256 ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d,
revision 1792877132011:770c9b27:3, unsaved false.

ToggleSoftwareMenu at 0x08080760 chooses available/unavailable callbacks from
HasSoftwareType when creating each category. StartMenuItemHighlightUnavailable
at 0x08080610 closes existing submenus without querying new inventory. Update
at 0x0807fda0 only handles the delayed version menu. AcceptClick at 0x080b5770
inserts purchased Data and dirties sale rows; it does not refresh Software's
callbacks. Reopening rebuilds the categories from current inventory. The existing
C++ launcher preserves this behavior; this slice changes only the walkthrough.
No Ghidra mutation or native runtime execution was performed.

## Checks and limits

The combined public contract passes Dev and ASAN/UBSAN. Installed content and
both retail resource layouts pass on macOS/Cocoa/Metal with dummy audio.
English/pseudo CPU-lesson captures show the row with Finance open. Exact checks
and limits are recorded in [progress](../../PROGRESS.md#t13a-combined-tutorial-sequence-2026-11-12).
Physical input/listening, the supplied missing-row failure, native raster/runtime
parity and other-OS
execution remain separate acceptance gates. The two retail layouts are resource
variants; executing both on macOS does not prove Windows or Linux execution.
