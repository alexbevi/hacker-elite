# ScummVM source reference

The original checkout, `/Users/alex/Workspace/scummvm-uplink`, is read-only.
Hacker Elite does not need it to build or run. The ported source families are
implemented; future imports must still preserve attribution and check drift.
[STATUS](STATUS.md) records remaining acceptance and further game development.

## Baseline and later imports

The original capture was taken on 2026-11-01, branch `uplink`, at
`156591e135ce2a5c840f91b4398f46c16b8bbb80`.
[source-manifest.json](source-manifest.json) records the inspected paths, hashes
and Git status, including 15 modified tracked files and five untracked files.
Those were working-tree bytes, not just HEAD. The captured pending work included
mail views, notifications, scrolling text, date formatting and tests. These
counts describe that capture, not the current source checkout.

[Dated source comparisons](source-revisions/) record later inspected/adopted
inputs. The initial manifest remains immutable. The per-slice import diary and
exact checks are retained in [Git history](STATUS.md#historical-checks).
Keep the manifests/comparisons, source notices and [NOTICE](../NOTICE); removing
completed plans does not remove copied-code attribution.

Before another import:

1. Inspect source HEAD, status and the affected working-tree files, including
   pending/untracked inputs. Do not commit, discard or stash source changes.
2. Compare affected bytes against the original manifest and relevant dated
   comparison. Record a new dated comparison when adopting later source work.
3. Retain copyright/license notices and identify the adapted source in NOTICE
   when needed. Replace ScummVM services at their boundaries, without a Common
   compatibility layer.
4. Verify behavior independently in Ghidra. Source code locates the question;
   it does not prove native parity. Apply [current ownership](script-boundary.md):
   rules/data to Lua, UI/UX and mechanisms to C++, display text to catalogs.

## Source families and standalone owners

Source names below are relative to `engines/uplink`. This maps ownership rather
than preserving the old source feature limits. New task/mail/mission rules now
extend beyond that baseline; [the rule registry](runtime-inventory.md#selected-behavior-registry)
links their current C++/Lua owners, tests and native evidence.

| Source family | Standalone owner and contract |
| --- | --- |
| uplink, menu_controller, main_menu, interfaces/main_menu | [Application loop](../src/app/main.cpp), [Frontend](../src/app/frontend.cpp), SDL lifecycle and checked navigation. Engine/OSystem/plugin/detection/module.mk integration is replaced. |
| resources, gateway_defs, tiff, image | [Resources](../src/resources/resources.cpp), [TIFF](../src/resources/tiff.cpp), explicit retail variants and ordered/loose precedence. [Mount evidence](evidence/resource-mounts.md). |
| fonts, text, theme | [Fonts](../src/ui/font.cpp), [layout](../src/ui/text_paragraph.cpp), [theme](../src/ui/theme.cpp), native metrics plus bounded Unicode shaping/fallback. [Text evidence](evidence/text-rendering.md). |
| button, animation_manager, cursor; shared interface/dialog/scroll/dialler helpers | [Controls](../src/ui/button_manager.cpp), [dialogs](../src/ui/message_box.cpp), C++ input, rendering, motion and callback lifetime. [Pointer](evidence/login-pointer.md), [scrolling](evidence/scroll-bar.md). |
| login, profiles, onboarding/registration/gateway interfaces | [Login](../src/app/login_screen.cpp), [Frontend](../src/app/frontend.cpp), [profiles](../src/profiles/profile_directory.cpp); C++ UX with selected initialization and validated storage. [Restart audit](evidence/onboarding-session-audit.md). |
| game_date, game_session, session_save | [GameSession](../src/game/game_session.cpp), [state](../src/game/session_state.cpp), [records](../src/game/session_record.cpp); session clock/RNG, selected rules and canonical saved world. [Storage](evidence/session-storage.md). |
| audio and ScummVM WAV/UniversalTracker services | [AudioOutput](../src/audio/audio_output.cpp), static MikMod UN05/WAV decoding and C++ music/cue ownership. [Decoder](evidence/un05-decoder.md), [output](evidence/audio-output.md). |
| desktop, HUD, map/routes, gateway/remote/local inspection and bank interfaces | [Desktop](../src/app/desktop.cpp), C++ panes/views with selected game permissions and outcomes. [Connections](evidence/desktop-connection.md), [runtime rules](runtime-inventory.md). |
| Email interfaces and pending-at-baseline text helpers | [Reader](../src/ui/mail_reader.cpp), [composer](../src/ui/mail_composer.cpp), [picker](../src/ui/mail_picker.cpp); selected mail rules supply candidates, C++ validates publication and presents results. [File selection](evidence/mail-files.md), [mail rules](evidence/mission-mail.md). |

Native retail-save import remains unsupported. Porting the source did not
implement the entire original game; see [future work](STATUS.md#further-game-development).

## Native reference

The imported architecture identifies project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, language `x86:LE:32:default`, compiler `gcc`, image base
`0x08048000`, imported-file SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
These are expected reference identities, not proof of a current connection.
Verify live identity using [the Ghidra workflow](../.agents/skills/ghidra-uplink/SKILL.md).
Host OS and retail resource variant are independent.

[UPLINK-ARCHITECTURE.md](../UPLINK-ARCHITECTURE.md) retains native anchors,
resource identities, execution order and historical ScummVM mappings. Source
links resolve into the sibling checkout. Imported implementation/test claims
remain scoped to ScummVM unless a standalone mapping explicitly replaces them.
