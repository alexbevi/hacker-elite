# Chapter-one acceptance

T5a, 2026-11-10. The selected default tutorial reaches the chapter menu through
the actual Desktop controls, including missing or deleted mail and missions.
The installed-content replay also accepts separately supplied retail resources.
Physical walkthrough acceptance remains T5b. Field-layout recovery found the
sender/subject mismatch below; the corrected v3 binding now uses the sender.

## Native reference

Read-only Ghidra checks identify project `/Users/alex/Uplink.gpr`, analyzed
program `/Linux/uplink.bin.x86`, language x86:LE:32:default, compiler gcc and
base 0x08048000. Imported and on-disk SHA-256 agree:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads retain saved revision `1792877132011:770c9b27:3`, unsaved false. Manager
status/instances identify PID 9614. Doctor retains its basename/path mismatch;
exact-path MCP project/options/function reads succeed. No Ghidra mutation or
native executable run was performed.

Fresh `Tutorial::RunTutorial1` at `0x080e14f0` establishes these branches.
The [selected rule](tutorial-progression.md) uses the corrected sender mapping.

| Entry | Native decision | Desktop replay |
| --- | --- | --- |
| 1.22 | First mail from Uplink public access system requires opening Mail. Otherwise the generic mail narration allows Next. | Missing/different sender takes the generic branch; changing only the subject retains the read-mail gate and hint. |
| 1.23 | No remaining mail redirects to 1.24. Other remaining mail still receives the welcome narration. | Delete the welcome mail through MailReader; separately retain a message from another sender. |
| 1.25 | Only the first mission with employer Uplink enters the mission-reading gate. Otherwise redirect to 1.28. | Missing, different-employer and removed-before-entry missions skip the gate. |
| 1.29 | Return to the chapter menu. | Every route reaches the actual chapter controls. |

The existing qualified SessionText references replace native English comparisons.
C++ supplies the first-mail sender/mission employer and pane state; Lua owns all
lesson decisions. No new provider, host, catalog key or persisted field is added.
Base 0.99.0/runtime v99 version the changed argument meaning through
tutorial-progression-v3. Hints and primitive types/arity stay fixed.

### Sender mapping correction

The T6a1 Script33 read prompted a field-layout cross-check. Fresh
`Message::SetFrom` at `0x081630f0` writes the inline sender at offset 0x90;
`Message::SetSubject` at `0x08162f70` writes the owned pointer at offset 4.
RunTutorial1's comparison at mail offset 0x90 is therefore the sender, not the
subject stated in the earlier recovery. Script33 sets that sender to Uplink
public access system and the subject to Welcome to Uplink.

The v98 binding and provider used subject.key and session.mail.welcome.subject.
The ordinary tour passed because both fields had their expected defaults, while
the changed-subject fixture asserted the wrong native branch. A new changed-sender
regression failed on that implementation before the correction.

The C++ v3 binding now passes the actual from.key. Default Lua compares
session.mail.welcome.from. Headless and Desktop replay checks distinguish
changed senders from changed subjects. A localized-sender check preserves
reference identity. A custom provider echoes the reference before and after a
sender change, checking
that C++ neither caches nor classifies it. v1/v2 manifest requirements reject;
the installed custom example declares v3 and base 0.99.0. A retained v98 save
reopens under current selected rules without rewriting profile/session files.
No tutorial cursor or persistent schema migration is introduced.

The remaining first-mission field was cross-checked too: Mission::SetEmployer
at 0x08105500 writes offset 0x20, matching RunTutorial1's employer comparison.

## Map Close visibility

The Gateway route leaves Links behind the expanded map. An earlier replay
assertion sampled only the top of the Close halo and wrongly required that
pixel to pulse on every remote page. Fresh native reads establish why it does
not pulse with Links underneath:

- `LinksScreenInterface::Create` at `0x0809f8e0` registers every reserved row.
  At 1024×768, their rectangles are x30, y145+15*i, width600, height14.
- `LinksScreenInterface::LinkDraw` at `0x080a0e20` calls `clear_draw` before
  checking whether the row has data. Empty slots therefore paint too.
- `clear_draw` at `0x08052ae0` fills the rectangle with Background.
- `WorldMapInterface::CreateWorldMapInterface` at `0x08085290` replaces map
  controls, leaving Links registered. Large-map creation at `0x08083520`
  registers its Close icon to the right of Connect.
- `EclSuperHighlight` at `0x08179840` sends its halo to the back through
  `EclButtonSendToBack` at `0x08178190`. `EclDrawAllButtons` at `0x08179480`
  traverses the list in reverse, so the row clears paint after the halo.

This control-flow/geometry inference predicts an obscured top edge, with
exposed side pixels at the one-pixel gaps between rows. The replay checks both
the covered top and the pulsing gap, while Cancel stays unhighlighted. With
the restored welcome page underneath, the top still pulses. No production draw
order changes were needed. A captured native OpenGL frame has not verified the
inference. Mission Close retains its separate [panel occlusion](mission-details.md#mission-close-hint).

## Checks and limits

[The replay](../../tests/tutorial_replay.cpp) uses the real shared task registry,
selected CPU/tutorial rules, panes, notifications and maps. It covers:

- Seven mail/mission branch scenarios, with full encoded-world comparison against
  the declared fixture edits and actual MailReader deletion. Mission removal
  is injected before its gate; mission abandonment is still unsupported.
  Saved bytes and modification times remain unchanged.
- Complete default chapter one from restored Desktop and Gateway Setup Yes,
  including live CPU rows, hint pixels, movement, priority controls and final menu.
- Installed custom Tutorial launch through Software Other with its distinct
  Finance objective and selected custom CPU policy. This tests replacement,
  not native default behavior or L3 durable recurring-gameplay acceptance.

The default CTest mode uses authored resources. Optional `--retail` runs those
three launch routes with installed base/ICU/examples and the supplied resource
variant. It loads the real world mask and preserves the initializer's CPU speed.
Profiles live in temporary directories. Synthetic missing-art mutations and
fixture branches remain in CTest mode; retail inputs are read-only.

Local runs passed on Intel macOS with both macOS six-archive and Windows/Linux
ten-archive datasets using SDL Cocoa/Metal and dummy audio. Both sets' archive
sizes/hashes remained unchanged. Installed application startup/close also passed
with empty temporary profiles/preferences for both resource variants. Those are
macOS executions, not Windows or Linux platform results. No personal save was
opened. The original ScummVM HEAD/status and all 153 recorded hashes match.

Computer Use is disabled in this session. T5b retains a physical default/custom
walkthrough and listening check. Scripted events/pixel assertions do not prove
physical input, all narration timing, native raster/audio parity or a whole
localized tour. The remaining tutorial chapters and migration gates stay open.
