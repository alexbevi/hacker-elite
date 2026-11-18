# Installed second tutorial

Historical acceptance record. Its command-line startup/tutorial overrides are
retired; current launches use saved startup preferences and in-game controls.

## Checkpoint, 2026-11-13

L4b4d completes chapter two through the installed application with both retail
asset layouts on Linux. Actual purchases, the caught direct attempt, relay
connection, password recovery, file placement and mission submission produce
the expected saved result. Fresh login and tutorial replay retain that result.
[Metadata](installed-second-tutorial.json) records the inputs, facts, comparisons
and private capture/probe hashes. No game code, rule, catalog or save contract
changes in this slice.

Runtime code is 0559bcc, base 0.124.0/runtime v123/body 9. Executable SHA-256 is
f169bd732eed7cb3435f0c2dbebae255feaa4638653259447269834ace7c9b94.
The eighteen default providers retain gameplay SHA-256
0e54ea5804bab651882b16fc48d32f77250f4d9a10504e1134d25bc835d56de6.
The [native chapter-two ledger](tutorial-chapter-two.md) and
[combined sequence](tutorial-sequence.md) remain the behavior references.
This check executes the reimplementation, not the retail executable.

## Setup and controls

The historical [installed journey](installed-localized-journey.md#environment-and-launch)
requested tutorial replay. Xvfb :105 at 1024x768x24, SDL X11/software/dummy audio,
en-xa, localized layout and explicit DejaVuSans.ttf run in the separate
he-m14b2-comparison container. The executable starts from /tmp as ubuntu, without
a source mount. Generated pointer/key events enter the actual application loop.
No controller calls, test clocks, selected-rule replacements or state injections
perform the mission.

| Case | Assets and map | Disposable root |
| --- | --- | --- |
| linux-hack-observed | windows-linux, defcon | /home/ubuntu/l4-linux-hack-observed |
| macos-hack-observed | macos, original | /home/ubuntu/l4-macos-hack-observed |

macos means assets on Linux, not host macOS execution. Copy each earlier
chapter-one agent's active/retired/settings directories before starting. After
login and Gateway OK, release the selected task, use Skip to open the chapter
menu and choose Tutorial Two. Native chapter selection has no chapter-one
prerequisite. The existing mission is still present in both starting worlds.

| Sequence | Observed result |
| --- | --- |
| Mission and shop | Open the real mission and Test Machine. Visit Internal Services using the stored code and purchase Password Breaker v1 for 1500 credits. |
| Direct attempt | Launch the installed breaker and target UserID. The game's security mechanism disconnects the attempt; the saved test host ends with exactly one caught event. |
| Tracker and relays | Buy Tracker v2 for 600 credits and launch it. Select Gateway → InterNIC → Public Access → Internal Services → Test Machine through the map. The macos case also resets an incorrect route with Cancel and saves the corrected order. |
| Password and authentication | The second breaker finishes while connected. Click Proceed separately, then open the actual file server. Password recovery alone does not authenticate. |
| Copy | Launch File Copier and select Uplink test data. Memory initially has no copied file; a valid slot click commits the owned Data in slots 3..8. |
| Submission | Disconnect, reopen the mission, Reply, attach the copied Data through the picker and Send. The localized claim and attachment are accepted by the selected default rule. |
| Completion | The mission disappears, completion/promotion mail arrives, the rating changes and the daemon returns to its chapter menu. The two final menu crops match in RGB after accounting for the moved window. |

## Input-driver corrections

An early attempt is interrupted when the runtime container exits with code 137;
its cause is not established and it is not an acceptance run. Later generated
steps expose three input requirements. None establishes a game defect:

- Wait for a visible lesson transition before sending another Next. Short fixed
  delays can leave the input sequence ahead of the presented tutorial. OCR of
  saved frames identifies the stale caption; later input waits on the window.
  OCR assists the driver and is not part of the engine or a substitute for the
  saved-result checks.
- Right-click to release the picked-up File Copier after placing the file.
  Otherwise its icon follows the pointer over later controls. The Linux run
  finishes its closing narration after this ordinary input correction.
- Move the Tutorial Daemon when it covers a map marker. In the macos world it
  covers Internal Services. Dragging from 200,400 to 400,500 exposes that marker.
  Cancel resets the earlier incorrect route, then all four remote markers are
  selected in the prescribed order. A low-confidence OCR stop near the closing
  narration is completed with inspected Next clicks.

The live trace continues during inspection. A preliminary run left at the
password screen is caught again and is excluded. The accepted runs each retain
exactly one caught event from the intended direct attempt. No engine timing,
trace policy or success outcome is changed to accommodate the driver.

## Saved result and replay

Installed session-storage-probe --load checks the records written by the game.
Both completed worlds have:

- Balance 900, loan 3000 and three bank logs. The two purchases cost 2100 total;
  the native training mission pays zero.
- Password_Breaker v1, Trace_Tracker v2 and the copied Uplink test data. The Data
  is size 6, version 1, unencrypted and uncompressed.
- No remaining mission or queued outgoing mail; Uplink score/rating 2 and the
  welcome, mission-completed and promotion messages. Narration alone does not
  establish these consequences.
- The remembered Test Machine code, one caught event and a disconnected local
  route. The macos case also retains the saved five-host relay route.

A fresh process without the flag opens Finance, Memory, Status and both result
messages through their real controls. All inspected probe fields match the saved
result except date, generation and storage metadata. Independently comparing
the complete decoded body-9 state before/after this reopening finds only date,
generation and world_next_update changed: twenty of twenty-three state fields
match exactly, including RNG, credentials, files, mission, mail and bank facts.
The records are validated by the installed reader before that comparison.

A third replay process starts the chapter-one welcome in each
completed world. Normal restore has no task-row pixels. Replay recreates 113
white title pixels and 887 blue allocation pixels in 335,23,100,10; both welcome
bodies contain 1473 bright pixels in the recorded crop. Replay admission leaves
active file bytes/mtimes unchanged, and the final saved probes again differ
only in date, generation and storage metadata. This starts a new transient
tutorial context; it does not reset the completed world.

All six acceptance application processes exit zero through F12 with empty logs
and retired directories. No game process remains running. Original source
HEAD/status and 153 input hashes remain unchanged, as do sixteen original retail
archive sizes/hashes. Captures, agents and input/OCR helpers stay outside Git.

This evidence-only slice needs no rebuild or dummy test suite. It establishes
the named default-rule journey with generated input on Linux. Custom gameplay
through the installed app, chapter three, physical/IME input, listening/intro
continuity, the original missing-row report and remaining platform/native-parity
gates remain separate. Next is installed chapter three, then the custom-rule
consequence check. Keep both plans active.
