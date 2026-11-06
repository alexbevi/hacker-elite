# Installed retail Desktop navigation

M14b4 exercises the supported Desktop on the installed Linux application with
Linux/DEFCON and macOS/ordinary resources. Both use reference English and the
unmodified default pack. [Metadata](retail-desktop.json) records commands,
observations, capture hashes and persistence checks. No production code, script,
catalog, dependency or saved-state contract changes.

## Setup

Use the [M14b3 installation and environment](retail-onboarding.md): Ubuntu
24.04.5 x86_64, SDL 3.4.18 x11/software/dummy and Xvfb 1024x768x24 without a
window manager. Each run starts from `/tmp`. Xdotool sends pointer and keyboard
events through the actual application loop. The installed build at `2721812`
still uses base 0.58.0/runtime v58 and the same resolved gameplay identity.

Copy each M14b3 case's active/retired/settings directories into a new disposable
root. Keep its originals unchanged. Use the same variant, assets, ICU data and
installed default pack arguments, replacing only those three writable paths.
No custom/fast providers or direct frontend calls are used. Session probes only
read records written by the UI. The macOS resource case runs on Linux; it is not
a Cocoa result.

## Navigation checked

After login and the welcome-back OK, exercise the following controls. Coordinates
refer to the application's 1024x768 logical window. Allow default reveal and
movement to finish before inspecting text. Dismiss modal notices through their
Close button at `(512,374)` before continuing.

| Flow | UI actions and observed result |
| --- | --- |
| Hardware and layout | Hardware `(72,738)` shows 60 GHz CPU, bandwidth 1 Gq/s, memory 24 Gq, no devices/upgrades. View Gateway `(870,657)` shows the gateway artwork and installed components. Overlay Close `(972,58)` returns to the pane. |
| Memory | `(99,738)` shows capacity 24, File_Copier at slot 14, File_Deleter at 15 and Tutorial occupying 17..20. |
| Status | `(126,738)` shows registered Uplink rating, neutral Neuromancer rating and no criminal record. |
| Software | `(28,725)` opens categories; hover File Utilities `(55,583)` to see Copier/Deleter v1.0. Clicking Copier `(175,583)` reports Software unavailable. Execution remains unsupported. |
| Expanded map | Click the compact map, zoom in/out, append the public server, Save, Reset and Load. The route disappears on Reset and returns on Load. Connect reaches the public-server About page; OK opens its menu. |
| Disconnect | Compact-map Disconnect `(870,166)` shows the gateway disconnected page; OK `(320,390)` returns to Links. |
| Finance and bank | Finance `(153,738)` shows the current 3000-credit account. Click its row `(850,294)`, wait for dial completion, then View Account `(210,140)`. Owner/number match the saved account, balance and loan are 3000, APR is 20%. OK returns to the five-option menu. Loans reports Bank page unavailable. |
| Quick links | After disconnecting, the public-server Links row `(210,211)` dials and opens About. The Test Machine row `(210,151)` reports Destination unavailable and retains the gateway page. |
| Mail and Reply | Mail notification `(1006,738)` opens the welcome message with headers, body, links and credentials from the disposable profile. Reply `(870,710)` opens the composer with sender, subject and quoted-subject prefill. |
| Contact/file pickers | Click To `(750,217)` and select the mission contact. Click File `(850,690)` and select File_Copier from the slot-ordered list. Its metadata attaches slot 14; file transfer remains unsupported. |
| Retained draft | Enter the synthetic subject/body recorded in metadata. Send reports Mail sending unavailable and retains the draft. Replace the composer with Hardware and reopen New Mail `(180,738)`; the fields and attachment remain. F12 saves and exits with status 0. |

The expanded map's control row is at y=581: zoom in x=232, zoom out x=157,
Save x=45, Reset x=490, Load x=100 and Connect x=565. Select a location at its
actual marker, derived from the saved host coordinates. These generated worlds
put the public server at `(380,330)` for Linux/DEFCON and `(556,422)` for ordinary
resources. Coordinates are case observations, not constants for future worlds.

## Restoration, logoff and deletion

Start a fresh process for each case. Login and open New Mail. The entered draft
and File_Copier attachment reappear. Click the HUD logoff control `(9,10)` while
the composer is open. The app returns to login and the read-only session probe
confirms that logoff saved the same draft. Login again, open the welcome mail
and click Delete `(970,710)`. Its notification disappears. F12 saves and exits
with status 0.

Independent probe comparisons establish the following for both cases:

- Navigation, logoff and final exit retain the expected recipient, subject,
  body and attachment slot 14. Send has not dispatched or erased the draft.
- The welcome message remains through navigation/logoff and is absent only
  after Delete. The initial mission remains unchanged.
- The saved route remains localhost -> public server. The final live route is
  localhost and connected=false after the explicit disconnections.
- All inspected world fields other than generation, clock, saved route, draft,
  messages and storage metadata match the M14b3 baseline. This includes RNG,
  hosts, account, gateway/software, ratings, links and mission data.
- Generations increase across navigation, logoff and exit. Default autosaves
  also run during the longer navigation check; no fixed total is assumed.
- Onboarding checkpoint bytes/mtimes and all original M14b3 records stay
  unchanged. Both application processes per case exit with status 0, their logs
  are empty, and retired directories stay empty.

The original source HEAD/status and all 153 captured source hashes remain
unchanged, as do the 41 original retail input hashes, sizes and nanosecond mtimes.
Private records, assets, screenshots and event helpers remain outside Git.
The owned comparison container is stopped after verification.

## Limits and next check

These checks accept the named navigation paths with default rules and retail
resources. They do not establish native raster/timing/audio parity, arbitrary
routes and saved worlds, fault recovery, or every control state. Existing focused
contracts retain those explicitly tested boundaries. Software tasks, bank
mutations, unsupported destinations, sending/transfer, mission execution and
full simulation remain unsupported. No new Ghidra/native-execution claim follows
from this verification-only slice.

Next, run the installed default onboarding and Desktop journey in en-xa with
the explicit fallback font and localized layout. Cocoa full-flow, Windows/MSVC,
hosted CI, physical/IME input and audible output retain separate acceptance gates.
