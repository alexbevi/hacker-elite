# Public-server About page and acknowledgement handoff

L1c1 retires this historical About provider API. [C++ About ownership](cpp-public-server-about.md)
records the current owner, catalogs, embedded lifetime and compatibility.


M8b1 opens the first public-server page after acknowledgement and supplies its
native title/body/OK presentation through selected Lua/catalogs. The next menu
destination remains explicit unavailable feedback until M8b2. No world, profile,
first-time preference or audio operation is added.

## Native evidence

Read-only queries verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 analyzed
functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded. Doctor retains its known basename/path mismatch;
exact-path metadata/options/function queries verified the program and behavior.
No Ghidra mutation was made. The retail executable hash matches this identity.

| Native anchor | Address | Adopted observation |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkPublicAccessServer` | `0x08161640` | Generates Uplink/About us, exact body, next page 1 and OK. Generated world/computer creation is not imported. |
| `MessageScreenInterface::Create` | `0x080a5400` | Passive title/subtitle, passive 400x245 body at 50,120, 2000-ms reveal and 40x20 OK at 300,370. No mail-to-self control for this generated page. |
| `MessageScreenInterface::ReturnKeyPressed` | `0x080a5890` | Routes immediately to next page 1, independently of reveal completion. |
| `MessageScreenInterface::Click` | `0x080a59e0` | Parses the native internal control name and routes the same next page. Standalone uses a stable control ID and owned intent. |
| `RemoteInterfaceScreen::DrawMainTitle` | `0x080af550` | Clip at 80,60,350x25; MenuText, font 7, x and y+5+h/2 baseline. |
| `RemoteInterfaceScreen::DrawSubTitle` | `0x080af4a0` | Clip at 80,80,350x20; DefaultText, font 6, same baseline rule. |
| `EclRemoveButton` | `0x081790e0` | Clears matching highlight/click/edit state and removes matching animations before deleting a control. |
| `EclUpdateAllAnimations` | `0x08178a20` | Missing controls cannot receive retained animation callbacks. |
| `ScriptLibrary::Script32` | `0x0805fce0` | Generates a world before pickup audio and old-UI removal. Source-owned direct About navigation is a deliberate different boundary. |

The extracted About body matches the generator string byte for byte: 541 ASCII
bytes, including paragraph breaks and double spaces. `Uplink`, `About us` and
`OK`/its identical tooltip are also native values. These become five qualified
catalog entries, with translator context and authored pseudo-locale text.
The body retains native text-button wrapping, x+10/y+10 baseline and 15-pixel line
step through the existing verified text renderer. Font roles reuse the pinned
7/8/12-point startup set; no new rasterizer or font family is introduced.

## Source and standalone mapping

The [source record](../source-revisions/2026-11-03-public-server-about.json)
compares public-server/remote pages, first-loading, controller/MainMenu and the
engine loop with the original inventory at clean inspected source HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. The source calls menu.update, consumes
its request, then updates button animations. Its controller opens About directly
without implementing native Script32 world generation. Standalone adopts that
UI-only destination, consuming after the active loading update and preparing the
selected candidate before removing loading. Failure leaves loading and Return
usable with common feedback, without an automatic retry loop or default fallback.

The source preloads all three menu images before first showing About. Standalone
About consumes none of them, so those reads are deferred to M8b2's actual menu
consumer. This changes the failure boundary for missing menu art deliberately;
it does not claim that menu loading has already migrated. No source Interface/
RemoteInterface hierarchy, World/Computer model or Common services are copied.

[Frontend](../../src/app/frontend.h) owns login, loading or About plus its view.
The loading behavior's new `request_public_server` host stages one owned intent
per invocation. Explicit successful nil commits it; failed calls commit no new
intent, and owner cancellation discards pending intents. Input callbacks return before replacement. Queued
input handled before handoff is not replayed into About. Return to login uses
the existing source extension, reinitializing fields/help/roster without writes.

[PublicServerAbout](../../src/ui/public_server_about.h) owns one selected VM,
controls, caption and dialog/tooltip state. C++ supplies fixed page geometry and
rendering; default Lua chooses scoped catalog IDs, 2000-ms reveal and menu policy.
Its exact start/activate exports stage one present, menu intent or message per
call. Preparation validates text/glyph/layout and tooltip presentation before
page publication. Tooltip validation registers no bar and starts no animation.
Failed calls discard staged effects, stop the VM/caption and preserve accepted
visible content with common feedback. No custom failure runs default policy.

Reference English keeps native rectangles/fonts/colors/baselines. Other catalogs
use measured Unicode layout/fallback and whole-grapheme reveal, rejecting unusable
regions. Body prefixes retain their selected provider/locale and full-layout
baseline rather than performing new catalog lookup. The view clears its whole
canvas, draws no old scene or login art and retains its renderer/font lifetimes.

Mouse-up, Return and keypad Enter invoke selected activate, even while revealing.
Escape has no action. Default activate requests the next menu; the current
consumer shows authored `public-server.menu.unavailable` and keeps About usable.
This temporary destination feedback is not native behavior or successful menu
navigation. The engine-owned Return control stays available after provider errors.

Base `0.11.0`/runtime v11 add the handoff/About features, behavior/script and six
catalog IDs. Lua/numeric patches, script API 1 and dependency/toolchain pins are
unchanged. No persistent state schema is added. The
[pack guide](../CONTENT_PACKS.md#implemented-m8b1-public-server-about) records exact
exports, hosts, scope/range limits, suppression and compatibility contracts.

## Checks and limits

The loading/controller contract now reaches About after strict acknowledgement
equality, checks its blank/intermediate/full body, early Return, OK and fresh
login. The new About contract checks native geometry/text, 2000-ms completion,
foreign-window keys, Escape, Return/keypad Enter, release-position OK and owner
cancellation. It proves that pre-handoff queued input is not replayed and failed
candidate preparation retains loading without calling default About.

Custom checks cover French catalogs, combining graphemes, frozen script source,
retained VM state, suppression, late presentation/callbacks, scoped messages,
module/metadata/host/result/budget/layout/glyph/tooltip errors and staged rollback.
Failed actions retain accepted text and deliver no menu intent. Failed/duplicate
loading handoffs deliver no destination. Pseudo-locale presentation/reveal/drawing
and unchanged disposable profile bytes are checked. The app driver separately
proves that an unused About module does not execute during ordinary login.

Installed/native results and captures are recorded in [historical slice log](../STATUS.md#historical-checks).
These checks do not establish original-runtime raster/timing parity, audible
behavior, whole-language typography, native world generation, menu/registration
completion, profile persistence or other-platform execution. Retail assets and
captures remain outside Git.
