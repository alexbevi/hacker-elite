# Tutorial chapter three

## Native contract, 2026-11-12

Fresh read-only recovery uses `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000 and imported/original ELF SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Saved revision is 1792877132011:770c9b27:3, unsaved false. Exact MCP identity
succeeds despite the manager's known basename/path doctor mismatch. No Ghidra
mutation or native execution is performed.

RunTutorial3 at 0x080dfd10 agrees with all 29 entries in
[the transition ledger](tutorial-steps.json). Steps 1..28 emit captions; step 29
runs the shared chapter menu. Next/latch writes marked inherit are preserved.
Steps 3, 11, 13, 17 and 20 reveal over 1000 ms; other captions use 3000 ms.
Step 6 highlights all four speed controls, and step 7 clears those hints.
Next only sets the latch; each eligible Tick advances once. Chapter selection
requires no earlier chapter completion. Skip returns to the menu; Close removes
the transient task. No world, mission, balance or RNG effect belongs to this tour.

HasCompletedCurrentSection at 0x080ddd40 proves these exceptional gates; all
other steps use the Next latch:

| Step | Gate |
| --- | --- |
| 2 | Actual remote host is Internal Services, 128.185.0.8. |
| 3, 11 | Same host and ComputerScreen object type 33. |
| 4 | Same host and remote interface type 4, the mission board. |
| 13 | Same host and exact ComputerScreen name Help/, including the terminator. |
| 17 | Same host and exact name Internal Services Main Menu. |
| 20 | Same host and remote interface type 32, the gateway catalogue. |

MenuScreen::GetOBJECTID at 0x0810fad0 returns 33; its constructor at 0x08110620
installs the MenuScreen vtable. Internal Services' main menu and all five Help
menus use that class. Thus steps 3/11 accept a Help menu as well as the main
menu, while step 17 accepts only the main menu. Help documents do not satisfy
those MenuScreen gates, and a child Help menu does not satisfy exact Help/.

## Standalone boundary

The selected base tutorial owns chapter-three entries, inherited flags, objective
predicates and narrative references under tutorial.future.*. C++ exposes published
semantic pages mission-board, help-root, help-menu, help-document and
gateway-catalogue in the existing invocation snapshot. Existing main-menu covers
the top-level menu. The [game entry](../content/runtime.md#game-entry) maps
committed Help roles and the gateway catalogue list and form to page tags.
Translated captions, pending navigation and raw widget identities are excluded.
Lua maps the three supported MenuScreen page tags to the native type-33 test.
No navigation, renderer, timer or generic object host is introduced.

The same public advance API adds select-future; defaults and explicit custom
providers receive it through the C++ chapter picker. C++ owns reveal durations,
speed-control hints and removal of temporary unavailable feedback. The feature
advances to tutorial-progression-v6 and runtime v120/base 0.121.0; seventeen
providers and body 8 stay unchanged. The opaque
chapter token remains transient. Restore/recreation begins at chapter one.

The default mission bank can remain empty: step 5 requires Next, not generated
work. Narration about payments, ratings, exchange and security does not grant or
implement those mechanics. T13 retains whole-plan default/custom/platform
acceptance; L3 retains its separate recurring-gameplay/save/restart proof.

## Checks and limits

The public progression/replay checks preserve all seven disabled-Next objectives,
wrong-host rejection, category versus document type 33, exact root/main-menu,
clock hints, native caption boundaries, custom selection and transient restore.
The real hack driver continues from chapter two into the actual board/Help/
catalogue tour with default, fallback, custom-market and custom-reward cases. The fixture
initializes the fixed computers through the selected pack. The check replays
background computer activity for each world update and verifies the gateway
and Internal Services [access log sequence](access-log-tracing.md#connection-login-and-disconnect-writes).
The encoded comparison then accounts for the advancing clock, RNG and logs.
No narrated payment, mission, rating or exchange is granted. Save/restart keeps
the actual hack result and drops tutorial state. These checks supplement the
independent native ledger and matched ELF text rather than generating an oracle
from the Lua implementation.

Dev/sanitizer and installed-content checks pass on Intel macOS. Both retail
resource layouts run through Cocoa/Metal with synthetic input and dummy audio.
English/pseudo final-frame readbacks show the complete final narrative, actual
catalogue and task rows.
No physical/listening, other-OS or native runtime/raster parity is established.
T13's combined sequence/custom consequence and T5b/L3/L4/M14 gates remain open;
both full plans stay in place.
