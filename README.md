# Hacker Elite

Debug logging is off by default. Use `-v` through `-vvvvv` for cumulative numeric
verbosity. `--debug` enables all components at level 1; combine a component list
with a verbosity, for example `./hacker-elite -vv --debug graphics,sound`.
Output goes to stderr, so `2>debug.log` captures it. `--help` lists the registered
components. See [debug logging](docs/DEBUG_LOGGING.md) for policy and Lua support.

A standalone C++ reimplementation of Uplink for Linux, Windows and macOS,
grounded in the original executable through Ghidra. Recovered rules run through
replaceable Lua providers, with display text in separately localizable catalogs.
See the [migration acceptance record](docs/migration-result.md) for current
behavior/source mappings and open local runtime checks. The
[current runtime inventory](docs/runtime-inventory.md) lists the 18 active rules,
their hosts, saved-state contracts and public examples.
The [installed localized journey](docs/evidence/installed-localized-journey.md)
checks onboarding, chapter one and fresh login/replay with both asset layouts on
Linux/X11. The [installed Desktop check](docs/evidence/installed-localized-desktop.md)
adds custom catalogs, navigation, mail and draft save/reload. Physical input,
audible output and wider acceptance remain open.
The [installed second tutorial](docs/evidence/installed-second-tutorial.md)
also completes the default training mission on Linux with both asset layouts,
retaining its file, rank and mail after reopening.
The [installed third tutorial](docs/evidence/installed-third-tutorial.md) visits
the board, Help and gateway catalogue while preserving that world.

During development, use native testing on the local macOS host only. Windows/
Linux execution, other architectures and hosted CI are deferred unless explicitly
requested; missing results do not block development or migration/tutorial
checkpoints. Keep the cross-platform build configuration. See the
[verification policy](ARCHITECTURE.md#development-verification).

The [accepted ownership](docs/script-boundary.md) puts game rules/data and
gameplay updates in Lua, and UI/UX flow and functional mechanisms in C++.
The current base 0.124.0/v123 runtime runs login help, navigation, profile UI,
startup routing, public-server pages, registration, gateway selection, explanation,
connection, initial loading, boot, the Desktop header/toolbar/notifications, both
maps, Desktop dialler, gateway layout, Hardware/Memory/Status panes, Software
launcher, Mail reader/composer, Finance pane, bank menu and Desktop navigation
in C++. Autosave, menu music and click feedback are also owned by C++.
The account view is C++, with selected Lua bank loan terms owned by the session.
A selected loan-interest rule now charges the supported account during shared
world updates and delivers localizable notices. Loan, inbox and saved deadline
publish together after C++ preflight. Canonical computer names come from a
host-free selected Lua query, independently of localized labels.
Links is C++, with selected Lua removal permission owned by the session. All eighteen
providers are game rules/data, including tutorial progression and CPU
cadence/allocation/work rules, remote authentication/permissions and the software
market catalogue/purchase rule. Tutorial v6 runs all three chapters from selected
Lua through read-only connection/page, file, task, route and live attachment
snapshots. C++ owns the chapter menu, reveal and hint binding. Chapter two's
automated walkthrough covers the actual hack and deferred mission result.
Chapter three visits the authenticated mission board, exact Help root and gateway
catalogue, then returns to the chapter menu. The tour preserves the supported
empty board and does not grant narrated rewards or perform gateway purchases.
See [the progression API](docs/CONTENT_PACKS.md#chapter-two-progression).
Internal Services' Mission list now opens a C++ board backed by saved available
offers, separate from assigned missions. Selected Lua supplies missing data and
viewing permission. Select an offer to reveal its public details; Exit BBS or
Escape returns to the menu. The default bank is explicitly empty. A
[custom example](examples/packs/org.example.mission-board/README.md) supplies
authored offers through the same API. Accept/Contact report unsupported; native
startup/recurring generation remains upcoming.
Internal Services' Help now opens all five native menus and 24 documents. C++
owns navigation, animated rows and the two-second text reveal; catalogs own
headings, documents, controls and tooltips. Return leaves a document immediately;
Escape does not navigate Help. Localized pages use measured, bounded layouts.
The six Mail this to me controls deliver complete documents to the inbox,
including during reveal. Repeated clicks create new messages and preserve the
composer draft. Saved receipts use localizable references and a separate raw
sender fact. Run `ctest --test-dir build/dev -R '^help-page-contract$'
--output-on-failure`. See [the Help contract](docs/CONTENT_PACKS.md#internal-services-help).
Selected Lua now supplies gateway catalogue order and trade-in quotes, with
gateway names/descriptions in catalogs. The native defaults and a custom
[80-percent trade-in example](examples/packs/org.example.gateway-catalogue/README.md)
use the same API. Gateway upgrades opens the authenticated C++ catalogue with
ten rows, selectable thumbnails/stats/descriptions and live affordability.
Close or Escape returns to Internal Services. Translations use measured layouts;
Upgrade reports unsupported. Purchasing and dynamic definition discovery remain
unsupported. Run `ctest --test-dir build/dev -R '^gateway-catalogue(-page)?-contract$'
--output-on-failure`.
See [the catalogue contract](docs/CONTENT_PACKS.md#gateway-catalogue-contract).
The selected Password Breaker rule and shared
credential query now drive installed tasks with scoped targets and checked
progress/RNG/code publication. Purchased Password Breaker launches its C++ window
and targets the UserID image, Name or Code field. Completion reveals and remembers the code;
Proceed separately authenticates. See [the rule contract](docs/CONTENT_PACKS.md#password-breaker-rule).
Remembered-code storage now supports multiple accounts per host, native key
replacement and version-6 saves. Older records reopen without inspection writes.
The selected Lua security rule now has session-owned trace/monitor candidates
and prepared caught effects. Body-6 saves preserve per-host caught counters;
versions 1..5 gain zero counters without inspection writes. Restore drops the
transient trace and disconnects. Targeting Password Breaker or authenticating as
admin now starts the shared Lua trace. Calendar updates advance it independently
of tasks; getting caught prepares and publishes the C++ disconnected screen with
its route, RNG and counters. Bounced routes add waiting hops. Purchased Trace
Tracker versions 1..4 now launch from Software > Security. Their C++ display
observes the same trace, with native captions, prediction, mute and CPU-row
recreation. Closing the tracker leaves tracing running. Non-test legal
consequences remain pending. The selected security rule now also owns the
read-only firewall permission for file targeting. The authenticated test machine now opens its
File Server page with real files/free space, scrolling and checked targets.
File Copier launches from Software / File Utilities. Select a remote file to
bind its source and download through the selected Lua work rule. C++ owns its
window, captions, movement, CPU row and conditional pickup. Closing removes the
task; hiding/recreating the view preserves its game counters. When ready, open
Memory and click a valid destination slot to store the current source metadata.
Local sources and authorized remote destinations use the same rule. Copied files
survive save/reload; the running tool does not. Mission Reply's File picker can
attach the owned copied Data, including after saving/reloading the draft.
Mail submission now uses the checked Send path below; remote access logs remain
pending. [The evidence](docs/evidence/file-copier.md)
records source lifetime, placement, numeric behavior and localization.
The selected `missions.file-copy` rule now evaluates recipient/body claims and
attached metadata without publishing effects. Its default follows native title
and encryption checks; [the custom example](examples/packs/org.example.file-mission/README.md)
requires version-2 uncompressed data. The query publishes no effects; live Send
delegates its acceptance to this selected rule. Run
`ctest --test-dir build/dev -R '^file-mission-contract$' --output-on-failure`. See [the API](docs/CONTENT_PACKS.md#file-mission-acceptance).
Selected `world.mail` now supplies routing and payment/rating/log/mail candidates
around that file result. Its messages keep employer/rank references for localized
display. [The training example](examples/packs/org.example.mail/README.md) changes
mailboxes, payments, scores and narrative through the same API. Run
`ctest --test-dir build/dev -R '^world-mail-contract$' --output-on-failure`.
Body 7 now preserves queued owned drafts/claims, score totals and localized
response references, plus the shared world-update cursor. Older records convert
in memory without writing files or guessing missing gameplay facts.
prepareWorldUpdate now stages recipient effects with security under the shared
world gate; commitSecurity validates and publishes that result once. The backend
checks use authored queues. Desktop now preflights notifications, local views and
cues before publication. Composer Send now uses that checked publication path.
Run `ctest --test-dir build/dev -R '^session-mail-contract$' --output-on-failure`.
Email Reply uses a stored raw sender independently of translated From text.
Selected initialization prepares missing sender facts for supported older/new
messages without inspection writes. Known saved senders remain unchanged.
Missing sender identities produce explicit Reply feedback while the reader
remains usable. See [the sender contract](docs/CONTENT_PACKS.md#raw-sender-facts).
Checked mail admission now prepares direct delivery, selected bounces or owned
recipient queues, with one-shot publication and save/reload checks. Send captures
visible fields and closes only after notification/UI preflight and accepted
publication. Failures retain the composer for editing/retry; custom provider
errors never fall back to default rules. Incoming player attachments remain
unsupported. See [the API](docs/CONTENT_PACKS.md#composer-send).
The [recurring acceptance](docs/evidence/recurring-interest.md) now compares native
and capped Lua interest across session/process restarts, including catalog-only
changes. The existing bank page and mail reader display retained and live loan/
notice changes. This closes the bounded L3 gameplay/save/reload/UI check locally;
current inventory, localization, physical/audio and platform gates remain.

The runtime supports login/roster operations, New User onboarding/boot,
engine-created checkpoint/session restoration, Desktop navigation/inspection and
mail reader/draft/picker operations, selected tasks and the test-mission Send
path. Other tasks/mission families, full simulation, bank transfers,
incoming player attachments and native save import remain unsupported.
Probes and synthetic checks can run without retail assets; actual game
presentation uses separately supplied retail data. The migration starts from the
ScummVM Uplink implementation, including its captured pending work. Original game
data is not included.

The gateway now stores owned file metadata in a sparse file bank. Memory,
software menus and draft attachments use that single inventory. Draft attachments
keep a copy even if their source disappears. Existing version-1 through version-8
standalone saves convert in memory; normal saves write version 9, which older builds cannot read.
Older interest schedules initialize in the opening candidate without back-charges
or inspection writes; known deadlines are preserved.
Remote banks now persist, with Lua defining the test machine's files. A one-time
file phase upgrades older worlds without replaying initialization, consuming RNG
or refilling existing empty/deleted banks. The selected software market now
prepares atomic purchases with file/HUD, debit and saved log effects. Its full
27-product/73-version catalogue and default/custom save/restart contracts work
through the C++ market. Connect to Internal Services, log in and choose Software
upgrades to select a product/version and purchase it. Memory and Finance display
the resulting state; Software uses the selected catalogue's localized names.
Exit Market or Escape returns to the authenticated menu. Purchased tools remain
unrunnable until their task slices. Older records gain empty logs without invented
history. File servers and file-transfer tasks remain upcoming.
See [the purchase contract](docs/CONTENT_PACKS.md#software-market-contract) and
[custom price/text example](examples/packs/org.example.software-market/README.md).
See [the file contract](docs/CONTENT_PACKS.md#gateway-file-bank-contract).
Run the focused storage check with
`ctest --test-dir build/dev -R '^file-bank-contract$' --output-on-failure`.
Run the headless purchase contract with
`ctest --test-dir build/dev -R '^software-market-contract$' --output-on-failure`.
Run the real login/purchase/default/custom UI contract with
`ctest --test-dir build/dev -R '^software-market-page-contract$' --output-on-failure`.

Internal Services now connects through the map or saved link. Its C++ UserID
form accepts the initialized agent account through selected Lua authentication;
known codes prefill the fields without logging in. Successful login opens the
main menu with Lua-selected permissions. Software upgrades opens the market;
Mission list opens the board. Other destination pages remain unimplemented and
report that explicitly.
Reconnect, disconnect and restore revoke the session's grant. See
[the contract](docs/CONTENT_PACKS.md#remote-authentication-and-permissions).
Run the synthetic default/custom checks with
`ctest --test-dir build/dev -R '^(world-authentication|internal-services)-contract$' --output-on-failure`.

The Uplink Test Machine now connects through saved links or a bounced map route.
Its welcome page leads to the shared UserID form and selected Lua authentication,
then the native three-option menu. File-server, log and console operations remain
unimplemented. Purchased Password Breaker and Trace Tracker use the shared
authentication/tracing owners described above. Run
`ctest --test-dir build/dev -R '^test-machine-contract$' --output-on-failure`
for default/custom rules, welcome/form/menu failures, direct/bounced tracing,
observer lifetime, caught counters and save/reload.
The file-server row projection has an asset-free contract:
`ctest --test-dir build/dev -R '^file-server-rows-contract$' --output-on-failure`.
The file-server screen and File Copier remain unfinished.

The [tutorial plan](docs/TUTORIAL_PLAN.md) covers all three native chapters.
To restart the tutorial after logging into an agent, launch with:

```sh
./hacker-elite --run-tutorial
```

The flag starts a fresh selected Lua tutorial once after the Desktop opens. An
unfinished boot completes first. It also works with `--play` or explicit `--login`
options. Closing the daemon does not restart it until the next flagged launch;
the request and lesson cursor are never saved. Replay keeps the agent's saved
world and uses the currently selected tutorial.

The visible chapter-1 daemon supports Next, Skip, chapter selection, Close and
pointer following. Left-click the title, then right-click to put it down, or
hold the title and drag, releasing to drop. Close and Yes/No boxes have fixed
placement.
Shared CPU dispatch advances the Lua rule, respecting pause.
The tutorial flashes the relevant controls, including the first running task
below CPU usage. Mission details open from the mission notification and support
Close and Reply. Reply prefills a claim draft. The mission Close halo is covered
by the panel under the recovered native draw order. Chapters 2 and 3 explicitly
report unavailable. Standalone saves from earlier builds can reopen if their
format, state and saved references are supported by the current installation.
Gateway Setup Yes starts the tutorial. To launch it from the Desktop, open
Software, move to Other, then select Tutorial. Version submenus use the selected
installed version.

Chapter-one automated acceptance covers restored entry, Gateway Yes and a
custom Lua tutorial launched through Software. It includes missing/deleted mail
and mission branches. Run the public fixture replay with:

```sh
ctest --preset dev -R '^tutorial-replay-contract$' --output-on-failure
```

To check installed content with your own macOS retail resources on macOS:

```sh
SDL_VIDEO_DRIVER=cocoa SDL_RENDER_DRIVER=metal SDL_AUDIO_DRIVER=dummy \
python3 tests/tutorial_replay.py build/dev/tutorial-replay-contract \
  out/dev/share/hacker-elite/icu/icudt79l.dat \
  out/dev/share/hacker-elite/packs/org.hackerelite.base \
  --examples out/dev/share/hacker-elite/examples/packs \
  --retail macos ./game-data
```

Use `--retail windows-linux /path/to/retail` for that resource layout, regardless
of host OS. This mode reads the retail archives and creates temporary profiles.
The default routes complete chapter one; the custom example checks its separate
Finance objective. Both resource layouts passed locally on Intel macOS with
scripted events and dummy audio. The native welcome gate checks the first mail's
sender; changed subjects and translated captions do not bypass it. A physical
walkthrough/listening check remains open.
The replay also checks rendered Tutorial text and its allocation bar beneath the
CPU meter. Set `HE_TUTORIAL_CAPTURE` to an existing directory to save BMP
checkpoints, including the CPU lesson with Finance open. The supplied missing-row
failure is not reproduced by these checks; its cause remains unknown.
[Evidence](docs/evidence/tutorial-chapter-one.md) records the exact scope,
including Links rows covering most of the map Close halo.

See [the API](docs/CONTENT_PACKS.md#tutorial-progression-chapter-1) and
[replay evidence](docs/evidence/tutorial-replay.md).

The combined walkthrough completes all three chapters on the same live Tutorial
task, using real desktop, shop, launcher, map, UserID, file-server, Memory and
composer controls with the selected session clock. It buys Password
Breaker and Trace Tracker v2, gets caught on the direct attempt, then completes
the three-relay hack, file placement and mission submission. Default English,
pseudo-localization and the custom software-market prices use the same C++ UI.
The test distinguishes download readiness, committed file possession, queued
Send and deferred mission completion, visits the real Internal Services pages,
then checks a fresh Tutorial after restore. A fourth case selects the training
mail pack: the same file earns 25 credits and rank Novice, shown in Finance,
Status and MailReader before and after restart. See
[custom gameplay acceptance](docs/evidence/tutorial-custom-gameplay.md).
The [installed custom-mail journey](docs/evidence/installed-custom-gameplay.md)
also checks that outcome through the Linux application window and a fresh login
with the pack selected. Its English response falls back within the en-xa UI.
The walkthrough checks the rendered CPU row with Finance open and Software both
closed and retained open. It preserves the corresponding menu state across
chapters. [Remaining acceptance](docs/tutorial-acceptance.md) includes the
unexplained missing-row report and interactive/listening/platform gates.

```sh
ctest --preset dev -R '^tutorial-hack-contract$' --output-on-failure
```

For installed content, use `tests/tutorial_hack.py` and
`build/dev/tutorial-hack-contract` with the same ICU/base/examples and optional
`--retail` arguments as the replay command above. Public checks generate synthetic
assets and temporary profiles. See [the chapter-two evidence](docs/evidence/tutorial-chapter-two.md#t11d-whole-hack-acceptance)
and [the combined sequence](docs/evidence/tutorial-sequence.md) for local results
and physical/native/platform limits. Set `HE_TUTORIAL_SEQUENCE_CAPTURE` to an
existing directory for optional English/pseudo CPU-lesson BMPs. The driver
accepts `--scenario custom-reward` for the focused mod case. Set
`HE_TUTORIAL_REWARD_CAPTURE` to capture its live/restored consequence views.

The [mission pane](docs/evidence/mission-details.md) reads the current mission's
producer-scoped text and attached host names. Abandon requires a second click
and then reports that its gameplay effects are unavailable.

After building, run its asset-free contract with:

```sh
ctest --preset dev -R '^tutorial-(progression|replay)-contract$' --output-on-failure
```

[The custom tutorial example](examples/packs/org.example.tutorial/manifest.json)
replaces the rule with a Finance objective and its own catalog. It is installed
under `share/hacker-elite/examples/packs`. These checks establish rule/state
behavior, not visible or audible tutorial parity.

From a built checkout, start the game with:

```sh
./hacker-elite
```

The launcher uses the development build and looks for retail files in
`./game-data`, relative to your current directory. If that directory is missing,
a native error dialog explains where to put the files; click **OK** to exit.
ICU and the base pack are found beside the executable. Saves, retired profiles
and settings use SDL's application user-data directory. No arguments are needed
for installed executables either. Windows uses `hacker-elite.exe`.

Use `--play` when supplying optional login settings such as `--locale` or
`--profiles`. `--smoke-test --play` checks game startup with these defaults;
`--smoke-test` alone remains the asset-free developer shell.

The message-box contract uses original synthetic fonts and strings. Run its
normal dummy/software check with `ctest --preset dev -R '^message-box-contract$'`.
To exercise the host window/renderer from the checkout:

```sh
python3 tests/message_box.py build/dev/message-box-contract \
  build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat \
  packs/org.hackerelite.base --native
```

The Windows contract executable has an `.exe` suffix. The test covers mouse
routing, callback teardown and reference/localized rendering; it does not add a
new game action. See [message-box evidence](docs/evidence/message-boxes.md).

Pointer checks use queued SDL events and synthetic resources, including resize
and letterbox conversion. Run `ctest --preset dev -R '^login-pointer-contract$'`,
or use the host window/renderer:

```sh
python3 tests/login_pointer.py build/dev/login-pointer-contract \
  build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat \
  packs/org.hackerelite.base --native
```

Live `--login` additionally needs each native sidebar/Proceed `_h.tif` and
`_c.tif` resource. `--login-preview` still needs only normal images. See
[pointer evidence](docs/evidence/login-pointer.md) for ownership and check limits.

Run `ctest --preset dev -R '^login-input-contract$'` for field input checks, or:

```sh
python3 tests/login_pointer.py build/dev/login-input-contract \
  build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat \
  packs/org.hackerelite.base --native
```

In live login, hover Name/Code or press Tab to select a field. Shift-Tab also moves
forward, Escape clears, and Enter/keypad Enter reaches the selected Proceed rule.
Code retains UTF-8 and draws one asterisk per grapheme.
Long values clip without shortening; unsupported glyphs, vertical overflow,
reserved/control text and values over the rendering byte limit are rejected while
retaining the old value and showing a localized Close box. During composition,
Escape cancels preedit first and Tab cancels before moving focus. Enter remains
with the IME until commit/cancel. The engine draws preedit; the OS owns candidate
lists. Reference Name blinks an underscore, Unicode Name has a vertical caret,
and Code has no committed cursor. Candidate anchors follow the drawn cluster edge.
See [input evidence](docs/evidence/login-input.md) and
[composition checks/limits](docs/evidence/login-composition.md). Queued-event
checks do not establish interactive IME behavior on every OS.

Live tooltips use existing catalog text, preserve native hover/clear timing and
reveal whole graphemes. The English strip keeps native wrapping/clipping;
localized bars grow upward for measured text. Passive controls and Tab preserve
the previous tooltip. Run `ctest --preset dev -R '^tooltip-contract$'` for the
focused checks. [Tooltip evidence](docs/evidence/tooltips.md) records ownership,
native mappings and validation limits.

Exit is owned by C++ and immediately requests close from either its icon or
label. The event loop stops before the next queued release and releases owners
through RAII. `login.exit`, `login-exit-v1` and the reminder example are retired;
packs cannot suppress Exit or insert a confirmation. Catalogs still own the
label and tooltip. Run `ctest --preset dev -R '^login-exit-(contract|window)$'`.
[Current evidence](docs/evidence/cpp-login-exit.md) records native mapping,
cancellation and lifecycle checks. Session save-before-exit remains separate.

C++ owns Proceed, New User and Options navigation. Proceed and Return snapshot
validated UTF-8 Name, without reading Code; loading validates profiles in explicit
storage. New User clears the tooltip and enters initial loading. Options remains
explicitly unavailable. Catalogs own labels and feedback; packs cannot intercept
these requests, rewrite Name or insert messages. See the
[current contract](docs/CONTENT_PACKS.md#l1b2-cpp-login-navigation) and
[evidence](docs/evidence/cpp-login-navigation.md). Run
`ctest --preset dev -R '^login-actions-contract$'` for focused checks.

Roster selection uses guarded Name/Code caption animation.
Run `ctest --preset dev -R '^field-captions-contract$'` for native timing, live
editing/Proceed prefixes, Unicode masks and owner-lifetime checks through SDL.
Use `--profiles` as described below to populate rows and resume compatible records.
[Field evidence](docs/evidence/field-captions.md) describes that boundary.

Live login state now has one screen lifetime. Closing or replacing that owner
cancels its input, captions and selected Lua instances; shared assets/content and
profile storage remain available for a fresh screen. The focused lifetime check is
`ctest --preset dev -R '^login-screen-contract$'`.

New User replaces login with a blank loading view. After the strict 2000-ms delay,
selected Lua reveals the connection caption over 1500 ms, followed by the local
computer/key and arriving server/lock. The server group moves into place over
500 ms, followed by the keypad, digit progression and acknowledgement caption.
After the acknowledgement delay, the About us page reveals its native message
over 2000 ms. OK or Enter opens the menu, whose two rows arrive over 500/1000 ms.
About Us returns to a fresh About page. Register as an Agent opens the complete
membership description. Cancel restarts the menu; Continue or Enter opens the
registration form. Done or Enter validates its three fields through selected Lua.
An accepted draft opens the gateway map, with eight city markers and help text.
Use `--world-map defcon` or `--world-map original` to choose its variant; DEFCON
is the default. Selecting a city writes a standalone onboarding checkpoint to the
existing `--profiles` directory before committing the choice. A duplicate name
or storage error leaves the map retryable. Successful publication locks the city
choice and opens the gateway explanation with its public-server artwork. Done or
Enter opens the scripted disconnect and gateway departure/arrival sequence.
The keypad dials 127.0.0.1, then the diagonal returns and gateway acknowledgement
reveals over 700 ms. After its strict 3500-ms delay, checked completion writes a
matching `.tmp` companion and advances the live checkpoint to connected. The selected
`.usr` stays unchanged. A failure retains the scene and Retry; Enter or keypad Enter
retries storage without replaying dialling. Successful completion prepares and publishes the session before entering the real
boot screen. Startup failure retains the connection and offers Retry without
rewriting the checkpoint. Return preserves saved files.
If connection assets fail to prepare, the explanation stays open. Close the error
and retry Done after restoring resources. If the explanation cannot open, Yes retries
the saved choice and No returns to login. Restore missing resources before retrying;
pack edits require a restart. Return discards the
in-memory draft, retains the saved checkpoint and rereads the roster.
A map loading error retains the form; close its error message to retry or use
Return to discard the draft. Registration itself only checks names and never
creates a directory. Publication needs filesystem hard-link support; use a
disposable local directory while migration is active. First-time settings and
supported sessions now persist through the checked stores described below.
Loading resource/catalog failure preserves Return and stops pending work.
Use `ctest --preset dev -R '^initial-loading-(contract|window)$'` for the timing,
translation, cancellation and retired-API checks. [Current loading evidence](docs/evidence/cpp-initial-loading.md)
records the initial status; [scene evidence](docs/evidence/loading-scene.md)
records diagrams/movement; [dialler evidence](docs/evidence/loading-dialler.md)
records progression/acknowledgement. [About evidence](docs/evidence/public-server-about.md)
records page handoff. [Menu evidence](docs/evidence/public-server-menu.md) records
option movement/navigation. [Membership evidence](docs/evidence/public-server-membership.md)
records the description, keyboard callback and Cancel boundary.
Use `ctest --preset dev -R 'public-server|initial-loading'` for those checks.
Registration uses the shared three-field Unicode/IME editor. Run
`ctest --preset dev -R 'gateway-connection|gateway-explanation|gateway-selection|registration|configured-input|login-input|field-captions'`.
[Registration evidence](docs/evidence/registration.md) records native rules,
byte bounds, custom replacement and the draft/storage boundary;
[input evidence](docs/evidence/configured-input.md) records password rendering.
[Completion evidence](docs/evidence/gateway-completion.md) records checked storage,
identity validation, explicit retry and the session dependency.
[Dialling evidence](docs/evidence/gateway-dialling.md) records keypad progression,
acknowledgement timing.
[Connection evidence](docs/evidence/gateway-connection.md) records disconnect,
movement branches and shared scene ownership.
[Explanation evidence](docs/evidence/gateway-explanation.md) records native text,
artwork, selected Done and post-publication failure/retry.
[Gateway evidence](docs/evidence/gateway-map.md) records map geometry, sampling,
selected replacement and the source/native boundary.

## Build requirements

Use CMake 3.28 or newer and a C++20 compiler. The configured compiler floors
are GCC 12, Clang/AppleClang 15 and MSVC 19.36, available in Visual Studio 2022
17.6. Ninja presets require Ninja 1.11 or newer. The Windows preset uses the
Visual Studio generator and does not need Ninja. CI pins CMake 3.28.4 and Ninja
1.13.2. These are project requirements; the compiler/OS coverage actually checked
is recorded in [PROGRESS.md](PROGRESS.md). Tests also require Python 3.10+
with its standard `zipfile`/`zlib` modules; use `-DBUILD_TESTING=OFF` for a build
without tests. Python is not needed to run the installed executables.

- On macOS, install Xcode or its Command Line Tools. The deployment target is
  macOS 13.0; the default build uses the host CPU architecture.
- On Windows, install Visual Studio 2022 with Desktop development with C++ and
  a Windows SDK. Use the `windows` preset below from PowerShell. Ninja presets
  also work from an x64 Native Tools command prompt.
- On Linux, install the compiler, CMake, Ninja, `pkg-config` and development
  packages for your display and audio backends. The Ubuntu 24.04 CI job lists its
  X11, Wayland, ALSA and PulseAudio packages in [build.yml](.github/workflows/build.yml).
  Without audio development packages, SDL can configure successfully with only
  disk/dummy audio drivers. Check its configure summary for the required backends.
  See SDL's
  [Linux build dependencies](https://github.com/libsdl-org/SDL/blob/release-3.4.18/docs/README-linux.md)
  for other distributions or additional backends.

## Configure, build and run

For Linux and macOS:

```sh
cmake --preset dev
cmake --build --preset dev --parallel
ctest --preset dev
cmake --install build/dev
```

The installed executable is `out/dev/bin/hacker-elite` on Linux and
`out/dev/hacker-elite.app/Contents/MacOS/hacker-elite` on macOS. Run that path
directly; macOS also supports opening `out/dev/hacker-elite.app` in Finder.
Close the window or quit the application to exit.

For Windows:

```powershell
cmake --preset windows
cmake --build --preset windows --parallel
ctest --preset windows
cmake --install build/windows --config Debug
& .\out\windows\bin\hacker-elite.exe
```

`release` selects an optimized Ninja build under `build/release`, installed to
`out/release`. `asan` enables AddressSanitizer and UndefinedBehaviorSanitizer on
the application, project libraries, probes and C dependencies including MikMod
with GCC/Clang, under `build/asan` and `out/asan`. Use the matching configure/build/test preset and install directory for each. For a
Visual Studio Release build, pass `--config Release` to build/install and
`-C Release` to CTest instead of using the Debug build/test presets.
Sanitizer builds need the compiler's sanitizer runtime and are for development.

Configure downloads SDL 3.4.18, miniz 3.1.2, libtiff 4.7.2, FreeType 2.15.0,
HarfBuzz 15.0.0, nlohmann/json 3.12.0, ICU4C 79.1, libmikmod 3.3.16 and Berkeley
SoftFloat 3e. It verifies the SHA-256 pins in [SDL.cmake](cmake/SDL.cmake),
[Miniz.cmake](cmake/Miniz.cmake), [TIFF.cmake](cmake/TIFF.cmake),
[FreeType.cmake](cmake/FreeType.cmake), [JSON.cmake](cmake/JSON.cmake),
[ICU.cmake](cmake/ICU.cmake), [HarfBuzz.cmake](cmake/HarfBuzz.cmake),
[MikMod.cmake](cmake/MikMod.cmake) and [SoftFloat.cmake](cmake/SoftFloat.cmake).
Lua/PicoSHA2 pins are recorded below. JSON is
header-only; the other dependencies are built
statically; no system library fallback is selected. Build products, downloaded
sources and installation trees stay under ignored `build/` and `out/` directories.
After the dependencies have been populated in a build directory, reconfigure
it without network access using:

```sh
cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=ON
```

A clean build directory needs the initial downloads. When a slice adds a new
dependency, configure once with `-DFETCHCONTENT_FULLY_DISCONNECTED=OFF`. Preserve
the populated dependency directory for offline rebuilds. Use `CMakeUserPresets.json` for local
compiler/SDK choices; keep it untracked. If configuring through a temporary
Python environment, select a persistent test interpreter with
`-DPython3_EXECUTABLE=/absolute/path/to/python3`.

## Shared tasks and CPU policy

T3a3a adds session-owned [TaskRegistry](src/game/task_registry.h) and headless
Tutorial dispatch through the selected Lua CPU and tutorial rules. Stable handles
survive list changes, while saving preserves live tasks and reloading drops them.
Relaunch starts the tutorial at 1.1. Direct Script43 launch and software-menu
installed title/version checks retain their separate native admission paths.
Run `ctest --preset dev -R '^task-registry-contract$' --output-on-failure` after
building. Its custom CPU/tutorial cases run through actual session dispatch.
T3b1 now connects Desktop observations and the monotonic SDL clock and supplies
the C++ daemon through `--run-tutorial`. Running programs appear beneath CPU
usage in the top bar. The arrows adjust each program's CPU share. Click a task
bar to reopen its window if the task is still running and its window is absent.
Tutorial's CPU caption uses `org.hackerelite.base:tutorial.ui.task.title`; catalog
contributors can translate it while the canonical task name remains `Tutorial`.
Gateway Setup **Yes** also starts the tutorial. Software **Other** launches the
installed Tutorial, including a chosen copy from its version submenu.
Build outputs are in `build/dev`;
`cmake --install build/dev` refreshes the runnable install under `out/dev`.

T3a2 puts CPU cadence, budget, allocation and work rules in selected Lua, backed by
[TaskCpuPolicy](src/game/task_cpu_policy.h). Default rules preserve recovered
100 ms eligibility, CPU-speed/10 budget, redistribution, deficit-only compensation
and strict work boundaries. C++ stages validated candidates and supplies precise
numeric operations, with no UI or
registry commands. Run `ctest --preset dev -R '^task-cpu-policy-contract$' --output-on-failure`
after building. The [public custom pack](examples/packs/org.example.cpu-policy/manifest.json)
favors the newest task, uses a 5 ms cycle with CPU-speed/5 budget and doubles work
through the same API. It installs under share/hacker-elite/examples/packs.
T3a2 raised base to 0.97.0 and runtime to v97, rejecting v96 saves
unchanged; translation-only packs remain gameplay-compatible.

T3a1's [ExtendedFloat](src/math/extended_float.h) uses hash-pinned Berkeley
SoftFloat 3e for finite binary80 operations. The new CPU context exposes bounded
per-invocation numeric references, preserving intermediate precision until an
explicit double store. Standard integer arithmetic and per-thread modes avoid
host long double/rounding dependencies. Existing compiler floors and C11/C++20
requirements stay fixed. No system SoftFloat package is needed; its complete
license installs in shared and macOS bundle paths.

`ctest --preset dev -R '^extended-float-contract$' --output-on-failure` checks
exact rational arithmetic and, on supported x86 GCC/Clang hosts, an independent
x87 oracle. The retail ambient FPU mode remains unmeasured. These headless checks
do not establish visible or persistent recurring gameplay. See
[registry evidence](docs/evidence/task-registry.md),
[CPU policy evidence](docs/evidence/task-cpu-policy.md) and
[the numeric ledger](docs/evidence/task-arithmetic.md).

## Lifecycle checks and installation

Without live login, `--smoke-test` creates the window and renderer, presents a
frame, then queues a window-close request through the normal event loop. CTest
runs this mode with SDL's dummy video/software renderer and a ten-second timeout.
This checks startup, event handling and teardown without needing a display server or assets.
It does not establish native visual or game behavior parity.

Run the installed executable from a directory outside the checkout to check its
independence. Pass `--smoke-test` for an asset-free lifecycle check, or run
without arguments from a directory containing `game-data` to start the game.
Installation includes the application and project/SDL
license notices. The probe and its miniz/libtiff/project notices install under `bin/`
and `share/licenses/hacker-elite/` on all platforms. macOS installs an `.app`;
other platforms install into `bin/`.
The MSVC runtime is linked statically. System display, graphics and audio libraries remain
platform requirements. Signing, notarization and release installers are later
delivery work.

The [current install audit](docs/evidence/installed-content-audit.md) verifies
Linux and Intel macOS file sets, dependency notices, all fifteen installed example
selections and a fresh macOS install matching out/dev. No retail assets or saves
are bundled. This is local install evidence, separate from release packaging.

[CI](.github/workflows/build.yml) configures Ubuntu 24.04/GCC 12,
Windows Server 2022/MSVC and macOS 15/AppleClang jobs. Each builds, runs the
configured contract suite and installs. Application/probe checks and authored
contract drivers then use installed content from the runner's temporary directory.
Linux additionally runs the installed window and help flow on X11 through Xvfb,
with software rendering and dummy audio. The full job limit is 60 minutes;
individual contract timeouts remain bounded.
These jobs remain configured for later use. Do not trigger Windows/Linux or hosted
checks during development unless explicitly requested; native local macOS checks
are sufficient. Deferred results are not acceptance gates. See
[the acceptance record](docs/migration-result.md) for tested platforms and
[PROGRESS.md](PROGRESS.md) for local slice checks.

The [current platform record](docs/evidence/current-platforms.md) covers 177/177
local Dev contracts on Linux/GCC and Intel macOS at 0101351, with focused caption
checks on both at 0559bcc. The earlier [Linux record](docs/evidence/linux-build.md)
also documents source-free installed execution and macOS save exchange. Hosted
CI and Windows/MSVC execution are deferred. Local physical input/audio and native full-flow
parity retain their separate acceptance checks.

[Retail login checks](docs/evidence/retail-login.md) additionally cover both
resource layouts in English/en-xa on X11/software and Cocoa/Metal. A native Linux
1.55 frame/Exit comparison records the existing one-level field-color difference.
[Retail onboarding checks](docs/evidence/retail-onboarding.md) cover default
New User, boot, Desktop Links and fresh-process restoration for both resource
layouts on the installed Linux application. [Retail Desktop checks](docs/evidence/retail-desktop.md)
cover inspection panes, map/routes, supported connections, unavailable actions
and mail/draft persistence. These journeys use reference English on Linux;
localized/Cocoa full-flow, native full-flow parity and physical audio/input
remain unverified.

## Probe one archive

After building, read a member without starting the application:

```sh
build/dev/hacker-elite-probe /path/to/Uplink/data.dat data/agentaliases.txt
# Installed form, including on macOS:
out/dev/bin/hacker-elite-probe /path/to/Uplink/data.dat data/agentaliases.txt
```

Windows uses `build/windows/Debug/hacker-elite-probe.exe` or the installed
`out/windows/bin/hacker-elite-probe.exe`. Output is `bytes=<count>` and
`crc32=<eight hexadecimal digits>`. Exit codes are 0 for success, 1 for read
errors and 2 for incorrect arguments. The tool opens archives read-only and
does not extract files. Use your own retail installation; none is distributed.

The reader accepts plain ZIP and `REDSHIRT\0`-wrapped ZIP, stored/deflated
members, ASCII case-insensitive names and either slash direction. The earliest
physical duplicate wins. Reads validate CRC; unsupported encryption, malformed
archives and missing members report errors. Limits are 256 MiB per archive and
64 MiB per expanded member. Content packs remain later work.
See the [archive evidence and differences](docs/evidence/archive-reader.md).

Read through the ordered dataset and loose-file index with an explicit asset
variant, regardless of the OS running the probe:

```sh
out/dev/bin/hacker-elite-probe --dataset windows-linux /path/to/Uplink data/agentaliases.txt
out/dev/bin/hacker-elite-probe --dataset macos /path/to/Uplink/Resources data/agentaliases.txt
```

`windows-linux` requires data, graphics, loading, sounds, music, fonts, patch,
patch2 and patch3 `.dat` files, in that order. `macos` requires only the six base
archives. Extra archives, including `world.dat`, are not mounted. Earlier
archives win duplicate members. An indexed loose file wins over every archive,
including when it is empty. A corrupt selected member or failed loose read
reports an error instead of trying lower-priority data.

Loose paths and archive filenames use ASCII case folding and either slash
form. The index includes root files and up to three nested directories. It skips
links below the selected root and rejects ambiguous normalized paths. Loose
contents are read anew; discovering added paths requires reload. The API clears
its mounts on a failed reload. See the
[mount contract and native differences](docs/evidence/resource-mounts.md).

`ctest --preset dev` runs nine single-archive scenarios, ten dataset scenarios
and a C++ reload/lifetime check through the public API. Filesystem-dependent
cases skip explicitly when their required filenames or symlink privileges are
unavailable. No test requires retail files. Sanitizers include miniz, libtiff and the
reader but exclude SDL sources; use the `asan` preset for those checks.

The gateway catalog needed for hardware inspection can be checked independently:

```sh
out/dev/bin/hacker-elite-probe --gateways --dataset windows-linux /path/to/Uplink
out/dev/bin/hacker-elite-probe --gateways --dataset macos /path/to/Uplink/Resources
out/dev/bin/hacker-elite-probe --gateways /path/to/data.dat data/gatewaydefs.txt
```

The dataset form uses the normal loose-file/archive precedence. Output is an
ordered JSON array with `name_hex`, `description_hex`, `cost`, `max_upgrades`,
`image_index`, `bandwidth`, `width`, `height`, CPU/memory/security slot arrays and
modem/power coordinates. Names and raw descriptions use hex to preserve legacy
bytes without claiming UTF-8. Descriptions retain internal/trailing whitespace
and allow at most 255 bytes after leading whitespace. The probe preserves source
order and reports raw data before any selected rule's sorting, pricing or text
correction. Failed parsing produces an error and no partial report. Desktop loads
this catalog on first hardware inspection. Dynamic definitions and hardware
purchases remain later work. Run the synthetic checks with
`ctest --preset dev --output-on-failure -R '^gateway-definitions-(contract|probe)$'`.
See [the catalog evidence](docs/evidence/gateway-definitions.md) for supported
format and limits.

## Inspect profile names

After installing, scan an explicitly selected active profile directory:

```sh
out/dev/bin/hacker-elite-profile-probe /path/to/disposable/active-profiles
```

Windows uses `out/windows/bin/hacker-elite-profile-probe.exe`. The tool needs no
retail assets, SDL window or ICU data. It does not create the directory or open
profile contents. It preserves host order, duplicates and empty names, using the
first lowercase `.usr` marker anywhere in a direct entry's filename. Directory
and symlink names also qualify, following the Linux reference.

JSON `entries` contains `name`, `filename` and their complete `_hex` byte forms.
Readable fields are null for invalid UTF-8; no legacy encoding is guessed.
`error` is null on success or a diagnostic object, with no partial entries, on
failure. Exit statuses are 0 for success, 1 for failure and 2 for wrong arguments.
An empty directory differs from a missing/unreadable directory.

Run `ctest --preset dev -R '^profile-directory-(contract|probe)$'` for focused
checks. [Discovery evidence](docs/evidence/profile-discovery.md) records source/
native mappings and filesystem limits. Listing is not save validation, and no
native or ScummVM profile is imported automatically.

To inspect a source engine-owned onboarding record without assets or a window:

```sh
out/dev/bin/hacker-elite-profile-probe --read /path/to/disposable/active-profiles Agent
```

This reads `Agent.usr` and an optional matching `Agent.tmp`. It supports the
116-byte `UPLKONBD` v1 payload, raw or wrapped in one gzip/zlib stream, and
validates compression, CRC, fields, filename identity and completion agreement.
Recognized compressed input is limited to 64 KiB. A bad companion fails the whole
read. No files are created, changed or renamed; keep the selected storage idle.
Use the name without a suffix. The tool does not strip ScummVM target prefixes.

JSON contains `profile` or `error`, with the other null. Success includes format,
name/name_hex, stage and gateway index/map. Legacy records report
`gameplay_identity: null`; standalone `HEONBD01` checkpoints report their resolved
gameplay selection, SHA-256, state-schema versions and diagnostic release versions.
They contain bounded UTF-8 JSON plus CRC32 and are limited to 256 KiB. The probe
never prints passwords. Legacy invalid UTF-8 names retain null text and hex bytes.
Failures include a stable code, `profile`/`completion` record and optional numeric
system error. Exit statuses remain 0/1/2 for success/failure/wrong arguments.
Names must satisfy the source's 63-byte schema and portable single-file rules.

Run `ctest --preset dev -R '^onboarding-profile-(contract|probe)$'` for focused
checks. [Reader evidence](docs/evidence/onboarding-reader.md) describes the exact
format and limits. [Publication evidence](docs/evidence/gateway-publication.md)
defines the standalone format and storage contract. Inspection does not decode
native world saves, authorize gameplay compatibility or restore the GUI.
Live Proceed now performs the same read checks against explicit `--profiles`.
It reports missing/unreadable, unsupported, corrupt and future-version records
through selected pack-owned feedback. Compatible standalone selected checkpoints
open gateway explanation; connected checkpoints restore or create a session before
entering boot. Code is not authentication, matching native Proceed. Existing session
restoration does not rerun initialization or rewrite records. Failure retains login
and its fields; correct missing resources and press Proceed again. Custom Lua can
defer or suppress restoration through the same validated API.

Identity-less legacy records and earlier gameplay selections need explicit migration;
no converter or automatic identity rewrite is provided. Base 0.22.0/runtime v22
reject preceding v21 gameplay records unchanged. Booted records now restore into
Desktop with the native Log on complete acknowledgement. Restoration preserves saved
files; later autosave or logoff writes the live session. Run
`ctest --preset dev -R '^login-restore-contract$'` for synthetic resume/retry/custom
checks. See [restore evidence](docs/evidence/login-restore.md).

To populate live login rows, append `--profiles` to the usual login command:

```sh
out/dev/bin/hacker-elite --login windows-linux /path/to/game \
  /path/to/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base \
  --profiles /path/to/disposable/active-profiles --startup login
```

Without that option, rows are empty; no default directory is scanned or created.
Selection reads only the current row caption and animates Name/PASSWORD at the
default 50-ms pace. Names must be valid UTF-8 with configured glyph coverage;
otherwise the roster shows fixed feedback. Legacy conversion remains pending.
Add `--fallback /path/to/font.ttf` explicitly where needed. C++ owns selection,
field targets and pace. The roster Lua API and example are retired; catalogs
retain labels, tooltips and feedback. [Current evidence](docs/evidence/cpp-login-roster.md)
records lookup, masking and callback lifetime.

Run `ctest --preset dev -R '^login-roster-(contract|window)$'` for focused checks,
or use the host window/renderer with synthetic resources:

```sh
python3 tests/login_roster.py build/dev/hacker-elite.app/Contents/MacOS/hacker-elite \
  build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat \
  packs/org.hackerelite.base --contract build/dev/login-roster-contract --native
```

Use the platform's application path outside macOS; the contract executable has
an `.exe` suffix on Windows. [Roster evidence](docs/evidence/login-roster.md)
records native/default/custom behavior, ownership, input and validation limits.

To enable default retirement, also append
`--retired-profiles /path/to/disposable/retired-profiles`. Both directories must
already exist; neither is inferred or created. Retire checks the current Name
against a fresh listing. No/title dismiss; Yes closes the box, rereads Name,
attempts retirement and refreshes rows even on failure. Keyboard editing and
caption animation continue under confirmation. Code is not used.

The checked service copies opaque bytes and existing session slots before
deleting the profile. Retirement is not a multi-file transaction; see the
[storage limits](docs/evidence/profile-retirement.md). Smoke never clicks Retire
or Yes, even with both directories selected. The profile probe stays read-only.
C++ owns confirmation and the retirement request; the Lua API and dry-run
example are retired. Normal catalog contributions can translate the dialogs
without changing file operations. [Current evidence](docs/evidence/cpp-login-retirement.md)
records the native contract and failure/lifetime checks.

Run `ctest --preset dev -R 'profile-retirement-contract|login-retirement'` for
storage and C++ UI checks. [Flow evidence](docs/evidence/login-retirement.md)
records native/default/custom behavior, ownership, formatting and validation limits.

The public-server About page also uses C++ for layout, 2000-ms caption reveal
and menu navigation, in onboarding and the Desktop. Normal catalog contributions
can translate its text. The old About scripting API is retired.
[Current About evidence](docs/evidence/cpp-public-server-about.md) records input,
handoff, shared control/dialog ownership and remaining limits.

The public-server menu also uses C++ for its two destinations and 500/1000-ms
entry movements. Captions/tooltips remain translatable. Shared images, bitmap
states and failed-destination rollback retain their existing contracts; the Lua
menu API is retired. [Menu evidence](docs/evidence/cpp-public-server-menu.md)
records the native mapping and checks.

Membership also displays its complete catalog text and handles Cancel/Continue
in C++. Keyboard Continue, cached menu return, registration handoff and Desktop
feedback retain their existing behavior. The old membership Lua API is retired.
[Membership evidence](docs/evidence/cpp-public-server-membership.md) records the
mapping, checks and limits.

Registration also uses C++ for form text, native-order validation and owned
drafts. Translations can change the placeholder and feedback. Editing, bounded
Unicode submission, profile preflight and checked gateway handoff retain their
contracts; the registration Lua API is retired.
[Registration evidence](docs/evidence/cpp-registration.md) records the checks.

Gateway selection now uses C++ for fixed map controls, help reveal and choice
intent. World coordinates remain replaceable Lua game data; translated city
labels/tooltips retain stable slots. Checked writes still precede committed
selection. [Gateway evidence](docs/evidence/cpp-gateway-selection.md) records checks
and compatibility limits.

The gateway explanation uses C++ for immediate text, server art and Done/Return.
Catalogs translate the fixed page; checked connection preparation retains the
explanation and saved choice on failure. The old explanation Lua API is retired.
[Explanation evidence](docs/evidence/cpp-gateway-explanation.md) records the checks.

Gateway connection phases, digit pacing, captions and cue requests also run in
C++. Translation catalogs retain the fixed flow. Cancellation and late preparation
failure preserve accepted controls; checked completion/session/save retry keep
their existing owners. The old gateway connection Lua API is retired.
[Connection evidence](docs/evidence/cpp-gateway-connection.md) records the checks.

Load feedback and compatible restore intent also run in C++. Catalogs can
translate feedback; packs cannot suppress or redirect restoration. Checked reads,
compatibility, modal ownership and destination retry retain their safeguards.
[Current load evidence](docs/evidence/cpp-login-loading.md) records the supported
standalone formats and remaining native/platform limits.

## Probe decoded images

Add `--image` before either probe form to report width, height, RGBA byte count
and CRC-32. For example:

```sh
out/dev/bin/hacker-elite-probe --image /path/to/Uplink/graphics.dat graphics/mainmenu/uplinklogo.tif
out/dev/bin/hacker-elite-probe --image --dataset macos /path/to/Uplink/Resources graphics/mainmenu/uplinklogo.tif
```

Output is top-left RGBA8. Associated colour channels remain premultiplied.
Supported classic TIFF inputs include gray, RGB, associated RGBA, eight-bit
palettes and one-bit black-is-zero masks, using raw/LZW/PackBits strips.
[TIFF evidence](docs/evidence/tiff-images.md) records format/error limits and
native differences. CTest includes synthetic decoding and preparation checks.
No Python image package or retail file is needed for these tests.

The optional read-only corpus check compares every TIFF in the image archives
with tifffile/imagecodecs and verifies archive hashes. With Python 3.13 and
`uv`, run this separately from the build:

```sh
uv run --no-project --python 3.13 --with tifffile==2026.10.15 --with imagecodecs==2026.10.10 --with numpy==2.5.4 python tools/check_images.py build/dev/hacker-elite-probe /path/to/Uplink --variant windows-linux
```

Use `--variant macos` for a macOS resource directory. These Python packages are
validation tools only. The image probe does not display a window or extract
files. Use the application preview below for window presentation and the font
probe for CPU metrics. Theme/login text composition remains M3d work.

## Preview a resource in the window

```sh
out/dev/hacker-elite.app/Contents/MacOS/hacker-elite --preview macos /path/to/Uplink/Resources graphics/mainmenu/uplinklogo.tif
```

On Linux use `out/dev/bin/hacker-elite`; on Windows use
`out/windows/bin/hacker-elite.exe` and select the asset variant explicitly.
Preview draws the image at the top-left of a 1024x768 logical canvas and
letterboxes resized windows. Close the window to exit. Prefix `--smoke-test`
for a bounded upload/present/close check. The explicit `--smoke-test` shell needs no
retail assets. This preview does not implement the login screen yet.

CTest also checks rendered RGB/clipping with an in-memory software renderer and
runs the preview lifecycle against generated fixtures. To repeat the pixel
checks through the platform's window renderer on a machine with a display:

```sh
build/dev/image-rendering --native
```

The command reports the renderer it actually tested. This differs from headless
CI coverage. See [presentation contracts](docs/evidence/image-presentation.md).

## Prepare image pixels

Both developer tools accept `--scale WIDTH HEIGHT` and `--alpha OPACITY` before
the resource-selection arguments. Scaling always runs first. Alpha overwrites
all existing alpha bytes; use `--blend` in the application to see its effect.
The default opaque draw ignores alpha. Opacity must be finite and within 0–1;
positive dimensions are limited to 32767 per axis and 64 MiB of RGBA pixels.

```sh
out/dev/bin/hacker-elite-probe --image --scale 425 60 --alpha 0.85 --dataset macos /path/to/Uplink/Resources graphics/mainmenu/uplinklogo.tif
out/dev/hacker-elite.app/Contents/MacOS/hacker-elite --blend --scale 425 60 --alpha 0.85 --preview macos /path/to/Uplink/Resources graphics/mainmenu/uplinklogo.tif
```

CPU scaling adapts the public SGI/Mesa GLU filter: area reduction, linear
magnification with wrapped edge samples, and independent RGBA channels. It
requires no OpenGL/GLU runtime. [Transform evidence](docs/evidence/image-transforms.md)
records source/license provenance and numeric limits. CTest covers recorded
synthetic pixels, alpha overwrite, invalid inputs, ownership and prepared draws.

An optional check executes the identified Linux `SetAlpha` and bundled 32-bit
GLU functions under emulation, using synthetic images. It verifies the reference
file hashes and leaves retail inputs untouched. It needs Python 3.13 plus
validation dependencies, separately from the application's build:

```sh
uv run --no-project --python 3.13 --with unicorn==2.1.4 --with pyelftools==0.33 python tools/check_image_transforms.py build/dev/hacker-elite-probe /path/to/Linux/Uplink
```

Add `--samples 5000` for the expanded generated set (the default is 250, plus
eight fixed geometries). This is a bounded CPU-function comparison, not native
graphics or gameplay execution. Other native variants and platform builds need
separate checks.

## Probe font metrics

The installed `hacker-elite-font-probe` uses owned, in-memory FreeType faces and
requires no window. Supply a font file or a retail dataset, integer points and
hexadecimal **legacy bytes** to measure. Native profiles use 7, 8 and 12 points,
all at 96 DPI. For example, `4156` measures `AV`:

```sh
out/dev/bin/hacker-elite-font-probe /path/to/font.ttf 12 4156
out/dev/bin/hacker-elite-font-probe --dataset macos /path/to/Uplink/Resources 7 4156
```

Use `out/windows/bin/hacker-elite-font-probe.exe` on Windows. Output includes
point/DPI/ppem, face metrics, outline bounds, rounded width and total advance.
Each `glyph=` row reports code point, glyph index, baseline-relative bitmap X/Y,
mask width/height, mask CRC-32, outline xMin/yMin/xMax/yMax, advance and kerning
to the next byte. Masks use top-left rows of 0/255 bytes. A glyph may have a
nonempty blank mask; ink bounds and advances are different quantities.

`Font` accepts scalable horizontal outlines with a Unicode character map. The
legacy layout stops at NUL and treats bytes as unsigned character values; it
does not decode UTF-8 or shape text. Unicode scalar lookup is available, while
paragraph layout/fallback are available in the shaping probe below. SDL drawing
is available through the legacy and Unicode previews described here.
Input is capped at 64 MiB; points 1–256 and DPI 1–600 are supported. The font
cache has 64 MiB of mask data and 65,536 entries; legacy runs allow 65,536 bytes.
[Font evidence](docs/evidence/fonts.md) describes coordinate limits and native
versus selected FreeType behavior.

FreeType 2.15.0 is a hash-pinned static build. No system FreeType is required.
Configure downloads it on first use; if an existing cache was deliberately
configured offline, rerun `cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=OFF`
to acquire the newly pinned source. The FTL and third-party notices install
with the probe. CTest builds a small original TrueType fixture using Python's
standard library; it needs no retail or system fonts.

The optional original-BBox check takes the exact Linux executable and a font
file. It checks native layout arithmetic with the probe's glyph/kerning metrics,
not the original FreeType rasterizer:

```sh
uv run --no-project --python 3.13 --with unicorn==2.1.4 --with pyelftools==0.33 python tools/check_font_layout.py build/dev/hacker-elite-font-probe /path/to/Linux/Uplink/uplink.bin.x86 /path/to/font.ttf
```

## Preview text in the window

```sh
out/dev/hacker-elite.app/Contents/MacOS/hacker-elite --text-preview macos /path/to/Uplink/Resources 12 41564f6a
```

Use the usual application path on Linux/Windows and select the resource variant
explicitly. Prefix `--smoke-test` for upload/present/close. The command draws the
supplied legacy bytes in white at baseline (20,40) on the 1024x768 logical canvas.
It is a developer preview. The static login preview below adds theme colors and
composition; M4d2 adds selected catalog text. Image-only `--blend`, `--scale` and
`--alpha` flags do not apply here.

CTest checks full-frame RGB against generated glyph geometry, including holes,
clipping, caller state, color changes and 2x renderer scaling. It also checks the
text region on a 1024x768 software canvas and exercises the real application
with a generated font dataset. To repeat the pixel checks with a display:

```sh
python3 tests/text_rendering.py build/dev/text-rendering --native
```

The command reports the selected window renderer. Its additional 1024x768 canvas
check uses software rendering. [Text evidence](docs/evidence/text-rendering.md)
records limits, including unverified original rasterization and platform runs.
The macOS application now ships the FreeType notices within its standalone bundle.

## Preview the static login screen

After installing, use explicit retail, ICU data and base-pack paths:

```sh
out/dev/hacker-elite.app/Contents/MacOS/hacker-elite --login-preview macos /path/to/Uplink/Resources out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Select `windows-linux` for that dataset. Linux/Windows use the installed `bin`
application path. Prefix `--smoke-test` to draw, present and close. The explicit
`--smoke-test` shell needs no files. The temporary nine-line input has been removed.

Default base-owned `en` preserves the reference rendering and retail artwork.
For authored expanded text, append:

```sh
--locale en-xa --fallback /path/to/covering-font.ttf
```

Repeat `--fallback` for an explicit ordered list of up to 15 SFNT fonts after the
retail Dungeon face. Fonts must cover the selected text; the engine does not
search the host or choose another translation when glyphs are missing. Supply
fonts separately; none are bundled. Each 7/8/12pt role retains the same order.

`--pack /path/to/translation-pack` enables a declared catalog contributor.
Custom providers, other requested locales and `--localized` use measured Unicode
layout with a themed authorization panel and drawn labels instead of English
panel/Proceed bitmaps. `--localized` also opts edited base-owned English into
this layout. Overlong captions fail with their ID instead of silently clipping.
Absent locales retain the selected entry's actual fallback locale for shaping.

The preview has empty fields, fully revealed help and no profile access, actions,
timing or audio. It does not start a Lua behavior. The footer `1.55` identifies
the Linux native reference, independently of pack/engine versions. Full RTL
mirroring, input/IME and whole-language coverage are not established.

Run `ctest --preset dev -R 'catalog-login|base-catalog|login-rendering'` for
English reference pixels, catalog/expanded/custom layout and window lifecycle.
The original synthetic reference check can also use the native renderer:

```sh
python3 tests/login_rendering.py build/dev/login-rendering --native
```

[Preview evidence](docs/evidence/catalog-login-preview.md) records ownership,
layout choices, retail checks and limits; [earlier evidence](docs/evidence/login-preview.md)
records the reference geometry.

## Validate a catalog pack

```sh
out/dev/bin/hacker-elite-catalog-probe /path/to/pack fr org.example.training:training.greeting
```

Use `bin/hacker-elite-catalog-probe.exe` under the Windows install prefix. The
probe loads `manifest.json` and every declared catalog, then prints UTF-8 JSON
with the selected text, context, locale and fallback flag. It needs no retail
assets. Invalid packs and missing/wrong-owner keys fail; an absent requested
translation falls back to that pack's declared default. Empty text is valid.

[CONTENT_PACKS.md](docs/CONTENT_PACKS.md#implemented-m4a-manifest-and-plain-catalogs)
contains a complete original example, exact format/path limits and diagnostics.
Plain lookup keeps text literal. Formatted entries are available through the
explicit mode below. The installed base pack also drives the static login preview.

The JSON parser is nlohmann/json 3.12.0, pinned by release archive/hash in
[JSON.cmake](cmake/JSON.cmake). Its MIT notice is installed with the project
licenses. This adds no compiler/tool requirement. Public catalog tests generate
their own content and include a snapshot-lifetime check. Case-collision or
symlink tests report skips when the host cannot create the required fixture.

For an explicit owner/translation selection:

```sh
out/dev/bin/hacker-elite-catalog-probe --selection fr org.example.training:training.greeting /path/to/training /path/to/training-fr
```

The extra mode reports `provider` and dependency-ordered `packs`, while `pack`
continues to identify the string namespace owner. Dependencies use exact
versions. Existing locale entries need explicit replacement; competing suppliers
fail instead of depending on directory order. All packs validate before a new
snapshot becomes usable. The normal single-directory syntax remains available.
[The translation example](docs/CONTENT_PACKS.md#implemented-m4b-translation-selection)
includes the complete contributor manifest/catalog and current limits.

## Try message formatting

M4c1 provides a separate formatter probe with no retail inputs. After installing:

```sh
out/dev/bin/hacker-elite-message-probe out/dev/share/hacker-elite/icu/icudt79l.dat fr '{user} : {count,plural,one {# tâche} other {# tâches}}' --string user Zoë --integer count 2
```

This prints `Zoë : 2 tâches`. Windows uses `out/windows/bin/hacker-elite-message-probe.exe`
and the data file under `out/windows/share/hacker-elite/icu/`. Paths are explicit
and may be absolute; running from another directory needs no environment setup.
The probe takes `ICU_DATA_FILE LOCALE PATTERN`, followed by zero or more typed
triples, `--string NAME VALUE`, `--integer NAME VALUE` or `--number NAME VALUE`.
Quote the complete pattern in your shell. Output is UTF-8 text followed by a
newline. Errors use stderr and exit 1; invalid invocation shape exits 2.

The engine uses ICU4C 79.1's stable MessageFormat 1 syntax, with named arguments,
select/cardinal/ordinal branches and number formatting. The independent C++ API
also accepts a separate signature and requires exact names/types on every call.
[Formatting evidence](docs/evidence/message-formatting.md) records supported
syntax and limits. The catalog probe integrates the same formatter below; this
standalone probe is not a second catalog format or a game-string source.

The pinned archive includes the 32 MiB ICU data package. Our static CMake adapter
builds its common/i18n source lists without Autoconf, MSBuild sub-builds or system
ICU. No minimum toolchain changed. Full ICU notices install beside the probe's
project notices. The asset-free application does not use this dependency yet.
CTest runs the direct ownership/type contract and six public probe groups. The
CI workflow also runs the installed probe; see PROGRESS for platforms executed.

## Format a catalog selection

Packs using `icu-mf1` add `messageformat-v1` to their required capabilities and
supply a named argument/type map with each formatted entry. All translations
must match their owner's default signature. [The authoring guide](docs/CONTENT_PACKS.md#implemented-m4c2-formatted-catalogs)
contains English/French entries and a matching argument file.

```sh
out/dev/bin/hacker-elite-catalog-probe --format out/dev/share/hacker-elite/icu/icudt79l.dat /path/to/arguments.json fr org.example.training:training.queue /path/to/training /path/to/training-fr
```

The mode takes explicit ICU data and JSON arguments before the requested locale,
qualified ID and enabled directories. It returns the same selection JSON with
rendered text. An English fallback uses English plural/number rules and reports
its actual provider. Plain entries work with `{}` arguments and keep braces
literal. `0` is an integer argument; `0.0` is a number. Types are never coerced.
Boolean/null/container values fail. Invalid patterns/signatures in unused entries
also fail loading. Existing plain lookup modes need no ICU data file, but reject
any selection containing formatted entries without an explicit data owner.

The catalog probe now links the pinned static formatter. No new dependency or
minimum toolchain changed. Its data/ICU notices use the same install paths as the
standalone message probe. Unicode layout and native base-string preview
integration are implemented below.

## Inspect Unicode text edits and reveal

The installed `hacker-elite-text-probe` exercises logical grapheme editing without
SDL or retail inputs. Given a UTF-8 `text.txt` containing exactly `Aé👩🏽‍💻`, with
no trailing newline:

```sh
out/dev/bin/hacker-elite-text-probe out/dev/share/hacker-elite/icu/icudt79l.dat text.txt --caret 1 --delete --reveal 2
```

This removes the whole accented `e` cluster, leaving `A👩🏽‍💻`. JSON reports text,
grapheme count, UTF-8 byte boundaries, logical caret/index and requested reveals.
Windows uses `out/windows/bin/hacker-elite-text-probe.exe` with its installed data.
Explicit paths work from other directories. This probe does not display text.

Operations are `--caret INDEX`, `--previous`, `--next`, `--backspace`, `--delete`,
`--insert UTF8_FILE`, `--replace FIRST LAST UTF8_FILE` and `--reveal COUNT`.
Indices/ranges/counts use graphemes; replacement excludes `LAST`. Each insertion
re-segments the result so combining marks, emoji joins and flag pairs cannot
leave the caret inside a cluster. Reveal clamps at the end and leaves the caret
unchanged. The probe allows at most sixteen reveal queries. Errors use stderr
and exit 1; missing initial operands exit 2.

Inputs are strict UTF-8 without NUL, up to 1 MiB, with no normalization. The
library supports rollback and independent copies; the installed probe prints
only successful final results. [Unicode-text evidence](docs/evidence/unicode-text.md)
records the Unicode 18 conformance checks and original edit fixtures. Grapheme
boundaries alone do not supply font coverage, shaping, visual bidi movement,
line wrapping or IME. Those UI/layout stages remain pending.

## Shape one text run

The installed shape probe measures one uniform horizontal script/direction run
with the pinned HarfBuzz/FreeType stack. For a UTF-8 file containing exactly `fi`
and the original test font:

```sh
out/dev/bin/hacker-elite-shape-probe tests/fixtures/shaping.ttf 12 ltr Latn en text.txt
```

The fixture substitutes one ligature, glyph ID 6, with cluster byte offset 0 and
advance 640 units, or 10 pixels. JSON includes advances/offsets in 1/64 pixel
units, glyph IDs, byte clusters, break-safety flags and indexed bitmap metrics/
CRCs. `FONT_FILE POINTS ltr|rtl SCRIPT LANGUAGE UTF8_FILE` are all explicit.
Windows uses `out/windows/bin/hacker-elite-shape-probe.exe`. This probe needs no
ICU data file, SDL or retail input. It does not display text.

Runs require strict UTF-8 without NUL, at most 65,536 bytes, canonical script-tag
syntax such as `Latn`/`Arab`, and a lowercase language tag such as `en`/`ar`.
Mixed strong scripts, line separators/tabs and bidi controls require paragraph
itemization first. Missing required glyphs fail. Default ignorables follow the
shaper's removal policy. No system-font fallback or host-locale inference occurs.
Shaping clusters are distinct from grapheme cursor indices. Paragraph ordering
and wrapping are available in the modes below, including explicit fallback fonts.
The Unicode preview below draws positioned lines through SDL.

HarfBuzz 15.0.0 uses its community-maintained CMake integration; upstream's primary
build system is Meson. The adapter uses pinned FreeType; calls explicitly select
the OpenType backend, with optional platform/rendering libraries disabled. No
extra build tools or minimum-version changes are needed.
The app bundle and shared install licenses include HarfBuzz and its shaping-data
notices. [Run-shaping evidence](docs/evidence/run-shaping.md) records scope and
validation; [the original fixture](tests/fixtures/README.md) explains regeneration.

## Shape an unwrapped paragraph

Use the same probe with explicit engine ICU data to resolve direction/scripts:

```sh
out/dev/bin/hacker-elite-shape-probe --paragraph out/dev/share/hacker-elite/icu/icudt79l.dat tests/fixtures/shaping.ttf 12 auto-ltr en text.txt
```

`BASE` accepts `ltr`, `rtl`, `auto-ltr` or `auto-rtl`. Auto uses the first strong
character outside isolates and the stated fallback when none exists. `LANGUAGE`
remains explicit. JSON reports the resolved `base_level` and `runs` in left-to-right
visual order, including original half-open UTF-8 byte ranges, scripts, embedding
levels and the same glyph metrics as single-run mode. For `AبببΑ`, the scripts
are Latn/Arab/Grek; Arabic glyph clusters are bytes 5/3/1. The original fixture
checks mechanisms with rectangles; it is not a readable multilingual typeface.

This mode accepts one block without tabs or line/paragraph separators, at most
1 MiB. Bidi controls participate in analysis and produce no visible glyphs.
HarfBuzz sees full surrounding context for each range, preserving cross-run
joining. Individual shaped ranges are limited to 65,536 bytes and the complete
result to 262,144 glyphs; long runs still need later line layout. Missing required
glyphs fail without output. Windows uses the `.exe` probe and installed data paths
under `out/windows`. See [paragraph evidence](docs/evidence/paragraph-runs.md) for
script-selection rules and exact verification scope.

These results describe an unwrapped paragraph. Use the mode below for wrapped
lines. Both modes accept explicit fallback fonts as described below. The Unicode
preview draws those results. Pseudo-locales, visual caret placement and IME remain
later work.

## Measure wrapped lines

For a UTF-8 file containing exactly `AV AV`, the original test font and a
19-pixel width:

```sh
out/dev/bin/hacker-elite-shape-probe --wrap out/dev/share/hacker-elite/icu/icudt79l.dat tests/fixtures/shaping.ttf 12 auto-ltr en 19 text.txt
```

The two lines cover source bytes `[0,3)` and `[3,5)`. Both have measured advance
1,216 units, or 19 pixels; the first has `content_last: 2` because its trailing
space is retained but not painted. JSON includes `line_breaks`, each line's byte
range, advance, `overflow` and visual runs/glyphs. The final input arguments are
`LANGUAGE WIDTH_PIXELS UTF8_FILE`; width is an integer from 1 to 32,767. The C++ API
accepts widths in 1/64 pixel units. Windows uses the `.exe` probe and data paths
under `out/windows`.

ICU chooses locale-specific break opportunities, constrained to graphemes.
Words that cannot fit use emergency grapheme breaks; an over-wide grapheme stays
whole and reports overflow. Each line is reshaped, with bidi levels inherited
from the paragraph and trailing whitespace reset for that line. Soft breaks keep
Arabic joining context. Trailing ASCII spaces/bidi controls are not counted in
painted width. Advances measure text flow; ink can extend past the advance.

This mode accepts one block without hard separators/tabs. It inserts no hyphens,
normalizes no source bytes and chooses no system fonts. Empty input produces one
empty line. Missing glyphs or resource-limit failures produce stderr and exit 1
without partial JSON. [Wrapping evidence](docs/evidence/text-wrapping.md) records
byte/glyph/work limits and tests. The Unicode preview below draws these lines.

## Choose fallback fonts explicitly

Paragraph and wrap modes accept repeated `--fallback FONT_FILE` pairs after
`UTF8_FILE`. The primary file is slot zero; fallbacks follow in argument order.
For a UTF-8 file containing exactly `AΑA` (Latin A, Greek alpha, Latin A):

```sh
out/dev/bin/hacker-elite-shape-probe --paragraph out/dev/share/hacker-elite/icu/icudt79l.dat tests/fixtures/primary.ttf 12 auto-ltr en text.txt --fallback tests/fixtures/fallback.ttf
```

JSON reports `font_count: 2` and runs with `font` slots 0/1/0, byte ranges
`[0,1)`, `[1,3)`, `[3,4)` and advances 640/768/640 in 1/64 pixel units.
These original rectangle fonts test selection and metrics; they are not game
fonts. Supply appropriately licensed fonts for actual text. No host/system font
is selected or shipped implicitly.

Selection keeps a complete grapheme in one face, then shapes adjacent matching
selections together. Missing glyphs exposed by substitution retry the complete
cluster in a later face. Wrapping uses selected-font metrics; Arabic context
survives font changes. Malformed fonts and other shaping failures do not silently
try another font. Exhausted coverage fails without partial JSON.

There are at most 16 faces and 64 MiB of combined font source bytes, all at the
requested point size and 96 DPI in the probe. One operation permits 262,144
shaping attempts and 64 MiB of active text across attempts; existing paragraph/
wrap limits still apply. Run slots refer to that exact font list, not persistent
identities. [Fallback evidence](docs/evidence/font-fallback.md) explains ownership
and coverage limits. Pack font manifests remain pending.

## Preview positioned Unicode text

The application can draw wrapped UTF-8 text without retail assets. For a file
containing exactly `AΑA`, use the original rectangle fonts:

```sh
out/dev/hacker-elite.app/Contents/MacOS/hacker-elite --unicode-preview out/dev/share/hacker-elite/icu/icudt79l.dat tests/fixtures/primary.ttf 12 auto-ltr en 984 text.txt --fallback tests/fixtures/fallback.ttf
```

Linux uses `out/dev/bin/hacker-elite`; Windows uses
`out/windows/bin/hacker-elite.exe` and its installed data path. Append additional
`--fallback FONT_FILE` pairs in preference order. Prepend `--smoke-test` to draw,
present and queue a close event. The existing asset-free startup needs no font or
ICU data. Image-only `--blend`, `--scale` and `--alpha` options are rejected here.

The inputs are `ICU_DATA_FILE FONT_FILE POINTS BASE LANGUAGE WIDTH_PIXELS UTF8_FILE`.
Base/language and input/font/work limits match the wrap probe. Width is 1..32,767
pixels; 984 fits between the preview's side margins. One block is accepted,
without tabs, NUL or hard separators. All layout/coverage errors fail before
video starts. Nothing is inferred from host fonts, locale or retail files.

Lines start at the left margin of a 1024x768 letterboxed canvas and are clipped
to a 728-pixel-high region. The baseline step accounts for every face's ascent,
descent and height; text beyond the visible region is not scrolled. Shaped
advances/offsets remain fractional until each monochrome bitmap origin is floored
to a pixel. This Unicode baseline differs from the legacy native bitmap offset.
Unusual ink can extend beyond font metrics and is clipped at the preview region.
The fixtures test geometry, not readable typography. Supply licensed fonts to
inspect actual language text. [Drawing evidence](docs/evidence/unicode-drawing.md)
records pixel checks, ownership and remaining UI/language limits. Catalog-driven
login text and pseudo-locale integration follow below; this is developer input.

## Check pseudo-localized content

The original [pseudo pack](tests/fixtures/pseudo-pack/README.md) exercises `en-xa`
selection with expanded accented text, combining sequences, bracket markers and
typed plural arguments. After building, run:

```sh
ctest --preset dev -R '^pseudo-locale'
```

The C++ check connects formatting, grapheme reveal, wrapping and exact pixels.
The CLI check passes actual catalog/text-probe output into the Unicode window
preview, including missing-entry fallback and incomplete-font rejection. CI also
runs that pipeline with installed executables. These are original rectangle-font
fixtures, not readable game fonts or a production translation. Pseudo text is
authored in an ordinary catalog; the engine does not transform strings or caller
arguments automatically. [Evidence](docs/evidence/pseudo-locale.md) records checks
and limits. Native base-string extraction and catalog-driven login follow below.

For the current installed en-xa login on macOS, the checked explicit fallback
list is Arial Unicode followed by Apple Symbols. Arial Unicode alone lacks the
opening pseudo-locale bracket. See [the installed localization record](docs/evidence/installed-localization.md)
for paths, options, hashes and the limited startup-frame result. Fonts remain
local external inputs; this does not accept full onboarding/Desktop fit.

## Inspect the base login catalog

The initial base pack installs under
`share/hacker-elite/packs/org.hackerelite.base`. Release `0.28.0` includes scripted
gateway connection/explanation/selection, registration, initial loading, load feedback, retirement, roster selection,
navigation, Exit, help,
23 English login/dialog
messages checked against the Linux native executable and three authorization
labels transcribed from retail art. An authored `en-xa` catalog
checks expansion through the static login preview.

After installing, create an `arguments.json` containing `{}` and inspect the help:

```sh
out/dev/bin/hacker-elite-catalog-probe --format out/dev/share/hacker-elite/icu/icudt79l.dat arguments.json en org.hackerelite.base:login.help.body out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Use the corresponding `out/windows` paths and `.exe` on Windows. The probe needs
ICU data even for plain entries because the pack also contains compiled formats.
For `login.retire.confirm` or `login.retire.impossible`, supply a string `agent`
argument. Names containing apostrophes, braces or `%s` stay literal. Missing
locales report English fallback; font coverage remains a separate layout error.

Run `ctest --preset dev -R '^base-catalog'` for native-text/format/probe checks.
[Evidence](docs/evidence/login-strings.md) describes the source/ELF verification
and the origin of the English raster labels. The installed pack includes native
inventory and license/notices; no retail images or executables are bundled.

## Inspect a Lua context

M5a embeds Lua 5.5.1 as pinned static C11 with two reviewed upstream numeric fixes.
No system Lua installation is needed, and minimum toolchains are unchanged.
The `--login` mode activates recovered Lua help; `--login-preview` remains static.
Build/install with the existing presets, then create `example.lua`:

```lua
return {sum = function(a, b) return a + b end}
```

Create `arguments.json` with explicit primitive kinds so integer overflow cannot
silently become a floating-point argument:

```json
[{"kind":"integer","value":4},{"kind":"integer","value":7}]
```

```sh
out/dev/bin/hacker-elite-script-probe example.lua sum arguments.json
```

The result is `{"kind":"integer","value":11}`. Windows uses the corresponding
`out/windows/bin` executable with `.exe`. Inputs need no retail files or ICU data.
Kinds are `nil`, `boolean`, `integer`, `number` and `string`; at most 16 arguments,
64 KiB per string, finite doubles and signed 64-bit integers. JSON strings support
escaped NUL and Unicode; malformed data and type mismatches fail.

Each source chunk gets an independent VM and must return an exports table.
Source-only loading, restricted libraries, exact typed host bindings, resource
limits, cancellation and failure teardown are described in
[runtime evidence](docs/evidence/lua-runtime.md). The probe exposes no host game
commands or pack loader. Default limits are 1 MiB source, 8 MiB Lua-accounted heap,
100,000 VM instructions per load/call and 256 host calls. They do not impose a
hard wall-clock deadline on C/host work. Lua failures close the context rather
than retrying another provider. The C++ API permits separate calls within a live
owner; every probe process starts fresh.

Run `ctest --preset dev -R '^script-'`. Lua MIT and patch notices install under
`share/licenses/hacker-elite` and the macOS bundle's licenses directory. The
[pinned source](cmake/Lua.cmake) and [patch notices](LICENSES/Lua-NOTICES.txt)
record upstream provenance. Provider resolution and fingerprints are implemented;
login help now uses the C++ controller described below.

## Inspect a gameplay candidate

After installing:

```sh
out/dev/bin/hacker-elite-pack-probe /path/to/pack
```

Use the Windows `.exe`/`out/windows` path there. Add `--icu ICU_DATA_FILE` if the
candidate has formatted catalogs, including the current base pack. Catalog-only
packs report `gameplay: null`. The probe needs no retail assets or system Lua.

[CONTENT_PACKS.md](docs/CONTENT_PACKS.md#implemented-m5b1-behavior-candidates)
defines `behaviors-v1`: explicit Lua modules, exported primitive signatures,
state-schema declarations, limits and replacement targets. Source bytes are
retained once and hashed; the probe prints a reproducible canonical record plus
module sizes/hashes. It does not execute Lua, activate replacements or certify
that exports match the declared functions.

The local digest excludes catalogs/locales, release/title/provenance, root paths
and dependency release strings. It changes with code/contracts/schema/limits/
replacement declarations. Single-pack mode is not a resolved gameplay or save
identity; use the selection mode below for resolved providers and explicit
activation. The single-pack probe does not activate the base-pack rule; `--login` does.

Run `ctest --preset dev -R '^gameplay-pack'` for candidate/digest contracts.
[Evidence](docs/evidence/gameplay-pack-candidates.md) records byte encoding,
limits, the PicoSHA2 source/license pin, validation and remaining boundaries.
Existing build/install presets and minimum toolchains are unchanged.

## Resolve and call a behavior

M5b2 adds explicit selection and invocation to the installed pack probe:

```sh
out/dev/bin/hacker-elite-pack-probe --selection /path/to/owner /path/to/custom
out/dev/bin/hacker-elite-pack-probe --invoke org.example.flow:sample.flow start arguments.json /path/to/owner /path/to/custom
```

For the second command, `arguments.json` can contain
`[{"kind":"integer","value":41}]` when the declared operation takes one integer.
Use packs declaring that example behavior, or substitute their qualified ID and
public operation. Append `--icu ICU_DATA_FILE` for formatted catalogs.

Selection reports providers and a reproducible gameplay fingerprint. Invocation
activates retained source, checks declared functions and enforces exact argument/
result kinds. The probe binds no host functions. Conflicts/chains reject; errors
never call a default rule. [The pack guide](docs/CONTENT_PACKS.md#implemented-m5b2-selection-and-activation)
records the schema and lifecycle. The live help flow is described below.

Run `ctest --preset dev -R '^behavior-|^gameplay-pack|^script-'` for the affected
contracts. Catalog-only changes/packs do not change gameplay identity; persistent
save compatibility still needs M9. Linux/Windows CI includes these checks;
execution results and current platform limits are in PROGRESS.md.

## Caption timing contract

M5c1 adds a shared timed caption owner for the upcoming help/message-box flows:

```sh
ctest --preset dev -R '^caption-reveal-contract$|^text-buffer-contract$'
```

It preserves the recovered ASCII float/truncation timing while revealing whole
Unicode grapheme clusters. Replacement/cancellation, empty targets, completion,
clock wrap and rejected-input preservation are checked. [Native evidence](docs/evidence/login-help.md)
records source/Ghidra identities and deliberate clock/Unicode adaptations.
`--login-preview` stays fully revealed. The `--login` mode below uses this timing
mechanism; message boxes remain M5c3.

## Run catalog-driven login help

After building/installing, select your retail dataset and the installed base pack:

```sh
out/dev/hacker-elite.app/Contents/MacOS/hacker-elite --login windows-linux /path/to/Uplink out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Use `out/dev/bin/hacker-elite` on Linux or the `.exe` under `out/windows/bin` on
Windows. Dataset variant `macos` selects the macOS archive layout independently
of the host OS. C++ reveals the recovered English help with the existing native
timing adapter. Live login also supports shared controls, editing, tooltips and
selected Exit/navigation requests. The acceptance record lists supported
profile/onboarding/Desktop paths.

Append `--pack out/dev/share/hacker-elite/examples/packs/org.example.help` for the
installed original example. It contributes translated text; C++ keeps the reveal
timing and flow. Add `--locale fr` for its French briefing. Supply
`--fallback FONT_FILE` if the chosen fonts lack a required glyph. The example
has no retail assets.

`--smoke-test` in live mode waits for startup help to complete, presents it and
exercises the C++ Exit action. The preview and asset-free
shell keep their first-frame smoke close. Startup catalog/layout failures stop
before publishing the screen. Exit has no script failure path.
There is no default-provider fallback or live file reload.

[The pack guide](docs/CONTENT_PACKS.md#l1a-cpp-login-help) describes UI catalog
selection and retirement of `login-help-v1`. [Current evidence](docs/evidence/cpp-login-help.md)
records native timing, translated frames, cancellation and compatibility limits.
Run `ctest --preset dev -R '^login-help-'` for the frame/window checks.

## Inspect game dates without retail assets

The installed date probe uses Uplink's twelve 30-day months. Encode fields with
a full year and one-based month/day, or decode unsigned 32-bit serial seconds:

```sh
out/dev/bin/hacker-elite-date-probe --encode 2010 3 24 8 6 5
out/dev/bin/hacker-elite-date-probe --decode 1251360365 --format out/dev/share/hacker-elite/icu/icudt79l.dat en out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Use the `.exe` under `out/windows/bin` on Windows. Raw conversion needs no data
files. Formatting needs the explicit installed ICU file and pack directories;
append translation pack directories after the base directory. `en-xa` selects the
authored pseudo-locale. JSON includes numeric fields and each text provider/locale.
The English result is `08:06.05, 24 March 2010` (long) or `08:06, 24-3-2010` (short).
Invalid fields/overflow return an error without JSON; February 30 is valid.

Serial zero means logical 1970-01-01; the maximum is 2108-02-01 06:28:15.
These are game-calendar values, not Unix timestamps or an original save layout.
The probe supplies a session-initialization prerequisite; a running session,
clock advancement, boot and restoration remain pending. Run
`ctest --preset dev -R '^game-date-'` for focused checks. See the
[calendar contract](docs/CONTENT_PACKS.md#implemented-m9a1-game-calendar) and
[evidence](docs/evidence/game-calendar.md).

## Inspect the selected session starting date

The session probe invokes the selected starting-date rule with an explicit uint32
seed, without retail assets or profiles:

```sh
out/dev/bin/hacker-elite-session-probe --start-date 12345 out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Use the corresponding `.exe` under `out/windows/bin` on Windows. Add enabled custom
pack directories after the base directory. JSON reports the selected provider,
checked date/fields, final RNG state and gameplay identity. Zero input seeds
normalize to one. Errors produce no JSON and never invoke the base provider as a
fallback. The current rule advances the 360-day calendar from 24 February until
at least 24 March 2010, using the portable source-engine RNG.

This prepares a date/RNG candidate only. Complete candidate construction is available
below; live clock, persistence and boot remain pending. This does not reproduce
native libc RNG or world simulation. Base 0.20.0/runtime v20 change gameplay
identity; older checkpoint identities need explicit compatibility handling. Run
`ctest --preset dev -R '^session-start-date-'` for default/custom checks. See the
[host contract](docs/CONTENT_PACKS.md#implemented-m9a2-session-starting-date) and
[evidence](docs/evidence/session-start-date.md).

## Inspect a complete session candidate

Supply a connected standalone checkpoint directory, agent name and a prepared
594x315 TIFF mask, with an explicit seed or `auto`:

```sh
out/dev/bin/hacker-elite-session-probe --create /path/to/checkpoints Agent /path/to/mask.tif 12345 out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
```

To load/scale the mask from an explicit retail dataset instead:

```sh
out/dev/bin/hacker-elite-session-probe --create-retail windows-linux /path/to/Uplink /path/to/checkpoints Agent auto out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Use `macos` for that archive layout and `.exe` under `out/windows/bin` on Windows.
The checkpoint's map variant selects the original/DEFCON mask independently of the
host OS. Add custom pack directories, then optionally `--locale en-xa` or another
locale. Output includes complete starting values, catalog references/arguments and
rendered text; passwords and access-code values are omitted. Inputs are read-only.
That inspection JSON is not a session save format.

Base 0.20.0/runtime v20 add the shared gateway-location and initialization rules.
Earlier checkpoint identities need explicit migration; legacy records without
identity cannot authorize creation. The same copied generator passes through host/
account generation, selected date and initial delivery. Auto seed acquisition uses
std::random_device; retain its resulting candidate across persistence retries.
This prepares the supported six-host state, not a native World or live session.
Persistence, clock advancement and boot remain pending. Run
`ctest --preset dev -R '^session-creation-|^gateway-selection-contract$'` for focused
synthetic checks. See the [pack API](docs/CONTENT_PACKS.md#implemented-m9a3-session-creation)
and [evidence](docs/evidence/session-creation.md).

## Inspect a standalone session record

The session probe can validate an explicit HESESS01 record against a connected
standalone checkpoint and the selected content:

```sh
out/dev/bin/hacker-elite-session-probe --restore /path/to/Agent.state0 /path/to/checkpoints Agent out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base --locale en-xa
```

Use `.exe` under `out/windows/bin` on Windows. The probe preserves files and
prints redacted inspection JSON. It restores saved values without executing Lua
or repeating initial mail/mission delivery. Catalog-only/release changes remain
compatible; changed gameplay or unsupported persistent provider state fails.
Native/ScummVM saves are unsupported. This command does not write records or
select a slot. The storage probe below supplies generation-checked storage before
live boot.
Run `ctest --preset dev -R '^session-record-'` for synthetic contracts. See the
[record contract](docs/CONTENT_PACKS.md#implemented-m9b1-session-records) and
[evidence](docs/evidence/session-record.md).

## Exercise session storage

The installed storage probe writes only to the explicit connected-checkpoint
directory. Create from a prepared 594x315 mask and explicit seed, then inspect:

```sh
out/dev/bin/hacker-elite-session-storage-probe --create /path/to/checkpoints Agent /path/to/mask.tif 12345 out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
out/dev/bin/hacker-elite-session-storage-probe --load /path/to/checkpoints Agent out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
out/dev/bin/hacker-elite-session-storage-probe --save-current /path/to/checkpoints Agent 1 out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Use `.exe` under `out/windows/bin` on Windows. Save-current requires the expected
generation, preserves restored values and advances generation after publication.
Create refuses existing state; corrupt-only or incompatible slots never trigger
regeneration. Load is read-only and reports recognized-damage recovery. Inspection
redacts credentials; `--locale en-xa` may follow pack directories. The store requires
a quiescent directory and preserves the selected slot while replacing the other.
It does not change .usr/.tmp, activate live state, manage Windows ACLs or promise
power-loss durability. See the [contract](docs/CONTENT_PACKS.md#implemented-m9b2-session-storage)
and [evidence](docs/evidence/session-storage.md). Run
`ctest --preset dev -R '^session-storage-'` for synthetic storage/retry checks.

## Exercise prepared session opening

The storage probe's --open mode publishes an owned session after a checked restore
or first save. It uses mask/seed only if there is no existing record:

```sh
out/dev/bin/hacker-elite-session-storage-probe --open /path/to/checkpoints Agent /path/to/mask.tif 12345 out/dev/share/hacker-elite/icu/icudt79l.dat out/dev/share/hacker-elite/packs/org.hackerelite.base
```

Use `.exe` under `out/windows/bin` on Windows. Existing sessions restore without
reading the mask or parsing the seed, and without rewriting files or rerunning Lua.
The live route returns to disconnected localhost; saved routes, boot status and
other state remain intact. Output reports created/restored and recovery, redacting
credentials. Invalid locale formatting fails before publication. The owner lives
for the probe invocation. The live frontend uses the same prepared owner to enter
boot after connection completion; see the startup section below.

C++ callers retain a SessionOpening across destination/save failure, then publish
it once through GameSession. A failed attempt preserves the old active model and
the candidate; first-save retry does not recreate it. Run
`ctest --preset dev -R '^session-opening-'` for lifecycle and synthetic probe checks.
See the [contract](docs/CONTENT_PACKS.md#implemented-m9c1-session-opening) and
[evidence](docs/evidence/session-opening.md).

## Working documents

| Document | Purpose |
| --- | --- |
| [AGENTS.md](AGENTS.md) | Reusable working agreement, verification and automatic local commits. |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Standalone libraries, layout, ownership, toolchains, scripting and localization decisions. |
| [Content packs](docs/CONTENT_PACKS.md) | Evolving default/custom pack contract, script APIs, replacement, catalogs and save compatibility. |
| [UPLINK-ARCHITECTURE.md](UPLINK-ARCHITECTURE.md) | Copied native findings and ScummVM behavior/source mappings, updated as migration lands. |
| [PLAN.md](PLAN.md) | Migration stages and acceptance conditions. |
| [PROGRESS.md](PROGRESS.md) | Current checkpoint, completed work, checks and next slice. |
| [Migration source](docs/migration-source.md) | Source revision, pending work, provenance and known gaps. |
| [Kickoff prompt](docs/migration-kickoff.md) | Original M1 shell request; use PROGRESS.md to resume subsequent slices. |

The source reference is currently the sibling `/Users/alex/Workspace/scummvm-uplink`
checkout. Its code links and optional Ghidra workflow links need that local
workspace; the standalone build will not. The
[source manifest](docs/source-manifest.json) identifies the inspected bytes.

## Check the gateway boot screen

Run `ctest --preset dev -R '^gateway-boot-contract$'` for the fixed C++ OS
sequence and French catalog contributions. Synthetic fonts/assets exercise timer/
resize order, all package bands, check rows, drawing, failure rollback and
cancellation. The first download text/tooltips prepare before publication;
later caption errors freeze the accepted frame and leave Return usable.

The screen stages fourteen done.wav cues and emits one completion intent while
retaining its rows. Frontend owns audio execution, checked completion save/retry
and Desktop handoff. The former boot Lua API is retired under base 0.74.0/runtime
v74; v73 sessions reject unchanged without conversion. Catalog-only changes keep
current compatibility. See [the pack contract](docs/CONTENT_PACKS.md#l1c9-c-gateway-boot)
and [current evidence](docs/evidence/cpp-gateway-boot.md). CI is configured;
[PROGRESS](PROGRESS.md) records the platforms and checks actually run.

## Start a saved session through onboarding

With --login, an explicit --profiles directory and the selected retail resources,
New User now continues from connection acknowledgement into the actual OS download
and gateway checks. Session creation uses the saved map variant's mask. A complete
session saves before boot owns the screen; missing assets or save failure keep the
connection and offer Retry/Enter. Retry retains a prepared world and does not repeat
initial mail/mission delivery. Return to login preserves files.

The check sequence prepares Desktop, saves boot completion and transfers owners.
Failed preparation or storage retains the rows and unfinished session for explicit
Yes/No retry. The completed default enters Started, Setup/tutorial choice and Links.
Compatible checkpoints can now enter explanation or boot from login Proceed.
Existing session records found during startup restore before mask/seed/rule work;
already booted records restore directly into Desktop with Log on complete, then
Links. Restore changes no saved bytes or generation and never repeats boot/delivery.

Run `ctest --preset dev -R '^session-startup-contract$'` for synthetic frontend
journeys, including a real partial-write failure on POSIX and French boot catalogs.
No retail assets are needed for these checks. Installed-content/CI results and
platform limits are recorded in [PROGRESS.md](PROGRESS.md). Current base 0.31.0/runtime
v31 includes selected startup, autosave and checked in-session saves; save wire
versions remain unchanged. See the
[startup contract](docs/CONTENT_PACKS.md#implemented-m9c2b-frontend-session-startup).

## Restore a completed session

Run `ctest --preset dev -R '^login-restore-contract$|^session-startup-contract$'`
for supported checkpoint and completed-session restoration. The synthetic checks
cover restart, all supported saved fields, Code independence, disconnected entry,
paused clock/resume, missing-resource retry, stale publication, selected custom
navigation and logoff followed by Proceed. The startup journey also renders en-xa
with the calendar fixture font. No retail assets or personal profiles are used.

Proceed on a compatible booted record prepares the HUD and Log on complete page
before replacing login. OK opens Links directly. It uses the selected navigation
provider, skips boot and reads no world-generation mask. A failed destination keeps
login/fields and offers explicit retry. Restoration validates the current selected
gameplay identity; mismatched records reject unchanged. See [evidence](docs/evidence/booted-restore.md)
and [pack authoring](docs/CONTENT_PACKS.md#implemented-m7c3b-booted-restoration).

## Automatic saves

Published sessions now autosave after strictly more than 60 whole real-time seconds,
including while paused or booting. C++ owns that timer. The SDL loop
wakes idle sessions for autosave without treating them as animated. Successful
saves preserve live state and advance generation; a failed write preserves the
session and selected files, shows feedback and waits for the next interval.
Observing cancellation stops the scheduler once with explicit feedback.

Run `ctest --preset dev -R '^session-autosave-contract$'` for synthetic timing,
paused scheduling, checked write/retry, restart, cancellation and retired API checks. No
retail assets or profiles are required. Checked shutdown saving is described below.
Base 0.91.0/runtime v91 retire session.autosave, session-autosave-v1 and its Lua
script; v90 sessions reject unchanged. Catalog translations remain compatible.
See [evidence](docs/evidence/cpp-autosave.md),
[current ownership](docs/CONTENT_PACKS.md#l1d17-c-autosave-scheduling) and
[actual platform results](PROGRESS.md).

## Inspect first-time preferences

The new asset-free `hacker-elite-preferences-probe DIRECTORY` reads the standalone
application flag. `--first-time DIRECTORY true|false` sets it through checked staged
replacement. Supply an existing disposable directory; no default location is
chosen. A missing file reports `first_time: null`, distinct from false. The file is
`preferences.json`; retail options and agent records are not read or modified.

Run `ctest --preset dev -R '^preferences-contract$'` for separate-process round
trips, invalid-file rejection, unchanged-value writes and storage failure/retry.
The live application now uses the startup policy below. See
[storage details](docs/evidence/firsttime-preferences.md).

The [M8/M9 requirement audit](docs/evidence/onboarding-session-audit.md) records
local onboarding/session acceptance and its limits. The startup contract now
reopens UI-generated selected and completed saves in a second frontend process,
with no world mask and no profile/session rewrites. Persistent Lua mission state,
native/legacy save conversion, audio and other-platform acceptance remain pending.

## First-time startup

A live launch with `--profiles ACTIVE_DIRECTORY` now chooses loading or login from
saved first-time settings. Without a saved flag, an empty roster starts New User;
otherwise it opens login. A saved false flag keeps login even after the last agent
is retired. A saved true flag keeps onboarding available across restart.

`--preferences DIRECTORY` selects an existing isolated settings directory. Otherwise
SDL selects the HackerElite application directory. `--startup login` skips automatic
selection and default-directory discovery for developer login checks. If you also
supply `--preferences`, later navigation still updates that record. Live login
without `--profiles` remains a storage-free developer view.

Successful New User, Return, resume, gateway/session completion and logoff update
the flag through C++ and checked storage. Failed settings writes keep the
current screen/game and offer Yes to retry settings only. No continues with the
older saved flag. Startup settings/roster errors offer a separate explicit retry from
login. Native options files and older patch conversions are unsupported.

Run `ctest --preset dev -R '^startup-routing-contract$|^preferences-contract$'` for
restart, C++ routing, failure/retry and application checks with synthetic assets
and disposable profiles/settings. Base 0.65.0/runtime v65 reject v64 gameplay
identities unchanged; preference format v1 is unchanged. Packs can translate
feedback but cannot replace startup choice or transition flags. See
[current evidence](docs/evidence/cpp-startup-routing.md) and
[pack ownership](docs/CONTENT_PACKS.md#l1b6-c-startup-routing).

## Save and quit

F12, window close and application quit save a published session before accepting
shutdown. The selected login Exit action uses the same checked close path. With
no live session, these commands close without writing. F12 is save-and-quit;
there is no separate save-only shortcut.

A failed save cancels the quit request and retains the session and screen. Feedback
waits for an existing dialog to close. After resolving the storage problem, make a
new quit request to retry; dismissing feedback never quits automatically. Saving
preserves the current connection and route, including during unfinished boot.

Run `ctest --preset dev -R '^session-exit-contract$|^login-exit-'` for synthetic
close, failure, retry and selected Exit checks. Current base 0.31.0/runtime v31
records support this close path; v30 gameplay records reject unchanged.
See [evidence](docs/evidence/session-exit.md) and the
[content contract](docs/CONTENT_PACKS.md#implemented-m9e2-checked-shutdown).

## Session clock

The session now owns a selected Lua clock rule. After checked boot completion,
frontend updates advance time once before updating screens. The default preserves
native strict thresholds and single steps for supported speeds, including pause/resume.
Clock state keeps saved date/speed and starts a fresh transient tick boundary on
restore. A custom clock can change pace through the same checked API. Failed rules
freeze time until reload, without falling back to default policy.

Run `ctest --preset dev -R '^session-clock-contract$'` for asset-free timing,
custom-provider, ownership and restore checks. The ordinary onboarding journey now
runs this clock on Desktop, including speed/pause controls and visible failures.
There is no world-event scheduler. M9e1 adds real-time autosave.
Base 0.23.0/runtime v23 reject preceding v22 gameplay records unchanged; save wire
versions remain fixed. See the [clock contract](docs/CONTENT_PACKS.md#implemented-m9d-session-clock)
and [evidence](docs/evidence/session-clock.md).

## Complete boot into Desktop

Desktop navigation is fixed C++ under base 0.90.0/runtime v90. Gateway setup,
local panes, map/dial completion and supported public/bank/mail routes use one
dispatcher. Text stays in catalogs. The desktop.navigation Lua replacement and
its thirteen shared UI feature flags are retired, and desktop_navigation.lua is
not installed. v89 sessions reject unchanged. Catalog-only translations preserve
gameplay identity.
[Evidence](docs/evidence/cpp-desktop-navigation.md) records native routing and
preparation/ownership checks.

Run `ctest --preset dev -R '^desktop-contract$'` for the synthetic frontend journey.
It checks completion save/retry, native Started/Setup/Links prompts, composed shared
controls, one clock/input pass, pause/resume, custom navigation and checked logoff.
No retail assets are needed. CI also configures the built contract executable
against installed base content and ICU data.

In `--login` with selected retail resources and explicit `--profiles`, completing
boot opens the HUD and Gateway prompts. No opens Links. Yes starts Tutorial and
then opens Links. Logoff prepares login and saves a disconnected copy before
retiring Desktop. A save failure leaves the session live for another logoff attempt.
Window close now uses [checked save-and-quit](#save-and-quit). Booted records can
re-enter from login through
Proceed; saved speed/date and supported state survive. Failed preparation retains
login and its fields for another explicit Proceed.

Base 0.31.0/runtime v31 reject preceding v30 gameplay records without changing them.
API/wire versions and pins are fixed. See [desktop evidence](docs/evidence/desktop.md),
[authoring API](docs/CONTENT_PACKS.md#implemented-m11a3c-desktop-navigation) and
[actual platform results](PROGRESS.md). Tutorial, full navigation, event simulation,
audio and manual/exit saves remain pending.

## Desktop header component

The C++ HUD header displays date/location and native speed icons. Visible buttons
select 0..3; Pause opens a catalog-owned dialog whose title and Close resume at
one. Other shared dialogs block header actions. Saved paused/hidden-speed states
retain their existing representation. The header emits logoff intent; Desktop
and Frontend own checked saves, disconnection and audio.

Run `ctest --preset dev -R '^hud-header-contract$'` for synthetic input/rendering,
clock boundaries, French/pseudo catalogs, pause failures and ownership checks.
The former header Lua API is retired under base 0.75.0/runtime v75. v74 sessions
reject unchanged; catalog-only changes retain current identity. See the
[current contract](docs/CONTENT_PACKS.md#l1d1-c-desktop-header),
[evidence](docs/evidence/cpp-hud-header.md) and executed checks in
[PROGRESS](PROGRESS.md).

## Desktop toolbar component

The C++ toolbar owns native staggered movement and same-button closing. Local
buttons request pane selection or close; Software requests its independent menu
toggle. Shared modals block input while movement continues. Requests are consumed
once and selection changes only after destination preparation succeeds.

Run `ctest --preset dev -R '^hud-toolbar-contract$'` for synthetic input/rendering,
movement, selected images, French/pseudo catalogs and ownership checks without
retail assets. The former Lua API is retired under base 0.76.0/runtime v76;
v75 sessions reject unchanged. Catalog-only contributions retain current identity.
See the [current toolbar contract](docs/CONTENT_PACKS.md#l1d2-c-desktop-toolbar),
[evidence](docs/evidence/cpp-hud-toolbar.md) and executed checks in
[PROGRESS](PROGRESS.md).

## Desktop notification component

C++ notification controls preserve mail/mission order, fixed arrival/reflow
movement and localized hover. Clicking the selected icon requests close; other
clicks request the captured entry. Callbacks and pending requests validate the
persisted ID and session publication. Shared modals block input while UI movement
continues. New controls request newmail.wav once at quarter gain after publication.

Run `ctest --preset dev -R '^(hud-notifications|notification-sounds)-contract$'`
for synthetic input/pixels, French/pseudo catalogs, identity, refresh failures,
queued sound and publication/retry checks. No retail assets are required. The
former Lua APIs retire under base 0.77.0/runtime v77; v76 sessions reject unchanged.
Catalog-only changes retain current identity. See the
[current contract](docs/CONTENT_PACKS.md#l1d3-c-desktop-notifications),
[evidence](docs/evidence/cpp-hud-notifications.md) and executed checks in
[PROGRESS](PROGRESS.md).

## Desktop CPU display

The passive CPU component adds the recovered title and fixed dotted scale. Labels
come from catalogs and localized text is shaped within the fixed width. English
retains native unclipped glyphs; no utilization value is invented before tasks exist.

Run `ctest --preset dev -R '^hud-cpu-contract$'` for synthetic rendering, passive
control ownership, localized clipping and catalog/gameplay identity checks. No
retail assets are needed. This slice preserved the preceding gameplay identity;
current compatibility is described below. The component is composed into Desktop; task
execution and full native rendering parity remain unverified. See the
[evidence](docs/evidence/hud-cpu.md),
[catalog contract](docs/CONTENT_PACKS.md#implemented-m11a2c-cpu-labels) and
[progress](PROGRESS.md).

## Desktop compact-map component

[CompactMap/CompactMapView](src/ui/compact_map.h) retain ordinary/DEFCON images,
native bounds/projection, connected route stippling and hover. C++ owns the strict
100-ms animation threshold and fixed expand/disconnect intents. Route/publication
checks guard pending actions; shared modals block input and pause retains timing.
Desktop owns actual mode transitions and checked route/connection consumers.

Run `ctest --preset dev -R '^compact-map-contract$'` for synthetic pixels, input,
strict timing/pause/wrap, French/pseudo catalogs, preparation and ownership checks
without retail assets. Mode/layout checks retain shared phase/boundary and control
identity. The former Lua API retires under base 0.78.0/runtime v78; v77 sessions
reject unchanged. Catalog-only changes preserve current identity. See the
[current contract](docs/CONTENT_PACKS.md#l1d4-c-desktop-compact-map),
[evidence](docs/evidence/cpp-compact-map.md) and [PROGRESS](PROGRESS.md).

## Initial gateway Links component

[Links/LinksView](src/ui/links.h) prepare saved rows with native geometry,
gradients and display icons. C++ owns display cycling and connection intents;
Desktop prepares the dialler. Host names retain producer-owned SessionText,
while headings/tooltips use the existing catalogs. Long lists use the filter and
scrollbar described below.

Selected Lua world.link-policy owns removal permission. The default protects
InterNIC 458.615.48.651. GameSession validates saved index/address/host identity,
prepares a candidate, then commits after view preparation succeeds. No other link
or world host is removed. Save persists the resulting list normally.
[The custom example](examples/packs/org.example.link-policy/manifest.json) protects
the test machine instead of InterNIC through the same game API; enable it with
--pack and create a profile for that selection. It changes no C++ view code.

Run `ctest --preset dev -R '^(links-contract|links-filter-contract|desktop-contract)$' --output-on-failure`.
Authored checks cover native/default and custom permission, prepared/moved/stale/
cancelled removals, save/reload and view lifetime. Base 0.95.0/runtime v95 retire
desktop.links, its three exports/five hosts, two feature flags and Lua file.
v94 sessions reject unchanged; catalogs and save fields/formats stay fixed.
See [the current API](docs/CONTENT_PACKS.md#l2b-link-permission-and-c-links-view),
[evidence](docs/evidence/world-link-policy.md) and [progress](PROGRESS.md).

## UN05 music decoding

M10a adds a device-free MikMod decoder and installed PCM probe. The app remains
silent. Configure/build/install with the existing presets; no system MikMod
package is needed. If an existing build uses fully disconnected FetchContent,
allow the new pinned dependency to download once:

```sh
cmake --preset dev -DFETCHCONTENT_FULLY_DISCONNECTED=OFF
cmake --build --preset dev --parallel
ctest --preset dev -R '^un05-contract$' --output-on-failure
cmake --install build/dev
out/dev/bin/hacker-elite-music-probe /path/to/track.uni /tmp/track.pcm 96000 48000
```

Windows uses the windows preset and bin/hacker-elite-music-probe.exe. The standalone
probe installs under bin on macOS too. Arguments are input, output, optional frame
count and optional rate. Defaults are 48,000 frames at 48,000 Hz. Output is raw
signed-16 little-endian stereo, with JSON geometry, frame count, nonzero sample
count and SHA-256 on stdout. The rate must be 8,000..65,535 Hz and the request at
most 30 seconds. Input is capped at 32 MiB. Use a separate destination; output can
replace an existing PCM file. No audio device opens and nothing is played.

The public test generates original one-note UN05 fixtures and checks decoding,
rewind/replacement, corrupt/oversized input and ownership. MikMod is static C11,
with two hash-checked source fixes documented in [decoder evidence](docs/evidence/un05-decoder.md)
and [notices](LICENSES/MikMod-NOTICES.txt). Existing minimum toolchain versions
still apply. Local checks cover Intel macOS; configured Linux/Windows CI has not
been run here. Retail inputs and PCM captures are excluded from Git. WAV effects,
SDL playback, selected playlist policy, gain/mute and audible acceptance remain
later M10 slices. No Lua/content contract or gameplay save identity changes.

## WAV effects and voice ownership

M10b adds device-free PCM WAV decoding and a bounded shared effect voice pool.
The app remains silent. Build/install with the existing presets, then run:

```sh
ctest --preset dev -R '^effect-voices-contract$' --output-on-failure
out/dev/bin/hacker-elite-sound-probe /path/to/effect.wav /tmp/effect.pcm
```

Windows installs bin/hacker-elite-sound-probe.exe. The macOS probe also installs
under bin. Output is raw signed-16 little-endian PCM at the source rate/channel
count. JSON reports rate, channels, frames, format and SHA-256. Input must be a
complete RIFF PCM 8/16-bit mono/stereo WAV at 8,000..96,000 Hz, at most 8 MiB.
Use a separate output path; an existing PCM destination can be overwritten.
No system audio package or device is needed. The pinned SDL build owns decoding
and conversion. [Evidence](docs/evidence/wav-effects.md) describes supported
formats, resource bounds and independent synthetic/optional retail checks.

The 15-voice C++ mechanism checks overlap, selective replacement, stale handles,
cache budgets and teardown at unity gain. SDL device/mixing, selected game sound
requests, gain/mute and actual playback remain later M10 slices. This changes no
Lua/content contract or gameplay save identity.

## SDL audio device probe

M10c adds owned SDL streams/device, bounded control-thread refill and independent
effect/music gain inputs. The normal app remains silent until selected policy
and frontend integration land. Build/install with the existing presets, then:

```sh
ctest --preset dev -R '^audio-output-contract$' --output-on-failure
SDL_AUDIO_DRIVER=dummy out/dev/bin/hacker-elite-audio-probe effect.wav track.uni --silent
```

The public test generates original WAV/UN05 fixtures and forces SDL's dummy audio
driver. It observes real SDL postmix samples, overlap/resampling, active gain/mute,
queued completion and teardown. No physical sound or retail assets are needed.

The probe takes a WAV effect, a UN05 track and optional --silent. It previews both
for at most three seconds, then closes its owned streams/device. --silent uses
zero gain while still advancing playback. Without SDL_AUDIO_DRIVER=dummy it uses
the platform's default device; without --silent it plays at unity gain. JSON
reports driver and effect_finished/music_finished; a long track can remain
unfinished at the preview cap. Windows installs bin/hacker-elite-audio-probe.exe;
the macOS probe also installs under bin. For PowerShell, set
`$env:SDL_AUDIO_DRIVER = "dummy"` before invoking it. Device/backend errors fail
explicitly, with no dummy fallback.

[Evidence](docs/evidence/audio-output.md) describes ownership, scheduling and
validation. Local checks cover Intel macOS with dummy audio. Hardware/listening,
native mix/latency, hotplug and other-platform execution remain unverified. The
existing minimum toolchains, base pack and gameplay identity remain unchanged.

## Menu music

C++ MenuMusic owns the native six-track order, request/enabled state and exact
85/128 gain. Repeated requests preserve playback. Disabling stops music and resets
the index; re-enabling starts bluevalley on the next update. Current-track EOF
loops the retained module in the same SDL stream. Playback must report finished
before the playlist advances. AudioOutput owns decoding, refill and master gain.

```sh
ctest --preset dev -R '^(menu-music-contract|frontend-music-contract|audio-preferences-contract)$' --output-on-failure
SDL_AUDIO_DRIVER=dummy out/dev/bin/hacker-elite-menu-music-probe \
  windows-linux /path/to/resources
```

Use macos for the six-archive retail dataset, independently of host OS. The probe
is silent and runs for 2.4 seconds; JSON reports finished state and the last
resource/gain/repeat selection. It needs no ICU data or content pack. Public
checks use authored UN05/WAV data and real missing/corrupt resource failures.

Base 0.92.0/runtime v92 retire menu.music, menu-music-v1, three exports, two hosts
and scripts/menu_music.lua. v91 sessions reject unchanged; catalog-only
translations preserve gameplay identity. [Current ownership](docs/CONTENT_PACKS.md#l1d18-c-menu-music)
and [evidence](docs/evidence/cpp-menu-music.md) record the contract and adapters.

## Live menu music

Live --login starts music before first draw and retains one device/owner across
onboarding, boot, Desktop and logoff. Idle and paused screens wake at 16 ms to
service audio; session speed does not change playback. Accepted close stops music
after any required save. Resource/device failures end the run with an error;
failed owners do not retry automatically. Shell/static previews need no audio
backend. Saved music enable/volume, mute and effect controls keep their independent
owners. Dummy playback and component checks do not prove listening, native loop
seams or physical-device parity. Audible acceptance remains open.

## Shared-control click sound

Live shared controls play sounds/mouseclick.wav at native 32/128 gain on valid
mouse-down paths, including repeated presses. Hover, release, keyboard activation
and passive controls stay silent. C++ preloads the sample once and uses the same
fifteen effect voices as other sounds. Missing/corrupt click data logs once and
stays unavailable until a fresh owner retries; gameplay can continue without it.
Accepted close blocks late feedback after required saving.

Run `ctest --preset dev -R '^click-sound-contract$' --output-on-failure` for
synthetic PCM, gain, cached playback, resource failure, press routing and lifetime
checks. Base 0.93.0/runtime v93 retire ui.click, ui-click-v1, configure/click_sound
and the Lua file. Prior v92 sessions reject unchanged. No catalog or save schema
changes. [The current contract](docs/CONTENT_PACKS.md#l1d19-c-click-feedback)
and [evidence](docs/evidence/cpp-click-sound.md) describe ownership and the source
preload adapter. Dummy output does not prove listening or native sample/latency
parity; other-platform execution remains separate.

## Initial connection sounds

The C++ initial-loading controller requests server-arrival, accepted-digit,
ringout and pickup sounds. It preloads twelve samples on entry, then stages
one-shot requests with its existing phase/digit timing. Frontend plays them
through the shared cache/voice pool before handing off to About. Missing/corrupt
sounds skip without stopping the UI; failed transitions publish no staged audio.

Run `ctest --preset dev -R '^loading-sounds-contract$' --output-on-failure` for
synthetic cue, playback, cancellation and frontend checks. Initial cue policy is
fixed C++; its former Lua sound hosts are retired under base 0.73.0/runtime v73.
[The current evidence](docs/evidence/cpp-initial-loading.md) records timing and
compatibility. These checks use dummy audio; physical/listening and other-platform
acceptance remain open. Gateway/boot use the same transport below.

## Gateway and boot sounds

C++ gateway connection plays departure/arrival and accepted dialler digits at
native quarter gain. Gateway acknowledgement stays silent. C++ boot requests done
once per fourteen check rows, with silent download and completion phases. Both
use the shared cache and fifteen effect voices. Failed preparation/save attempts
produce no candidate audio; explicit retries do not replay accepted commands.

Run `ctest --preset dev -R '^gateway-sounds-contract$' --output-on-failure` for
synthetic fixed connection/boot sequences, queue rollback and frontend
publication/retry checks. Both connection and boot use C++ cue policy; their
former sound hosts and replacement scripts are retired under base 0.74.0/runtime
v74. [Current evidence](docs/evidence/cpp-gateway-boot.md) records native order
and tested limits. Dummy audio does not establish listening or physical
playback. Other UI sounds remain later M10 work; saved controls are described below.

## Saved audio settings

Live frontend audio now uses saved music/effects volumes, global mute and music
enable. Both volume defaults are 192 on the source 0..256 master scale. Global
mute and zero volume leave playback running silently; disabling music stops/resets
the default playlist. Lua track/sample gain still multiplies the user master.

Use an existing standalone preferences directory:

```sh
out/dev/bin/hacker-elite-preferences-probe --audio /path/to/preferences
out/dev/bin/hacker-elite-preferences-probe --audio /path/to/preferences 128 192 false true
```

The four write values are music volume, effects volume, global mute and music
enable. Volumes accept integers 0..256; booleans accept true/false. A successful
write preserves first-time state and applies on the next launch with that
preferences directory. Options UI and live file watching remain unsupported.
--startup login still loads an explicitly supplied preferences directory's audio.
Invalid initial settings retain login and offer an explicit read retry.

V1 records read unchanged; an audio write upgrades a valid record to v2. Audio
writes can preserve unset first-time state until the existing startup rule chooses
it. Invalid/unsupported records remain untouched. Session/gameplay identity stays
v35. Run `ctest --preset dev -R '^audio-preferences-contract$' --output-on-failure`
for storage, live gain/mute and failure/retry checks. [Evidence](docs/evidence/audio-settings.md)
records source/native distinctions and remaining physical/platform limits.

## Expanded-map viewport component

[WorldMapViewport/View](src/ui/world_map_viewport.h) prepare the ordinary or
DEFCON large map with recovered projection, zoom, edge panning and clipped opaque
drawing. The camera can be copied and its texture prepared before publication;
pan reuses the texture. No retail assets are needed for
`ctest --preset dev -R '^world-map-viewport-contract$' --output-on-failure`.
Synthetic checks cover numeric/timing boundaries, image selection, retained
pixels, staged zoom and caller render-state restoration.

Desktop starts with the compact map. ExpandedMap below supplies labels/controls;
Desktop mode handoff is implemented, with route editing and dialling still pending.
The viewport itself adds no Lua or save contract. Native OpenGL pixel parity and
other-platform execution remain unverified. See
[evidence](docs/evidence/expanded-viewport.md) and [progress](PROGRESS.md).

## Map label placement

[WorldMapLayout](src/ui/world_map_layout.h) supplies the expanded map's placement
mechanism: eight native label positions, weighted collision costs and bounded
incremental layout. A separate UI seed leaves gameplay randomness untouched.
Temporary labels can be refreshed without moving completed known labels.

Run `ctest --preset dev -R '^world-map-layout-contract$' --output-on-failure`.
The check needs no display or retail assets. It measures overlap independently,
checks clipping/termination, exercises timeout continuation and verifies temporary
bookkeeping and input rejection. ExpandedMap below consumes its measured-label
API; Desktop now consumes expansion/return. Exact native random choices and
other-platform execution remain unverified. See [evidence](docs/evidence/map-label-layout.md).

## Expanded-map locations and controls

[ExpandedMap](src/ui/expanded_map.h) draws ordinary/DEFCON large maps, measured
labels, colored markers, routes and hover panels. C++ owns fixed visibility,
color, strict 200-ms animation pacing, zoom and map actions. Catalogs retain
labels, tooltips and whole-grapheme status reveal. Text/control/state preparation
finishes before publication; errors retain the previous view and state.

Run `ctest --preset dev -R '^(expanded-map-contract|route-edit-contract|map-handoff-contract)$' --output-on-failure`.
Fixtures use authored resources. The expanded-map driver also accepts `--app`
with a built or installed executable to check startup/close and rejected retired
APIs. Base 0.79.0/runtime v79 retires the expanded-map, route-snapshot and route-edit
Lua APIs; v78 sessions reject unchanged. Catalog-only changes retain current
identity. See the [current contract](docs/CONTENT_PACKS.md#l1d5-c-desktop-expanded-map),
[evidence](docs/evidence/cpp-expanded-map.md) and [PROGRESS](PROGRESS.md).

## Desktop map expansion and return

Click the compact map to expand it, then use Close or connected Cancel to return.
The remote page remains underneath; camera and stipple phase survive switches.
Selected Lua owns mode choice and the quarter-gain close cue. Both map controllers
live in C++; only the visible one updates. Shared modal controls, logoff and
checked shutdown keep their existing ownership.

Run `ctest --preset dev -R '^(map-handoff-contract|desktop-contract)$' --output-on-failure`.
These checks use authored images and samples, without retail assets. CI also runs
the new driver with installed ICU/base content. Base 0.37.0/runtime v37 rejects
older gameplay identities read-only; API 1 and save formats remain unchanged.

Failed preparation retains the current view, discards cues and cancels navigation
with explicit feedback; a new Desktop is required after that failure. Map connection
and disconnection are implemented below; quick-link connection is also implemented below.
Save is implemented as described below. See [pack API](docs/CONTENT_PACKS.md#implemented-m11b1c-desktop-map-handoff),
[evidence](docs/evidence/map-handoff.md) and [progress](PROGRESS.md).

## Saved route snapshot

Expanded-map Save copies the complete ordered route, including localhost, and
reveals "Connection saved". It also works while connected. The saved snapshot
is independent of later route changes; Save itself writes no profile file.
Existing autosave/logoff/shutdown triggers persist it with other session state.
C++ owns Save; catalog packs can translate its text.

Run `ctest --preset dev -R '^(expanded-map-contract|map-handoff-contract|session-record-contract)$' --output-on-failure`.
Authored fixtures check fixed behavior, translations and rollback; no retail
assets are required. Base 0.79.0/runtime v79 rejects v78 gameplay identities
unchanged. API 1 and save wire formats remain unchanged. Map and quick-link
connections are implemented below. See
[pack API](docs/CONTENT_PACKS.md#implemented-m11b2a-route-snapshot) and
[evidence](docs/evidence/route-snapshot.md).

## Editing and loading routes

While disconnected, click a map location to append it or remove only that hop.
Other hops keep their order and localhost stays first. Save copies the route;
Load restores that independent snapshot. Cancel clears a planned route and keeps
the map open; Cancel again at localhost closes it. Connected edit/load requests
show the disconnect-first caption. Connection/dialling consumers remain separate.

C++ uses the existing checked operations. Text, label/control changes and cues
prepare before mutation; failed preparation retains the old route/view and
reports once. Addlink plays through shared frontend audio after
accepted edits. Load/reset add no success caption or sound.

Run `ctest --preset dev -R '^(route-edit-contract|expanded-map-contract|map-handoff-contract|desktop-contract)$' --output-on-failure`.
Fixtures are authored; no retail assets are required. Existing CI also runs the
route driver with installed content. Base 0.79.0/runtime v79 rejects v78 gameplay
identities unchanged, with save wire versions unchanged. See
[pack API](docs/CONTENT_PACKS.md#implemented-m11b2b-route-edits-and-loading) and
[evidence](docs/evidence/route-edits.md).

## Map disconnection

A connected map's Disconnect now resets the live route to localhost and displays
the gateway notice. The saved route is retained. Expanded mode remains open until
OK/Return returns to Links; Return waits while paused, while mouse OK works.
The localized whole-grapheme caption continues revealing during pause. Default
and custom navigation use the same checked host, with preparation failure leaving
the previous connected page/map intact. No extra disconnect cue or save is issued.

Run `ctest --preset dev -R '^(desktop-disconnect-contract|map-handoff-contract|desktop-contract)$' --output-on-failure`.
The new contract uses authored fonts/maps and a valid connected SessionState;
normal map connection is implemented below. No retail assets are required.
CI also configures the driver against installed content; that does not establish
another platform passed. Current base 0.46.0/runtime v46 rejects older gameplay
identities read-only. Native logs/security/trace/account side effects remain
unsupported. See [pack API](docs/CONTENT_PACKS.md#implemented-m11b3a-map-disconnection),
[evidence](docs/evidence/desktop-disconnect.md) and [progress](PROGRESS.md).

## Desktop keypad

[DesktopDialler](src/ui/desktop_dialler.h) owns the fixed keypad, native digit
pacing, skipped protocol bytes, highlight/cues and completion in C++. It reuses
PhoneDialler presentation and preserves pause, preparation failure, control
ownership and cancellation. Completion is delivered once before controls are
removed; Desktop retains checked destination and connection publication.

Run `ctest --preset dev -R '^(desktop-dialler-contract|desktop-connection-contract|desktop-quick-link-contract|bank-contract|finance-contract)$' --output-on-failure`.
Authored fixtures need no retail assets. The dialler driver accepts `--app` with
a built/installed executable for login startup/close and retired-API rejection.
Base 0.80.0/runtime v80 retires the dialler Lua API; v79 sessions reject unchanged.
Catalog-only changes preserve current identity. Protocol numbers remain separate
from translated display text. See the [current contract](docs/CONTENT_PACKS.md#l1d6-c-desktop-dialler),
[evidence](docs/evidence/cpp-desktop-dialler.md) and [PROGRESS](PROGRESS.md).

## Live map connection

Expand the map, plan a route and choose Connect to dial the last hop. Supported
endpoints are localhost and the public server. Completion checks the current route,
so edits made while dialling affect the destination. Unsupported endpoints report
unavailable without fabricating a connection. The saved route remains independent.

The public server shares its About/Menu/Membership presentation with onboarding,
retains the HUD and omits Return to login. Membership Continue reports registration
unavailable. Connected map Disconnect returns through the gateway notice to Links.
Pause stops dial progression and Return, while public reveal/movement continues.
Quick-link connection is implemented below; account routing and native world
side effects remain pending.

Run `ctest --preset dev -R '^(desktop-connection-contract|desktop-contract|desktop-dialler-contract|public-server-about-contract|public-server-menu-contract|public-server-membership-contract)$' --output-on-failure`.
Authored checks include frontend digit playback through SDL dummy postmix. No retail
assets are required by tests. CI configures the installed driver; other-platform
execution and native audiovisual parity must be verified separately. Current base
0.46.0/runtime v46 rejects older gameplay identities read-only. See
[pack API](docs/CONTENT_PACKS.md#implemented-m11b3b2-live-map-connection),
[evidence](docs/evidence/desktop-connection.md) and [progress](PROGRESS.md).

## Quick-link connection

Click a saved link with the map collapsed to dial that site directly. Starting a
supported quick dial disconnects and clears the planned route; completion resets
again and connects to the originally released address. Route edits or deleting that
saved row during dialling do not change its target. The saved route snapshot stays
independent. Unsupported sites retain the old page, route and pending keypad.

Run `ctest --preset dev -R '^(desktop-quick-link-contract|desktop-connection-contract|desktop-contract|links-contract)$' --output-on-failure`.
Authored fixtures check default routing and custom Lua suppression/errors/redial.
The same built driver has a separate --quick-links mode; no retail assets are
needed. CI configures an installed-content check; actual platform results are in
[PROGRESS.md](PROGRESS.md). Current base 0.46.0/runtime v46 rejects older gameplay
identities read-only. Account routing is implemented below; native world effects remain pending.
See [pack API](docs/CONTENT_PACKS.md#implemented-m11b3c-quick-link-connection) and
[evidence](docs/evidence/quick-link.md).

## Financial local pane

Click Finance to open the current account summary. C++ owns its initial loading
text, first poll, strict greater-than-five-integral-seconds refresh and fixed
Close/Account actions. Game pause stops polling. The delta lasts one poll and
retains native signed 32-bit wrap and the previous-balance -1 sentinel.

The account row starts the existing account dial; closing Finance leaves that
dialler and remote pages independent. Opening Finance preserves expanded-map
mode; map expansion retires the pane after preparation. Catalog-only translations
preserve gameplay identity. One current account is supported. Recurring loan
interest now uses the shared world update; transfers and arbitrary bank
authentication remain separate work.

Run `ctest --preset dev -R '^(finance-contract|desktop-contract|map-handoff-contract|bank-contract)$' --output-on-failure`.
The finance driver accepts `--app` for startup/close and retired-API rejection.
Base 0.88.0/runtime v88 retire desktop.finance and desktop-finance-v1; v87 saves
reject unchanged without conversion. See the [current contract](docs/CONTENT_PACKS.md#l1d14-c-finance-pane),
[evidence](docs/evidence/cpp-finance-pane.md) and [PROGRESS](PROGRESS.md).

## Account dial and bank management menu

Click the current FINANCIAL row to dial its bank and open Manage Existing Account.
The dial retains account identity independently of the pane and live route edits.
Closing finance keeps the keypad alive; completion preserves an open local pane.
The bank menu shows its company heading and five animated icon/text choices.
L1d15 moves this presentation and fixed actions into C++ under base 0.89.0/runtime
v89. Labels, tooltips and the formatted company heading still use catalogs.
The retired desktop.bank-menu replacement, desktop-bank-menu-v1 feature and
scripts/bank_menu.lua are no longer accepted or installed. v88 sessions reject
unchanged; catalog-only translations preserve gameplay identity. Loan terms
remain in Lua for the separate rule/view split. [Evidence](docs/evidence/cpp-bank-menu.md)
records the contract and retained limits.

Run `ctest --preset dev -R '^(bank-contract|finance-contract|desktop-contract|desktop-connection-contract|desktop-quick-link-contract)$' --output-on-failure`.
The synthetic checks cover default/custom Lua/catalogs, identity and mode lifetime,
failed publication and shared Frontend delivery. [Progress](PROGRESS.md) distinguishes
actual local, installed-content and sanitizer runs from configured CI.

View Account opens the read-only overview below. Other menu destinations report unavailable;
ordinary bank map/quick links, transactions and native world/security simulation
remain unsupported. The grant applies only to this current-account path. Current
base 0.46.0/runtime v46 rejects old gameplay identities read-only without changing
save formats. See [pack API](docs/CONTENT_PACKS.md#implemented-m11b3d2-account-dial-and-bank-menu)
and [evidence](docs/evidence/bank-menu.md).

## Bank account overview

Choose View Account to see owner, number, balance, loan and APR. C++ owns the
page, immediate first poll, strict >5-whole-second refresh and OK/Escape return.
Later polls pause with the session. Lua bank.loan-terms owns the rate thresholds:
20% through 3000 credits, 40% through 7000, 70% through 10000, otherwise 100%.
The session owns that rule independently of the view. This page changes no funds
and does not charge interest.

[The custom example](examples/packs/org.example.loan-terms/manifest.json) replaces
annual_rate(loan) with a 17% introductory rate. Enable its directory with --pack;
create a profile using that gameplay selection. Its rate appears in the same C++
account view. Account text is translated through the existing base catalogs,
independently of the selected terms. Custom rules have no presentation hosts.

Run `ctest --preset dev -R '^(bank-account-contract|bank-contract|desktop-contract|session-opening-contract)$' --output-on-failure`.
Synthetic English/en-xa checks cover dial/menu/page routing, native thresholds,
strict/paused polling and unchanged profile storage. Rule checks cover the custom
example without a page, invalid results, cancellation and latched errors. View
checks cover independent translations, rollback and control lifetime. The account
driver accepts --app for built/installed startup and retired-API rejection.

Base 0.94.0/runtime v94 retire desktop.bank-account, its seven hosts and three
exports, desktop-bank-account-v1 and bank_account.lua. v93 sessions reject
unchanged; API 1 and save fields/formats stay fixed. [The new API](docs/CONTENT_PACKS.md#l2a-bank-loan-terms-and-c-account-view)
and [evidence](docs/evidence/bank-loan-terms.md) describe stateless terms and
source timing adapters. Loan interest now runs independently of this page through
[shared world publication](docs/CONTENT_PACKS.md#l3b3b-live-loan-interest). Other bank
pages, transfers and arbitrary bank login remain unsupported. Platform, native
interactive and physical/audible acceptance remain separate.

## Prepared scrollbar

M11b4a adds a shared scrollbar component with single-row arrows, page releases,
centered dragging and scoped control/callback lifetime. Run the asset-free check:

```sh
ctest --preset dev -R '^scroll-bar-contract$' --output-on-failure
```

The driver opens an SDL window and checks real input, rendering and teardown with
authored images. It can also run directly as build/dev/scroll-bar-contract with a
native SDL backend. These mechanisms feed the live Links consumer below.
M11b4a kept pack APIs and base/runtime 0.46.0/v46 unchanged.
See [evidence](docs/evidence/scroll-bar.md) and [progress](PROGRESS.md) for tested
backends and limits.

M11b4b1 extends prepared control replacement to editable fields. The input drivers
check rollback, Tab order, Unicode editing and SDL input retirement. Live Links
uses this boundary in M11b4b2:

```sh
ctest --preset dev -R '^(login-input-contract|configured-input-contract)$' --output-on-failure
```

M11b4b1 changed C++ ownership only and kept pack/save contracts fixed.
See [architecture](ARCHITECTURE.md#m11b4b1-editable-control-replacement).

## Live Links filtering

C++ connects the scrollbar/editor to gateway Links. Filter or Return applies a
literal name substring with ASCII-only case folding. Editing alone does not
apply it. Matching uses the full localized name before the reference caption cap.
Visible rows retain their saved-address identity after filtering and scrolling.
Headers/filter controls persist after shrinking below the threshold and retire
when another remote page opens.

```sh
ctest --preset dev -R '^(links-contract|links-filter-contract|desktop-contract)$' --output-on-failure
```

Rows and the scrollbar thumb retain separate native offsets. Deletion rebuilds
the unfiltered list, reapplies the typed caption and restores the old row offset
when an editor exists. C++ preserves shared input, modal, pause and map guards.
Public checks cover literal matching, Unicode editing, separate offsets,
publication failure and teardown; Lua filter replacement is retired. The driver
accepts --app for built/installed startup and retired-API rejection. Synthetic
checks do not establish native pixel/input or cross-platform parity. See
[the current API](docs/CONTENT_PACKS.md#l2b-link-permission-and-c-links-view) and
[evidence](docs/evidence/world-link-policy.md).

## Inspect gateway hardware

The Hardware toolbar button opens a read-only entry snapshot of CPU totals,
capped bandwidth, memory and ordered installed labels. C++ owns formatting, reveal
and Close/View Gateway intents. Catalogs remain translatable; saved labels remain
verbatim. Captions advance on UI time even while game time is paused. Title or
repeated toolbar selection closes the pane. View Gateway opens the separate
layout overlay; Desktop keeps navigation, map handoff and the close cue.
Preparation failure retains the current pane; cancellation removes owned controls.
Hardware purchases, native item-catalog recovery and world effects remain later work.

Run `ctest --preset dev --output-on-failure -R '^(gateway-layout-contract|hardware-contract|finance-contract|desktop-contract|map-handoff-contract)$'`.
Authored fixtures need no retail assets. The hardware driver accepts `--app` with
a built/installed executable for startup/close and retired-API rejection. Base
0.82.0/runtime v82 retires the hardware Lua API; v81 sessions reject unchanged.
Catalog-only changes preserve current identity. See the [current contract](docs/CONTENT_PACKS.md#l1d8-c-hardware-pane),
[evidence](docs/evidence/cpp-hardware-pane.md) and [PROGRESS](PROGRESS.md).

## Gateway layout

View Gateway opens a read-only overlay with the selected diagram, installed and
empty component slots, hover feedback and localized title/tooltips. C++ owns
slot presentation and Close intent. It prepares text, images and controls before
publication; failure retains the accepted view. Close restores the retained compact
map while preserving newer local/remote panes and pending diallers. Desktop keeps
mode publication and the close cue.

Run `ctest --preset dev -R '^(gateway-layout-contract|hardware-contract|desktop-contract|map-handoff-contract)$' --output-on-failure`.
Authored fixtures need no retail assets. The layout driver accepts `--app` with a
built/installed executable for startup/close and retired-API rejection. Base 0.81.0/
runtime v81 retires the layout Lua API; v80 sessions reject unchanged. Catalog-only
changes preserve current identity. See the [current contract](docs/CONTENT_PACKS.md#l1d7-c-desktop-gateway-layout),
[evidence](docs/evidence/cpp-gateway-layout.md) and [PROGRESS](PROGRESS.md).

## Inspect memory

The Memory toolbar button opens a read-only, scrollable slot view. C++ owns
slot grouping, captions, hover and Close. Hover outlines the full software group;
labels appear only at its actual first slot. Offset/group selection survive
local-pane replacement. Title or repeated toolbar selection closes with the normal
cue. Catalogs remain translatable; saved file names remain verbatim. Rows do not
execute or target tasks. Inventory polling pauses with gameplay; scrolling and
hover stay live. Failed preparation preserves the prior page, offset and thumb.

Run `ctest --preset dev --output-on-failure -R '^(memory-contract|message-probe|desktop-contract|hardware-contract)$'`.
Authored fixtures need no retail assets. The memory driver accepts `--app` with a
built/installed executable for startup/close and retired-API rejection. Retail
scrollbar images load on entry. Base 0.83.0/runtime v83 retires the memory Lua API;
v82 sessions reject unchanged. Catalog-only changes preserve current identity.
See the [current contract](docs/CONTENT_PACKS.md#l1d9-c-memory-pane),
[evidence](docs/evidence/cpp-memory-pane.md) and [PROGRESS](PROGRESS.md).

## Inspect agent status

The Status toolbar button opens stored ratings, grade and the source model's
initial legal status. C++ owns the label mapping, grade presentation, 50-ms reveal
and Close. Labels and templates remain localizable. The pane snapshots on entry;
reopen to read changed ratings. Captions continue during game pause. Title or
repeated toolbar selection closes without retiring sibling views. Unsupported
rating indices fail before replacing the accepted pane. Criminal records, awards
and rating progression remain unimplemented.

Run `ctest --preset dev --output-on-failure -R '^(status-contract|desktop-contract|hardware-contract)$'`.
Authored fixtures need no retail assets. The status driver accepts `--app` with a
built/installed executable for startup/close and retired-API rejection. Base
0.84.0/runtime v84 retires the status Lua API; v83 sessions reject unchanged.
Catalog-only changes preserve current identity. See the [current contract](docs/CONTENT_PACKS.md#l1d10-c-status-pane),
[evidence](docs/evidence/cpp-status-pane.md) and [PROGRESS](PROGRESS.md).

## Browse installed software

The Software toolbar button toggles a separate launcher. C++ owns category/version
menus, grouping, hover timing, motion and menu cues. Hover a category to browse
programs; strictly after one second on the retained program, multiple copies open
a version menu. Labels and version text remain localizable without changing
selection identity. Blank left release or the toolbar closes the launcher
independently of other views. Failed preparation preserves the accepted menu.

The temporary metadata adapter covers File_Copier, File_Deleter and Tutorial.
Unknown titles report missing catalogue support before a partial menu appears.
A matching installed version closes with Software unavailable; removed/unmatched
versions close silently. Tasks and purchases remain unimplemented. Native
catalogue recovery needs a separate pack-data/model contract.

Run `ctest --preset dev --output-on-failure -R '^(software-launcher-contract|desktop-contract|login-pointer-contract)$'`.
Authored fixtures need no retail assets. The launcher driver accepts `--app` with
a built/installed executable for startup/close and retired-API rejection. Base
0.85.0/runtime v85 retires the software Lua API; v84 sessions reject unchanged.
Catalog-only changes preserve current identity. See the [current contract](docs/CONTENT_PACKS.md#l1d11-c-software-launcher),
[evidence](docs/evidence/cpp-software-launcher.md) and [PROGRESS](PROGRESS.md).

## Read mail

Click a mail icon to open its reader; clicking the selected icon closes it.
C++ owns framing, 100 ms header reveals, identity polling and Close/Delete/Reply.
Use the scrollbar to read the body, included links and codes. Close preserves
mail. Delete removes only the captured current message and closes the reader;
the next normal save persists that change.

The reader replaces other local panes. Reply opens the retained composer with
the sender and a quoted subject, preserving the original message. Frozen catalogs
and producer-owned mail text remain localizable. Failed preparation preserves the
accepted pane and draft. Send uses [checked publication](docs/CONTENT_PACKS.md#composer-send);
incoming player attachments remain unsupported.
Code order retains the source adapter's byte sort; native BTree traversal differs.

Run `ctest --preset dev --output-on-failure -R '^(mail-reader-contract|mail-composer-contract|mail-files-contract|desktop-contract)$'`.
The reader driver accepts `--app` for built/installed startup/close and retired
provider rejection. Base 0.86.0/runtime v86 retires desktop.mail; v85 saves reject
unchanged. Catalog-only translations preserve current gameplay identity. See the
[current contract](docs/CONTENT_PACKS.md#l1d12-c-mail-reader),
[evidence](docs/evidence/cpp-mail-reader.md) and [PROGRESS](PROGRESS.md).

## Notification arrival sounds

New mail/mission icons request the selected arrival cue when their controls
publish. Default Lua chooses newmail.wav at quarter sample gain. Retained icons,
compaction and mission reflow stay silent. Prepared Desktop cues wait for a
successful save/publication; retry delivers them once. Fresh restored Desktop
controls request their cues again. Missing samples are skipped once per key;
custom providers can change or suppress the cue through the same API.

Run `ctest --preset dev --output-on-failure -R '^(notification-sounds-contract|hud-notifications-contract|gateway-sounds-contract)$'`
for authored checks. Base 0.58.0/runtime v58 change gameplay identity without a
saved-schema change or converter. v57 records require their prior content/runtime.
See [evidence](docs/evidence/notification-sounds.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m10d6-notification-arrival-sounds).

## Retained mail draft

The desktop New Mail button opens or closes the composer. Hover To, Subject or
the body to edit; Tab follows editable controls, Return inserts a newline,
Backspace removes a grapheme and Escape clears the focused field. IME previews
are visible but are never stored as draft text. Clear resets fields to the native
single-space values and removes attachment metadata.

Closing/replacing the pane retains committed text. Autosave, logoff and exit
capture visible committed fields before saving; failed saves retain the session
for retry. Existing attachment metadata displays a file title. Reply retains it
and reveals To, Subject and Body over independent intervals. Typing during a
pending reveal is overwritten by its next update; Clear cancels pending work.
Closing mid-reveal stores the visible prefix. Click the To label to toggle mission
contacts, including duplicates in their original order. Selecting a row reveals
its captured value in To and closes the list. An empty list shows No contacts.
Labels can be translated independently of recipient values. Long lists retain
native positions without added scrolling.

Click File to toggle installed files in source-model memory-slot order, including
duplicate versions. Selection resolves the captured raw title against current
files and retains the lowest matching slot, or clears metadata when missing.
Translated labels do not change lookup. An empty list shows No files. File and
address lists can coexist; Clear leaves them open and detaches. Selection stores
visible committed text while pending reply reveals continue. The later bank model
now retains native file identity/order and owned Data copies. Send captures the
visible draft, preflights publication and closes only after acceptance; failures
retain editable fields. Incoming player attachments remain unsupported.

Run `ctest --preset dev --output-on-failure -R '^(mail-files-contract|mail-address-book-contract|mail-composer-contract|desktop-contract)$'`
for authored checks. C++ owns composer actions, prefill and pickers. Catalog-only
translations preserve gameplay identity. Base 0.87.0/runtime v87 retire the
composer provider and its hosts; v86 saves reject unchanged without a converter.
The composer driver accepts `--app` for installed startup/close and retired-target
rejection. See the [current contract](docs/CONTENT_PACKS.md#l1d13-c-mail-composer),
[native evidence](docs/evidence/cpp-mail-composer.md) and [PROGRESS](PROGRESS.md).

## Iterating

Ask for one slice at a time, or explicitly name a larger scope. Each slice
includes implementation, relevant documentation and tests where they establish
a useful contract. Successful slices are committed locally with short
Conventional Commit messages. Read `PROGRESS.md` to resume without repeating
completed work. After migration acceptance, move lasting findings into the
architecture/evidence docs and remove the temporary plan and progress files.

Repository skills are available at
[ghidra-uplink](.agents/skills/ghidra-uplink/SKILL.md) and
[migration-slice](.agents/skills/migration-slice/SKILL.md). Agents that do not
discover local skills can read those files directly through `AGENTS.md`.

## License and inputs

The project uses GPL-3.0-or-later. See [COPYING](COPYING) and [NOTICE](NOTICE).
Retain upstream notices when importing code. Retail executables, archives,
fonts, music and personal saves stay outside the repository. Ghidra supports
development and evidence gathering; it is not a runtime dependency.
