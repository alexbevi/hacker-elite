> Imported ScummVM reference, captured 2026-11-01. The implementation and
> verification described below belong to the source checkout, not Hacker Elite.
> See [migration source](docs/migration-source.md) for revision, pending work and
> limits, and [the manifest](docs/source-manifest.json) for the original hashes.
> Source links point to the sibling `scummvm-uplink` checkout. Rebind each source
> mapping here when its standalone slice lands. Historical `/tmp` artifacts may
> no longer exist. The imported mail verification section ends mid-sentence.
> Standalone design decisions belong in `ARCHITECTURE.md`.

# Uplink architecture

The engine loads the detected resource set, theme, Dungeon fonts, menu images,
and native cursor. It presents the Linux login layout at 1024x768, draws through
ButtonManager, and forwards ScummVM mouse and keyboard events. Name/Code fields
accept native byte input, Tab traversal, Backspace and Escape. The Name field
draws the native blinking underscore. Help text and hover tooltips reveal byte
prefixes through the caption animation service. Agent filenames from the
configured ScummVM save folder populate the roster; selecting a row animates
the name and literal PASSWORD into the fields. Each menu screen owns a lazy
message box with native panel, message animation and response controls.
MainMenu owns the login screen, whose registered buttons are removed on
destruction. Retirement uses native confirmation/error boxes, copies profiles
to the retired namespace and refreshes the roster. Quit and return-to-launcher
events and the Exit controls stop the engine. Proceed/Return reload supported
onboarding profiles; Options remains a pending request. Startup uses a persistent per-target first-time flag, seeded from the
roster only when absent. New User replaces login with the first-time loading
status screen, waits two seconds, then reveals its connection caption over
1500 ms. It reveals the local computer/key, waits 800 ms, then moves the public
server/lock left over 500 ms. A timed keypad dials the public server, plays its
connection effects and enters the public-server About us page after acknowledgement.
Its OK/Return routes lead to an animated menu; About Us reopens the message and
Register as an Agent opens the membership explanation. Cancel returns to the
menu; Continue/Return opens the registration form. Name, password and confirmation
use the existing byte editor, with clipped plain/masked drawing. Done and Return
reach the same validation callback. Errors preserve the editable form; success
retains bounded registration data and opens the gateway map. Its eight locations
use the selected map's coordinates, native labels and hover tooltips. Choosing
one writes a versioned onboarding profile, retains its index/map variant and
opens the gateway explanation. Done/Return reconstructs the connection scene,
disconnects from the public server, moves it out and moves the gateway in, then
dials 127.0.0.1 through the existing widget. A 700-ms acknowledgement caption
precedes a 3500-ms wait. Successful persistence of a completion companion clears
the scene and emits the gateway handoff once. Storage errors retain the scene
with a Retry action. MenuController then loads or creates/persists an engine-owned desktop session.
Failed promotion offers an explicit Retry without replaying connection animation.
An unfinished session runs the Uplink OS download and fourteen boot checks.
Successful boot persistence enters the desktop and its native OS-started and
setup/tutorial-choice pages. Gateway links now support saved-link ordering,
protected deletion, map-display cycling and conditional filtering/scrolling.
Quick links and map routes dial the gateway/public-server destinations, update
connection state and return through the native gateway disconnection notice. The
finance pane dials the current account bank and opens its account-management
menu and read-only balance/loan page.
Other destination screens and tutorial execution remain explicit unavailable boundaries. A top-right Return
to login control is available throughout onboarding. Proceed resumes selected
profiles at the gateway explanation and completed profiles through their saved
boot state, without reseeding; original saves remain opaque
and produce a load error. Ordinary completed-agent login opens Gateway / Log on
complete with the top bar, current-host address, stepped game clock, speed selection,
pause dialog and save-before-logoff. The compact world map shows localhost or
connected-route markers. The expanded map supports zoom/pan, clipped location labels and ordered route editing with
Save/Load and Cancel/Close. The toolbar selects hardware, memory, status and
finance and mail panes. Hardware inspection includes the gateway layout. Mail
notifications open a scrolling reader with Close/Delete/Reply; the retained
composer supports native field editing and contact/file pickers. Sending and
attachment transfer, mission presentation and task execution remain later work.
The software launcher presents
installed starting programs and their versions; selection reaches an explicit
unsupported task boundary.
Default button mouse-down callbacks play the retail click through the shared
WAV decoder and mixer. The main music playlist starts bluevalley, repeats the
selected UN05 track through the shared tracker stream and respects ScummVM music
volume, music-only disable and global mute. Simulation and native save
decoding/writing remain separate work.

## Contents

- [Binary and resource identities](#binary-and-resource-identities)
- [Native anchors](#native-anchors)
- [Ownership and source map](#ownership-and-source-map)
- [Interface hierarchy](#interface-hierarchy)
- [Startup and execution order](#startup-and-execution-order)
- [Resource contracts](#resource-contracts)
- [Fonts and text](#fonts-and-text)
- [Images and rendering](#images-and-rendering)
- [Buttons and input](#buttons-and-input)
- [Caption animations and tooltips](#caption-animations-and-tooltips)
- [Agent profiles](#agent-profiles)
- [Login screen](#login-screen)
- [Message boxes](#message-boxes)
- [Login action requests](#login-action-requests)
- [First-time loading](#first-time-loading)
- [Phone dialler](#phone-dialler)
- [Public-server pages](#public-server-pages)
- [Agent registration form](#agent-registration-form)
- [Registration submission](#registration-submission)
- [Gateway location selection](#gateway-location-selection)
- [Gateway connection](#gateway-connection)
- [Startup policy and onboarding resume](#startup-policy-and-onboarding-resume)
- [Desktop ownership and gateway entry](#desktop-ownership-and-gateway-entry)
- [Agent status and account overviews](#agent-status-and-account-overviews)
- [Installed-software launcher](#installed-software-launcher)
- [Gateway mail and retained drafts](#gateway-mail-and-retained-drafts)
- [Gateway OS download and boot](#gateway-os-download-and-boot)
- [Sound effects](#sound-effects)
- [Tracker music](#tracker-music)
- [Menu music policy](#menu-music-policy)
- [Interactive login milestone](#interactive-login-milestone)
- [New User milestone plan](#new-user-milestone-plan)
- [Initial game experience milestone](#initial-game-experience-milestone)
- [Diagnostics](#diagnostics)
- [Verification boundaries](#verification-boundaries)

## Binary and resource identities

Ghidra project: `/Users/alex/Uplink.gpr`. The behavior reference is the unstripped
Linux x86 executable. All addresses below are loaded addresses in that exact
program, not file offsets. Its language is `x86:LE:32:default`, compiler `gcc`,
and image base `0x08048000`. `RunUplink` reports version `1.55` for `-v`.

| Label | Ghidra program | Imported-file SHA-256 | Scope |
| --- | --- | --- | --- |
| Linux x86 | `/Linux/uplink.bin.x86` | `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` | Primary behavior reference |
| macOS | `/macOS/Uplink` | `05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c` | Binary identity recorded; no behavior mappings asserted here |

These imported hashes match the local files as checked on 2026-10-25. The macOS
program uses `x86:LE:64:default` with image base `0x100000000`; do not apply Linux
addresses to it. The available Linux x86_64 binary and Windows executable are
not behavior references for this document.

| Resource set | Local root |
| --- | --- |
| Linux GOG | `/Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game` |
| Windows GOG | `/Users/alex/.wine/drive_c/GOG Games/Uplink` |
| macOS GOG | `/Users/alex/Downloads/uplink/package.pkg/payload/Contents/Resources` |

Windows and Linux have byte-identical game archives, including `world.dat`.
Windows also has an installer-owned `unins000.dat`; it is not a game archive.
Detection deliberately groups Windows/Linux as `Common::kPlatformUnknown`.
macOS is detected separately from its different `graphics.dat`. The detection
hashes in [detection_tables.h](../scummvm-uplink/engines/uplink/detection_tables.h) are MD5 values
of the first 5000 bytes plus full file sizes, not whole-file MD5 values.

| Dataset | Archive | Bytes | Whole-file SHA-256 |
| --- | --- | ---: | --- |
| All three | `data.dat` | 34911 | `569e52f3b4c997f40e9d612cc748506172dcb3928635adbdf276ee3c639b83f8` |
| Windows/Linux | `graphics.dat` | 5645148 | `9def1f3f0df72979bb7395a8f73e1321f5d4c92457a4d384c97dd2b764b71197` |
| macOS | `graphics.dat` | 6551080 | `8103c82c716489acae0dde87f171a1f9ed40f0713e25c788182f3d9a9f280fc9` |

The current startup resources resolve as follows without loose overrides:

| Resource | Windows/Linux archive | macOS archive | Unpacked identity |
| --- | --- | --- | --- |
| `graphics/mainmenu/uplinklogo.tif` | `graphics.dat` | `graphics.dat` | 61500 bytes, SHA-256 `2d0108e173ed64589eb01eb292d834fea472d51664a2dd4ea4ad787cddce3f89` |
| `graphics/theme.txt` | `patch.dat` | `graphics.dat` | 1242 bytes, SHA-256 `182d09a638e5100129ccb00f068b387e84c712f7606d9c2313a88695906a07a9` |
| `fonts/dungeon.ttf` | `fonts.dat` | `fonts.dat` | Windows/Linux: 67904 bytes, SHA-256 `d7e85a2fd061f44f1df8fa909d1a6c44ec0dde242ad5447d926c78206ba64228`; macOS: 59544 bytes, SHA-256 `db57a78f35390010241f6148d70e3014b0836ee5a4a976e1354863dbe5380d6a` |

Matching archive/member names do not imply matching bytes or executable behavior.

## Native anchors

Every row belongs to `/Linux/uplink.bin.x86`. Function entries and their current
symbol identities were rechecked in Ghidra on 2026-10-25. The contracts below
come from the corresponding control/data flow; a matching address alone is not
a behavioral comparison with another release.

| Native function | Address | Contract or implementation correspondence |
| --- | --- | --- |
| `_start` | `0x0804cb10` | Calls the C runtime with `main` |
| `main` | `0x080ff260` | Installs native signal handlers, calls `RunUplink` |
| `RunUplink` | `0x080ff050` | Application startup sequence and version string |
| `Run_MainMenu` | `0x080fda70` | Chooses login or first-time loading from version/first-time options |
| `App::Initialise` | `0x0804ebd0` | Creates Options, Network, MainMenu |
| `Game::NewGame` | `0x0805b6f0` | Creates World, View, gameplay Interface |
| `Load_Data` | `0x080fe310` | Ordered nine-archive Linux manifest |
| `RsLoadArchive` | `0x0817d9b0` | Opens an archive through REDSHIRT and BGL |
| `decryptBuffer` | `0x0817ce00` | Adds 0x80 to each byte, equivalent to XOR 0x80 |
| `RsArchiveFileOpen(char *)` | `0x0817d2a0` | Loose file takes precedence over an archive member |
| `BglOpenZipFile(FILE *, char *, char *)` | `0x0817e840` | Inserts members into the archive path tree |
| `BTree<LocalFileHeader *>::PutData` | `0x0817f1e0` | Equal keys descend left and create another node; lookup returns the first equal node (earliest physical entry) |
| `Init_Fonts` | `0x080fdd70` | Dungeon font IDs 5/6/7, nominal sizes 9/11/16 |
| `GciLoadTrueTypeFont` | `0x08174640` | Nominal size to integer points at 96 DPI |
| `GciTextWidth(char *, int)` | `0x08174780` | Rounds FTFont bounding-box width |
| `FTFont::BBox(char const *, ...)` | `0x0818b4a0` | Byte-string outline bounds and advances |
| `FTGlyphContainer::Advance` | `0x0818bdc0` | Adds kerning to the glyph advance |
| `GciDrawText(int, int, char *, int)` | `0x081742c0` | Raster baseline followed by FTGL rendering |
| `wordwraptext` | `0x08054760` | Alphabet-width character budget and hard-break behavior |
| `Options::SetThemeName` | `0x080fc480` | Theme metadata, colour insertion/replacement |
| `Options::GetColour` | `0x080fadd0` | Named lookup and missing-colour warning/default |
| `MainMenu::RunScreen` | `0x080ec430` | Destroys the prior screen before constructing its replacement |
| `MainMenuScreen::Create` | `0x080ecae0` | Menu logo position and image-only button registration |
| `MainMenuScreen::RegisterButton(int, int, int, int, char *, char *)` | `0x080ec980` | Forwards geometry unchanged to ECL and retains the button name |
| `MainMenuScreen::RegisterButton(int, int, int, int, char *, char *, char *)` | `0x080eca00` | Tooltip overload also retains the registered name |
| `MainMenuScreen::Remove` | `0x080eca80` | Removes its recorded button names without clearing unrelated controls |
| `MainMenuScreen::~MainMenuScreen` | `0x080ecbc0` | Frees recorded names after the caller removes the screen controls |
| `button_assignbitmap(char *, char *)` | `0x08053020` | Loads the standard image, sets alpha 0.85, installs image drawing |
| `button_assignbitmaps(char *, char *, char *, char *)` | `0x08053400` | Loads all three opaque state images and sets alpha 0.85 on each |
| `Options::ThemeFilename` | `0x080fb4a0` | Default graphics prefix; optional loose custom-theme override |
| `Init_Options` | `0x080fe410` | Stores float window scales from width/640 and height/480 |
| `SetWindowScaleFactor` | `0x08052090` | Stores the two single-precision scales |
| `GetScaledXPosition` / `GetScaledYPosition` | `0x080520b0`, `0x080520e0` | Extended-precision multiplication of the stored float scale, truncated to integer |
| `imagebutton_draw(Button *, bool, bool)` | `0x08055b00` | Image selection and button scissor; no caption/background |
| `imagebutton_draw_blend` | `0x080558f0` | Same state-image selection with DrawBlend |
| `Image::Draw` | `0x08175530` | Unscaled RGBA pixels with blending disabled |
| `Image::SetAlpha` | `0x08174dd0` | Pixel alpha truncates alpha * 255 |
| `display` | `0x080517d0` | Top-left projection, 0.375 translation, ECL drawing |
| `GciMainLoop` | `0x08176200` | Display, queued events, timers, idle callback |
| `button_draw` | `0x08054490` | State palettes, colour quad, caption baseline and clipping |
| `border_draw` | `0x080529a0` | Current-colour line loop at inclusive button edges; a 1x1 loop has no segment |
| `clear_draw` | `0x08052ae0` | Fills the complete rectangle with Background |
| `Button::Draw` | `0x08176fb0` | Invokes the registered drawing callback without adding a scissor |
| `EclRegisterButton` | `0x08179710` | Unique names; newest button inserted at the front |
| `EclRegisterButtonCallbacks` | `0x08179580` | Draw/up/down/move callback order; null callbacks permitted |
| `EclGetButtonAtCoord` | `0x08177820` | Frontmost hit with inclusive right/bottom edges |
| `EclDrawAllButtons` | `0x08179480` | Back-to-front drawing; negative origins skipped |
| `EclDrawButton(int)` | `0x08179350` | Pressed buttons receive highlighted=false, pressed=true |
| `EclRemoveButton` | `0x081790e0` | Clears selection/click state for a removed button |
| `mouse` | `0x08051640` | Left down/up dispatch at event coordinates |
| `passivemouse` | `0x08051150` | Hover dispatch and native software-cursor position |
| `mousemove` | `0x08051490` | Drag update path and software-cursor position |
| `mousedraw` | `0x08051350` | White line cursor geometry |

## Ownership and source map

| Component | Ownership/lifetime | Source and shared facilities |
| --- | --- | --- |
| `UplinkEngine` | Engine owns Resources, AudioManager and GameSession; run() owns theme, fonts, shared logo/HUD/map images, graphics screen, ButtonManager, Profiles, MainMenu, Desktop and MenuController | [uplink.h](../scummvm-uplink/engines/uplink/uplink.h), [uplink.cpp](../scummvm-uplink/engines/uplink/uplink.cpp); `Engine`, `Graphics::Screen`, `FrameLimiter` |
| `MainMenu` | Front-end flow owns one polymorphic Interface through ScopedPtr and optionally borrows AudioManager; routes transitions, Return-to-login controls and onboarding profile snapshots | [main_menu.h](../scummvm-uplink/engines/uplink/main_menu.h), [main_menu.cpp](../scummvm-uplink/engines/uplink/main_menu.cpp); `Common::ScopedPtr` |
| `Interface` | Abstract noncopyable UI owner borrows ButtonManager, retains registered names and owns a lazy MessageBox; destruction removes only its controls and their animations | [interface.h](../scummvm-uplink/engines/uplink/interfaces/interface.h), [interface.cpp](../scummvm-uplink/engines/uplink/interfaces/interface.cpp); Common::StringArray, existing manager and image loader |
| `MainMenuInterface` | Interface subclass owns the shared logo and login's native scaling policy; LoginInterface derives from it | [main_menu.h](../scummvm-uplink/engines/uplink/interfaces/main_menu.h), [main_menu.cpp](../scummvm-uplink/engines/uplink/interfaces/main_menu.cpp); inherited control lifetime |
| `RemoteInterface` | Abstract Interface subclass centralizes passive remote heading styles and fixed native title/subtitle geometry; implemented remote-style pages derive from it | [remote.h](../scummvm-uplink/engines/uplink/interfaces/remote.h), [remote.cpp](../scummvm-uplink/engines/uplink/interfaces/remote.cpp); inherited static text registration |
| `MenuController` | run() owns the controller; it borrows Resources/Profiles/GameSession/Desktop, retains logo/HUD images/target/platform, chooses startup and consumes screen requests after dispatch/update; it does not own controls or timers | [menu_controller.h](../scummvm-uplink/engines/uplink/menu_controller.h), [menu_controller.cpp](../scummvm-uplink/engines/uplink/menu_controller.cpp); ConfigManager and existing screen/image loaders |
| `Desktop` / `DesktopImages` | run() owns the compositor separately from MainMenu; it owns remote/local slots, persistent HUD, optional gameplay dialler and destination/error box; it borrows GameSession and retains shared link/keypad/menu/gateway images and definitions; owns the independent gateway-layout overlay and transient memory-view state | [desktop.h](../scummvm-uplink/engines/uplink/desktop.h), [desktop.cpp](../scummvm-uplink/engines/uplink/desktop.cpp); Interface, ScopedPtr, PhoneDialler and shared image/event services |
| `HUDInterface` / `HUDImages` | Desktop owns the HUD; it borrows GameSession/Desktop, retains shared images and owns header/CPU/toolbar controls, the pause dialog and SoftwareInterface; startup preloads 15 header, 18 toolbar and three mail-notification images plus both compact/large map variants before graphics/screen installation | [hud.h](../scummvm-uplink/engines/uplink/interfaces/hud.h), [hud.cpp](../scummvm-uplink/engines/uplink/interfaces/hud.cpp); Interface, image states, ButtonManager and MessageBox |
| `SoftwareInterface` | HUD owns the launcher independently of local/remote views; it borrows GameSession/Desktop and owns category/program/version controls, entry snapshots, hover deadline, caption surface and task-boundary dialog | [software.h](../scummvm-uplink/engines/uplink/interfaces/software.h), [software.cpp](../scummvm-uplink/engines/uplink/interfaces/software.cpp); Interface, ButtonManager hover/hit testing, Fonts, ManagedSurface and AudioManager |
| `LocalInterface` | Desktop owns one typed local view; the base shares panel layout, section headings, title-close routing and virtual state-storage/HUD-selection hooks | [local.h](../scummvm-uplink/engines/uplink/interfaces/local.h), [local.cpp](../scummvm-uplink/engines/uplink/interfaces/local.cpp); Interface scoped controls and Button panel rendering |
| `EmailInterface` / `SendMailInterface` | Desktop's local slot owns the reader or composer; both borrow GameSession and own a ScrollText. Reader owns a message snapshot and index/id identity; composer stores visible fields on pane changes and before logoff, with session-owned draft/attachment metadata | [email.h](../scummvm-uplink/engines/uplink/interfaces/email.h), [email.cpp](../scummvm-uplink/engines/uplink/interfaces/email.cpp); LocalInterface, ButtonManager animations/editing and shared ScrollBar images |
| `ScrollText` | Borrowed owner and manager outlive the widget; it registers one clipped text control and owns a ScrollBar, cached wrapped text and range | [scroll_text.h](../scummvm-uplink/engines/uplink/scroll_text.h), [scroll_text.cpp](../scummvm-uplink/engines/uplink/scroll_text.cpp); Fonts wrapping/drawing, Button themed gradient, ManagedSurface clipping and existing ScrollBar |
| `GatewayDefinitions` / `GatewayImages` | DesktopImages owns the parsed retail catalogue and fifteen diagram/item images; views borrow definitions and retain or borrow image handles through Desktop | [gateway_defs.h](../scummvm-uplink/engines/uplink/gateway_defs.h), [gateway_defs.cpp](../scummvm-uplink/engines/uplink/gateway_defs.cpp), [gateway_layout.h](../scummvm-uplink/engines/uplink/interfaces/gateway_layout.h); Common streams/tokenizer/arrays and the existing image loader |
| `HardwareInterface` | Desktop's local slot owns the view; it borrows GameSession and the selected definition, and owns its caption animations and View Gateway action | [hardware.h](../scummvm-uplink/engines/uplink/interfaces/hardware.h), [hardware.cpp](../scummvm-uplink/engines/uplink/interfaces/hardware.cpp); LocalInterface, ButtonManager and Fonts |
| `StatusInterface` | Desktop's local slot owns the ratings/legal view and its reveals; it borrows GameSession and reads verified rating-label tables | [status.h](../scummvm-uplink/engines/uplink/interfaces/status.h), [status.cpp](../scummvm-uplink/engines/uplink/interfaces/status.cpp); LocalInterface section headings, text and caption animations |
| `FinanceInterface` / `BankInterface` | Desktop owns the finance local pane and independent bank remote page; both borrow GameSession, keep only polling/display state and route through Desktop | [finance.h](../scummvm-uplink/engines/uplink/interfaces/finance.h), [finance.cpp](../scummvm-uplink/engines/uplink/interfaces/finance.cpp); shared fonts/buttons, ManagedSurface blending, menu layout and PhoneDialler |
| `MenuImages` | DesktopImages and onboarding public-server pages retain the three shared menu-option images; RemoteInterface supplies the native option layout/animation | [remote.h](../scummvm-uplink/engines/uplink/interfaces/remote.h), [remote.cpp](../scummvm-uplink/engines/uplink/interfaces/remote.cpp); existing image loader and ButtonManager movement animations |
| `MemoryInterface` / `MemoryViewState` | Desktop owns transient offset/hover state; its local view owns rows, scrollbar and cached alpha surfaces, borrowing the session inventory | [memory.h](../scummvm-uplink/engines/uplink/interfaces/memory.h), [memory.cpp](../scummvm-uplink/engines/uplink/interfaces/memory.cpp); LocalInterface, ScrollBar, Fonts and ManagedSurface blending |
| `GatewayLayoutInterface` | Desktop owns the overview independently of local/remote views; it borrows session/definitions/images, hides the map and restores compact mode on explicit close | [gateway_layout.cpp](../scummvm-uplink/engines/uplink/interfaces/gateway_layout.cpp); Interface, image buttons and shared clipped drawing |
| `WorldMapInterface` / `WorldMapImages` | HUD owns both map modes; the map borrows GameSession/Desktop, retains four map images/shared close images and owns controls, route edits, viewport cache and layout; connection actions call Desktop | [world_map.h](../scummvm-uplink/engines/uplink/interfaces/world_map.h), [world_map.cpp](../scummvm-uplink/engines/uplink/interfaces/world_map.cpp); Interface, Button render hooks, ManagedSurface, bilinear scaler and Graphics::Primitives |
| `WorldMapLayout` | WorldMapInterface owns measured label positions, candidates and overlap occupancy; Common::RandomSource is independent of session randomness | [world_map_layout.h](../scummvm-uplink/engines/uplink/interfaces/world_map_layout.h), [world_map_layout.cpp](../scummvm-uplink/engines/uplink/interfaces/world_map_layout.cpp); Common containers/rectangles and native annealing contracts |
| `GameDate` | Value type over native-calendar serial seconds, independent of UI/resources; used by initialization, persistence migration and HUD formatting | [game_date.h](../scummvm-uplink/engines/uplink/game_date.h), [game_date.cpp](../scummvm-uplink/engines/uplink/game_date.cpp); Common::String and TimeDate fields |
| `LinksInterface` / `LinksImages` | Desktop owns page 0 as its remote view; it borrows GameSession/Desktop, retains row/display/scroll images, owns full/filtered snapshots, filter/scroll state and delegates connection requests | [links.h](../scummvm-uplink/engines/uplink/interfaces/links.h), [links.cpp](../scummvm-uplink/engines/uplink/interfaces/links.cpp); RemoteInterface, existing editor/fonts/images and session state |
| `ScrollBar` / `ScrollBarImages` | LinksInterface owns the widget; it borrows its owning Interface registrar, retains shared arrow images and a change callback, owns current/count/window/grab state, and removes only its three registered controls on destruction | [scroll_bar.h](../scummvm-uplink/engines/uplink/scroll_bar.h), [scroll_bar.cpp](../scummvm-uplink/engines/uplink/scroll_bar.cpp); Button renderer/gradient, Common::Event and OSystem EventManager mouse position |
| `GatewayRemoteInterface` | Desktop owns the current gateway page; page changes destroy only remote controls and retain local/UI siblings | [gateway.h](../scummvm-uplink/engines/uplink/interfaces/gateway.h), [gateway.cpp](../scummvm-uplink/engines/uplink/interfaces/gateway.cpp); RemoteInterface and existing text/themed button drawing |
| `GatewayBootInterface` | MainMenu owns the temporary remote view, timer phase and scoped download/check/retry controls; it borrows GameSession and Profiles, saves boot completion and emits a desktop-entry request | [gateway_boot.h](../scummvm-uplink/engines/uplink/interfaces/gateway_boot.h), [gateway_boot.cpp](../scummvm-uplink/engines/uplink/interfaces/gateway_boot.cpp); RemoteInterface, existing text/buttons, resize animation and AudioManager |
| `SessionErrorInterface` | MainMenu owns only a failed-promotion view; it borrows MainMenu and owns the error value, Retry/Exit/navigation and lazy error box | [session_error.h](../scummvm-uplink/engines/uplink/interfaces/session_error.h), [session_error.cpp](../scummvm-uplink/engines/uplink/interfaces/session_error.cpp); existing remote headings, text/buttons and error rendering |
| `LoginInterface` | Menu owns the screen; it preloads 16 images and attaches shared handles to registered controls | [login.h](../scummvm-uplink/engines/uplink/interfaces/login.h), [login.cpp](../scummvm-uplink/engines/uplink/interfaces/login.cpp); existing text/image button modes |
| `FirstTimeLoadingInterface` / `FirstTimeLoadingImages` | Menu owns the screen, phase timestamp/state and scene images and an owned PhoneDialler; images load before screen installation; base teardown removes its controls and all their animations; its dialler is destroyed first | [first_time_loading.h](../scummvm-uplink/engines/uplink/interfaces/first_time_loading.h), [first_time_loading.cpp](../scummvm-uplink/engines/uplink/interfaces/first_time_loading.cpp); Interface, loadInterfaceImage, ButtonManager and OSystem clock |
| `PhoneDialler` / `PhoneDiallerImages` | An onboarding screen or Desktop owns the widget; it owns eleven controls, eighteen shared image handles and number/timing state, borrowing ButtonManager and optional AudioManager | [phone_dialler.h](../scummvm-uplink/engines/uplink/phone_dialler.h), [phone_dialler.cpp](../scummvm-uplink/engines/uplink/phone_dialler.cpp); existing buttons, panel renderer, image helpers and audio service |
| `PublicServerPage` / `PublicServerInterface` / `PublicServerRemoteInterface` | The abstract page owns shared About/Menu/Membership rendering and images; concrete subclasses route through MainMenu for onboarding or Desktop for gameplay | [public_server.h](../scummvm-uplink/engines/uplink/interfaces/public_server.h), [public_server.cpp](../scummvm-uplink/engines/uplink/interfaces/public_server.cpp); RemoteInterface, existing buttons and caption/movement animations |
| `RegistrationInterface` | MainMenu owns the form; the base screen owns its form/navigation controls, three editable captions and error MessageBox; it borrows ButtonManager, MainMenu and Profiles and loads no assets | [registration.h](../scummvm-uplink/engines/uplink/interfaces/registration.h), [registration.cpp](../scummvm-uplink/engines/uplink/interfaces/registration.cpp); existing title/text/password modes and editor |
| `AgentRegistration` | MainMenu owns an optional accepted name/password snapshot through ScopedPtr; getRegistration borrows it until New User, Return to login, profile restoration or menu destruction; it survives screen replacement and request consumption | [profiles.h](../scummvm-uplink/engines/uplink/profiles.h), [main_menu.cpp](../scummvm-uplink/engines/uplink/main_menu.cpp); Common::String and existing menu request slot |
| `NearestGatewayInterface` / `GatewayMap` | MainMenu owns the screen; it retains a map bundle with bounds, variant and shared scaled image and borrows Profiles; base teardown removes its map/navigation controls and help animation | [nearest_gateway.h](../scummvm-uplink/engines/uplink/interfaces/nearest_gateway.h), [nearest_gateway.cpp](../scummvm-uplink/engines/uplink/interfaces/nearest_gateway.cpp); Interface, image loading/scaling, existing input, fonts and caption animation |
| `GatewayConnectionInterface` / `GatewayConnectionImages` | MainMenu owns explanation/connection phases, deadlines, shared images and PhoneDialler; the screen borrows Profiles/MainMenu; dialler teardown precedes base control/animation removal | [gateway_connection.h](../scummvm-uplink/engines/uplink/interfaces/gateway_connection.h), [gateway_connection.cpp](../scummvm-uplink/engines/uplink/interfaces/gateway_connection.cpp); existing FirstTimeLoadingImages, fonts, buttons, movement/caption animation, audio and profile service |
| `GatewaySelection` / `OnboardingProfile` | MainMenu owns the live index/map-variant pair; Profiles reads independent registration/gateway/stage values into caller-owned records; New User and Return to login reset live state without deleting a saved profile | [profiles.h](../scummvm-uplink/engines/uplink/profiles.h), [main_menu.cpp](../scummvm-uplink/engines/uplink/main_menu.cpp); Common::ScopedPtr, Serializer, CRC32 and SaveFileManager |
| Interface image loading | Caller receives a read-only shared image after successful resource read/decode, optional size conversion and alpha preparation; failure preserves the output handle | [loadInterfaceImage](../scummvm-uplink/engines/uplink/interfaces/interface.cpp); private Resources lookup, owned stream, existing Image decoder and ManagedSurface scaling |
| Detection/meta-engine | Describes resource datasets, debug channels, creates engine with detected platform | [detection.cpp](../scummvm-uplink/engines/uplink/detection.cpp), [detection_tables.h](../scummvm-uplink/engines/uplink/detection_tables.h), [metaengine.cpp](../scummvm-uplink/engines/uplink/metaengine.cpp) |
| `Resources` | Owns a private `Common::SearchSet`; caller owns each opened stream | [resources.h](../scummvm-uplink/engines/uplink/resources.h), [resources.cpp](../scummvm-uplink/engines/uplink/resources.cpp); ZIP, FSDirectory, streams |
| `AudioManager` | Engine owns a named WAV cache, 15 shared SFX voices, music handle and playlist state; voices retain their immutable sample bytes; teardown stops music then effects; UI borrows the service | [audio.h](../scummvm-uplink/engines/uplink/audio.h), [audio.cpp](../scummvm-uplink/engines/uplink/audio.cpp); shared WAV/tracker decoders, Audio::Mixer, Common::SharedPtr and MemoryReadStream |
| UN05 stream factory | Caller owns the returned shared tracker stream; optional input ownership transfers to it, including on decode failure; only one MikMod module may exist at a time | [audio.h](../scummvm-uplink/engines/uplink/audio.h), [audio.cpp](../scummvm-uplink/engines/uplink/audio.cpp); Audio::makeUniversalTrackerStream, libmikmod loaders/player |
| `Fonts` / internal `Font` | Owns three TTFFont subclasses, their metrics and missing-glyph bitmap | [fonts.h](../scummvm-uplink/engines/uplink/fonts.h), [fonts.cpp](../scummvm-uplink/engines/uplink/fonts.cpp); shared TTFFont/BdfFont drawing |
| Text wrapping / `TextCursor` | Wrapping returns independent strings; ButtonManager owns one shared text-cursor deadline | [text.h](../scummvm-uplink/engines/uplink/text.h), [text.cpp](../scummvm-uplink/engines/uplink/text.cpp); `Common::StringArray`, `Common::DateTime::getTime` |
| `Theme` | Owns metadata and colour map; returned references are borrowed | [theme.h](../scummvm-uplink/engines/uplink/theme.h), [theme.cpp](../scummvm-uplink/engines/uplink/theme.cpp) |
| `TIFFDecoder` / `Image` | Decoder owns RGB24 or associated RGBA32 pixels; Image owns converted/scaled RGBA pixels | [tiff.h](../scummvm-uplink/engines/uplink/tiff.h), [tiff.cpp](../scummvm-uplink/engines/uplink/tiff.cpp), [image.h](../scummvm-uplink/engines/uplink/image.h), [image.cpp](../scummvm-uplink/engines/uplink/image.cpp); `Image::ImageDecoder`, BitStream8MSB, PackBits, ManagedSurface |
| `Button` / `ButtonManager` | Manager owns buttons, editable-name registration order, last-hovered control name, TextCursor and caption/movement/resize animations; buttons retain shared functors and read-only image handles; selected pointers are borrowed | [button.h](../scummvm-uplink/engines/uplink/button.h), [button.cpp](../scummvm-uplink/engines/uplink/button.cpp), [button_manager.h](../scummvm-uplink/engines/uplink/button_manager.h), [button_manager.cpp](../scummvm-uplink/engines/uplink/button_manager.cpp) |
| `MainMenuRequest` | MainMenu owns one pending action and username copy independently of its screen; takeRequest returns owned data and clears the slot | [main_menu.h](../scummvm-uplink/engines/uplink/main_menu.h), [main_menu.cpp](../scummvm-uplink/engines/uplink/main_menu.cpp); `Common::String` |
| `MessageBox` | Each Interface owns the component; it owns its named registrations and borrows ButtonManager; buttons retain response functors | [message_box.h](../scummvm-uplink/engines/uplink/message_box.h), [message_box.cpp](../scummvm-uplink/engines/uplink/message_box.cpp); existing buttons, caption animations and ManagedSurface drawing |
| `GameSession` / `SessionState` | Engine owns the active state independently of screens; open validates/loads or creates and saves before replacing it; no widget pointers | [game_session.h](../scummvm-uplink/engines/uplink/game_session.h), [game_session.cpp](../scummvm-uplink/engines/uplink/game_session.cpp); Common::RandomSource, GameDate, private Resources and Image |
| `Profiles` | Borrows Engine's SaveFileManager, owns the target key, creates/reads onboarding and session records and copies raw profile streams on retirement; login, registration and map screens borrow it; login owns the roster snapshot | [profiles.h](../scummvm-uplink/engines/uplink/profiles.h), [profiles.cpp](../scummvm-uplink/engines/uplink/profiles.cpp), [session_save.cpp](../scummvm-uplink/engines/uplink/session_save.cpp); SaveFileManager, Serializer, memory streams and CRC32 |
| `ButtonAnimation` | Manager retains shared caption/movement/resize slots; each owns its button name, timing, caption or position/size data and completion functor; manager resolves the live button by name | [button_animation.h](../scummvm-uplink/engines/uplink/button_animation.h), [button_animation.cpp](../scummvm-uplink/engines/uplink/button_animation.cpp), [animation_manager.cpp](../scummvm-uplink/engines/uplink/animation_manager.cpp); `Common::SharedPtr`, `Common::Array`, `OSystem::getMillis` |
| Cursor | CursorMan copies setup bitmap; Engine's dummy cursor stack entry owns its lifetime | [cursor.cpp](../scummvm-uplink/engines/uplink/cursor.cpp), [cursor.h](../scummvm-uplink/engines/uplink/cursor.h), [Engine cursor lifetime](../scummvm-uplink/engines/engine.cpp) |
| Diagnostics | Detection registers stable channel IDs; callers choose level and useful context | [debug.h](../scummvm-uplink/engines/uplink/debug.h), [debug channel registration](../scummvm-uplink/engines/uplink/detection.cpp) |

The native `App` owns Options, Network, and MainMenu; gameplay `Game` creates
World, View, and Interface. Generic ECL buttons serve the menu too. The current
ScummVM components do not implement those gameplay classes or copy the native
application's global ownership model.

## Interface hierarchy

Implemented UI classes live in engines/uplink/interfaces with domain filenames.
The root [main_menu.h](../scummvm-uplink/engines/uplink/main_menu.h) is the front-end flow owner;
[interfaces/main_menu.h](../scummvm-uplink/engines/uplink/interfaces/main_menu.h) is its menu view
base. Their names distinguish controller state from UI inheritance.

```mermaid
classDiagram
 Interface <|-- MainMenuInterface
 MainMenuInterface <|-- LoginInterface
 Interface <|-- RemoteInterface
 RemoteInterface <|-- PublicServerPage
 PublicServerPage <|-- PublicServerInterface
 PublicServerPage <|-- PublicServerRemoteInterface
 Desktop *-- PhoneDialler : pending connection
 RemoteInterface <|-- RegistrationInterface
 RemoteInterface <|-- GatewayConnectionInterface
 RemoteInterface <|-- SessionErrorInterface
 RemoteInterface <|-- GatewayRemoteInterface
 Interface <|-- Desktop
 Interface <|-- HUDInterface
 Desktop *-- HUDInterface : persistent header
 Interface <|-- WorldMapInterface
 HUDInterface *-- WorldMapInterface : compact and expanded map
 Interface <|-- SoftwareInterface
 HUDInterface *-- SoftwareInterface : installed software launcher
 WorldMapInterface *-- WorldMapLayout : label placement
 RemoteInterface <|-- LinksInterface
 LinksInterface *-- ScrollBar : filtered list navigation
 Desktop *-- RemoteInterface : remote page
 Interface <|-- LocalInterface
 LocalInterface <|-- HardwareInterface
 LocalInterface <|-- MemoryInterface
 LocalInterface <|-- StatusInterface
 LocalInterface <|-- FinanceInterface
 LocalInterface <|-- EmailInterface
 LocalInterface <|-- SendMailInterface
 EmailInterface *-- ScrollText
 SendMailInterface *-- ScrollText
 ScrollText *-- ScrollBar
 Desktop *-- LocalInterface : local pane
 RemoteInterface <|-- BankInterface
 RemoteInterface <|-- GatewayBootInterface
 Interface <|-- FirstTimeLoadingInterface
 Interface <|-- NearestGatewayInterface
```

Interface is abstract, has a virtual destructor, and is noncopyable. It borrows
ButtonManager and the full-screen width/height. Constructors register nothing;
create() is the required view hook. update() defaults to no work;
returnKeyPressed() and escapeKeyPressed() default to declining the key. Its lazy
MessageBox closes only controls owned by that instance, allowing sibling UI
owners to coexist.

registerButton accepts explicit absolute Common::Rect geometry and the existing
caption/tooltip, records one ownership entry and preserves the manager's default
callbacks. Re-registering the same owned name returns that control without
changing its bounds/caption, and updates the tooltip as before. Registering a
name owned elsewhere is a programming error checked by assertion. Global button
names remain unique; an owner and its controls must not outlive ButtonManager.
removeButton checks ownership before removing a control, so sibling interfaces
cannot remove each other's controls. Manager removal retains existing selection,
editable-field and animation cleanup. Destruction closes the owned MessageBox
before removing remaining registered names. Callback/button lifetime during
screen replacement is still retained by ButtonManager dispatch.

The protected registerText helper selects an existing text draw style and clears
mouse callbacks for passive labels. Login uses it instead of its duplicated
registerLabel helper, without changing its separately bound sidebar actions. RemoteInterface uses it for title geometry
(80,60)-(430,85), kRemoteTitle, and subtitle (80,80)-(430,100), kRemoteSubtitle.
Public-server, registration, gateway explanation, session-error and desktop gateway views use these
helpers rather than duplicate heading creation. Their captions, IDs, drawing,
clip rectangles and registration order are preserved. Common layout mechanics
stay with Interface; domain positions stay with the appropriate subclass.
MainMenuInterface alone owns the logo and the native stored-float login scaling.
Neither generic nor remote interfaces inherit a logo or menu navigation policy.

MainMenu owns ScopedPtr<Interface>, allowing heterogeneous view replacement.
Its addReturnToLogin explicitly registers navigation with the target interface;
the view owns the resulting button, while the flow owner handles its callback.
The base has no MainMenu, session, profile, audio or world reference. The free
loadInterfaceImage helper replaces the old menu-named loader with unchanged
private resource lookup, TIFF/image conversion, optional scaling, alpha and
failure-output semantics. PhoneDialler now depends on that generic UI helper
instead of the front-end flow header.

The engine-local RemoteInterface currently represents shared remote-page view
behavior. It does not claim the native RemoteInterface controller's complete
world/computer routing. WorldMapInterface now owns both map modes under this
directory. LocalInterface in local.h/.cpp derives from Interface and supplies
shared local-panel geometry, background and title-close behavior. Desktop owns
one LocalInterface subclass independently of the remote view. Compose independent
HUD/map/remote/local owners rather than making one UI region inherit another
region's gameplay state. GameSession construction,
profile promotion and desktop state ownership are implemented by GameSession.

Native scoped registration/removal and remote title drawing were rechecked in
retail Linux /Linux/uplink.bin.x86 at MainMenuScreen::RegisterButton 0x080ec980,
MainMenuScreen::Remove 0x080eca80, MainMenu::RunScreen 0x080ec430 and
DialogScreenInterface::Create 0x08097a80 and
RemoteInterfaceScreen::DrawMainTitle/DrawSubTitle 0x080af550/0x080af4a0.
The generic base and tightened sibling ownership are engine design decisions,
not a claim that the original has this inheritance tree. No shared code or
new routine diagnostics are added.

## Startup and execution order

Native startup is `_start` -> `main` -> `RunUplink`. After application/options
and resource checks, `RunUplink` invokes game, graphics, OpenGL, font, sound and
music initialization, then the main menu and game loop. `GciMainLoop` draws
before polling events and subsequently services timers and idle callbacks.
Its Linux SDL motion case calls both motion and passive-motion handlers.
Run_MainMenu selects login or first-time loading using version/first-time options.
The current controller chooses login or automatic first-time loading from the
per-target flag and also handles explicit New User entry. The native global
script scheduler remains unimplemented.

UplinkEngine registers graphics_defaultworldmap=false, matching the native
DEFCON-map default. It constructs one AudioManager after its Resources member.
The audio manager borrows the shared mixer without opening assets and receives Resources
only when loading or updating playback; it stores no resource reference. run()
synchronizes sound settings, loads resources -> theme -> fonts -> logo -> HUD/compact-map and links/scroll images, initializes
1024x768 graphics, rejects CLUT8 and installs the cursor. AudioManager preloads eighteen effects, including the click, onboarding, close,
add-link and software-menu WAVs, through
Resources. A single load summary reports unavailable effects; missing effects
do not stop the menu or animation.
run() creates ButtonManager, Profiles, MainMenu, Desktop and MenuController in that order.
The controller chooses first-time loading or login using the per-target policy
described under startup policy and onboarding resume. MainMenu borrows
AudioManager, which outlives the local controls and profiles.
LoginInterface borrows Profiles and its owning MainMenu and loads its images
before installation. A failure returns Common::Error and destroys the uninstalled
screen without registering controls.
MainMenu::setScreen takes ownership and calls LoginInterface::create(), which
requests main music after its duplicate-create guard. The engine services that
request after screen creation and before the first draw. Its base
screen registers `mainmenu_background` at `(scaledX(320) - 170, 75)` with 425x60
bounds and the shared logo. Its mouse callbacks are null. Login then registers
the sidebar, authorization panel, fields, Proceed, help, roster heading,
agent rows and footer. CreateExistingGames lists names when registering rows,
matching the native discovery point. Confirmation rereads the current Name
caption and refreshes the roster after a nonempty retirement attempt.
The loop starts the limiter, clears to `Background`, draws the manager, waits
before the swap, updates the screen, and polls ScummVM events. Quit/return-to-
launcher return without a menu transition. An active Desktop routes Return and
Escape to its remote page after event observation and the pause gate. MainMenu
forwards the event to its active screen before Return routing; unconsumed events go to ButtonManager for mouse dispatch
or generic editable-button input. After each dispatch, Engine checks for the
Exit request, calls Engine::quitGame and returns before later queued input or
caption updates. New User preloads four scene images and eighteen keypad images
through loadInterfaceImage after its callback returns. Failure returns Common::Error without installing a partial
screen; success consumes the request and replaces login before later queued
input is dispatched. Membership Continue/Return similarly consumes kRegisterAgent
and installs RegistrationInterface before later queued input. Accepted registration
loads the chosen map and replaces the form with NearestGatewayInterface through
the same boundary. Selecting a gateway saves its first-stage profile; the engine
then preloads the connection images and consumes kGatewaySelected to replace
the map with the explanation. kGatewayConnected opens/promotes the session and
starts unfinished boot, with an error-only view on promotion failure. kGatewayBooted
closes MainMenu and enters desktop page 6; a boot-complete kLoadGame enters
page 3. Gateway page 0 now creates LinksInterface, independently of the gateway
dialog presenter. kReturnToLogin preloads login, clears Desktop and resets the active
session after installation, then refreshes the roster. Desktop uses kLogoff:
it preloads login, saves disconnected session state and then clears desktop/model
before installing login. Failure consumes the request once and shows a desktop
error, preserving the live state for explicit retry.
Options remains pending. These transitions share MenuController::handleRequest, called
after each input dispatch and after the active-screen update. Assets load before
request consumption and screen replacement; failure returns Common::Error.
After polling, MainMenu forwards one OSystem millisecond timestamp to the active
screen's update(). A kPublicServer request then loads three menu-option images
and replaces the connection scene with About us. ButtonManager subsequently
services caption/movement/resize animations with the same timestamp. This places screen
timing before animations, following the native timer pass before the idle callback
and next draw. AudioManager::updateMusic runs
immediately
after caption animations, matching native idle's EclUpdateAllAnimations -> SgUpdate
order. Desktop::update then updates the session clock/HUD, followed by local and remote
when speed is nonzero. Pause leaves animations/music running. The clock occupies
the native World::Update position before interface updates; there is no task or
full-world update yet. A music-load error returns
Common::Error. Quit skips these updates.

Replacing or clearing a menu screen destroys the prior screen before calling
the replacement's create(). Constructors must not register controls. Each screen
records names through registerButton(); its base destructor closes its message
box before removing those names through ButtonManager, preserving unrelated
buttons and invalidating only its
own highlighted/pressed selections and cancelling their pending caption changes.
The lazily registered tooltip belongs to the manager and survives screen
removal. The native caller explicitly calls Remove before deleting the screen;
this implementation combines removal with RAII destruction. ButtonManager's dispatch references retain the active button and
functor through a callback that destroys its screen. Such a callback must not
access its screen members after requesting replacement. MainMenu::update makes
no screen accesses after the virtual call. New User, public-server entry,
registration-form entry, gateway-map entry and gateway explanation entry have
controller consumers. Engine handles Exit directly. Login resume and explicit return/completion screens
use the same boundary. General native screen-ID routing and gameplay loading
remain separate work.

Fonts can load before graphics here because shared FreeType glyph loading does
not depend on an OpenGL context. This startup is a subset of the native flow.

The build is opt-in with `--enable-engines=uplink` and depends on `16bit`,
`highres`, `freetype2`, and `mikmod`, as declared in
[configure.engine](../scummvm-uplink/engines/uplink/configure.engine). The same file registers the
MikMod feature against configure's existing _libmikmod setting and selects the
universaltracker component. This keeps build integration in the engine directory
without editing shared code. The current build detects installed libmikmod
3.3.14 automatically. Without MikMod, configure disables Uplink with an unmet
MikMod dependency message. Configure prefers OpenMPT when both libraries are
installed; use --enable-mikmod --disable-openmpt to select the required backend.
The project generator already defines the mikmod feature; its generated projects
have not been built in this checkout.

## Resource contracts

The mount order is `data.dat`, `graphics.dat`, `loading.dat`, `sounds.dat`,
`music.dat`, `fonts.dat`, then `patch.dat`, `patch2.dat`, `patch3.dat` for the
Windows/Linux dataset. macOS mounts the six base archives only. `world.dat`
is present in the Windows/Linux installations but is not mounted by `Load_Data`
or by this implementation.

Loose files use FSDirectory with depth 4 and priority 1. Archives use priority 0;
earlier archives win duplicate paths. `Resources::open()` normalizes backslashes
to slashes; shared archive lookup supplies case-insensitive paths. No global
SearchMan entries or extracted temporary files are required. The returned
stream is caller-owned. A failed `load()` clears the mount set.

A `REDSHIRT\0` prefix occupies nine bytes. XOR 0x80 transforms the remaining
bytes into a ZIP stream; plain ZIP archives are also accepted. Common supplies
ZIP parsing and decompression. The native loader extracts members to temporary
files, whereas this engine reads shared streams directly.

### Standalone M2a mapping

The preceding mount/stream description records the ScummVM implementation.
The standalone [ResourceArchive](src/resources/archive.h) currently reads one
archive into owned bytes through miniz. It preserves the nine-byte REDSHIRT
wrapper, ASCII/slash name rules
and earliest physical duplicate selection. CRC validation, deflate support and
the complete-central-directory requirement are explicit standalone differences.

[Archive-reader evidence](docs/evidence/archive-reader.md) records the rechecked
Linux binary identity and anchors. `PutData` does not discard equal keys: its
left branch inserts another node, while `LookupTree` at `0x0817edd0` returns the
first equality. The probe and independent synthetic fixtures validate observable
selection without copying native layouts or ScummVM services. This format/I/O
mechanism has no script, gameplay behavior ID or localized game text.

### Standalone M2b mapping

[Resources](src/resources/resources.h) loads the explicit nine-archive
Windows/Linux or six-base-archive macOS dataset. It selects an indexed loose
file first, then the earliest archive containing the normalized name. All
required archives must load; failure clears the dataset. Returned bytes survive
reload or owner destruction. The SDL shell and content-pack resolver do not use
this API yet.

[Mount evidence](docs/evidence/resource-mounts.md) separates native Linux
anchors from source-provided macOS/depth contracts. The standalone index rejects
ambiguous normalized file/directory names, skips links below its root, and fails
on directory scan or selected read errors. These differences replace the
source's enumeration-dependent collisions and fallback after an unreadable
loose stream. Canonical host paths remain separate from resource byte keys.

## Fonts and text

Font IDs 5, 6, and 7 map to Dungeon small, medium, and large. Nominal sizes
9/11/16 become 7/8/12 integer points at 96 DPI. FreeType rasterization is
monochrome. The loader owns a font stream after success; failed font-set reloads
preserve the prior set. Borrowed font references expire after a successful
reload or destruction.

`Font` extends [Graphics::TTFFont](../scummvm-uplink/graphics/fonts/ttf_font.h) within Uplink. It caches 256 byte-glyph outline
control bounds and advances, uses unfitted kerning, and rounds the resulting
bounding-box width with `+0.5`. This differs from summing shared character
advances. Byte strings stop at NUL; this path is not UTF-8 decoding.

Drawing accepts a native baseline. The pen starts at `x + 0.375`, glyph X is
floored, and the shared font top is `baselineY + 1 - ascent`. Missing characters
retain glyph-zero metrics and use a one-glyph BdfFont backed by the owned
monochrome `.notdef` bitmap. Shared font drawing handles clipping and pixel
packing. No new shared-font hooks are required.

### Standalone M3c mapping

The preceding TTFFont/BdfFont description belongs to ScummVM. The standalone
[Font](src/ui/font.cpp) owns FreeType faces and copied CPU masks directly,
without those adapters. Its generic point/DPI constructor does not choose a
screen/locale; the font probe loads an explicit file or dataset font. Native
font profiles remain 7/8/12 points at 96 DPI. `layoutLegacy` retains unsigned
byte/NUL semantics, outline bounds, unfitted kerning and baseline-relative bitmap
placement. Scalar glyph lookup is available for later Unicode layout; legacy
measurement is not UTF-8 decoding.

[Font evidence](docs/evidence/fonts.md) records rechecked Gci/FTGL anchors,
FreeType pin/options, lifetime/input limits and validation scope. In particular,
`FTFace::KernAdvance` at `0x0818d270` returns nonzero unfitted kerning on the
success branch; its decompiler output incorrectly collapses that x87 result to
zero. Disassembly verifies the actual branch and mode. Optional original-BBox
execution checks use probe-supplied metrics; they do not establish native
FreeType rasterization. UI drawing/theme composition remains M3d; recovered
wrapping and localized layout are separate contracts. These font mechanisms
introduce no game rule, catalog string, script entry or saved state.

### Standalone M3d1 mapping

[TextRenderer](src/ui/text_renderer.cpp) now draws the selected Font's legacy
layout through retained SDL glyph textures. The rechecked
`FTGLBitmapFont::Render(char const*)` at `0x0818bb10` disables blending before
bitmap rendering; binary mask coverage therefore preserves full ink RGB and
leaves zero bits untouched. Baselines follow the recovered 0.375 projection and
bitmap bearings. Rendering preserves the caller's clip and draw state and uses
source-style partial clipping rather than invalid OpenGL raster-position state.

[Text evidence](docs/evidence/text-rendering.md) separates tested glyph geometry,
software/Metal results and standalone text preview from original FreeType/frame
parity. Generic RGB tinting was added to ImageTexture for white glyph masks;
existing image draws default to white tint. Text preview consumes developer-
supplied bytes, not a hardcoded game-string catalog. Theme/login composition,
localized layout and pack flows remain their planned slices; no game policy,
pack behavior, script entry or saved state changed here.

### ScummVM wrapping and text styles

Wrapping measures the 52-character lowercase/uppercase alphabet. The budget is
`max(1, max(0, width) * 52 / alphabetWidth)` using wide integer arithmetic.
Explicit newlines survive. Overlong text breaks at the last space in the
first `budget - 1` bytes; if absent, the boundary byte is discarded. Empty text
returns one empty row, and nonempty text has a trailing empty row. For nonnegative widths, these rules follow native character-budget wrapping
rather than shared pixel-perfect wrapping. Negative widths are clamped by the
ScummVM implementation.

Button::style selects the themed button, five text drawing modes, a panel or
an invisible drawing mode. Invisible buttons draw nothing. For other styles,
image assignment takes priority and suppresses text/background rendering.
The text modes reuse Fonts, the existing native wrapping function, and
ManagedSurface drawing/clipping:

| Draw style | Background and state border | Text placement |
| --- | --- | --- |
| kTitle | Neither background nor border; clips only to the target, not the button bounds | TitleText, font 7, left, top + 5 + height/2 |
| kText | Leaves the underlying pixels; no state border | DefaultText, font 5, left + 10, top + 10, wrapped at the full button width, 15-pixel line spacing |
| kTextButton | Clears Background; highlighted/pressed border uses TextBorder | Same wrapped text and button clipping as kText |
| kNameField | PasswordBoxBackground leaves the rightmost column untouched; highlighted/pressed border uses DefaultText | Same wrapped text and button clipping as kText |
| kCodeField | Same background and state border as kNameField | DefaultText, one asterisk per caption byte before NUL, left + 10, top + 10, no wrapping |
| kPasswordField | Clears the entire rectangle to Background; highlighted/pressed border is white | White, font 5, one asterisk per caption byte before NUL, left + 10, top + 10, no wrapping or cursor |
| kPanel | Existing opposed-corner gradient with PanelBackgroundA/B and a PanelBorder outline independent of hover/press | None |
| kInvisible | Does not touch pixels; still participates in manager hit testing | None |

Code uses small font 5 explicitly because native requested font 2 is unloaded
and GciFallbackDrawText selects default font 5. The mask is temporary and does
not modify the stored caption. Title drawing preserves native overflow beyond
the button's hit rectangle. Other text clips to the button/target intersection;
clipping the border preserves its original edges instead of moving them to the
viewport edge. Shared frameRect supplies the native border pixels, with 1x1
borders skipped because the corresponding GL_LINE_LOOP has no line segment.

Wrapped drawing uses an integer baseline and stops once remaining rows are
below the clipping surface plus the font height. This prevents long captions
from wrapping a 16-bit Common::Point back into the visible area. ButtonManager
supplies the cursor draw flag only for highlighted, unpressed, registered
editable buttons whose mode draws wrapped text. The renderer appends an
underscore to a temporary caption before wrapping, including an empty caption.
The stored text stays unchanged. Code, registration passwords, title, themed and
image modes do not draw this cursor. Code and registration passwords mask only
the stored caption.

## Images and rendering

`TIFFDecoder` is an ImageDecoder with no Resources, UI, OSystem, or engine-debug
channel dependencies. It reads byte-order/header/IFD/tag/strip structure and
uses Common::PackBitsReadStream for compression 32773. It supports black-is-zero
gray with one unsigned 8-bit sample, RGB with three, or RGBA with four and
ExtraSamples=1. These formats use
chunky planar configuration, top-left orientation and normal fill order, with
raw, TIFF LZW or PackBits strips. Predictor=2 is supported for LZW and restores
each component from the previous pixel, resetting at each row. Output is RGB24
or associated RGBA32; gray expands to RGB24 and premultiplied colour components
remain premultiplied.
Unassociated/unspecified alpha and other formats are rejected. Malformed or
unsupported input returns false. The parser checks field/strip sizes and offsets
before reading and clears any partially decoded surface on failure.

The engine-local LZW helper uses Common::BitStream8MSB for TIFF's 9-to-12-bit
codes, Clear/EOI markers and early width changes. It bounds dictionary traversal
and decoded output and requires an EOI with the expected output size. There is
no shared generic TIFF-LZW decoder in this checkout; engine-specific LZW variants
have different format/ownership contracts. No new library dependency was added.
The format reference is [TIFF 6.0](https://www.itu.int/itudoc/itu-t/com16/tiff-fx/docs/tiff6.pdf),
sections 2, 6, 9, 13, 14 and 18.

`Image` converts decoded pixels to RGBA and delegates copying, alpha updates,
blending, clipping, scaling and destination conversion to ManagedSurface. Decode
failure offsets and image-load summaries are logged at this outer boundary,
keeping TIFF decoding extractable.

### Standalone M3a mapping

[decodeTiff](src/resources/tiff.cpp) now uses pinned libtiff to produce an owned
[Image](src/resources/image.h), with top-left RGBA8 bytes and preserved associated
samples. This replaces the source's custom decompression at the native
`Image::LoadTIF` boundary, rechecked at `0x08175900`. Palette loading images and
the one-bit world-map mask extend the source decoder's subset; an independent
retail corpus check exposed that gap and now covers those assets.

[TIFF evidence](docs/evidence/tiff-images.md) records supported layouts, bounds,
warning/error policy, native identity and validation. The asset probe accepts
`--image` for single archives or explicit datasets. SDL drawing, alpha changes,
scaling, clipping, theme loading and fonts remain separate M3 work. No script
or pack behavior is introduced by this format mechanism.

### Standalone M3b1 mapping

[ImageTexture](src/ui/image_texture.h) now owns copied SDL textures and preserves
native opaque/source-alpha RGB draw modes. `Image::DrawBlend` was rechecked at
`0x08175480`. Source surface-style clipping, integer logical positions and CPU
pixel lifetime are covered by rendered readback tests. SDL destination-alpha
and invalid OpenGL raster-position behavior remain explicit differences.

The standalone application previews a selected retail member through its real
window/event loop. [Presentation evidence](docs/evidence/image-presentation.md)
records lifetime and backend checks; M3b2 adds alpha/scaling preparation below.
This is an image preview, not migrated login/gameplay or pack behavior.

### Standalone M3b2 mapping

[Image](src/resources/image.h) now validates owned RGBA pixels, overwrites alpha
and returns scaled image values. `Image::SetAlpha` at `0x08174dd0` truncates the
wide float-times-255 product and preserves RGB. `Image::Scale` at `0x081755c0`
calls `gluScaleImage` for RGBA unsigned bytes. The standalone scaler adapts the
public SGI/Mesa area filter and preserves the observed Linux numeric boundaries,
edge wrapping and 16-bit normalization. The source's bilinear ManagedSurface
scale is not used as the native oracle.

[Transform evidence](docs/evidence/image-transforms.md) records the exact native
and public-source identities, emulation checks and input/roundoff guards. CPU
preparation precedes copied texture upload; the preview/probe expose these
operations for verification. This C++ image mechanism has no pack behavior ID,
game string, script entry or persisted state. Future screen policy chooses its
sizes and opacity through the established content boundary.

Theme loading reads `NAME:`, `AUTHOR:`, and `COMMENT:` metadata and named float
RGB triples. Names are case-sensitive; duplicate rows replace earlier colours,
and successful reloads merge colours while replacing metadata. Failure preserves
the old theme. Missing colour lookup warns and returns black. Channels are
clamped to [0,1] and rounded to bytes when packed into the destination format.

### Standalone M3d2 mapping

[Theme](src/ui/theme.cpp) now replaces the ScummVM parser with owned standard
library values, staged merge/rollback and locale-independent finite RGB parsing.
[FontSet](src/ui/font_set.cpp) owns the immutable 7/8/12-point startup profiles.
[LoginPreview](src/ui/login_preview.cpp) combines these owners with copied SDL
textures for the normal single-player frame at 1024x768. It preserves scaled
anchors, fixed image sizes, title/help baselines, image/control clips and empty
field fills. The preview has no button dispatch, profiles, animation or audio.

[Login evidence](docs/evidence/login-preview.md) records rechecked native theme,
font and login anchors, source hashes, ownership and synthetic/retail checks.
Its temporary developer text file supplies all dynamic captions; it is neither
a pack nor a game catalog. M4 replaces it with qualified default-pack strings
and Unicode layout; M5 owns the scripted login-help behavior. Raster text within
retail panel/proceed images remains an explicit localization limit. No script
entry, pack API, game rule or saved state was added by this rendering checkpoint.

### Standalone M4a catalog boundary

[ContentPack](src/content/content_pack.cpp) now reads a new manifest/plain UTF-8
catalog format and resolves qualified IDs within one selected owner. Its probe
validates eager loading, owner-default fallback and content errors with original
synthetic strings. [Catalog evidence](docs/evidence/catalogs.md) records this new
mechanism; no native string or game policy was recovered in M4a. The static login
still uses its developer text file. Native login/help use sites, qualified
`org.hackerelite.base` IDs and script mapping remain M4d/M5 work. No Ghidra
mutation or original-format compatibility claim follows from this catalog format.

### Standalone M4b translation boundary

[CatalogSet](src/content/catalog_set.cpp) now resolves explicitly enabled pack
candidates, exact dependencies and translation contributions. It checks targets
against original owner catalogs, requires explicit replacements and rejects
competing suppliers before publication. Qualified lookup preserves the owner's
exact/default locale policy and reports the actual provider. This is new content
API behavior, not a recovered native rule. [Selection evidence](docs/evidence/catalog-selection.md)
records synthetic checks, snapshot ownership and the remaining script/save/UI
boundaries. No native text, game policy, script entry or saved state changed.

### Standalone M4c1 formatting boundary

[Message](src/i18n/message.cpp) adds ICU formatting for typed named arguments,
locale-specific plurals and number/select branches. Its standalone probe uses
original synthetic strings. [Formatting evidence](docs/evidence/message-formatting.md)
records the pinned library/data, ownership and supported subset. This is a new
localization mechanism, not recovered native policy or text. Catalog integration
and signature compatibility remain M4c2; native login/help string extraction and
qualified base-pack IDs remain M4d. No script entry or saved state changed.

### Standalone M4c2 catalog formatting boundary

ContentPack/CatalogSet now compile formatted entries eagerly and validate owned/
contributed signatures against original owner defaults. The shared resolver
preserves provider/fallback reporting while the selected entry's locale supplies
plural/number rules. [Catalog-format evidence](docs/evidence/catalog-formatting.md)
records synthetic checks and retained snapshot/runtime ownership. This is new
content mechanism, not recovered native text or policy. Native base IDs remain
M4d, scripted policy M5, and persisted gameplay compatibility M9.

### Standalone M4c3a Unicode boundary mechanism

[TextBuffer](src/i18n/text_buffer.cpp) now supplies strict UTF-8 grapheme edits,
logical cursor indices and whole-cluster reveal. The pinned ICU root character
iterator supplies boundaries; edits re-segment before publication and retain the
engine data owner. [Unicode-text evidence](docs/evidence/unicode-text.md) records
spec/API sources, conformance vectors and original edit/lifetime tests. This is
new localization mechanism, not recovered native input or caption timing. M4c3b
owns layout; native text extraction remains M4d and interactive dispatch/input M6.

### Standalone M4c3b1 shaping boundary

[Font](src/ui/font.cpp) now shapes explicit uniform runs with pinned HarfBuzz
and loads output glyph IDs through its existing FreeType mask owner. Advances
use the same monochrome load flags; returned positions own their data and reject
missing glyphs. [Run-shaping evidence](docs/evidence/run-shaping.md) records the
new localization mechanism, original fixtures and legacy interleaving checks.
Native byte layout/drawing remains active and unchanged. Paragraph itemization,
wrapping, font selection and UI integration still require later M4 slices; no
native text/rule or original-font/OpenGL parity was recovered in this slice.

### Standalone M4c3b2 paragraph boundary

[TextParagraph](src/ui/text_paragraph.cpp) now resolves ICU bidi/script runs and
shapes them through Font with complete UTF-8 context. Run ranges and glyph cluster
values remain byte offsets in the original paragraph. [Paragraph evidence](docs/evidence/paragraph-runs.md)
records Unicode ordering vectors, explicit base-direction policy, script rules
and original cross-run joining/mirroring checks. This is a new localization
mechanism; no native display string, game rule or input behavior was recovered.
Legacy preview drawing remains active. Wrapping, line bidi/reshaping, fallback
fonts and UI integration remain later M4 slices.

### Standalone M4c3b3 wrapping boundary

[TextParagraph](src/ui/text_paragraph.cpp) now wraps by shaped advances, derives
line bidi from the full paragraph and reshapes selected ranges. Source line ranges
partition original UTF-8; glyph clusters remain absolute byte offsets. Shaping
context is bounded by ICU-resolved paragraph level runs. [Wrapping evidence](docs/evidence/text-wrapping.md)
records greedy break/overflow policy, locale selection, original fixtures and
limits. This is a new localization mechanism; no native string, rule, caption
timing or input dispatch changed. Legacy preview drawing remains active. Fallback
fonts, positioned drawing and native catalog integration remain later M4 work.

### Standalone M4c3b4 fallback-font boundary

[FontCascade](src/ui/font_cascade.h) owns caller-ordered faces for TextParagraph
shape/wrap. Complete graphemes select one face, adjacent selections coalesce,
and post-substitution missing clusters retry a later common face. Numeric results
retain absolute source clusters and a transient font slot; masks must come from
the same retained cascade. Wrapped widths use selected-font advances. Context
can cross font changes within the existing paragraph level-run bounds.
[Fallback evidence](docs/evidence/font-fallback.md) records original fixtures,
coverage failures and resource limits. This is a new localization mechanism,
not a recovered native font-selection rule. No native text, timing, input,
gameplay or saved state changed. Legacy drawing remains active; positioned
Unicode drawing, pseudo-locales and native catalog integration still follow.

### Standalone M4c3b5 positioned drawing boundary

[TextRenderer](src/ui/text_renderer.cpp) now draws shaped visual runs with
face-specific glyph caches, fractional advances/offsets and indexed bitmap
bearings. Its Unicode baseline uses integer-floor placement without the native
legacy offset; byte drawing remains unchanged. An asset-free SDL preview wraps
explicit UTF-8 input using retained caller-supplied fonts and trusted ICU data.
[Drawing evidence](docs/evidence/unicode-drawing.md) records the new presentation
policy, pixel/lifetime checks and limits. This does not replace a recovered
native text flow, change caption timing/input or extract catalog strings.
Pseudo-locales and M4d's native catalog/preview integration still follow.

### Standalone M4c3c pseudo-locale boundary

An original `en-xa` fixture now checks CatalogSet formatting, TextBuffer reveal,
TextParagraph wrapping and TextRenderer pixels together. CLI checks connect the
actual probes to the asset-free window. Expanded/marked text uses explicit fonts
and selected-entry locale; missing pseudo entries retain English fallback metadata,
while missing glyphs remain errors. [Evidence](docs/evidence/pseudo-locale.md)
records fixtures and scope. No native string, rule, timing, input dispatch or
save state changed. M4d must still establish the native login/help inventory and
connect its base catalogs to the preview.

### Standalone M4d1 native login catalog boundary

The [base pack](packs/org.hackerelite.base/README.md) now owns 23 native-backed
English login/dialog messages and authored pseudo entries. [Evidence](docs/evidence/login-strings.md)
and the [literal inventory](docs/evidence/login-strings.json) record verified Linux
use sites, raw bytes, source hashes and semantic IDs. `%s` retirement names map to
typed literal `{agent}` arguments; the initial help keeps its hard breaks.
Control IDs, profile data, masked placeholders, version data and embedded raster
English are classified separately. The source checkout and native database were
unchanged. This slice activates no rule, input, timer or profile operation.
M4d2 connects catalogs to the preview; M5 owns the initial-help provider and M6/M7
integrate the remaining UI/profile use sites through the same content boundary.

### Standalone M4d2 catalog-driven preview

[CatalogLogin](src/ui/catalog_login.h) now resolves visible text through CatalogSet;
[the app](src/app/catalog_login_options.cpp) retains explicit ICU/pack/font owners.
Base English preserves the M3d2 reference renderer. Localized/custom text uses
Unicode wrapping/drawing and a themed panel instead of the English userid/Proceed
images. `login.panel.heading`, `login.username.label` and `login.password.label`
record the raster wording separately from the executable-literal inventory.
[Evidence](docs/evidence/catalog-login-preview.md) records layout choices and checks.
This is fully revealed presentation only: no help timing, input, profile operation
or C++ game rule was added. M5 retains ownership of `login.help` provider recovery
and registration; M6/M7 own interactive labels/tooltips and profile behavior.

### Standalone M5a Lua mechanism boundary

[ScriptProgram](src/scripts/program.h) now owns isolated, bounded source-only Lua
contexts, checked through a separate probe. [Evidence](docs/evidence/lua-runtime.md)
records the pinned runtime, typed host bridge, cancellation/failure semantics and
limits. No native game rule, help timing, input or persisted state migrated.
The native `login.help` use case remains M5c after M5b's explicit provider resolver;
default/custom providers must use the same host API and catalog ownership rules.

### Standalone M5b1 declared gameplay candidates

[ContentPack](src/content/content_pack.h), formerly CatalogPack, now retains
validated behavior declarations and declared Lua source bytes with a canonical
per-pack SHA-256 record. [Evidence](docs/evidence/gameplay-pack-candidates.md)
records this mechanism and its limits. No source is executed during discovery;
provider resolution/activation and the resolved gameplay fingerprint remain
M5b2. Native help recovery and the default/custom UI comparison remain M5c.
No native rule, timing, callback or persisted state migrated in this slice.

### Standalone M5b2 resolved behavior dispatch

[ContentSet](src/content/content_set.h) resolves explicit default/custom providers
and gameplay selection identity. Activation/calls use retained source, protected
function checks and exact primitive contracts, with independent execution owners
and no default fallback after errors. [Evidence](docs/evidence/behavior-selection.md)
records these pack/runtime mechanisms. No native rule, help callback, timing or
persisted state migrated. The base/custom help mapping and UI comparison remain M5c.

### Standalone M5c1 caption timing

[CaptionReveal](src/ui/caption_reveal.h) now supplies whole-grapheme timing,
replacement and silent cancellation using the recovered caption arithmetic.
[Login-help evidence](docs/evidence/login-help.md) reverifies the native creation/
removal trigger, float instructions, initial help and separate message-box path.
The new owner accepts explicit durations; default reading pace belongs in Lua.
No help rule, host API or live UI migrated yet. M5c2/M5c3 must connect default/
custom help and message boxes before M5 can pass its UI acceptance boundary.

### Standalone M5c2 base/custom help

The initial-help action was owned by the base pack's former
[login_help.lua module](docs/evidence/scripted-login-help.md), triggered at
live screen creation through ContentSet. [LoginHelp](src/ui/login_help.h) binds
scoped catalog/reveal operations and stages the resulting scene; CaptionReveal
and the existing renderer preserve timing, whole Unicode prefixes and reference
English pixels. [Evidence](docs/evidence/scripted-login-help.md) records the native
Create/Remove mapping, stateless identity, host version and default/custom checks.
M5c3 message boxes, M6 controls and later profile/audio/state policies remain.

### ScummVM button drawing and image preparation

Buttons select clicked colours before highlighted colours, then normal colours.
Their four-corner background interpolates the A/B vertices along the
top-left/bottom-right diagonal. The implementation matches the sampled AMD
OpenGL quad triangulation; GL_QUADS does not establish one universal diagonal
for every driver. Pixel-centre interpolation accounts for the native 0.375
projection translation. Captions use `left + width/2 - textWidth/2` and
`top + height/2 + 2` with clipping to the button and target.

Image buttons retain a required standard image and optional highlighted/pressed
images through shared read-only handles. They choose an available pressed image,
then an available highlighted image, then the standard image. Drawing is
unscaled and clipped to the button/target intersection, with no themed background
or caption. The blend flag selects the existing Image::drawBlend path; opaque
mode uses Image::draw and ignores source alpha. Shared blitting supplies pixel
conversion, clipping and dirty rectangles.

The manager clears the highlighted draw flag for pressed buttons, so a missing
pressed image falls back to the standard image even while the pointer hovers.
The direct drawing API can accept both flags, matching the native image callback's
pressed-to-highlighted fallback when called that way. Shared image handles keep
pixels alive after a caller releases its reference; replacing images or removing
a button releases its references.

`mainmenu_background` retains the native 425x60 hit bounds while the logo itself
is 340x60, with no scaling to fill the bounds. Its loaded pixel alpha is 216,
from truncating 0.85 * 255; opaque drawing leaves visible RGB unchanged.
loadInterfaceImage resolves `graphics/<filename>`, reads through Resources, and prepares
alpha 216 for the logo and menu images. Optional dimensions scale the decoded
image once with ManagedSurface's bilinear scaler before publication; invalid
sizes fail without replacing the output handle. The normal/highlight/pressed sets
use the native .tif, _h.tif and _c.tif filenames. Custom-theme path selection is
not implemented. Native alpha-border flood filling belongs to blend-assignment
helpers; the opaque login helpers do not call it.
Shared blitting clips partial images even when the native GL raster position
would have fallen outside the viewport; no GL raster-invalid suppression is added.

The native cursor is three white GL lines on an 8x8 button positioned one pixel
right/below the mouse. ScummVM uses an 8x8 RGBA cursor, transparent first row and
column, hotspot (0,0), diagonal (1,1)-(7,7), and arms ending at coordinate 5.
Shared line drawing builds the bitmap once. CursorMan handles cursor movement,
visibility, scaling, GUI restoration, and backend presentation; the engine
creates no cursor button or separate mouse-state cache.

## Buttons and input

Standalone M6a implements shared pointer dispatch in
[ButtonManager](src/ui/button_manager.h) and live login registrations in
[LoginControls](src/ui/login_controls.h). It reuses the M5c3 MessageBox through
that manager. [Evidence](docs/evidence/login-pointer.md) records native identity,
registration/draw/release order, retained callback ownership and the SDL adapter.
GciMainLoop calls both motion handlers on every mouse-motion event, so dragging
still updates hover. Keyboard/IME, tooltip animation and game actions remain later
work. The historical ScummVM contracts below remain source references.

New names append to the manager's array and are searched from the back; the
newest button is frontmost. Duplicate names return the existing button unchanged.
Names are case-sensitive. Drawing runs from oldest to newest and skips negative
origins. Hit tests include the right/bottom edges, even for zero-size bounds;
Common::Rect::contains excludes those edges and cannot replace them unchanged.

Default down/move callbacks set pressed/highlighted visual selection. Mouse-up
clears pressed selection before dispatch and invokes the callback of the button
under the release position, even without a prior press. There is no mouse-down
capture. Null callbacks still block buttons behind them. Moving over a button
with a null move callback leaves prior highlight intact; moving outside all
buttons clears highlight. Removal/clear invalidates the affected selections.
The dispatcher handles move, left down/up and key-down. It ignores key-up;
keyboard repetition remains with ScummVM's existing event source.

Dispatch holds shared references to both the selected button and callback, so
a callback may clear the manager or replace itself without invalidating its
active objects. Programmatic activation retains the same references and does
not change pressed/highlighted state. The manager makes no button/state accesses
after calling out.

Standalone M6b1 now implements editable registration and committed UTF-8 login
input in [LoginInput](src/ui/login_input.h), using the shared manager and validated
field updates. [Evidence](docs/evidence/login-input.md) records reverified native
Tab/hover focus, Return interception, Escape and masking, with explicit grapheme
extensions. Composition presentation, blinking caret and localized rejection
feedback were deferred at that checkpoint. Standalone M6b2 now supplies them in
the same input owner. [Composition evidence](docs/evidence/login-composition.md)
records reverified native clock comparisons, Name underscore versus Code, explicit
Unicode/IME extensions and authored rejection strings. ButtonManager owns the
shared deadline; no game policy or Lua operation is added. The following byte/key
description is the source reference.

Editable registration stores button names in registration order, independently
of drawing order. Removing a button removes its first editable registration;
clear removes the full list. Membership also requires a live named button.
Tab selects the first editable when highlight is absent/noneditable, otherwise
the next registration with wraparound. Shift-Tab still moves forward. Registering
an editable does not focus it. Mouse-down changes pressed state without changing
highlight, so keyboard input continues to follow highlight during a drag.

getKeyCharacter adapts Common::KeyState: control/keypad keys use native byte
values, ordinary text uses the low eight bits of layout-adjusted kbd.ascii,
and synthetic navigation/function-key values are excluded. A zero byte does
not append. The generic editor removes the last byte on Backspace, clears on
Escape, turns Return into a newline, and otherwise appends one byte without a
field-width limit. Delete has no editing command; a supplied DEL byte appends
as in native textbutton_keypress. Arrow/selection/clipboard editing is absent.
Backtick stays reserved and is not inserted; native screenshot/F-key commands
are not implemented here, and ScummVM's global bindings remain in effect.

TextCursor uses whole seconds from Common::DateTime::getTime through OSystem.
The native shared curserflash global is at 0x08206564; its only read/write
references are in Linux text_draw.
It follows native text_draw's comparison/update order: hide when now is less
than deadline - 1; otherwise show, then advance deadline to now + 2 only when
now has reached it. This includes a visible first draw before the following
same-second draws hide the cursor. One deadline is shared across eligible
buttons and survives focus, typing and screen/control removal. Pressed buttons
and Code drawing do not advance it. There are no cursor or per-keystroke logs.

Common EventManager already provides input and virtual game coordinates. The
inherited MetaEngine keymap supplies remappable mouse clicks and controller
clicks. Shared GUI::Dialog/ButtonWidget uses press capture and activation rules
that differ from Uplink's release-position dispatch. Native scrollbars,
super-highlights, general textured image drawing, and the remaining menu screens
are not yet implemented here.

## Caption animations and tooltips

Standalone M6c1 supplies the shared tooltip through manager-owned CPU state and a
separate [TooltipView](src/ui/tooltip.h). [Evidence](docs/evidence/tooltips.md)
records reverified native cache/clear rules, placement, passive dispatch and
stacking. It reuses whole-grapheme CaptionReveal; localized bars grow upward for
measured wrapping. No generic animation queue, movement/resize or action rule is
adopted. The following queue/byte description remains the ScummVM source reference.

ButtonAnimation implements caption changes, straight-line movement and resizing from Linux
ECL animations in one ordered slot array.
ButtonManager receives the screen height at construction; a zero height leaves
tooltips disabled for offscreen component use.
Registration snapshots a target byte string and optional completion functor,
replaces prior caption changes for that button, and leaves its existing caption
untouched until update. Missing buttons reject the request. The default duration
is 50 ms per destination byte; explicit durations are clamped to at least 1 ms.
Alternative movement paths, super-highlight and Options configuration remain
unimplemented.
Native defaults enable animations at normal speed. The update API accepts a
disabled state, which completes pending requests on that update; native faster
animation settings remain for the Options work.

Each caption update resolves its button by name. While running, a nonempty target
replaces the current caption with a prefix. The byte rate is stored as a float;
the clock is rounded to float before subtracting the integer start and
multiplying by that rate. The result truncates to a byte count. For a four-byte
caption with the default 200 ms duration, the first byte appears at 51 ms,
not 50 ms. On completion the full nonempty target is assigned before the
callback. An empty target has zero rate and never assigns a caption, including
at completion. It still completes and invokes its callback after the requested
duration, with a minimum of 1 ms. Editing during an animation does not cancel it;
its next update replaces the edited text.

The manager keeps reusable array slots and scans them in index order. A new
higher slot created by a callback can update in the same pass; an earlier or
current slot waits for the next pass. Button removal and clear cancel animations
without calling completion. Dispatch retains the current animation and callback
across screen removal or array replacement, and never accesses a button after
calling out. Cleanup resets a slot only if it still holds that animation. This
preserves a callback's replacement request; native unconditional index removal
can delete that replacement. No native stale-pointer behavior is reproduced.

Timing uses OSystem's unsigned integer millisecond clock, with one timestamp per
update pass. Native EclGetAccurateTime uses fractional gettimeofday milliseconds,
reads the clock separately for start, end and updates, and stores signed integer
endpoints. Submillisecond scheduling and process-clock origins therefore differ.
The engine waits for requests started after an update's captured timestamp and
supports clock wrap for durations below 2^31 ms. Default login durations are a
few seconds; no wall-clock calls or platform timer implementation are duplicated.

Movement registration snapshots the current left/top and destination, storing
each coordinate's velocity as a float. On update, elapsed integer milliseconds
multiply that stored velocity in double precision; the displacement truncates
toward zero before adding the original coordinate. The native x87 instructions
set the rounding control to truncation before FISTP; truncating the resulting
absolute position instead would differ for negative displacements. Movement does
not round the current clock to float as caption progress does. Rect::moveTo
preserves the live dimensions, matching native writes to x/y only. Completion
snaps to the exact destination before the callback; a zero-distance move leaves
the live position unchanged, including at completion. Disabled animations snap
on update, and duration zero takes at least 1 ms.

Caption, movement and resize entries use the same reusable slots, callback lifetime and
scan order. Registering a caption cancels only older caption entries for that
name. Movement entries coexist, matching EclRegisterMovement's registration path;
later slots can overwrite positions assigned by earlier ones in the same pass.
Button removal cancels every animation type. Removing and reusing a name cannot
inherit a prior movement or resize. Alternate movement paths and generic script
timers are not added for this sequence.

The tooltip is a lazy manager-owned textbutton at (0, height - 15), size 500x15,
sent behind other buttons with all mouse callbacks null. Its tooltip member
stores the last requested string. Equal requests do not restart an animation;
a different request cancels the prior one. Exactly one space sets the caption
immediately without an animation. An empty request uses the zero-rate behavior
above and preserves the visible prefix. Default mouse-move handling highlights
the hovered button and requests its tooltip. Moving outside all buttons clears
highlight and requests one space; moving over a null-move control leaves both
unchanged. Tab and direct highlight calls change focus without requesting a
tooltip. Removing the source control does not cancel the bar's copied text or
animation. Screens remove their own caption targets; the tooltip persists until
manager teardown or a later request.

Resize registration snapshots width/height and reuses the movement interpolation
and shared queue. It truncates each size displacement before adding the original
dimension and snaps to the target at completion or when animations are disabled.
It preserves the live origin, while movement preserves live dimensions, so
concurrent movement and resizing coexist. Removing a view cancels its resize
through the same scoped button teardown as caption and movement animation.
Native EclRegisterResize delegates to EclRegisterAnimation with unchanged x/y;
EclUpdateAllAnimations handles size at 0x08178b97..0x08178bf6. Disassembly confirms
x87 truncation before adding the original width/height. This engine exposes
separate movement/resize requests rather than every native combined path mode.

## Agent profiles

Standalone M7a1 supplies [ProfileDirectory](src/profiles/profile_directory.h) and
a read-only installed probe. It scans an explicitly selected active directory,
preserves native first-marker/order/duplicate/empty-name behavior and returns
owned filesystem identities alongside names. No profile contents are opened or
changed. [Evidence](docs/evidence/profile-discovery.md) records the explicit error
and legacy-byte boundaries. Standalone M7a2b adds ordered rows through
[LoginRoster](src/ui/login_roster.h) and explicit live `--profiles` selection.
Numeric row identity stays separate from filename and displayed Name. Invalid
UTF-8 or unavailable glyphs clear rows with fixed feedback; no conversion is
guessed. Current row captions reach selected base/custom Lua; native Name,
PASSWORD and 50-ms policy lives in the default pack. Refresh keeps VM state and
accepted animation; stale callbacks/owners cannot affect replacements.
[Roster evidence](docs/evidence/login-roster.md) records geometry, drawing,
logical-canvas input, scoped effects and failure checks. Retirement and loading
remain later M7 work. The following SaveFileManager/target namespace description
remains the ScummVM reference.

Standalone M7b1 separately supplies
[ProfileRetirement](src/profiles/profile_retirement.h): checked opaque bundle
copies/removals in explicit existing directories, with file-identity validation
and source-derived session protection. It retains native optional `.tmp`/required
`.usr` order with checked I/O before deletion. M7b2 now binds selected Lua
confirmation/response and roster refresh, as described below.
[Evidence](docs/evidence/profile-retirement.md) records current native anchors,
standalone validation and non-atomic failure limits. The Profiles description
below continues to refer to ScummVM.

Profiles adapts native App::ListExistingGames to ScummVM's save-file namespace.
It borrows Common::SaveFileManager from Engine. Listing uses filenames without
opening or validating profile contents; retirement copies their raw bytes.
Registration checks name availability; the gateway screen creates an identified
onboarding record through the same service. Reading that format is explicit and
does not change listing or retirement of opaque native files.
The configured savepath and backend own persistence. Resources remains limited to game assets.
There is no host HOME lookup, direct POSIX directory access, or game-directory
write path in the engine.

| Profile role | ScummVM filename | Current operation |
| --- | --- | --- |
| Active profile | `<target>.user.<agent>.usr` | Onboarding records created/read; all filenames enumerated; raw bytes copied and removed on retirement |
| Active companion | `<target>.user.<agent>.tmp` | Identified onboarding completion record when created by this engine; optional raw retirement copy for all profile types |
| Active desktop session slots | `<target>.user.<agent>.state0` / `<target>.user.<agent>.state1` | Versioned alternating session records; raw copies required before retirement |
| Retired session slots | `<target>.retired.<agent>.state0` / `<target>.retired.<agent>.state1` | Raw copy destinations, excluded from active enumeration |
| Retired profile/companion | `<target>.retired.<agent>.usr` / `<target>.retired.<agent>.tmp` | Copy destinations; excluded from active enumeration |

The target is Engine's configured target name. For target uplink and agent
alex, the active filename is uplink.user.alex.usr in the configured save folder.
No native-profile import or migration is performed. Native Linux App::Set uses
HOME/.uplink for active profiles, with userstmp and usersold below it; without
HOME it uses users, userstmp and usersold beside the executable. These native
paths establish the active/retired separation, not ScummVM's storage location.
The user selected ScummVM save-folder ownership for this milestone.

The query is `<target>.user.*.usr*`. The namespace prefix compares without case
because SaveFileManager filenames are case-insensitive. Within the remaining
filename, the first lowercase .usr terminates the agent name, matching Linux
strstr semantics. Uppercase .USR alone does not qualify. Backup suffixes,
duplicate displayed names and empty names are retained; no sorting or content
inspection is added. A .usr in the target prefix does not truncate the name.
The returned SaveFileManager order is preserved. That API does not promise
native readdir order, and its flat, case-insensitive namespace cannot represent
the native filesystem's directories or case-only filename distinctions.

A failed native opendir returns an empty list. A failed backend listing also
produces an empty roster here; the current operation's error remains available
and its existing diagnostics are not duplicated. One default-off UI level-2 message
reports the resulting profile count without names or filenames. Profiles keeps
no name cache. Each listAgents call asks the backend again; backend cache and
cloud-lock behavior remain with SaveFileManager. Each independent operation
clears stale save-manager errors before beginning, so an optional-file failure
does not prevent later mandatory work or a fresh listing.

Profiles::retireAgent builds active and retired basenames from the target key
and current agent name. Empty names or path separators are rejected before
backend calls because SaveFileManager supports flat filenames. It first copies
any existing .state0/.state1 records; a copy/existence error stops retirement
before active-file deletion. It then attempts the .tmp copy and required .usr copy. Only .usr copy success permits
removing active .tmp and then active .usr. A failed/missing companion copy does
not gate removal, following App::RetireGame. A missing companion removal also
does not prevent the .usr removal. Existing retired files are overwritten when
the corresponding source opens successfully. After .usr removal succeeds it removes active session slots. The return value
requires profile and session-slot removal; the login caller refreshes after an
attempt regardless of it. Failed session unlink can leave a retired agent
absent from the roster with an active orphan slot that still reserves its name.

Copying uses openRawFile, openForSaving with compression disabled, and the
shared WriteStream::writeStream chunked copier. Scoped pointers own both streams.
The engine compares the byte count with the source size and checks read, write
and finalize errors before allowing deletion. This preserves bytes even when a
profile begins with a compressed-stream signature. SaveFileManager::copySavefile
uses decoded reads and whole-file buffering, so it is not substituted for the
native raw copy. No codec or byte-copy loop is duplicated in Uplink.

Native CopyFilePlain opens both paths even when the source open fails, and does
not check read/write/close errors. The engine opens the source before its
destination and verifies the stream result. Failed required copies preserve
active files; a retired companion or partial destination can already exist.
There is no transaction or rollback across the profile, companion and session slots. Removal failures leave
the verified retired copy intact and are reported in the sparse result log.
SaveFileManager remains authoritative for failure/cache behavior. In the current
default backend, removeSavefile erases its cache entry before unlink; an unlink
failure can therefore hide a still-existing active file until the backend
refreshes its cache. Uplink does not reset cloud-lock lists or bypass that cache.
The copy guard protects active files from copy errors; it does not claim atomic
retirement or recovery from backend cache failures.

### Standalone M7c1 onboarding reader

[OnboardingProfiles](src/profiles/onboarding_profile.h) now reads the source-owned
format described below into standalone values. It replaces SaveFileManager,
Common::Serializer and Common::CRC32 services with checked standard streams,
explicit little-endian fields and the existing miniz pin. Raw/gzip/zlib input and
matching `.tmp` completion are supported. The installed profile probe exposes
this read-only operation; no GUI consumer, writer or live-state restore lands here.

The standalone filename is exactly `<name>.usr` with optional `<name>.tmp` in an
explicit directory. Source target prefixes and legacy encodings are not converted.
Portable flat-name checks and bounded transport validation are deliberate additions;
ASCII filename agreement ignores case and high bytes compare exactly. Failure
preserves files and caller output. No retail/native save is accepted by inference.

Read-only Ghidra checks follow `LoginInterface::ProceedClick`, Script91 and both
`App::LoadGame` overloads. Native loading restores a complete Game/world through
its own stream path. `UPLKONBD` is a source implementation format, not a format
recovered from those functions. Its missing gameplay-provider identity cannot
silently authorize default-pack restoration. M7c2 supplies errors/routing; M8/M9
own destinations and the compatibility decision. The focused
[evidence](docs/evidence/onboarding-reader.md) and
[source record](docs/source-revisions/2026-11-03-onboarding-reader.json) separate
these contracts and record the checks.

### Standalone M7c2 load errors and feedback

Live selected Proceed requests now reach
[LoginLoading](src/ui/login_loading.h) with an owned Name. It reads the explicit
directory through the M7c1 codec and invokes selected
`org.hackerelite.base:login.load-feedback` with status and stage only. Default Lua
chooses authored error or stage-unavailable catalogs. Code is never checked;
errors preserve fields/files and permit retry. No registration, gateway or live
session state is replaced, including after a valid decode.

Native Proceed switches to Loading before the 1 ms Script91 callback. Native
LoadGame opens world-save streams and handles failure independently of the
source engine's onboarding codec. Standalone validation is currently synchronous
after request consumption and leaves login open. Loading presentation/timers,
world restoration and identity-aware resume remain M8/M9/M7c3. The source controller's
temporary decode/error-before-state-replacement boundary informs this mechanism;
its backend, session promotion and save-error helpers are not imported.

The new behavior gives custom providers the same status/stage message contract
as base without granting file access or credentials. Base `0.7.0`/runtime v7 own
the added contract; state schema is null. The prior blanket Load-unavailable path
is removed. [Evidence](docs/evidence/login-loading.md) and the
[source record](docs/source-revisions/2026-11-03-login-loading.json) record native
anchors, standalone decisions and verification limits.

### Standalone M7c3a compatible login restoration

Fresh native reads confirm Proceed copies only Name, schedules Script91 after 1 ms
and consumes the owned name once through App::LoadGame. Code is not checked. Native
world loading, loading-screen timing and music remain distinct from the standalone
record format. The source controller prepares selected/connected destinations
before restoring menu state; that ordering informs this standalone handoff.

The selected login.load-feedback rule now opts into login-restore-v1. Default Lua
requests restore only after C++ validates canonical gameplay/runtime/schema
identity. Legacy records, mismatches and unsupported saved provider state receive
explicit feedback. Custom Lua can suppress/defer the same guarded request; no
credentials, file API or identity override enter the VM.

Frontend retains pending profile/session preparation separately from active state.
Stage 1 prepares explanation and rereads the checkpoint before replacing login.
Stage 2 uses prepared session publication before boot, restoring existing state
without mask/seed/rule execution. Failures keep fields and files and permit explicit
Proceed retry. Booted records remain unchanged pending real desktop entry. Base
0.22.0/runtime v22 reject earlier gameplay identity without conversion; wire versions
are unchanged. [Evidence](docs/evidence/login-restore.md) and the
[two-path comparison](docs/source-revisions/2026-11-03-login-restore.json) record
native/source distinctions, ownership and checks. No native world-save import,
password authentication or new ScummVM backend is added.

### Onboarding profile format

The user approved a versioned engine-owned onboarding record for this milestone.
It records accepted registration, gateway index/map variant and stage 1, gateway
selected, or stage 2, gateway connected. It contains no generated world, account, mail, mission or gameplay
state. Proceed resumes the supported stage through MenuController; a record is
not a playable native save. The value types live in profiles.h, independent of
menu classes.

The uncompressed version-1 payload is exactly 116 bytes. SaveFileManager applies
its default compression on write and openForLoading supplies decoded bytes.
Retirement continues to copy raw bytes, preserving that compression unchanged.

| Offset | Bytes | Encoding |
| --- | ---: | --- |
| 0 | 8 | UPLKONBD, two big-endian MKTAG checks |
| 8 | 4 | Version 1, little endian through Common::Serializer |
| 12 | 1 | Stage 1, gateway selected, or stage 2, gateway connected; other stages rejected |
| 13 | 1 | Gateway index 0 through 7 |
| 14 | 1 | Map flag, 0 original / 1 DEFCON |
| 15 | 64 | Name, at most 63 bytes plus NUL; writer zero-fills padding |
| 79 | 33 | Password, at most 32 bytes plus NUL; writer zero-fills padding |
| 112 | 4 | Little-endian Common::CRC32 over bytes 0 through 111 |

Readers check the identifier before interpreting the body. Size, full read,
checksum, version, stage, index, map flag, final string terminators, bounded
nonempty values and case-insensitive filename/name agreement must all pass.
Loading uses a temporary record and assigns the caller's result only on success.
Opaque/native saves receive an unsupported-format error and remain unchanged.
Unknown versions/stages, truncated or oversized records and malformed fields
are errors, with no fallback to filename-only agent state. Compression and CRC
provide storage/integrity handling; the credential bytes are not encrypted.

checkNewAgent lists backend files and compares literal, case-insensitive
`<target>.user.<name>.usr` prefixes and exact .tmp/.state0/.state1 companions. This reserves backup
variants too, since listAgents exposes them as the same agent. Listing all files
avoids treating an allowed # byte as the backend's digit wildcard. Exact exists
checks also reserve cloud-locked profiles/companions and orphan session slots
omitted from listings.
Listing/existence errors block creation. Retired files and other targets do not
reserve an active name. Creation never replaces an existing active file, even
if it is a valid onboarding record.

The form runs native validation first, then this storage preflight. A collision
or listing error keeps the editable fields and accepted-result state unchanged.
Unlike native Script33, the storage boundary rejects an empty name, because the
existing retirement path cannot manage it. Other native-accepted punctuation,
high bytes and bounded byte lengths remain unchanged. SaveFileManager and its
backend decide whether a filename is representable on the host filesystem.

The map repeats availability checks at creation, encodes the complete record in
memory, opens only its new destination, checks the write count, finalizes and
checks the stream error before accepting the selected gateway or emitting its
forward request. Open/write/finalize errors use the screen's existing Error
message box and leave registration available for retry. Failed writes close the
stream before attempting to remove only the newly created file. Failed cleanup
is reported explicitly; the remaining name stays reserved for manual recovery.
No selection/handoff is committed on a failed operation. Successful creation
does not save again on later map clicks or frame updates.

completeOnboarding rereads and validates the current profile and compares its
exact registration/password/index/map values with the connection being completed.
The selected-stage .usr stays unchanged. Completion writes the same identified,
compressed format with stage 2 into a new .tmp companion, using the existing
write-count/finalize/cleanup checks. A valid matching completed record makes a
repeat completion succeed without writing again. An opaque, malformed, locked
or mismatched companion is an error and is never overwritten.

loadOnboarding validates the base .usr first and then probes its companion.
When present, the companion must decode successfully, contain stage 2 and match
the base registration/password/index/map exactly. Only then does the caller
receive stage 2. A missing companion leaves the base stage unchanged; an unreadable or invalid
companion returns an error without changing the caller's output. There is no
silent fallback from a broken completion record. Retirement preserves/removes
both files through its existing raw-copy contract. This companion is an
engine-owned completion record, not native temporary-world serialization.

A completion write/finalize failure with successful cleanup leaves .usr usable
at stage 1. Failed cleanup can leave a malformed companion that blocks reading
until repaired or removed; the original selected-stage bytes remain intact.
No existing profile or companion is rewritten to roll back a failure. The
reader validates any complete surviving companion before accepting completion.

These are synchronous SaveFileManager operations, not an atomic filesystem
transaction or exclusive cross-process create. The API's renameSavefile is a
copy/remove operation; it is not substituted as an atomic publish step. Backend
cache/cloud-lock behavior remains authoritative. A crash or concurrent external
writer can leave a partial file; the reader's size/checksum checks detect
incomplete/corrupt data, while listing remains filename-based.

Native Linux App::SaveGame 0x0804d880 writes Game::Save through .tmp, REDSHIRT
encryption and copying to .usr, excluding the literal NEWAGENT handle.
Game::Save 0x0805acd0 serializes world/interface/view and further game state.
Script33 and ClickLocation do not call it. The five recovered direct callers
are Game::Update 0x0805ab80, App::Update 0x0804dad0, HUDInterface::CloseGame
0x0806c7a0, specialkeyboard 0x08050d70 and ScriptLibrary::Script51 0x0805e770.
Game::Update tests elapsed wall time greater than 60 seconds before autosaving;
the others cover end/close/F12/save-and-return paths. No fixed immediate
post-registration save point is inferred. Saving the onboarding record after
map selection is the agreed ScummVM milestone boundary, not native serialization
or a claim to reproduce the native autosave schedule.

## Login screen

LoginInterface implements the normal single-player layout from Linux
LoginInterface::Create. It registers 17 base controls plus one row per agent
in native order, retaining the logo's null callbacks, interactive default
down/move callbacks on icons, sidebar labels, panel and fields, and null input callbacks on the help, message, roster
heading and version controls. Name is registered editable before Code, without
initial focus. Return and keypad Enter are intercepted before generic editing
and activate userid_proceed through its retained mouse-up callback. Proceed
queues the current username for loading. Every sidebar image/text pair shares
one action functor; Retire performs its local action, while New User, Options
and Exit submit requests to MainMenu.
Tooltip strings are owned by Button and requested by the default mouse-move
callback. Help starts empty with an active caption change.

Menu anchors use single-precision width/640 and height/480 scales followed by
extended-precision multiplication and integer truncation. Scaled anchors are
combined with fixed offsets and image/control sizes. For example, 896x672 gives
scaledX(600)=839 and scaledY(270)=377, rather than rounding either result up.
The base screen shares these rules so the logo uses the same native X anchor.

Each sidebar icon and caption has its own control and state. New User's label
overlaps the icon's first five pixels; the later-registered label wins that hit
test and does not highlight the icon. Retire uses the loadgame image family.
Read-only text uses the native drawing modes; help reveals its target at the
default 50 ms per byte. Name and Code start empty. First-time/onboarding
selection remains outside this milestone.

Rows are registered after usernames_title and before login_int_version. Names
username 0, username 1, and so on identify controls independently of captions,
so duplicate/empty agent names still have distinct rows. At 1024x768 each row
starts at X 56, Y 480 + index * 18, width 272 and height 15. The X anchor,
width and initial Y are scaled from 35, 170 and 300; row height and spacing are
fixed pixels. At 896x672 float-scale truncation gives X 48, width 237 and Y 419.
There is no roster sorting, scrolling, initial selection or editable registration.
Each row uses the existing textbutton drawing path and default down/move
callbacks, with tooltip Log in as this Agent. Hovered and pressed rows use
the same TextBorder outline, as in native textbutton_draw.

Mouse-up uses the row under the release position, even when another row received
the press or no press occurred. selectAgent schedules the clicked caption for
userid_name and literal PASSWORD for userid_code, using one OSystem timestamp
and the default 50 ms per byte. It does not change focus, press state or the
stored captions immediately. Field editing/masking and animation replacement
stay with the existing components. Repeating selection restarts both requests.
An empty-name row follows the zero-rate animation behavior and leaves the prior
Name caption visible. Base screen destruction removes the rows and fields and
cancels their pending changes; row callbacks do not own the screen.

The footer is the Linux reference's 1.55 even with macOS resources. No macOS
executable behavior mapping is implied. The dumb-client COMMS/STATUS branch,
custom-theme asset selection, destination actions and audio remain unimplemented.

## Message boxes

Standalone M5c3 now implements this mechanism in
[MessageBox](src/ui/message_box.h), independently of ScummVM's ButtonManager.
[Native evidence and mapping](docs/evidence/message-boxes.md) records the
reverified geometry, drawing, release routing and response/teardown contract.
It reuses CaptionReveal and measured TextBox preparation for localized text;
base catalog IDs own labels/tooltips. No Lua operation or retirement rule was
added. M6 must wire general input/actions to this owner, preserving mouse-only
blocking and callback lifetime. The historical component description below
continues to describe the ScummVM implementation.

Every Interface owns a MessageBox component that borrows its ButtonManager
and screen dimensions. Construction registers nothing. show and showYesNo
ignore requests while msgbox_background exists, preserving the current title,
message animation and callbacks. The component records whether it registered
the controls, so destroying an unused/uninstalled screen does not close another
screen's box. Closing removes only the fixed msgbox names; it cancels the text
animation through normal button removal. Screen teardown closes the box before
removing the underlying screen controls. The component destructor also closes
any registrations still owned by it.

Let center be integer width/2 and top be integer height/3. A Close box has
width 200; a Yes/No box has width 300. The remaining dimensions are fixed pixels,
independent of the login float scales.

| Control | Bounds relative to panel left/top | Drawing and input |
| --- | --- | --- |
| msgbox_background | Whole screen | Invisible; null mouse callbacks block older controls without dimming |
| msgbox_box | (0, 0), panel width x 140 | PanelBackgroundA/B quad and PanelBorder; null mouse callbacks |
| msgbox_title | (2, 2), panel width - 5 x 15 | Ordinary centered themed button; tooltip Close the message box; always dismisses on release |
| msgbox_text | (2, 20), panel width - 5 x 80 | kText leaves the panel visible, uses existing wrapping/clipping; null mouse callbacks; starts empty and animates |
| msgbox_close | (50, 110), 100x15 in the Close box | Ordinary button; caption Close and tooltip Close the message box |
| msgbox_yes | (34, 110), 100x15 in the Yes/No box | Ordinary button; caption/tooltip Yes |
| msgbox_no | (166, 110), 100x15 in the Yes/No box | Ordinary button; caption/tooltip No |

Panel left is center - panel width/2. At 1024x768 the Close panel is
(412,256)-(612,396), and the Yes/No panel is (362,256)-(662,396). Registration
order is background, panel, title, text, then response buttons, so the existing
back-to-front renderer and newest-first hit tests provide stacking. The panel
reuses the existing colour-gradient function and shared rectangle outline.
Message text reuses Fonts, native byte wrapping and ButtonAnimation. Default
caption duration remains 50 ms per byte. No assets or shared GUI dialog code
are duplicated.

Response buttons use native default down/move behavior. A missing callback
binds dismissal; a supplied callback replaces dismissal and must close the box
itself when needed. The title always closes independently of response callbacks.
The dispatcher retains both button and functor across a callback that destroys
its box/screen or closes it and opens another. No message-box state is accessed
after invoking a supplied callback, because the response functor is installed
directly on the button.

Blocking is mouse-only. Passive background, panel and text controls preserve
the preceding highlight and tooltip. Keyboard characters and Escape still reach
a highlighted editable field; Tab still traverses the screen's editable list.
Escape does not dismiss a box. MainMenu Return handling also continues through
the active screen. No focus capture, keyboard filter, automatic default response
or focus restoration is added. This follows Linux keyboard and the message-box
creation functions rather than shared GUI::Dialog modal semantics.

The component is available to screen actions through the protected _messageBox
member. Retire opens the native confirmation/error requests; the component
itself owns no profile service and performs no file operation. UI level-2
logs report open width and close boundaries without title/message text; drawing,
animation ticks and passive mouse blocking add no logs.

### Agent retirement flow

Standalone M7b2 supplies [LoginRetirement](src/ui/login_retirement.h) through
selected `org.hackerelite.base:login.retire-agent`. Default Lua preserves fresh
exact membership, the 255-byte ASCII prompt bound, No/title dismissal, Yes/live
Name reread and refresh on any nonempty attempt. Unicode prefixes stay at whole
graphemes. Effects stage until successful nil return; script failures never fall
back or publish file work. C++ retains checked bundle integrity and dialog/control
ownership. Code is not exposed. Explicit active/retired selections replace native
HOME/ScummVM namespaces; missing configuration has authored feedback. The
[flow evidence](docs/evidence/login-retirement.md) records scope/formatting,
default/custom checks and partial-storage limits. The following LoginInterface
description remains the ScummVM reference.

Both Retire controls call LoginInterface::retireAgent. The prompt takes up to
255 bytes before NUL from the current Name caption, matching the native bounded
copy, and checks exact case-sensitive membership in a fresh Profiles listing.
An empty or missing name opens the Close box titled Retire with
`Impossible to remove '<name>' from the roster.` A matching name opens Yes/No
with `Are you sure you want to remove '<name>' from the roster?` Message strings
use the existing caption animation and wrapping paths.

No and the title use default dismissal without file work. Yes closes the box
before reading the current Name caption again. It does not freeze the prompted
name or repeat the membership test. Keyboard editing and field animations can
therefore change the name acted on while the confirmation is visible. If that
caption is empty, Yes returns without file work or roster refresh. Otherwise it
calls Profiles::retireAgent, removes the old rows and lists/registers current
rows even when the attempt fails. Native file-operation failure produces no
new message box; the engine preserves that UI behavior and logs the operation
stage/result without names. Name/Code captions and their animations are not
cleared by retirement.

Interface::removeButton removes only a control in its ownership list and removes
that list entry; it cannot remove another interface's controls.
Roster refresh uses this for every prior row before updating the snapshot, so
repeated confirmations/failures do not accumulate historical registrations.
New rows join the front of hit testing after the existing footer, as in native
RemoveExistingGames/CreateExistingGames. Their geometry, callback binding and
captions use the same registration path as initial creation.

## Login action requests

Standalone M7a2a adds guarded Name/Code animation to
[LoginInput](src/ui/login_input.h), reusing CaptionReveal. It leaves current
captions untouched until update, preserves pending work through keyboard edits
and lets Proceed observe the current prefix. Empty targets do not write; removed
controls and old guards cannot mutate replacement owners.
[Field evidence](docs/evidence/field-captions.md) records native setter/keypress
checks and Unicode/IME adaptations. M7a2b now binds selected
`org.hackerelite.base:login.select-agent`, staging a field pair or scoped message
until successful nil return. Default Lua supplies Name/PASSWORD/50; Code and
paths never enter the selection VM. Suppression/error does not cancel an earlier
accepted reveal, while owner cancellation does. No default fallback runs.

Standalone M6c2a binds Exit through `org.hackerelite.base:login.exit` and the
selected [LoginExit](src/ui/login_exit.h) adapter. The default rule requests close;
custom providers may suppress it or show a scoped catalog message. Effects stage
until a successful nil return, and the app stops before the next queued input.
Failed providers discard requests and leave login open with authored catalog
feedback; the selected default rule is never invoked as a fallback.
[Evidence](docs/evidence/login-exit.md) records native Create/ExitGameClick/Close,
ownership, host/version contracts and the remaining action/profile dependencies.
Standalone M6c2b adds selected `login.proceed`, `login.new-user` and `login.options`
rules through [LoginActions](src/ui/login_actions.h). Proceed snapshots full UTF-8
Name and ignores Code; Return shares its binding. New User clears the tooltip
only after successful request publication. The owned request is consumed after
dispatch; unavailable destinations show authored feedback without changing screens.
[Navigation evidence](docs/evidence/login-navigation.md) records default/custom
contracts and the remaining profile/onboarding/options work. The following
MainMenuRequest/controller description is the ScummVM reference.

LoginInterface holds a non-owning reference to its owning MainMenu. Each sidebar
icon/label pair shares one callback, and Proceed/Return share the same retained
userid_proceed mouse-up callback. Proceed snapshots the current Name caption
before requesting a load. It does not read Code, look up a profile, complete a
field animation or reject an empty name. There is no credential validation at
this screen. The request owns the byte string up to NUL, so later field edits,
screen removal and request consumption cannot leave a borrowed caption pointer.
Native ProceedClick asserts above 255 bytes before copying its fixed buffer;
ScummVM retains the full name in Common::String instead of reproducing that
assertion or silently truncating the request. Profiles validates the supported
onboarding record before restoration; full native loading remains later work.

MainMenuRequest has engine-local actions, not native screen IDs. A new request
replaces the single pending slot, and only kLoadGame retains a username.
getRequest borrows the current slot; takeRequest
returns a value and resets it to kNone with an empty name. Replacing/clearing a
screen does not discard a pending request. The pending data outlives the screen
member during MainMenu teardown. Request methods emit one UI level-2 action ID
per submission, without usernames, Code values or per-frame polling logs.

| Request | Current behavior | Confirmed Linux destination work |
| --- | --- | --- |
| kLoadGame | Owns the current Name; Code is ignored. Controller reloads a supported profile, restores owned state and installs explanation/completion; load errors consume the request and show Error on the existing login screen | RunScreen(2) removes the old screen and creates LoadingInterface, then SetNextLoadGame copies the name and script 91 is scheduled after 1 ms |
| kNewUser | Discards the previous accepted registration and gateway selection, clears the global tooltip with one space; Controller preloads assets, consumes the request, replaces login with FirstTimeLoadingInterface and persists game_firsttime=true | Set game_firsttime to 1, RunScreen(3) creates FirstTimeLoadingInterface, then script 30 is scheduled after 2000 ms |
| kPublicServer | First-time loading emits it once after acknowledgement; Controller loads three menu-option images, consumes the request and replaces the scene with public-server About us | Script32 creates the game world, plays phonepickup.wav and removes first-time menu controls before the generated server UI takes over |
| kRegisterAgent | Membership Continue/Return emits a request without a username; Controller consumes it after dispatch and installs RegistrationInterface | Native DialogScreenInterface runs public-server page 3, the registration form |
| kSelectGateway | Accepted registration emits this once without a username payload; Controller loads/scales the selected map before consuming it and replacing the form; MainMenu retains the bounded name/password | Script33 changes the player handle, creates records/mail/mission data and runs screen 4 |
| kGatewaySelected | Emitted once after writing selected-gateway state; Controller preloads the scene/dialler/gateway images, consumes it and replaces the map with GatewayConnectionInterface | ClickLocation sets the player's physical location and runs code-card page 9; the verified flag-false branch forwards to page 5 |
| kGatewayConnected | Emitted once after acknowledgement and successful completion persistence; no username payload; scene controls are removed; controller consumes the request, opens/promotes GameSession, enters boot when unfinished, and persists game_firsttime=false | Script36 resets the player's connection, enters the gateway's page 5 and schedules Script40 after 100 ms |
| kReturnToLogin | Engine-owned navigation clears live registration/gateway, preloads login, consumes the request, installs a fresh roster and persists game_firsttime=false; saved records remain unchanged | No native onboarding button inferred; the original continues into gateway OS/gameplay |
| kOptions | Keeps the tooltip state; no username payload | RunScreen(4) creates OptionsInterface |
| kExit | Engine::quitGame followed by successful run return; screen/resources unwind through RAII | App::Close sets closed, resets ECL and shuts down game, fonts, resources and sound |

The engine handles Exit immediately after the triggering input callback returns.
It does not process later queued menu input first, and does not call OSystem::quit
or the host exit function. Keyboard Return still reaches Proceed while a message
box is visible, following native keyboard routing. Existing ScummVM quit and
return-to-launcher events retain their prior paths.

Options remains pending with the login view visible. Load, New User and return
requests have controller consumers after dispatch. Native options import, general
script execution and world loading remain later work. Proceed/New User
re-request the main playlist through the borrowed AudioManager service; the active playlist is preserved. The owned request remains
available for other destination consumers without a global script scheduler.

## Standalone M8a1 login screen lifetime

[LoginScreen](src/app/login_screen.h) now owns standalone live-login controls,
input, help, selected action/roster/retirement/load instances, dialogs and renderer
caches. Shared ICU/content/assets/storage stay in app startup data. Native
MainMenu::RunScreen/Remove confirms remove/delete ownership; the source Interface
destructor closes boxes and removes controls. Standalone code uses existing RAII
and weak callback guards without importing that hierarchy or a global registry.

Destroying/recreating the concrete owner on one window cancels pending UI work,
releases SDL input and gets fresh VMs/fields/roster while preserving files and
shared content. Failed construction leaves an existing screen usable. Draw/update
order is retained, with one supplied millisecond tick per update pass and the
separate existing whole-second cursor clock. No rule, host operation or pack tag
changes. New User still reports its unavailable destination until M8a2.

The [evidence](docs/evidence/frontend-screen-lifetime.md) records current native
identity and NewGame/first-loading/timer observations for the next slice. These
observations are not a claim that loading/status/dialling migrated here. The
[source record](docs/source-revisions/2026-11-03-screen-lifetime.json) separates
ownership references from code import; no source implementation is copied.

## Standalone M8a2 New User entry and initial status

[Frontend](src/app/frontend.h) now consumes selected New User requests into a
prepared [LoadingSequence](src/ui/loading_sequence.h) and view, replacing the concrete
LoginScreen only after successful initialization. Return uses the source-owned
navigation extension and prepares fresh login state/roster before dropping the
loading owner. Caches/input/VMs remain scoped to their own screens; no profile,
world or first-time setting is written here.

Selected `org.hackerelite.base:onboarding.initial-loading` owns the strict
2000-ms wait and 1500-ms native connection caption through a scoped C++ timer and
CaptionReveal. Late dispatch starts from the supplied current tick; uint32 wrap
is handled explicitly and at most one timer advances per update. Exported calls
stage a caption and/or next wait until successful nil return. Errors discard
staged work and disable only that instance, with common feedback and an active
engine-owned Return control. No default provider fallback is introduced.

Reference English retains native status geometry, wrapping and baseline. Other
catalogs use the measured Unicode footer area and reject unsupported glyph/layout
without partial UTF-8. Source-derived button-gradient caching is shared between
message boxes and Return with unchanged sampling. Base 0.8.0/runtime v8 describe
the new host contract; the [pack guide](docs/CONTENT_PACKS.md#implemented-m8a2-initial-loading-flow)
and [evidence](docs/evidence/initial-loading.md) record exact APIs, source/native
provenance and checks. The [source record](docs/source-revisions/2026-11-03-initial-loading.json)
compares consulted inputs with the original inventory.

This slice stops after the first caption. Script31 diagrams/movement and later
dialling/acknowledgement, public-server handoff, first-time preferences, audio and
world generation remain pending. The full source flow described below is still
a reference, not a standalone completion claim.

## Standalone M8a3 connection diagrams and movement

Selected initial-loading Lua now supplies Script31's local computer/key/link,
800-ms wait and server/lock/link arrival with three 500-ms movements. Engine-owned
[LoadingScene](src/ui/loading_scene.h) validates/stages image/link/movement commands,
uses the retained resource mount/variant and publishes only after successful nil
return. Image pointer defaults, passive links and Return input priority are preserved.
Float rates and truncation of signed displacement match rechecked animation control
flow/disassembly; equality completes movement while timer dispatch remains strict.

The [evidence](docs/evidence/loading-scene.md) records Script31/DrawConnection,
bitmap/animation anchors, resource selection, geometry and the bounded custom API.
The [source record](docs/source-revisions/2026-11-03-loading-scene.json) distinguishes
source movement/link sampling from independently recovered native behavior. Base
0.9.0/runtime v9 describe this extension; no new strings or saved schema are added.
The scene holds after movement. Dialler, central diagonal link, acknowledgement,
public-server handoff, audio, preferences and world/session creation remain pending.
The full source reference below must not be read as standalone completion.

## Standalone M8a4 dialler and acknowledgement

Selected initial-loading Lua now owns the native address, digit byte scan,
strict >109-ms intervals and completion, followed by the central diagonal link,
800-ms acknowledgement caption and strict 900-ms timer. [PhoneDialler](src/ui/phone_dialler.h)
is candidate presentation only; it owns no number progression or time rule.
Show/display/hide commands publish with the existing successful-nil batch.
Scene/caption/timer publication precedes identity-checked dialler removal.
Return remains usable after selected-provider failures and pending work is scoped
to the loading owner.

[Evidence](docs/evidence/loading-dialler.md) records PhoneDialler Create/DialNumber/
UpdateDisplay/UpdateSpecial/Remove, Script92/32 and DrawConnection anchors, including
truncation/109-ms disassembly. Base 0.10.0/runtime v10 add the widget/clock/diagonal
hosts and a catalog-owned acknowledgement. The [source record](docs/source-revisions/2026-11-03-loading-dialler.json)
compares widget geometry/images/ownership and source completion order with the
original inventory. No global App dialler, audio service or world loader is imported.
The current continuation holds after the acknowledgement timer; public-server
pages, audio, preferences and world/session generation remain pending. The source
flow below is still a reference, not a standalone completion claim.

## First-time loading

FirstTimeLoadingInterface implements the initial New User status phase from the
Linux binary. Its constructor registers nothing. create() guards against an
existing firsttimeloading_text control, re-requests main music and registers the
blank textbutton at (width - 370, height - 30), size 370x20. All status mouse callbacks
are null. The engine-owned Return to login control is added separately.
It derives directly from Interface, so no menu-logo behavior is inherited. The
global tooltip survives removal of login, including the single-space caption
set by its New User callback. Login input fields, selections, help animation,
images and any message box disappear with their owning screen.

The screen stores a phase timestamp and an enum for waiting, connecting, local
computer, public server, dialling, acknowledgement and completed handoff. Its
update(now) starts the public-server connection caption once elapsed time is
greater than 2000 ms. GciTimerFunc stores SDL_GetTicks + delay, and GciMainLoop
dispatches when deadline < current ticks; equality does not dispatch. The
engine's unsigned elapsed subtraction also handles clock wrap, unlike the native
absolute comparison. A delayed pass starts the caption at dispatch time rather
than backdating its reveal. The existing ButtonManager::animateCaption overload
provides the explicit 1500-ms duration. Removing/replacing the screen discards
its pending delay and removes/cancels any active caption without a timer-thread
callback or retained screen pointer. Interface's default update does
nothing; only the active screen receives updates.

After the caption's 1500-ms timer, Script31's first stage registers local-computer
art at (230,200), size 64x78, the nonsecure key at (330,220), size 32x32, and its
horizontal link at (287,235), size 42x4. After another 800-ms timer the server
appears at (690,320), size 100x100, the lock at (650,340), size 32x32, and its
link at (682,355), size 31x4. Their three 500-ms movement entries finish at
(490,320), (450,340) and (482,355), preserving their dimensions. A final 800-ms
timer starts the phone dialler at (400,170) for 234.773.0.666. Every timer uses the strict comparison
above, starts from its actual dispatch time and advances at most one phase per
update. Delayed frames do not skip these reveals. Positions are fixed native
coordinates, independent of login's scaled anchors.

FirstTimeLoadingImages preloads the local computer, nonsecure key, public server
and lock through the existing Resources/Image/TIFF path and native 0.85 alpha
preparation. The screen retains shared handles. macOS data uses
start/localhost_mac.tif; the Windows/Linux dataset uses the Linux behavior
reference's start/localhost_linux.tif. The other three paths are shared. Asset
selection does not establish macOS executable layout parity. Image buttons
retain their native default down/move handlers; connection-line controls have
all mouse callbacks null. The server arrival plays newmail.wav once through the
borrowed AudioManager; missing audio does not delay the scene.

Button::kConnection renders the native clipped, two-pixel blue line segments.
It uses ManagedSurface sub-surfaces and shared drawThickLine, with endpoints and
pen offsets adjusted for the native 0.375 projection shift and GL_LINES endpoint
exclusion. Height 4 selects horizontal drawing before the width-4 vertical case;
the generated diagonal links are square and slope down-right. A local OpenGL
reference verifies these covered pixels, including clipping and endpoints.
Colour uses the existing Colour::toPixel conversion: the 8-bit red channel is
77, versus 76 in the local OpenGL reference, with green 128 and blue 255 in both.
This one-level quantization difference is renderer evidence, not a native Linux
runtime comparison. ScummVM's manager still skips buttons with negative origins
under its existing native drawing policy; direct Button drawing clips them.

Dialler completion creates the central link at (354,244), size 104x104, and
starts the acknowledgement caption over 800 ms while ringout.wav plays once.
The dialler controls are removed after that callback-equivalent stage, following
the native script-before-unregister order. After a strict 900-ms timer,
phonepickup.wav plays and MainMenu receives kPublicServer once. The engine consumes
that request after the active-screen update, loads the public-server menu images
and replaces the acknowledged scene before the button-animation update. Native
Script32 generates the world before removing the old UI; this implementation
opens its About us page directly. World generation, its additional ringout call
in Game::NewGame and profile creation remain deferred. No empty world or profile
file is created at this handoff.
There is no new navigation button or persistent first-time option. Existing quit
and return-to-launcher events unwind the screen before subsequent updates.
Each phase transition emits one UI level-2 numeric phase ID. It contains no
caption or entered text, and movement updates emit no trace.

Native anchors are Linux FirstTimeLoadingInterface::Create/IsVisible/Remove at
0x080e90f0/0x080e90a0/0x080e90c0, LoginInterface::NewGameClick at 0x080ec110,
ScriptLibrary::Script30 at 0x0805cc30, GciTimerFunc at 0x08176570 and GciMainLoop
at 0x08176200. The active-screen clock is engine-local lifetime management, not
a port of the global native script/timer registry.
Scene/movement anchors are ScriptLibrary::Script31 at 0x080609d0,
ScriptLibrary::DrawConnection at 0x08061560, button_assignbitmap at 0x08053020,
EclRegisterAnimation at 0x08178450, EclRegisterMovement at 0x08178870 and
EclUpdateAllAnimations at 0x08178a20. Movement-rate storage and negative-displacement
conversion were checked in disassembly as well as the decompiler.

## Phone dialler

PhoneDialler is an engine-local widget shared by connection flows. It owns its
number, index, last-update timestamp, visibility state and bitmap handles, and
borrows ButtonManager plus an optional AudioManager. FirstTimeLoadingInterface
owns it as a member; its destructor removes dialler controls before the base
screen removes the scene. The widget uses existing buttons, the panel renderer,
loadInterfaceImage, shared clipping and the audio service. It does not own a mixer,
resource search set, timer thread or font renderer.

PhoneDiallerImages loads nine normal and nine highlighted TIFFs. Pressed and
highlighted states share the same read-only image because native assigns the
same _h.tif filename to both. Dialling at (400,170) creates a 120x140 panel at
(390,160), nine 29x29 keys with 36-pixel spacing, and a 101x15 number control at
(400,278). The panel has null mouse callbacks; keys and number keep the native
six-argument EclRegisterButton defaults. Keys accept hover/press and normal
mouse-click audio, but have no action that changes the dialled number. The
number control uses ordinary button drawing and is not editable. No special
input capture or separate keyboard routing is added.

Dial resets the index to zero and the last-update timestamp to zero. Existing
controls keep their original geometry and caption on redial until the next
eligible update, matching the visible-screen guard. The first digit can run in
the same idle pass as creation when uptime already exceeds 109 ms. Later updates
advance only when unsigned elapsed milliseconds exceed 109; disassembly confirms
native truncates the fractional interval before comparing against 109. Each
eligible pass consumes bytes until it finds '1' through '9' or reaches the end.
A valid digit highlights its key, displays the original prefix including skipped
zeroes/punctuation, and requests that digit's WAV. Repeated digits still request
a sound. A delayed frame advances once rather than catching up in a burst.

After the last valid digit, completion occurs on the next eligible pass. Trailing
invalid bytes consume a pass without replacing the displayed prefix, so they
require another pass to complete. An empty number completes on its first eligible
pass. Missing number controls complete without dereferencing removed UI. update
returns completion to the owner, which runs its acknowledgement stage before
removing the controls, following native callback/unregister order. Removal cancels
only the widget's eleven named controls and resets the index. Common::String
owns the complete number rather than reproducing native's 64-byte prefix-copy
assertion; normal game addresses retain the verified byte behavior.

Native Linux anchors are PhoneDialler::DialNumber 0x0807d460, Create 0x0807d0a0,
UpdateDisplay 0x0807cc60, UpdateSpecial 0x0807cfa0, Remove 0x0807cff0,
LocalInterfaceScreen::BackgroundDraw 0x0807a570 and six-argument EclRegisterButton
0x08179710. App::RegisterPhoneDialler/UnRegisterPhoneDialler at
0x0804cea0/0x0804cda0 establish the original single-active-dialler ownership;
an onboarding screen or Desktop owns one widget instead of using App globals.

## Standalone M8b1 public-server About handoff

Selected loading Lua now requests the About destination after its acknowledgement
timer. Frontend consumes after active-screen update, prepares the selected About
model/view and replaces loading only on success. Failure retains loading/Return.
The new [PublicServerAbout](src/ui/public_server_about.h) owns passive title/body,
OK, caption, scoped Lua, tooltips and dialogs. Default Lua chooses native catalog
IDs/2000-ms reveal and requests menu page 1 on OK/Return/keypad Enter. Reference
English preserves native geometry/fonts/baselines/wrapping; localized/custom text
uses validated Unicode layout and whole-grapheme reveal.

Native generator/MessageScreen/remote-title anchors and the exact 541-byte body
are recorded in [evidence](docs/evidence/public-server-about.md). The source-owned
UI handoff is separate from native Script32 world creation; no generated World,
Computer, menu art, audio, preferences or profile/session write is added here.
The [source record](docs/source-revisions/2026-11-03-public-server-about.json) compares
page, remote-layout and controller references with the original inventory.
Base 0.11.0/runtime v11 add handoff/About hosts, behavior and catalog IDs. About
OK/Return currently reports the unavailable next menu explicitly; M8b2 supplies
that destination. The full source reference below still describes later work.

## Standalone M8b2 public-server menu

[PublicServerMenu](src/ui/public_server_menu.h) now follows About through a
prepare-before-replace handoff. Default Lua supplies native option IDs and
500/1000-ms arrival times, and maps semantic about/register actions to owned
requests. C++ retains the fixed geometry, shared normal/highlight/pressed images,
float-rate movement and negative-origin draw suppression. About/menu share
RemoteText's existing reference/Unicode rendering. Menu Enter has no action;
engine Return still creates fresh login state. Menu reentry restarts movement.

[Evidence](docs/evidence/public-server-menu.md) records reverified generator,
Create/DrawMenuOption/click and ECL movement contracts, with a dated source record.
Base 0.12.0/runtime v12 add the selected menu hosts and native strings. About
navigation works; membership reports its pending destination until M8b3. No native
world generation, security filtering, audio, preferences or persistence is added.

## Standalone M8b3 membership

[PublicServerMembership](src/ui/public_server_membership.h) now follows the menu.
Default Lua selects the native immediate description and Cancel/Continue policy.
The passive 100,110,380x270 text region, two 100x20 actions and remote headings
reuse verified reference/Unicode rendering. Enter/keypad Enter invokes Continue's
retained mouse-up callback, without pointer-down; Escape has no action. Cancel
prepares a fresh animated menu using retained CPU images, with no new retail reads.
Return creates fresh login state and releases the onboarding image bundle.

[Evidence](docs/evidence/public-server-membership.md) records generator text,
DialogScreen/Create/Return/Escape/next-page anchors and source lifetime checks.
Base 0.13.0/runtime v13 add the selected membership API and catalog IDs. Failed
preparation preserves the menu; failed actions retain accepted controls. Continue
reports pending registration until M8b4. The native 3000-credit wording has no
financial effect here. No world, profile/session, preference or audio work is added.

## Public-server pages

PublicServerPage implements the shared About us, Public server Main Menu and
Registration membership pages. Each instance represents one page. MainMenu owns
PublicServerInterface before agent entry; Desktop owns PublicServerRemoteInterface
after a supported gameplay connection. Constructors register nothing. All pages
use fixed native coordinates. The onboarding version omits the gameplay HUD and
adds Return to login; the desktop version retains the HUD and omits that control.
This does not implement a generated World/Computer screen model.
The RemoteInterface base supplies heading layout and its Interface base owns the
page's registrations and removes them and their pending animations on replacement
or quit. Navigation constructs the replacement with shared image handles before
the owner destroys the old instance. Existing dispatch retains the active button
and callback through that destruction.

MenuImages preloads menuscreenoption.tif, menuscreenoption_h.tif and
menuscreenoption_c.tif through loadInterfaceImage, retaining native 0.85 alpha. Both
menu options share those read-only handles. Load failure returns Common::Error
before replacing the first-time loading screen. Navigation requires no new
resource reads or audio owner; mouse-down uses the existing click service and
page changes leave the main music handle alone.

All three pages register Uplink at (80,60), size 350x25, and their subtitle at
(80,80), size 350x20. Button::kRemoteTitle clips to its rectangle and draws with
MenuText and font 7 at x/y+5+height/2; kRemoteSubtitle has the same baseline rule
with DefaultText and font 6. They are separate from login's unclipped TitleText
style. Both ignore hover/press and have null mouse callbacks. kMenuOption draws
unclipped MenuText/font 7 at x/y+20, without a border or state-dependent colour.
It retains the ordinary down/move handlers and click sound. These styles reuse
Fonts and ManagedSurface clipping; no new font, text-wrap or image decoder exists.

About us uses the exact generated server message. The (50,120), 400x245
textbutton starts empty and reveals over 2000 ms through animateCaption. Its
mouse callbacks are null. OK at (300,370), size 40x20, has tooltip OK and ordinary
button rendering. Mouse-up or Return opens the menu immediately, including while
the message is still revealing. Removing About cancels its caption animation.
No mail-to-self control is enabled for this generated message page.

The menu offers About Us and Register as an Agent. For row i=0/1, the 16x16 icon
starts at (-350,120+30i) and the 300x32 text starts at (-300,115+30i). They move
to (100,130+30i) and (140,125+30i) over (i+1)*500 ms. Both movements begin at
page creation, giving overlapping 500/1000-ms arrivals. Existing movement
interpolation, clipping and negative-origin drawing policy apply. Icon states
use the three bitmaps; text stays visually unchanged on hover/press. Both icon
and text route to the same destination and retain the exact native tooltip.
Return has no menu action. Security filtering is absent because both examined
public-server options have security 10 and are accessible to the new agent.
Other computer menus and dimmed options are outside this component.

Membership displays its exact package description, including the 3000-credit
loan, immediately in a textbutton at (100,110), size 380x270. Cancel at (160,380)
and Continue at (270,380), both 100x20, use ordinary button rendering and native
tooltips. Cancel returns to the menu, restarting its movement entries. Return
activates Continue's retained mouse-up callback without synthesizing a mouse-down
or sound. Escape has no action because this generated dialog sets no Escape
button. Continue/Return emits kRegisterAgent; Controller consumes it after dispatch
and replaces membership with RegistrationInterface. No validation, save or roster
entry is created by this transition. Page controls use engine-local names rather
than embedding native page numbers and the server IP in callback names;
destinations are explicit.

Native Linux anchors are WorldGenerator::GenerateUplinkPublicAccessServer
0x08161640, MessageScreenInterface::Create/ReturnKeyPressed/Click
0x080a5400/0x080a5890/0x080a59e0, MenuScreenInterface::Create/DrawMenuOption/
ClickMenuScreenOption 0x080a4830/0x080a5170/0x080a5060, and
DialogScreenInterface::Create/ReturnKeyPressed/NextPageClick/EscapeKeyPressed
0x08097a80/0x080985d0/0x08098940/0x08098380. Menu creation disassembly and
EclRegisterMovement's five-argument overload at 0x081788e0 confirm the movement
durations and delegation to existing ECL animation semantics. Remote title
callbacks are 0x080af550/0x080af4a0. Game::NewGame 0x0805b6f0 establishes the
world-generation work and additional ringout that this UI-only handoff defers.

## Standalone M8b4a registration input mechanism

[LoginInput](src/ui/login_input.h) now accepts explicit field styles and an Enter
target, reusing its existing Unicode editing, focus and composition owner. Text
supports the native registration Name palette/border; Password supports opaque
white stars/border on a full-width Background clear. The login constructor retains
its existing field roles. Hidden Unicode values and IME preview use one star per
whole grapheme, an explicit extension to native byte masking. The two-target login
caption API rejects three-field configurations before changing work.

[Evidence](docs/evidence/configured-input.md) records reverified password drawing,
clear/border, font fallback and disabled blend state. This supplies the three-field
mechanism only; the source registration form and selected submission policy below
remain M8b4b. No base/runtime/catalog, profile, world or storage change is added.

## Standalone M8b4b registration mapping

[Registration evidence](docs/evidence/registration.md) maps generated page 3,
Script33's 63/32/32-byte copies and ordered errors to selected base Lua/catalogs.
RegistrationScreen reuses the configured editor; Frontend owns the accepted draft.
Read-only profile preflight and one-accept ownership adapt source extensions.
Gateway selection, native financial/mail/mission mutations and profile writes
remain deferred. The pack guide records Unicode and portable-storage differences.

## Agent registration form

RegistrationInterface derives from RemoteInterface with no asset bundle or
extra editor.
MenuController consumes kRegisterAgent after Membership's callback returns and installs
the form before dispatching later queued input. The old page and its controls
are removed first. The form owns its ten named registrations through the base
screen; each field owns its caption in ButtonManager. Removal clears editable
registrations, selected/pressed pointers and any field animations while leaving
unrelated controls and the manager-owned tooltip intact. No World, profile file
or roster entry is created.

The form reuses kRemoteTitle/kRemoteSubtitle at the existing (80,60), 350x25 and
(80,80), 350x20 rectangles, with Uplink Registration and Create your agent profile.
Three ordinary themed-button labels occupy (80,140/170/200), size 170x20. They
retain their exact native captions/tooltips but have all mouse callbacks null.
The corresponding fields occupy (270,140/170/200), size 170x20. Name initially
contains Fill this in and uses kTextButton, including its blinking underscore,
full-width wrapping and clipping. Both passwords start empty and use the new
kPasswordField. The exact explanatory text is an immediate textbutton at
(80,270), size 360x100. Done is an ordinary button at (270,400), size 100x20,
with tooltip Click here when finished. All positions are native fixed coordinates;
there is no login logo or additional Cancel button.

Fields register as editable in name/password/confirmation order and do not take
initial focus. Existing ButtonManager input supplies Tab traversal, hover-based
editing, byte insertion, Backspace, Escape and the usual mouse click/tooltip path.
Input remains unbounded by the drawing width or the later 63/32-byte submission
copies. Escape clears only the highlighted field and does not cancel the form.
Return and keypad Enter activate Done's retained mouse-up callback and are
consumed, so they do not enter a newline or synthesize a click sound. Done's
submission callback validates bounded snapshots and stores the accepted result
in MainMenu. Other editor/selection rules are unchanged.

kPasswordField shares the existing mask path with login Code: one star per byte
before NUL, one line at x+10/y+10, clipped to the field, without scrolling,
wrapping or an underscore. It clears every column to Background, draws white,
and uses white for the highlighted/pressed border. Login Code retains its
PasswordBoxBackground and DefaultText policy. Native PasswordBoxDraw requests
font 2, but Init_Fonts loads only 5/6/7 and selects 5 as default; GciDrawText and
GciFallbackDrawText therefore resolve it to the existing small Dungeon font.
Native glColor4f sets white with alpha 0.85; opengl_initialise disables GL_BLEND
and the password callback does not enable it, so its RGB pixels remain opaque
white. No additional blending, glyph rasterizer or Common changes are needed.

Native Linux anchors are WorldGenerator::GenerateUplinkPublicAccessServer
0x08161640, DialogScreenInterface::Create/PasswordBoxDraw/ReturnKeyPressed
0x08097a80/0x08098a50/0x080985d0, clear_draw/border_draw 0x08052ae0/0x080529a0,
Init_Fonts/GciSetDefaultFont 0x080fdd70/0x08174180,
GciDrawText/GciFallbackDrawText 0x081742c0/0x08176630, and opengl_initialise
0x08051970. These establish the widget types/order, password mask/background/
border, font fallback and disabled blend state. Submission and its remaining
gameplay boundary are described below.

## Registration submission

Done's mouse-up callback and Return/keypad Enter invoke RegistrationInterface's
submit method. It copies the name and both passwords up to NUL, then takes at
most 63/32/32 bytes, matching Script33's 64/33/33-byte copies and explicit final
terminators. These are submission bounds; displayed captions and editing limits
are unchanged. Validation operates on those bounded values, so a forbidden name
byte after position 63 is ignored and differences after password byte 32 do not
cause a mismatch. High bytes remain bytes, without trimming, UTF-8 decoding,
normalization or case folding. Confirmation is temporary and is not retained.

The first error wins in this order:

1. An accepted registration already exists for this New User flow.
2. Name is exactly Fill this in.
3. Name contains any of : / \ ? . , " < > | *.
4. Name is exactly admin, readwrite or readonly, case-sensitive.
5. Password is empty.
6. Bounded password and confirmation differ.

Each failure calls the screen's existing MessageBox with title Error and the
exact native message, including line breaks, trailing newline/space where
present. It leaves captions, editable registrations, selection and any prior
accepted result unchanged. Existing message-box behavior blocks underlying mouse
input and retains the first visible box instead of replacing it. Keyboard Return
still reaches the form's callback while the box is visible. Other existing editor
routing is preserved. There is no explicit empty-name or duplicate-filename check
in Script33. After these native checks, Profiles::checkNewAgent performs the
engine's storage preflight. Empty or disallowed profile names, existing
active names and backend-listing errors keep the form editable and show the
returned Common::Error through the same message box. Successful preflight writes
nothing; profile creation happens at gateway selection.

MainMenu::acceptRegistration owns a copy of the validated name/password and emits
kSelectGateway. It asserts its single-acceptance precondition. The form checks
that state first on every subsequent submission, preventing a second acceptance
or handoff even after takeRequest or form removal/recreation. The result remains
owned by MainMenu through screen replacement; getRegistration returns a const
borrowed pointer. Explicit kNewUser discards it and any selected gateway and
begins a fresh flow. The main playlist continues. MenuController consumes kSelectGateway
after loading the map successfully and replaces the form before later queued
input. No success dialog, save, roster refresh or gameplay account is produced.

Native Script33 checks that the player handle is NEWAGENT before validation,
then changes the handle and creates bank/record data, rating, welcome mail and a
test mission before running screen 4. This engine has no generated player yet;
accepted-result presence supplies the already-registered guard. It also guards
an accepted literal NEWAGENT name, where the native handle comparison would
allow repeat registration. That one-acceptance rule follows the agreed milestone
contract. The native pre-validation GenerateAccessCode call is deferred with its
mail consumer; no second credential representation is stored for it.

Native Linux anchors are ScriptLibrary::Script33 0x08060ea0,
DialogScreenInterface::ScriptButtonClick/ReturnKeyPressed
0x08098820/0x080985d0, create_msgbox 0x08052570,
Computer::GenerateAccessCode 0x08109bd0 and Agent::SetHandle 0x081007f0.
Script33 disassembly confirms the three copy sizes and terminator offsets;
its caller runs script 33 before any configured next-page action, and this
form's next-page value is -1. The gateway transition is Script33's success path.
Diagnostics reuse message-box lifecycle and menu action IDs, with no name,
password, validation-caption or per-key trace.

## Gateway location selection

NearestGatewayInterface implements generated public-server page 4. It does not
create a world or mutate a VLocation. Engine reads graphics_defaultworldmap;
false selects worldmaplarge_defcon.tif, true selects worldmaplarge.tif. The map
bundle loads and scales before the request is consumed or form removed. The
screen retains the image through shared ownership and borrows MainMenu. Its
base destructor removes its controls and their animation; MainMenu retains
registration and any selected location independently.

The Linux NearestGatewayScreenInterface::Create contract registers these controls
in order. Coordinates here use the engine's 1024x768 logical viewport.

| Control | Bounds or drawing | Input |
| --- | --- | --- |
| nearestgateway_maintitle | (40,10), 350x25; Local gateway selection, existing kRemoteTitle style | Null mouse callbacks |
| nearestgateway_black | (470,280), 140x140; existing empty kTextButton clears Background before map drawing | Null mouse callbacks |
| nearestgateway_largemap | (23,50), 978x519; kGatewayMap draws the pre-scaled image, then RGB(81,138,215) frame | Null mouse callbacks |
| nearestgateway_location 0 through 7 | 7x7 white square; white default small-font caption at left-10, top+20, without clipping to marker bounds | Default move/down, bound mouse-up selection |
| nearestgateway_helptext | (50,589), 400x70; existing kTextButton starts with one space and reveals native help over 2000 ms | Null mouse callbacks |

Hover uses the existing tooltip and caption `Select <city> as your local Gateway`.
The square and label stay white in every hover/press state. Default
mouse-down uses the existing click sound. ButtonManager retains its native
release-position routing and inclusive right/bottom hit edges. Return has no
map action. The title, map and help are not custom widget/input owners.

Native map width is screenWidth-46; height truncates width/595*316. Each point
projects from a 594x315 coordinate range into the map rectangle. Disassembly
retains division/product in x87 precision before truncating the result; the
implementation uses long double. The verified coordinates at the fixed 1024
viewport are below. Platforms without extended long double precision may differ
at exact-ratio boundaries at other sizes; alternate viewport support is not
claimed.

| Index / city | Original physical coordinate | DEFCON physical coordinate | Original 1024 screen point | DEFCON 1024 screen point |
| --- | --- | --- | --- | --- |
| 0 London | (282,69) | (295,75) | (487,163) | (508,173) |
| 1 Tokyo | (514,104) | (527,103) | (869,221) | (890,219) |
| 2 Los Angeles | (91,125) | (99,106) | (172,255) | (186,224) |
| 3 New York | (171,98) | (175,94) | (304,211) | (311,204) |
| 4 Chicago | (138,88) | (151,91) | (250,194) | (271,199) |
| 5 Moscow | (331,70) | (356,65) | (567,165) | (609,157) |
| 6 Hong Kong | (485,133) | (483,126) | (821,269) | (818,257) |
| 7 Sydney | (547,244) | (545,226) | (923,452) | (920,422) |

The map saves an OnboardingProfile containing the accepted registration and
chosen index/map variant before MainMenu::selectGateway stores that live choice
and emits kGatewaySelected once. Storage errors show an Error box and leave the
registration available without committing a choice or request. The screen
ignores later choices after success, even after request consumption. New User
clears live registration/location without deleting the saved record. The record
is onboarding state, not a completed native agent or playable save. The engine
loads the explanation's image bundle before consuming the request and removing
the map. A resource failure returns Common::Error before replacement.

Native ClickLocation uses the chosen table to call VLocation::SetPLocation and
runs page 9. App initializes its code-card flag to false; the examined GOG path
does not set it true, and CodeCardScreenInterface::Create forwards directly to
its next page when false. The generated page 9 forwards to gateway explanation
page 5. The engine therefore emits an explanation handoff without showing a
code-card challenge. GatewayConnectionInterface consumes that handoff.

Both resource sets supply the same 512x512 default DEFCON image, an LZW RGBA8
TIFF with horizontal prediction, associated alpha and eight 64-row strips. Its
alpha values are all 255. Linux resolves it from patch3.dat, macOS from
graphics.dat. Image::LoadTIF in the reference binary uses libtiff's RGBA reader;
imagebutton_drawtextured uploads RGB and uses the initialized GL_LINEAR filter.
The engine reuses ManagedSurface bilinear scaling once on load and opaque image
drawing. This preserves the source RGB and avoids a second rasterizer, but has
not been compared pixel for pixel with the native textured quad's sampling and
0.375 projection translation. Border/marker rendering uses the existing shared
rectangle/font drawing. Diagnostics reuse image loads, button IDs and menu action
IDs, with no new per-frame or entered-text logs.

## Standalone M8b5a gateway map mapping

[Gateway evidence](docs/evidence/gateway-map.md) maps the recovered map, eight
city tables/markers, tooltip/help text and clicks to selected base Lua/catalogs.
NearestGateway owns accepted presentation; Frontend retains registration while
preparing the model and texture. Linear SDL texture sampling follows the native
GL_LINEAR path; fixed integer rational projection matches all 16 native points.
M8b5b below adds checked publication and a committed choice. Connection handoff
starts in M8b6.

## Standalone M8b5b checked gateway choice

[Publication evidence](docs/evidence/gateway-publication.md) rechecks native
ClickLocation at 0x080a61c0: physical-location mutation precedes RunScreen, with
no immediate save here. The source engine adds createOnboarding before committing
MainMenu's one-time gateway choice. Standalone preserves that write gate through
selected map intents and an owned frontend checkpoint.

New standalone HEONBD01 records store UTF-8 registration, canonical slot/map and
resolved gameplay identity/schema metadata. UPLKONBD remains a legacy read format
without an inferred identity. Failed writes keep map/draft retryable; successful
publication locks further city activations. Return retains the file. No native
VLocation/world, page 5 handoff or connection is implemented by this checkpoint.
The subsequent source-derived destination starts in M8b6.

## Standalone M8b6 gateway explanation mapping

[Explanation evidence](docs/evidence/gateway-explanation.md) maps generated page 5
and Done/Return to selected Lua/catalogs. The 601-byte body matches native string
concatenation around descriptive rent 300. GatewayExplanation uses shared native
text/heading/ordinary-button rendering and restores start_target at 490,320.
Default Enter invokes the retained Done callback; Escape has no page route.

Frontend prepares the page and uploads its requested server art before replacing
the published-choice map. Failure retains map/checkpoint; Yes retries without a
second write and No returns to login. Later connection assets are deferred to
their consumer, unlike the source's eager full-bundle load. There is no new world,
financial operation, status sequence or completion write. Native ScriptButtonClick
runs Script34 before page 6; M8b7a below implements the disconnect/movement sequence.
Runtime v16/base 0.16.0 version the new host surface; legacy and v15 checkpoint restoration remain explicit
unsupported migration boundaries.

## Standalone M8b7a gateway disconnect and movement

[Connection evidence](docs/evidence/gateway-connection.md) maps Script34 at
`0x0805f940` and Script35 at `0x08060610` to selected
`org.hackerelite.base:onboarding.gateway-connection`, start/advance and the shared
[LoadingSequence](src/ui/loading_sequence.h). Default Lua owns scene geometry,
strict delays, previous-sample position branches and the establishing caption ID.
C++ reuses LoadingScene interpolation/rendering and supplies scoped bounds,
removal, ordering and cached-image operations. Initial loading uses the same owner
with its independent behavior/host set.

The status begins blank because native Script34 requests its disconnect caption
before page 6 creates the control. Disconnect removes the diagonal after 800 ms,
then waits 600 ms. Departure and arrival move over 500 ms with 1000-ms phase timers.
Timer dispatch precedes movement sampling. A repeated departure uses the current
lock x+width+200, unlike the source engine's fixed 682; disassembly verifies the
dynamic offset. x=640 schedules nothing. Gateway replacement goes behind links.

Done prepares all default images/textures before releasing explanation. Failure
retains that page/checkpoint for Done retry; Return prepares fresh login. The
terminal dialler intent reports its pending implementation and leaves the selected
record/completion bytes untouched. Runtime v17/base 0.17.0 change selected gameplay
identity without changing HEONBD01 or supplying a converter. Dialling, completion,
startup, world and audio remain subsequent work. No native runtime/raster parity
is claimed by these synthetic and retail-resource checks.

## Standalone M8b7b gateway dialling and acknowledgement

[Dialling evidence](docs/evidence/gateway-dialling.md) maps Script35's nextscene 2
to the existing PhoneDialler presentation and selected gateway Lua. DialNumber at
`0x0807d460` starts its last-update at zero; UpdateSpecial at `0x0807cfa0` requires
truncated elapsed >109 ms. UpdateDisplay at `0x0807cc60` scans one digit 1..9 and
retains skipped punctuation/zeroes in the prefix. The default address 127.0.0.1
therefore displays 1, 12, 127 and 127.0.0.1. A late update advances once.

At the next eligible pass, nextscene 2 invokes Script93 at `0x0805cac0` before
dialler teardown. It restores the diagonal from current key/lock geometry, reveals
Awaiting connection acknowledgment from GATEWAY... over 700 ms and schedules
Script36 after 3500 ms. Neither Script93 nor Script36 requests ringout/pickup audio.
Script36 at `0x08060500` removes the scene, resets the connection, enters the gateway
remote page and schedules startup. It does not establish a native completion-save
format; that source-owned persistence boundary remains the next standalone slice.

The same selected onboarding.gateway-connection rule now owns these phases and a
terminal completion intent. Shared LoadingSequence/PhoneDialler mechanisms expose
uptime, staged show/set/hide, cache_dialler and request_completion behind the new
gateway-connection-dialler-v1 feature. The temporary request_dialler host is removed.
Default startup caches/uploads future keypad art before releasing explanation;
failure retains Done/checkpoint for retry. Successful nil publishes link/caption/
timer before widget removal. Base 0.18.0/runtime v18 change selected identity without
changing HEONBD01 or supplying a converter. The terminal intent reports pending
completion and preserves selected bytes/stage. Checked completion, session/startup
and M10 audio remain pending; no native runtime/raster or other-host parity is claimed.

## Standalone M8b7c checked completion and retry

[Completion evidence](docs/evidence/gateway-completion.md) distinguishes native
Script93/36 from source-owned onboarding storage. Fresh Script93 at `0x0805cac0`
schedules Script36 after 3500 ms. Script36 at `0x08060500` removes the scene,
resets the player's connection, enters its remote page 5 and schedules startup.
It does not establish the source engine's onboarding file or completion writer.

Standalone follows Profiles::completeOnboarding and GatewayConnectionInterface's
save-before-commit/retry order, using its existing HEONBD01 format. The selected
Lua completion intent reaches a fresh read and registration/gateway/gameplay/schema
comparison. A matching connected record is idempotent; a selected record produces
stage-2 .tmp through the existing closed-file/hard-link publisher. .usr and existing
companions remain untouched. Legacy, malformed or mismatching records do not authorize
conversion or publication. Diagnostic releases remain outside compatibility.

Failure keeps selected live state and accepted art, stops remaining script/timer
work and leaves a screen-owned Retry at 270,380,100x20. Close preserves Retry;
Return/keypad Enter invokes its callback for post-event storage consumption.
There is no automatic replay/write retry. Success commits live stage after storage,
then removes scene/status/dialler/retry controls. Until the real session destination
exists, saved feedback and engine Return remain available. Cancellation suppresses
queued retries. Native policy stays in selected Lua; C++ owns storage/integrity/UI
recovery. No Lua/API/runtime/schema change is introduced. Base 0.18.1 identifies
updated UI catalogs; runtime v18 gameplay identity remains compatible.

The source controller opens GameSession before choosing boot/desktop; open restores
or creates and persists validated state before publishing it. The remaining startup
handoff therefore depends on M9 session/persistence work. No placeholder world or
boot success is reported. Source autosave/preferences, native world reset/startup,
M7c3 restoration and M10 audio remain deferred.

## Gateway connection

GatewayConnectionInterface owns the generated public-server explanation page 5
and connection/status page 6 as successive phases. Engine loads its image bundle
before consuming kGatewaySelected. The bundle reuses FirstTimeLoadingImages for
the platform-specific local computer, key, public server, lock and eighteen
dialler images, adding graphics/start/gateway.tif. No renderer, editor, mixer,
decoder or animation implementation is added. Profiles and MainMenu are borrowed
and outlive the screen. Its PhoneDialler is destroyed before the base screen
removes its own controls and animations.

The explanation uses fixed native coordinates, independent of window scale.
Main title Uplink Registration is at (80,60), 350x25 with kRemoteTitle; subtitle
Your Gateway computer is at (80,80), 350x20 with kRemoteSubtitle. The complete
static allocation/rental text is a kTextButton at (100,130), 380x270. Done is an
ordinary themed button at (270,380), 100x20 with Click here when finished.
Return/keypad Enter activates that same callback; Escape has no page route.
Public-server artwork at (490,320), 100x100 sits behind these controls.

Native Script32 removes local/link/lock art but leaves start_target. MainMenu's
Remove calls FirstTimeLoadingInterface::Remove, which removes only its status
caption. That server survives the native public-server pages. The engine's
earlier connection screen instead removes all its owned controls on replacement;
this screen reloads and registers the server at its verified final position.
The earlier engine About/Menu/Membership/Form pages still omit this persistent
server art. This group restores it for the explanation/connection, without
claiming full earlier-page or native-executable rendering parity.

Done reconstructs the local computer/key/keylink and lock/locklink/central link,
then removes explanation/Done and clears the title/subtitle. Its status button
is (width-370,height-30), 370x20, with kTextButton and null mouse callbacks.
ScriptButtonClick invokes Script34 before RunScreen(6), while the status control
belongs to page 6. EclRegisterCaptionChange returns -1 when its button is absent.
The recovered caller/existence order therefore implies a blank first status,
despite Script34's disconnect-text request. The engine preserves this result.
This is control-flow evidence, not a native runtime capture.

| Phase | Deadline and behavior |
| --- | --- |
| Disconnecting | Local computer (230,200), 64x78; key (330,220), 32x32; keylink (287,235), 42x4; lock (450,340), 32x32; locklink (482,355), 31x4; central link (354,244), 104x104. After strictly more than 800 ms remove the central link. |
| Disconnected | Wait strictly more than 600 ms, then begin departure. |
| Departing | Move server/lock/locklink right by 200 over 500 ms to x=690/650/682. Reveal Establishing connection to your GATEWAY computer... over 600 ms; play newmailreverse.wav once per departure dispatch. After strictly more than 1000 ms, Script35 rechecks server x: below 640 repeats departure, above 640 replaces the server, exactly 640 schedules no followup. |
| Arriving | Remove start_target; add start_target2 at (706,320), 64x80 and send it behind all controls. Move it, lock and locklink left by 200 over 500 ms to x=506/450/482. Play newmail.wav once. Wait strictly more than 1000 ms before dialling. |
| Dialling | Existing PhoneDialler at (400,170), number 127.0.0.1. Its existing filtering produces visible prefixes 1, 12, 127, 127.0.0.1 with digit sounds 1/2/7/1. The first digit is immediate here; subsequent updates use 110-ms boundaries. On completion add the central link and remove the dialler. |
| Acknowledging | Reveal Awaiting connection acknowledgment from GATEWAY... over 700 ms. Wait strictly more than 3500 ms before saving completion. Script93 and Script36 add no ringout/pickup request. |
| Save failed | Keep connection art/status and stage 1; show the existing Error box and a screen-owned Retry button at the Done position. Dismissing the box still leaves Retry available. Retry or Return attempts persistence again without replaying movement, dialling or effects. No automatic per-frame write retries. |
| Complete | After completion persistence succeeds, remove all connection/status/retry controls and emit kGatewayConnected once. Subsequent updates do no work; the controller opens the session and chooses its boot/desktop entry before the next draw. |

connect(now) makes the explanation-to-connection transition explicit; the Done
callback supplies OSystem time. Updates use unsigned elapsed milliseconds and
start each subsequent phase at dispatch time, as the earlier connection screen
does. One update dispatches one scheduled step; it does not fast-forward through
all missed scenes. Script35's position branch can repeat departure after a long
stall. The exact-x=640 branch stops timer work even if movement later finishes,
matching its absent reschedule. Engine updates the screen before button animations, retaining
the native timer/idle order. Quit and return-to-launcher follow the existing
engine path. Removing the screen cancels active movement, caption and dialler
work without writing completion or emitting a stale request.

Completion is an engine-owned persistence boundary after the recovered Script93
wait. It does not claim Script36 writes a native save. The native next actions
reset the player's Connection, enter the gateway's screen 5 and schedule
Script40 after 100 ms. GameSession supplies the initial disconnected origin;
GatewayBootInterface implements the following download/check presentation. Full
native world/connection mutation and desktop construction remain later work.
MenuController supplies login resume and the explicit return/completion controls.

Linux anchors are WorldGenerator::GenerateUplinkPublicAccessServer 0x08161640,
ScriptLibrary::Script32/34/35/93/36 at
0x0805fce0/0x0805f940/0x08060610/0x0805cac0/0x08060500,
DialogScreenInterface::ScriptButtonClick 0x08098820,
EclRegisterCaptionChange(char *, char *, int, void (*)()) 0x08178710,
MainMenu::Remove 0x080ec2b0 and FirstTimeLoadingInterface::Remove 0x080e90c0.
Caller and Script34 disassembly confirm script-before-page order; the caption
wrapper's code confirms the missing-button guard. All belong to the verified
Linux x86 program, not the demo currently selected in the Ghidra GUI.

## Startup policy and onboarding resume

MenuController owns startup policy and request consumption, separate from the
engine's event/audio/render loop and the screens' controls/timers. It receives
the current target explicitly. Its game_firsttime key is read and written in
that target's ConfigManager domain, so global or other-target values do not
choose this target's startup screen. If absent, listAgents seeds true for an
empty active roster and false otherwise. Profiles optionally returns the listing
error immediately after SaveFileManager discovery; a bootstrap error returns
Common::Error without choosing a screen or persisting a flag. Existing roster
callers retain filename-only discovery and their prior listing-error behavior.
Once present, the flag controls startup regardless of later roster changes.
Retiring the final agent therefore does not repeat first-time onboarding.

New User and automatic first-time entry persist true after their images load
and their screen is installed. Explicit Return to login, successful profile
resume and the completion boundary persist false after installation. Changes
use ConfMan.flushToDisk; its void API provides no verified-write result. There
is no claim of atomic disk persistence or recovery after a failed config write.
Quitting during New User preserves true; returning through the visible control
then exposes saved agents. Startup assumes the detected current GOG version.
Native options-file import, version migration and the older patch/Script45 path
are not implemented.

Native Linux Options::CreateDefaultOptions seeds game_firsttime from the roster
only if the option is absent. Run_MainMenu then chooses first-time loading for
version 155 with that flag set; NewGameClick sets it. Script42 clears it after
OS boot checks and HUD construction. This milestone clears it earlier, at its
completion boundary, explicit return or successful resume. These are deliberate
engine policy differences. Boot now persists a separate per-agent flag at the
Script42 boundary; desktop entry creates the top-bar HUD, while full world state
remains later work.

Proceed reads the request's owned Name, using Profiles::loadOnboarding. Code is
ignored: native LoginInterface::ProceedClick passes only Name to the loading
screen and Script91/App::LoadGame. Stage 1 restores registration and saved
gateway index/map, and resumes at the explanation; no partially elapsed
animation is stored. Stage 2 opens/promotes GameSession, then installs
GatewayBootInterface when bootComplete is false, or closes MainMenu and enters
Desktop page 3 when it is true. A completed boot never repeats on an ordinary reload.
Promotion writes only the first session slot; the onboarding records remain
unchanged. Existing slots reload without writes or image access. Images load and
the next screen is constructed before restoring owned state, consuming the
request or replacing the current screen. Constructors register no controls.
Asset errors return Common::Error through the engine. Missing, opaque, corrupt
or mismatched profiles consume the load request once and use the current
screen's Error box, preserving fields for correction without per-frame retries.
Return and exit write no profile records. Returning to login or starting New
User resets active GameSession only after assets load and the next screen is
installed. Completion persistence remains the gateway screen's responsibility;
MenuController then opens/promotes the session. Failure shows an engine-only
Retry action at the completion boundary, retaining accepted registration and
gateway values. Retry/Return queues kGatewayConnected; it never retries per
frame. Retirement also preserves both raw session slots when present.

Each onboarding screen adds onboarding_return at (width - 160,10), size 150x20,
with caption Return to login and tooltip Return to the agent list. The helper
uses standard themed buttons, default down/hover behavior and click audio. It
queues kReturnToLogin, clearing live registration/gateway but preserving saved
records; login preloads its images and rereads the roster on installation.
Base teardown removes the control alongside captions, movement and dialler work.
Native membership Cancel still returns to the public-server menu; Escape keeps
its existing per-screen behavior. These top-right controls are engine navigation,
not recovered native UI.

SessionErrorInterface replaces the obsolete completion placeholder. It is used
only when gateway promotion fails, retains the accepted onboarding snapshot,
and offers Retry, Exit and Return to login with the existing error box. Normal
boot/login proceeds into the independent Desktop owner. MainMenu::close destroys
its screen, accepted registration/gateway snapshots and pending request. Desktop
views do not borrow MainMenu's profile data; persistent data belongs to GameSession.

## Desktop ownership and gateway entry

[Desktop](../scummvm-uplink/engines/uplink/desktop.cpp) is an engine-local compositor derived from
Interface and owned by run(), separately from MainMenu. MenuController borrows it
and hands off after successful session open/boot. Desktop borrows GameSession
and retains DesktopImages for shared links, dialler, menu and gateway assets.
Its remote slot owns a RemoteInterface subclass, and its local slot owns a LocalInterface subclass. Setters
take ownership, destroy the old view before create(), and leave the sibling
untouched. All views reuse Interface's scoped button removal and lazy MessageBox.
LocalInterface supplies panel layout, title-close routing, state storage and
HUD-selection hooks. Hardware, memory, status, finance, mail reader and composer
use domain subclasses. Selection comes from
the owned pane, without a separate cached ID.

Desktop::clear stores an active local draft, closes its message and releases local, remote and HUD views without
clearing unrelated manager controls. The native upper-left HUD logoff replaces
the temporary desktop_return control. MenuController preloads a replacement
login or New User screen before clearing Desktop and resetting GameSession.
Failed preload retains the desktop/session. Failed profile/session loads and
logoff consume their request once and show the error through Desktop if active,
otherwise MainMenu. These views retain GameSession, not raw SessionState pointers.

Front-end timers remain before ButtonManager animations/music. Desktop updates
the session clock and HUD after those services; when paused it skips local/remote
updates and remote Return/Escape dispatch. Remote/local/HUD event observation
runs before this pause gate for scrollbar grabs and launcher blank-release handling. Native Interface::Update updates local
(HUD then pane), remote and tasks; task and full World simulation are absent.
Native keyboard has an IRC-only local Return exception; IRC is outside this
milestone. Gateway pages leave Escape unassigned; the bank account overview
uses it to return to its account-management menu. A highlighted editable control
gets Escape first and clears its caption, as in the native global keyboard path.
ButtonManager owns mouse
state, release-position routing,
inclusive hit edges, click sounds and retained callback lifetime. A gateway
callback does not access its removed view after routing.

### Desktop toolbar and local panes

[HUDInterface](../scummvm-uplink/engines/uplink/interfaces/hud.cpp) owns the software button and
five local-pane toolbar buttons. HUDImages preloads their eighteen TIFFs through
the existing resource/image loader before graphics initialization. Construction
registers the map first, toolbar second and header last, matching the native HUD.
Software is at (3,height-70), 53x53. Hardware, Memory, Status, Finances and New Mail
are 24x24 at y=height-42, initially stacked at x60. Existing ButtonManager movement
animations send them to x60/87/114/141/168 over 200/300/400/500/600 ms. These UI
animations continue while game speed is zero and finish immediately when the
existing animation setting is disabled.

HUD's Button::Renderer draws only the images, with no caption. An unselected
icon uses its normal/highlight/clicked images. Native HighlightToolbarButton
replaces normal and highlighted with clicked, and clicked with the old normal.
A selected icon therefore shows clicked while idle/hovered and normal while
physically pressed. The renderer derives selection from Desktop::getLocalScreen
and reuses Button::drawImages, including clipping and pixel conversion; it does
not force Button::selected or retain another selection cache. Existing mouse
callbacks supply press/hover state, release-position routing and click audio.

[LocalInterface](../scummvm-uplink/engines/uplink/interfaces/local.cpp) is an abstract view base
with native screen IDs 0/3/6/7/8/9/11 for none/hardware/memory/status/mail/finance/send
mail. It borrows Desktop and reuses Interface's scoped control ownership. Its
common panel uses rawWidth=screenWidth*the stored double 0.29, width=trunc(rawWidth),
x=screenWidth-width-3 and y=trunc(rawWidth/188*100+30). The y calculation retains
the untruncated product. Default height truncates 300 times the stored float
screenHeight/480 scale. Native x87 disassembly sets truncation for FISTP despite
the decompiler's ROUND notation. The passive localint_background uses the
existing panel gradient/border. Title bounds are (x+3,y+3), width-7 by 15.
At 1024x768, background is (725,187), 296x480 and title (728,190), 289x15.

Desktop::runLocal replaces only the local owner. Clicking its selected toolbar
icon or title routes to none; none plays close.wav once, including when no pane
was open. World-map expansion uses the same close route before expansion.
Hardware/memory/status/finance/send-mail requests do not collapse the expanded
map; only native local IDs 16/17 do so, outside this milestone. Remote replacement
preserves the local pane and selected icon. Pending diallers remain Desktop-owned
and survive local replacement. Desktop::clear removes all owners and selection;
no pane selection is serialized. Local Return remains unassigned.

HardwareInterface and MemoryInterface supply the GATEWAY and MEMORY BANKS panes.
StatusInterface and FinanceInterface supply STATUS and FINANCIAL.
EmailInterface and SendMailInterface supply EMAIL and SEND MAIL, including
their text controls and shared scrolling body. Both panel heights are
height-(y+88)+41. HUD owns the independent
SoftwareInterface launcher; toggling it preserves the local pane.

UI level 2 logs explicit local-screen requests with a numeric ID. No motion,
redraw, selection-render or animation-step diagnostics were added.

| Native anchor, retail Linux /Linux/uplink.bin.x86 | Address | Examined contract |
| --- | --- | --- |
| HUDInterface::Create / ToolbarButtonDraw | 0x0806b010 / 0x0806c660 | Button order, geometry, assets, durations and image-only draw |
| HUDInterface::HighlightToolbarButton / UnHighlightToolbarButton | 0x0806b8e0 / 0x0806b840 | Selected normal/highlight/click image swap and restoration |
| HUDInterface::HardwareClick / MemoryClick / StatusClick / FinanceClick / SendMailClick | 0x0806c490 / 0x0806c3f0 / 0x0806c350 / 0x0806c2b0 / 0x0806c210 | Same-button close and local IDs 3/6/7/9/11 |
| HUDInterface::SoftwareClick / SWInterface::ToggleSoftwareMenu | 0x0806c780 / 0x08080760 | Independent software-menu ownership |
| LocalInterface::RunScreen | 0x08079ad0 | Pane replacement, selection, close effect and large-map exceptions |
| LocalInterfaceScreen::CreateHeight / BackgroundDraw | 0x0807a350 / 0x0807a570 | Panel geometry, truncation, passive callbacks and themed background |
| HWInterface::CreateHWInterface / MemoryInterface::Create / StatusInterface::Create / FinanceInterface::Create / SendMailInterface::Create | 0x0806cea0 / 0x0807ac30 / 0x0807ed80 / 0x08068430 / 0x0807da30 | Titles and panel heights; later contents excluded |
| HWInterface::TitleClick / MemoryInterface::TitleClick / StatusInterface::TitleClick / FinanceInterface::TitleClick / SendMailInterface::TitleClick | 0x0806d820 / 0x0807b8b0 / 0x0807f5a0 / 0x08069050 / 0x0807e050 | Unconditional local-none route |

Standalone **M11a2a** prepares only the animated toolbar and owned navigation
intents in `HudToolbar`/`HudToolbarView`. Selected desktop.toolbar Lua owns duration
and same-button close policy; native labels/tooltips live in base catalogs. The
owner acknowledges selection after successful destination preparation. Software
remains independent. No local pane, launcher contents, desktop publication or save
consumer is implemented here. Native image and movement mechanisms were freshly
checked, including displacement truncation and selected image swap. See
[toolbar evidence](docs/evidence/hud-toolbar.md) and the
[pack contract](docs/CONTENT_PACKS.md#implemented-m11a2a-hud-toolbar). Other claims in
this section continue to describe the source ScummVM engine.

### Gateway hardware, layout and memory

Standalone M12a1a now adapts the bounded catalog through
[GatewayDefinitions](src/resources/gateway_definitions.h), independent of SDL,
Lua and Desktop. Fresh exact-path Ghidra reads confirm World::World's ordered
base load, GatewayDef::LoadGatewayDefinition's fields/coordinates and
Gateway::GetBandwidth's definition cap. [Evidence](docs/evidence/gateway-definitions.md)
records the bounds, format differences and unsupported signed/dynamic metadata.
Standalone M12a1b now maps the hardware summary to
[HardwarePane](src/ui/hardware_pane.h), base desktop.hardware Lua and fourteen
catalog messages. [Pane evidence](docs/evidence/hardware-pane.md) records the fresh
native reads, snapshot adapter, selected navigation and deferred layout action.
The source class descriptions below retain their ScummVM names. Standalone
hardware borrows Desktop's catalog; layout/memory remain source references.

[GatewayDefinitions](../scummvm-uplink/engines/uplink/gateway_defs.cpp) reads data/gatewaydefs.txt
through Resources' owned streams. World::World loads this catalogue before the
initial gateway lookup. The parser preserves padded names and file order,
which selects gateway/gatewayN.tif. It reads bandwidth, dimensions and CPU/memory/
security/modem/power coordinates with Common::StringTokenizer, Common strings,
arrays and streams. Failed parsing preserves the previous catalogue. Counts and
numeric fields are bounded before allocation and coordinate conversion. The
current parser accepts the retail unsigned metadata and coordinate format; native
negative-cost clamping and dynamic data/gateways/*.txt additions are outside this
initial-gateway implementation. Cost, description and upgrade-capacity metadata
are consumed but not presented by these views.

GatewayImages belongs to DesktopImages and preloads all ten retail diagrams and
five CPU/memory/security/modem/power images before graphics initialization. Close
images and scrollbar arrows reuse the already loaded HUD/link handles. The
parsed catalogue is separate from image lookup. Hardware and layout views borrow
the catalogue from Desktop, whose lifetime exceeds theirs. Missing selected
metadata/layout reports an error through Desktop while preserving the current pane.

[HardwareInterface](../scummvm-uplink/engines/uplink/interfaces/hardware.cpp) derives from
LocalInterface. It reads the saved CPU sum, modem capped by definition bandwidth,
and memory capacity. At 1024x768, the common panel is (725,187), 296x480. Hardware
mini-title is (768,227), 80x20; its TitleText baseline is offset (10,10), using
large font 7. The three hardware lines are at (728,257/272/287), 286x15 and use
the existing default caption reveal. DEVICES at (728,317), 286x240 reveals over
1000 ms. The HUD Upgrades title at (748,477), 80x20 is registered after that text
area so it remains visible over the overlapping background. Upgrade text is
(728,497), 286x60. View Gateway is (728,649), 289x15. Stored security/upgrade labels
are shown verbatim; the initial lists are empty and show None. Native HUD upgrade
bitfield conversion and hardware purchases are not modeled by this slice.

[GatewayLayoutInterface](../scummvm-uplink/engines/uplink/interfaces/gateway_layout.cpp) derives
from Interface and belongs to Desktop's independent overlay slot, corresponding
to native HUD-owned GatewayInterface. View Gateway first closes the local pane
and its selection with close.wav, then removes the map and creates the overview.
Its background is (20,50), width=scaledX(600), height=scaledY(350), using the stored
float screen-width/640 and screen-height/480 scales with truncating extended
products. At 1024x768 this is 960x560. The unscaled diagram is centered with
separate integer halves, giving ALPHA (400,230), 200x200. GATEWAY uses large font
at (25,75). The close image is (965,52), 13x13.

Slots use the definition coordinates relative to the diagram: CPU/security
32x32, memory 10x25, modem 50x20 and power 40x30. Installed CPU/security counts
select occupied slots; memory occupies memoryCapacity/8 slots. ALPHA starts with
one CPU and three of four memory slots. Occupied items draw their existing TIFF
and a white border while hovered or pressed. Empty slots draw nothing but retain
native hover/down callbacks and tooltips. Releases perform no purchase/action.
Closing removes only overlay controls, plays close.wav and creates the compact
map, leaving any remote/local view intact. Remote replacement preserves the
overview and hidden map. Desktop teardown removes it without restoring controls.
WorldMapInterface::setVisible shares mode cleanup and skips hidden-map refresh,
input polling and drawing; remote setExpanded(false) leaves a hidden map hidden.

[MemoryInterface](../scummvm-uplink/engines/uplink/interfaces/memory.cpp) derives from LocalInterface
and reads SessionGateway::findSoftwareAt for each memory slot. At 1024x768 its
48 ten-pixel rows start at (733,237), width 264. The panel is 533 high; capacity
text is (728,210), 289x15. The shared scrollbar covers (1002,237), 15x480, including
arrows. All rows are registered, but rows outside memory capacity draw nothing
apart from the recovered native memoryCapacity*5 caption. Indices use white text
at row baseline +9. Bars start at x+30, with empty colour (0.3,0.3,0.5), software
colour (0.8,0.2,0.2), and right colour (0.3,0.3,0.8), changing to (0.6,0.6,0.8)
for the directly hovered row. Alpha 0.85 is represented by byte 217. Cached RGBA
bars/white strokes and ManagedSurface::simpleBlitFrom supply blending and pixel
conversion. Fonts draws first-block titles/version at baseline +8 into a reused
alpha surface; no font or blending implementation is duplicated.

Hovering a program outlines all its visible blocks, with top/bottom strokes only
at its actual first/last slot. A scrolled-in continuation does not repeat its
title. MemoryViewState retains row offset and hovered software across local-pane
replacement. Desktop owns and clears it at teardown; native presentation globals
survive view lifetimes more broadly. Neither is serialized into engine saves.
ScrollBar's existing clamping/index callback is now public so the view can restore
its offset. Desktop forwards local mouse observation before the pause gate, as it
already does for remote scrollbars; Return remains remote-only. Row release has
no task effect here: native TaskManager::SetProgramTarget calls a task only when
one is waiting for a target. Tasks and file transfers remain later work.

UI level 2 adds layout-open with definition index and layout-close boundaries.
There are no new frame, mouse-motion, redraw or per-row logs.

| Native anchor, retail Linux /Linux/uplink.bin.x86 | Address | Examined contract |
| --- | --- | --- |
| World::World / GatewayDef::LoadGatewayDefinition | 0x08171c30 / 0x081174f0 | Reachable base-catalogue load, padded names, numeric fields and slot coordinates |
| WorldGenerator::LoadDynamicsGatewayDefs | 0x08155180 | Separate dynamic definitions, outside current scope |
| Gateway::GetCPUSpeed / GetBandwidth / GiveStartingHardware | 0x08113ee0 / 0x08113700 / 0x08114c00 | Installed CPU sum, definition/modem cap and initial CPU label/memory |
| HWInterface::CreateHWInterface / MiniTitleDraw / ShowGatewayClick | 0x0806cea0 / 0x0806d7a0 / 0x0806d7f0 | Text, geometry, animation, overlapping registration order and overview request |
| GatewayInterface::Create / Remove / CloseClick | 0x080695a0 / 0x08069240 / 0x08069570 | Local/map removal, scaled overview, component slots, compact-map restoration |
| GatewayInterface::DrawMainTitle / DrawGatewayBackground / DrawPopulatedItem / DrawUnPopulatedItem | 0x0806a0c0 / 0x0806a140 / 0x0806a190 / 0x08069180 | Font baseline, themed clear/border, image-only items and hover/press border |
| MemoryInterface::Create / Update / ScrollChange / Remove | 0x0807ac30 / 0x0807a720 / 0x0807a990 / 0x0807aad0 | Row count, capacity, persistent offset, scrollbar and scoped teardown |
| MemoryInterface::MemoryBlockDraw / MemoryBlockHighlight / MemoryBlockClick | 0x0807b2a0 / 0x0807afa0 / 0x0807af10 | Slot colours, grouped outlines, first-block caption and task targeting |
| DataBank::GetData / GetDataIndex / TaskManager::SetProgramTarget | 0x08112640 / 0x081125c0 / 0x080dbce0 | Slot-to-file lookup and waiting-task dispatch |

### Gateway top bar and game clock

HUDInterface registers the native controls before creating the remote page.
Its cached images are shared with buttons; changing a remote/local view preserves
the HUD, compact map and selected speed. Button::selected chooses the pressed image without
altering ButtonManager's physical press/highlight state. Clock and CPU drawing
add no per-frame diagnostics. The only new diagnostic reports changed speed at
UI level 2. Existing image-load and persistence summaries supply failure context.

| Control | Native bounds at every resolution | Behavior |
| --- | --- | --- |
| hud_mainmenu | (3,4), 13x13 | close.tif / close_h.tif / close_c.tif; requests logoff without confirmation |
| hud_topleftclick | (0,0), 3x3 | Invisible alternate logoff target, ordinary press/hover callbacks |
| hud_date | (20,3), 147x15 | Passive themed button, centered/clipped small-font date string |
| hud_location | (170,3), 90x15 | Passive themed button; connected route endpoint or disconnected origin |
| hud_speed 0..3 | (263/280/297/314,3), 15x15 | Pause, normal, fast and very fast; each has normal/highlighted/pressed retail images |
| svb_mask | (332,11), 106x11 | Invisible passive native mask |
| svb_titlebar | (335,0), 100x12 | CPU usage in white small font, baseline (x+2,y+1+h/2) |
| svb_scalebar | (335,15), 100x5 | 0...........50...........100 in white with native blue gradient and same baseline rule |

CPU text is not clipped to its nominal bounds; the 5-pixel scale therefore still
shows its glyphs. Svb_textbutton_draw issues vertices without glBegin, so its
attempted black rectangle does not clear pixels. kCPUText preserves the target;
kCPUScale reuses the existing opposed-corner gradient without a border. No tasks
are implemented, so only the native title/scale appear, with no invented load.

Standalone **M11a2c** implements the passive CPU title/scale in HudCpu and
HudCpuView. Fixed geometry, white small text, untouched title/mask background and
blue gradient follow the recovered/source contract. Base catalogs own both labels.
English retains unclipped glyphs; localized text clips horizontally while preserving
vertical ink. There is no task execution, utilization value, Lua surface or session
write. Base 0.26.0/runtime v26 and gameplay identity remain unchanged. See
[CPU evidence](docs/evidence/hud-cpu.md) and the
[catalog contract](docs/CONTENT_PACKS.md#implemented-m11a2c-cpu-labels). Other claims
in this section continue to describe the ScummVM source engine.

Standalone L4b4b maps Tutorial's CPU caption to
org.hackerelite.base:tutorial.ui.task.title without changing its canonical task
name or task rules. Fresh RunSoftware, SvbRegisterTask and SvbCreateColumn reads
prove the native launch-name/wrapper/caption chain. The localized display is an
explicit C++/catalog extension; default English retains the native spelling.
See [the caption mapping](docs/evidence/hud-cpu.md#tutorial-task-caption-localization-2026-11-13).

Pause sets speed 0 and opens Message / Uplink is paused / Click Close to continue.
Both Close and the title remove the dialog and resume speed 1. The modal backdrop
blocks other mouse targets. Return does not dismiss it. UI caption/movement
animation and music continue while game time and interface updates stop. Other
message boxes do not implicitly pause the clock. Loading a saved speed-0 session
retains that value; the visible speed controls can resume it.

GameSession owns the transient last-update millisecond value, initialized to zero
on successful open and reset; it is not persisted. A normal-speed step occurs
only after more than 1000 ms and adds one second. Speeds 2/3/4 step only after
more than 150 ms and add 303/3903/86583 seconds respectively. Speed 4 is retained
for supported records but has no header button. A delayed update performs one
step, with no catch-up loop. Pausing or changing speed does not reset the clock
boundary; resuming after a long pause can immediately perform one step.

GameDate uses twelve 30-day months, including February, and formats English full
month names with the native HH:MM.SS, D Month YYYY layout. Its uint32 serial counts
seconds since logical 1 January 1970; this epoch is engine storage policy, not a
native file layout. Advancement saturates at UINT32_MAX instead of wrapping.
Native next-event clamping and forced world updates require a future event/world
model; this implementation follows the verified no-next-event branch only.

GameSession::logoff stages a copy, disconnects and resets its current route to
127.0.0.1 while preserving savedRoute/date/speed. It commits that copy only after
Profiles saves successfully. MenuController preloads login before saving; success
plays close.wav once through AudioManager, removes the desktop and active model,
then installs login. Failure preserves the desktop and active route/speed, opens
an error and requires explicit retry. This intentionally differs from the native
unchecked-save path. A normal re-entry uses the persisted speed and date. Quit,
launcher-return, F12 and autosave persistence remain group 16 work.

Additional verified retail Linux anchors for this domain:

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| HUDInterface::Create / Update | 0x0806b010 / 0x0806a710 | Header geometry, bitmaps, passive labels, host/date refresh and CPU service |
| HUDInterface::PauseButtonClick / UnPauseClick | 0x0806bb50 / 0x0806bbe0 | Speed zero, modal caption, both dismissal callbacks and resume speed one |
| HUDInterface::SpeedButtonClick / SpeedButtonDraw | 0x0806bc40 / 0x0806bcb0 | Speed selection and forced pressed rendering |
| HUDInterface::MainMenuClick / CloseGame | 0x0806c910 / 0x0806c7a0 | Immediate close sound, disconnect/reset, save then speed zero/menu |
| Date::Update / constructor / Load | 0x08121e00 / 0x08121da0 / 0x08121850 | Strict stepped timing, next-event branch and transient last-tick value |
| Date::AdvanceDay / AdvanceHour / AdvanceMinute / AdvanceSecond | 0x08121130 / 0x08121210 / 0x081212d0 / 0x081213b0 | 30-day month carry and lower-unit carries |
| Date::GetLongString / GetMonthName | 0x08121a00 / 0x081215b0 | Clock/date punctuation, English full month names |
| World::Update / Game::Update / Interface::Update | 0x081702f0 / 0x0805ab80 / 0x08062ef0 | Date before interface, pause gate, local then remote then tasks |
| Person::GetRemoteHost / Connection::Reset | 0x08164380 / 0x08120a40 | Current remote-host lookup and disconnected localhost origin |
| SvbCreateInterface / Svb_textbutton_draw / Svb_button_draw | 0x0817b9f0 / 0x0817ccd0 / 0x0817c9b0 | CPU controls, unclipped baselines, absent glBegin and fixed gradient colours |
| Game::Load / LoadGame / SetGameSpeed | 0x0805af20 / 0x0805b270 / 0x0805a570 | Saved speed retention and speed assignment without last-tick reset |
| keyboard / Game::IsRunning | 0x08050e80 / 0x0805a590 | Paused speed zero bypasses remote Return routing |

### Standalone M11a1 header mapping

Fresh retail Linux HUDInterface Create/Update/PauseButtonClick/UnPauseClick/
SpeedButtonClick/SpeedButtonDraw reads confirm fixed header bounds, asset names,
current date/remote-host captions, speed assignment, forced pressed selection and
pause's title/Close callbacks. The header uses the already migrated calendar and
clock; native Game updates time before interface refresh. The source separates HUD
from Desktop's remote/local owners and request consumer.

Standalone HudHeader prepares fifteen images and date/location text against a
candidate before publication. It borrows the stable GameSession plus shared controls
and dialogs; cancellation removes only its own identities. Selected desktop.header
Lua owns select/resume/logoff decisions. C++ stages one effect until successful nil,
validates speed/scope and publishes pause only after its dialog prepares. The default
pauses at zero, resumes at one and emits a logoff intent. Neither the component nor
its renderer writes files or advances time. Native pause/header text is catalog-owned;
reference English keeps small-font centering/clipping, while UTF-8 fields shape before
clipping. Forced selected icons leave pointer feedback unchanged.

Base 0.24.0/runtime v24 declare the host contract; earlier identities fail unchanged.
This header component is not a complete desktop. CPU/toolbar/notifications, compact
map, initial Links page, consumer save/retry/logoff and audio remain later work.
[Evidence](docs/evidence/hud-header.md) and the
[source comparison](docs/source-revisions/2026-11-04-hud-header.json) distinguish
native observations, source lifetime/renderer references and standalone validation.

### Standalone M9d selected clock mapping

Fresh Date::Update disassembly confirms signed comparisons greater than 1000/150
and x87 conversion with truncation toward zero. Constructor sets last tick zero;
Load omits it and SetGameSpeed only assigns speed. Game::Update gates world/view/
interface at speed > 0; World updates Date before the interface. Accelerated steps
are 303/3903/86583 seconds in the no-next-event branch. The native scheduler branch
clamps or advances around its next event and forces World::ForceNextUpdate.

Standalone SessionClock extracts the no-event default rule into selected
org.hackerelite.base:session.clock Lua. C++ owns the transient tick boundary, validates
results and saturates the uint32 serial date. Unsigned SDL tick wrap and bounded
serial storage are deliberate standalone conventions. Clock VM construction occurs
before checked session publication; reset/restore discard transient locals/timing,
retain saved date/speed and never redeliver initial content. GameSession gates on
bootComplete; Frontend calls the clock before screens. Invalid provider execution
freezes that instance with no default fallback or per-frame retry.

Base 0.23.0/runtime v23 record the new behavior; earlier identities fail unchanged.
No scheduler, event delivery, autosave, speed/pause UI or native save import is added.
Desktop entry remains the next dependency, so ordinary current boot does not yet
advance time. [Evidence](docs/evidence/session-clock.md) separates native timing,
source-engine policy and standalone contracts. The
[four-path comparison](docs/source-revisions/2026-11-03-session-clock.json) records
source lifecycle and regression references without copying a ScummVM backend.

### Standalone M9a1 calendar mapping

[GameDate](src/game/game_date.h) now supplies the source engine's uint32 serial
conversion with full-year, one-based fields. The native calendar carries at
30 days and 12 months; the logical 1970 epoch and uint32 range are engineering
conventions, not native Date storage or a save-import contract. The maximum
representable date is 2108-02-01 06:28:15; February 30 is valid. No host calendar,
timezone, session clock, RNG or world state is involved.

[Date formatting](src/game/game_date_text.h) extracts short/long patterns and all
twelve month names into selected base catalogs. English preserves native padding,
separators and order; translations may reorder typed fields and select month forms.
The two allowlisted ICU number skeletons control grouping/minimum width without
passing a timestamp to ICU. Month/pattern fallback is per key and reported by the
installed asset-free probe. No new Lua behavior or host API exists yet.

[Calendar evidence](docs/evidence/game-calendar.md) records fresh exact-program
Date::AdvanceDay/AdvanceMonth, time carries, GetShortString/GetLongString,
GetMonthName, constructor and raw month-table reads, with source drift review.
These checks establish the calendar prerequisite for GameSession::create's warmup;
complete candidate initialization, RNG sequence, advancing clock, persistence and
boot remain M9 work. Source HUD/mail consumers described above are not migrated
by this slice.

### Standalone M9a2 starting-date/RNG mapping

[SessionRandom](src/game/session_random.h) now adapts only the source Common
32-bit generator, with explicit state, inclusive checked ranges and no OSystem,
recorder or wall-clock seeding. This is a portable engineering choice; native
NumberGenerator uses libc rand with float scaling. No native sequence/distribution
parity is claimed. The zero-constructor-seed normalization is not saved-state
validation; future session restore must reject invalid zero state.

[The selected starting-date rule](packs/org.hackerelite.base/scripts/session_start_date.lua)
owns the supported February-to-March warmup, drawing hours before minutes.
[The C++ adapter](src/game/session_start_date.h) supplies checked random/calendar
hosts and validates a nonzero uint32 result. It operates on copied RNG and returns
both candidate values without live publication; failure/cancellation cannot change
the caller. Default/custom providers use the same activation path. Catalogs and
locale do not influence dates or draws.

[Evidence](docs/evidence/session-start-date.md) records fresh World constructor,
Game::NewGame and NumberGenerator reads, exact binary identity and source drift.
Native world updates, mission generation and intervening draws remain excluded,
as in the supported source subset. Base 0.19.0/runtime v19 advance gameplay identity;
older checkpoints need explicit compatibility work. Complete candidate construction,
live time, persistence, boot and source HUD/mail consumers remain later work.

### Standalone M9a3 complete candidate mapping

[SessionState](src/game/session_state.h) now owns the supported source state as
standard values. [Creation](src/game/session_creation.h) validates a compatible
connected checkpoint and prepared mask, then executes selected initialize, date
and delivery rules against one copied RNG. It returns only a complete validated
candidate, preserving caller inputs and files on failure. No active owner, save,
advancing clock or boot handoff is installed by this function.

Both the map and initializer now resolve one selected world.gateway-locations
behavior. Its original/DEFCON coordinate arrays move out of the map script;
physical slot mapping has no duplicate C++ or Lua default. Rules own initial
statistics, inventory, placement retries/order, generated account/address values,
ordered links and delivery. C++ retains reference/inventory/text/identity checks
and generation-zero, boot-incomplete, disconnected-home lifecycle state.

Initial labels/mail/mission prose retain their producing behavior, qualified
catalog references and typed arguments, not stored English. Protocol/data values
remain separate, including the native Uplink Test Data display spelling versus
Uplink test data identity.
The resulting bank fields are balance 3000/loan 3000: fresh Script33 disassembly
passes cash 0 and loan 3000, and Person::CreateNewAccount sums those for balance.

[Evidence](docs/evidence/session-creation.md) records fresh player/hardware/software,
mask/location/bank/code/delivery reads and both raw city tables, with a twelve-path
source comparison. This preserves the supported six-host source subset and its
portable RNG, not full native World generation, RNG distribution/sequence, record
banks or exact startup time. Base 0.20.0/runtime v20 change gameplay identity;
earlier checkpoints require explicit migration. Session persistence/live ownership
must precede M8 boot/startup and M7c3 restoration. Source HUD/mail views described
above remain later consumers.

### Standalone M9b1 session record mapping

[HESESS01](src/game/session_record.h) stores the supported state with typed catalog
references and the existing standalone profile/gameplay identity. It replaces the
source UPLKSESS binary transport for this project, using strict versioned UTF-8 JSON,
CRC32, bounds and complete validation before returning an owned state. It neither
publishes files nor executes rules. Nonempty required provider-state schemas fail
explicitly until an export/import API exists. Catalog-only/release edits remain
compatible when referenced keys/signatures remain valid.

Fresh App::SaveGame at 0x0804d880 writes/closes/encrypts a temporary native world
stream before copying it to the user profile. App::LoadGame at 0x0804de90 restores
Game state and its ordinary successful path disconnects/resets the connection.
The queued overload at 0x0804e450 consumes nextLoadGame once. Game::LoadGame at
0x0805b270 checks SAV56..SAV62 and the virtual load result, then reports failure
explicitly. Its native time-based libc reseed is not adopted: standalone retains
its owned portable generator. These are native lifecycle observations, not proof
that native or source saves use the new format.

[Evidence](docs/evidence/session-record.md) and the five-path source comparison
separate codec integrity/field mapping from pending two-slot publication, retry,
live ownership and boot restoration. No native/ScummVM save import, new rule/text,
clock or base/runtime version is introduced. M9b2 must finish storage before M9c
can publish a live session or consume a boot startup request.

### Standalone M9b2 session storage mapping

[SessionStorage](src/game/session_storage.h) adapts source two-slot generation,
connected-agent and save-before-generation contracts to explicit filesystem paths.
It preserves the selected record while publishing the other from a closed staging
file. Reads choose the highest valid generation and reject equal values. Recognized
frame damage can recover from a peer without repairing on load. Unknown formats,
versions, changed gameplay/agent, valid-checksum semantic/text failure and filesystem
errors cannot silently become missing state or a default-provider fallback.

Fresh native App::SaveGame at 0x0804d880 confirms temporary write/close/encrypt/copy
and error boundaries; App::LoadGame at 0x0804de90 confirms native world restoration
and later disconnect/reset. Native persistence does not use the standalone slots.
This adapts the source subset, not native/UPLKSESS save import or exact durability.

[Evidence](docs/evidence/session-storage.md) records source hashes, filesystem
publication guidance, permissions and limits. Failed partial writes preserve caller
state for retry without reseeding or redelivery. Storage remains quiescent, with
no multiwriter locking, Windows ACL management or power-loss guarantee. No live
owner/clock or boot routing is installed. The new installed probe exercises explicit
create/load/save-current; M9c must prepare ownership before consuming startup.

### Standalone M9c1 prepared session ownership

[GameSession and SessionOpening](src/game/game_session.h) adapt restore-before-create,
save-before-live-publication and disconnected/home-route open contracts. Preparation
owns the candidate and selected store, allowing destination construction or failed
save retry without replacing active state, reseeding or initial redelivery. Restore
is read-only and rechecks its canonical saved snapshot before publication, including
same-generation field edits. Success moves an allocated model into the stable owner
and consumes the preparation; reset deletes no files.

Fresh App::LoadGame at 0x0804de90 calls Connection::Disconnect at 0x0811fff0 and Reset
at 0x08120a40 on its ordinary successful path. Reset empties active locations, adds
owner home and clears connection/trace progress. The supported source/standalone
model adopts disconnected/localhost route while preserving savedRoute. Native log,
security, trace and complete world side effects are not represented or claimed.

The source controller chooses boot/desktop after GameSession::open. Standalone splits
preparation/publication so a complete destination can precede persistence, and keeps
failed new candidates instead of regenerating them on another source-style open.
[Evidence](docs/evidence/session-opening.md) records these deliberate differences
and seven source hashes. The installed --open probe exercises ownership; frontend
boot/startup and M7c3 routing remain next. Base/runtime/wire formats stay fixed.

### Compact world map

[WorldMapInterface](../scummvm-uplink/engines/uplink/interfaces/world_map.cpp) derives from Interface
and implements Button::ImageOverlay. HUD owns it by value, creates its controls
before header/remote controls and updates it after the clock/date/address pass.
The map borrows GameSession and reads the current state when drawing; it retains
no SessionState pointer. A route snapshot drives temporary-control reconciliation,
and measured labels/pixels are render caches. Remote replacement collapses the
expanded map; ordinary local replacement preserves it. HUD destruction removes the map's
controls and its own modal, independently of sibling interfaces.

WorldMapImages loads worldmapsmall.tif and worldmapsmall_defcon.tif through the
private Resources loader and existing Image/TIFF support, scaled before screen
installation. It also loads both large-map images and shares the three close
images among HUDImages' 15 header images. The map selects the completed profile's saved gateway-map variant;
this corresponds to the supported session's map type, rather than reevaluating
the current global onboarding preference on each login. No resource manager,
TIFF decoder, scaler or input manager is duplicated.

The compact rectangle uses width = trunc(screenWidth * stored-double 0.29),
height = trunc(width / 188 * 100), x = screenWidth - width - 3, y = 3. The native
x87 operations retain the division/product until conversion toward zero; the
engine follows the existing long-double convention where supported. At 1024x768
this is (725,3), 296x157. Alternate floating-point implementations have not been
validated for every resolution; the engine currently initializes at 1024x768.

| Control | Bounds | Behavior |
| --- | --- | --- |
| worldmap_smallmap | Compact rectangle | Global Communications tooltip; normal image, live markers/routes and state-dependent border; release requests expansion |
| worldmap_connect | x=map.left, y=map.bottom+1, map.width x15 | Invisible and no press/hover/action while disconnected; connected state displays Disconnect and the native break-connection tooltip |
| worldmap_toprightclick | (screenWidth-3,0), 3x3 | Invisible alternate expansion target with ordinary press/hover behavior |

Coordinate conversion truncates location.x / 594 * map.width and location.y / 315
* map.height with native intermediate precision. Disconnected rendering draws
only a white 3x3 marker around localhost, even if a longer route is planned.
Connected rendering draws a white stippled two-pixel polyline through the current
route, followed by a white 3x3 marker at every hop. Known links alone do not add
compact-map markers. The compact draw does not scissor markers to the image;
ordinary target clipping still applies. Border drawing comes last and uses
RGB 81/138/215 normally or 102/102/204 when highlighted/pressed. Native border
vertices end at x+width-1/y+height-1, matching ManagedSurface::frameRect, while
mouse hit testing still includes the extra right/bottom event edge.

The image overlay is an optional borrowed draw interface on an image button.
Button first draws its existing image, then delegates the foreground to the
owning interface. It contains no map/session/resource policy. Its lifetime follows
the same synchronous interface-owned control lifetime as input callbacks; removed
buttons are not retained for later rendering. WorldMapInterface keeps the map
foreground and border together rather than adding domain cases to Button's text
or image rendering switch.

Route rendering subclasses Graphics::Primitives for a per-point stipple writer,
reusing its line traversal. The writer excludes each segment's final endpoint,
retains phase across the strip and expands a covered sample across its minor
axis for width two. It does not copy Bresenham's algorithm. The native low-bit-first
patterns are 1111/1111/2222/2222/4444/4444/8888/8888 in hexadecimal. A running map
advances one pattern after strictly more than 100 wall-clock ms, with no catch-up.
HUD's pause gate freezes this phase while shared UI animations continue. Map
animation state starts at zero for each HUD instance; native globals can retain
phase across logins. No stipple/redraw/mouse-motion logs are added.

Expansion clears the local pane and replaces compact controls with the expanded
map described below. Connect/Disconnect delegates supported connection routing
to Desktop as described in the connection section.
Trace/revelation colouring and HUD upgrades require later world state.

The engine uses the existing shared bilinear image scaler and line primitives.
Runtime/fixture pixel comparisons verify this implementation; native OpenGL/GLU
filtering and diagonal aliased/stippled line rasterization were not run as a
pixel oracle, so full native raster parity is not established.

Verified retail Linux anchors for the compact map:

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| HUDInterface::Create / Update | 0x0806b010 / 0x0806a710 | Map construction before header and map update after HUD labels |
| WorldMapInterface::CreateWorldMapInterface_Small | 0x08085060 | Geometry, variant bitmap/scale, connect strip and hidden corner callbacks |
| WorldMapInterface::GetScaledX / GetScaledY | 0x08082700 / 0x08082860 | 594x315 virtual coordinates, x87 division/product and truncating FISTP |
| WorldMapInterface::DrawWorldMapSmall | 0x08085ae0 | Disconnected localhost, connected line strip/hop markers and border order/colour |
| WorldMapInterface::Update / CycleStipplePattern | 0x08084b30 / 0x08081a00 | Strict 100-ms small-map step and eight-pattern cycle |
| ::__static_initialization_and_destruction_0(int,int), world-map translation unit / STIPPLE | 0x08081a70 / 0x0819a140 | Initial 0x1111 and eight 32-bit table entries |
| WorldMapInterface::FullScreenClick / CreateWorldMapInterface / RemoveWorldMapInterface | 0x08087170 / 0x08085290 / 0x08082130 | Local-pane clear, mode replacement and removal of only owned map controls |
| WorldMapInterface::ConnectDraw / ConnectMouseDown / ConnectMouseMove / ConnectClick | 0x08086d00 / 0x08082340 / 0x08086de0 / 0x08086ed0 | Disconnected compact strip is inert; connected caption/tooltip and native disconnect routing |
| border_draw | 0x080529a0 | Current-colour line loop at x+width-1/y+height-1 |

Standalone M11a3a mapping: [CompactMap](src/ui/compact_map.h) and its view now
prepare the selected small bitmap, three shared controls, recovered projection,
markers and stippling. Default desktop.compact-map Lua owns the strict >100ms step
and expansion/disconnect intent policy; catalogs own the three captions/tooltips.
A local integer line walker replaces Graphics::Primitives and approximates native
GL rasterization. Only the selected small bitmap is required, matching native
CreateWorldMapInterface_Small. Prepared drawing uses a copied candidate; start()
binds a transient GameSession publication revision after publication. Live reads
and consumed intents recheck that revision, agent/gateway and captured route state.
RNG/save generation changes are independent. Notifications use the same corrected
publication lifetime. Canceled publication retains validity; successful publication
retires old views/requests even when IDs match. No expanded mode, actual disconnect,
trace/revelation/upgrades, audio or frontend desktop composition is supplied.
Phase starts per component; future mode handoff remains explicit work. See
[compact-map evidence](docs/evidence/compact-map.md) for fresh native anchors,
x87 conversion evidence, selected Lua API and remaining raster/platform limits.

### Expanded world map and route editing

WorldMapInterface owns both map modes and borrows Desktop for local-pane teardown
and AudioManager access. Interface::removeButtons clears only the view's registered
controls. Expanding clears the local pane, plays close.wav and replaces the compact
map. Desktop::setRemote removes the old remote view, collapses an expanded map,
then creates the replacement remote view. Saved-link connect/delete/show callbacks
return while worldmap_largemap exists. Other controls keep their verified input
semantics; this map is not a modal screen.

WorldMapImages preloads worldmaplarge.tif and worldmaplarge_defcon.tif with the
existing Resources/Image loader and shares HUDImages' three close images. Its
four map images belong to the completed profile's saved map variant. The large
rectangle is (23,50), width=screenWidth-46, height=trunc(width/595*316).
At 1024x768 it is 978x519. Native FISTP conversions truncate, despite Ghidra's
ROUND spelling. Controls retain fixed native coordinates below that rectangle.

| Control | Bounds at 1024x768 | Action |
| --- | --- | --- |
| worldmap_saveconnection / worldmap_loadconnection | (20,574), 50x15 / (75,574), 50x15 | Copy current route to savedRoute / restore that snapshot after resetting to localhost |
| worldmap_zoomout / worldmap_zoom / worldmap_zoomin | (150,574), 15x15 / (170,574), 50x15 / (225,574), 15x15 | Subtract/add 0.1; slider release chooses 1+3*relativeX/width |
| worldmap_texthelp | (235,572), 340x25 | Passive animated status/error text |
| worldmap_cancel / worldmap_connect | (455,574), 70x15 / (530,574), 70x15 | Reset/close rules below / Desktop map-route dial or disconnect |
| worldmap_close | (605,575), 13x13 | Return to compact map and play close.wav |
| worldmap address / worldmaptempcon index | Transformed host point minus (3,3), 7x7 | Hover IP/owner panel; non-localhost release edits route |

The chapter-one tutorial pulses the captionless Close icon to the right of
Connect. The Cancel button has its own route action and full caption. Native
button drawing clips the caption to the control bounds. See
[the map Close evidence](docs/evidence/tutorial-hints.md#expanded-map-close).

Zoom clamps to [1,4], shifts both scroll fractions by half the change in visible
fraction and clamps them to [0,1-1/zoom]. Zoom/scroll survive map-mode switches
within a HUD instance. Pan reads EventManager's current pointer, requires strictly
more than 20 ms and includes the map's right/bottom event edges. Horizontal/vertical
thresholds truncate width*0.42 and height*0.4; excess displacement divided by 3500
changes the corresponding scroll fraction once, with no elapsed-time multiplier.
The native zoom/scroll loops reposition saved-link and temporary buttons, leaving
the separately registered localhost hover target fixed. Reopening calculates its
position again. Marker/label base coordinates and node-button transforms follow
their distinct native calculations; their rounding and three-pixel origin offsets
are not collapsed into one transform.

The large image uses Graphics::scaleBlitBilinear and a cached ManagedSurface,
rebuilt only when zoom changes. Pan blits a viewport from that surface. The source
RGB is opaque, matching native GL_RGB texture upload; ordinary button image alpha
does not dim this map. The border is drawn before map foreground. Labels, 7x7
markers, planned/connected route strips and hover panels use borrowed surfaces
clipped to map bounds. Referenced message/mission locations are green, then display
mode 2 is orange, otherwise white. The large route uses the compact stipple writer
with factor two and advances once after strictly more than 200 ms. Pause freezes
map updates through the existing HUD gate.

Standalone M11b1a mapping: [WorldMapViewport/View](src/ui/world_map_viewport.h)
now prepare only the selected large image, camera and clipped background/border.
Fresh GetLargeMapRect/SetZoom/ScrollX/ScrollY/Update/GetScaledX/Y reads confirm
the rectangle, centre-preserving zoom, strict >20ms pan and float projection
intermediate. The pan clock refreshes on an eligible inside pointer even when no
offset changes; outside pointers do not refresh it. Stored-double threshold
products truncate before narrowing; a 1000-pixel width has edge 419, rather than
the 420 obtained by first rounding its 0.42 product to double. The implementation
uses a fused residual to preserve this boundary across long-double widths.
Owned CPU pixels, cached bilinear scaling and integer cropping follow the source
adapter; native GL filtering/repeat remains a separate parity question.
No labels, markers, controls, mode consumer, route mutation or Lua host is added.
The future map owner retains camera/phase across modes and gates pan while paused.
Base/runtime v35 and gameplay/save identity stay fixed. See
[viewport evidence](docs/evidence/expanded-viewport.md) for addresses, disassembly,
source provenance and synthetic-check boundaries.

WorldMapLayout owns label candidates and collision occupancy, without resource,
input or session ownership. First rendering supplies measured native font widths;
the layout caches eight native 13-pixel-high label positions that fit the map.
Location names and owner captions use the native 63-byte payload limit.
It uses the native weighted-overlap objective, 7x7 markers plus 21x21 exclusion
rectangles, simulated-annealing temperature/acceptance and bounded 20-attempt
updates. Initial layout runs to completion or 1500 ms, then continues through
map update. Temporary route labels do not restart known-label placement. The
engine keeps their occupancy bookkeeping consistent when adding/removing them.
It uses Common::RandomSource independently of the gameplay seed; the original
uses libc rand, so final collision choices and random consumption differ.
A name with no fitting candidate is omitted rather than indexing an empty native
candidate array. Font measurement and scaled-image caches are render data only.

Standalone M11b1b1 mapping: [WorldMapLayout](src/ui/world_map_layout.h) now
adapts the source's separate placement owner. Fresh Linux candidate, objective,
start/partial/full-layout and temporary lifecycle reads confirm the geometry,
weighted occupancy, 20-proposal batches and 1500ms initial limit. The owner stores
only identities, coordinates and measured widths; it does not resolve or clip
captions. Explicitly seeded UI mt19937 replaces Common::RandomSource and native
libc rand, so final choices and random consumption differ. Wider counts/costs
avoid source integer overflow; temporary occupancy bookkeeping follows the source
correction rather than native stale counts after deletion. Labels with no fitting
candidate are omitted safely. No location rendering, controls, provider or game
state change is added. See [layout evidence](docs/evidence/map-label-layout.md).

Standalone M11b1b2 mapping: [ExpandedMap](src/ui/expanded_map.h) composes the
prepared viewport/layout with markers, hover panels, catalog-owned controls and
one selected desktop.expanded-map provider. Fresh create/draw/object/hover/update,
zoom disassembly and action/caption reads establish the native subset. Lua owns
visibility/color, strict >200ms cadence and intent choice; C++ owns camera,
measurement, rendering and stale-request/session-revision checks. The shared line
walker uses factor two here and retains compact factor one. Localization adds
measured label heights and hover rows while English 13px/63-byte payload behavior
is retained. CaptionReveal preserves float timing and reveals UTF-8 graphemes.
This component emits requests only; it does not execute the route/snapshot/dialling
operations below. Desktop handoff, shared phase/camera/VM lifetime and close/addlink
audio remain next work. Native access/task/trace/revelation overlays are unsupported.
Base 0.36.0/runtime v36 changes gameplay identity without changing save wire formats.
See [evidence](docs/evidence/expanded-map.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b1b2-expanded-map).

Standalone M11b1c mapping: Desktop now publishes expansion/return through selected
desktop.navigation set_map/play_sound requests. Fresh FullScreenClick,
LocalInterface::RunScreen, Create/RemoveWorldMapInterface, CloseClick and remote
RunScreen/CloseWorldMapInterface_Large reads establish local clear, remote
preservation/collapse and cue differences. Prepared non-editable registrations
replace only map controls. Both selected VMs remain owned but hidden instances
cannot update/act; shared phase/boundary transfer and retained expanded camera
survive mode switches. Reentry refreshes inputs/localhost and clears status.
The overlay draws after the remote page and retains Links' callback guards.
Quarter-gain close cues publish only after successful mode preparation through
the shared frontend audio owner. Failed navigation retains the old view, cancels
once and discards cues without retry/fallback. Remote replacement collapse is
silent. Source UI lifetime, independent event-time layout seed and retained caches
differ from native globals/random/raster details. No route/snapshot/dialling
consumer is added. Base 0.37.0/runtime v37 changes identity with wire formats fixed.
See [evidence](docs/evidence/map-handoff.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b1c-desktop-map-handoff).

Clicking a disconnected non-localhost location appends it or removes that single
existing hop from index 1 onward, preserving other hop order and localhost.
It plays addlink.wav after either edit. Hidden or unsaved route hops remain drawn
and receive temporary controls while included; they disappear when removed.
The engine uses one temporary-control representation for these hops, avoiding
duplicate/stale fixed controls for hidden saved links. This differs from native
creation/rebuild-dependent control names while retaining supported route editing.

Save copies route to the separate savedRoute snapshot and animates Connection saved,
including while connected. Load resets to localhost then appends the saved hops;
an empty snapshot leaves localhost only. Connected edit/Load attempts animate
the native disconnect-first message and retain state. Close preserves the route.
While disconnected at the gateway, Cancel clears a planned multi-hop route and
keeps the map open; a subsequent Cancel on localhost closes it. Connected Cancel
closes without disconnecting or resetting the route. Remote-host-specific Cancel
logic beyond the supported gateway experience belongs with later destination
state. Save/Load here do not write profile files; existing session save/logoff
persists savedRoute. Connect/Disconnect delegates to Desktop.

Native account/security-level outlines, tracing, revelation, task overlays and
later local-screen map-collapse rules need their own world/UI state. This group
does not infer account access from cached credentials. ScummVM bilinear sampling
and integer viewport offsets differ from native repeat/linear OpenGL texture
coordinates, and line/triangle rasterization is not an original-renderer oracle.
Map zoom/layout state starts anew with each HUD; native globals may survive logins.

UI level 2 logs map mode, edited/reset hop counts and snapshot Save/Load counts.
No pan, zoom-step, layout, redraw, per-frame or hover-caption traces are added.

Verified retail Linux anchors for expanded-map behavior:

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| WorldMapInterface::CreateWorldMapInterface_Large / GetLargeMapRect / GetLargeMapHeight | 0x08083520 / 0x08082960 / 0x08082800 | Registration order, controls, dimensions and truncation |
| WorldMapInterface::SetZoom / ScrollX / ScrollY / Update | 0x080829b0 / 0x08083220 / 0x08082f20 / 0x08084b30 | View limits, node repositioning, pointer/time thresholds and stipple cadence |
| WorldMapInterface::ZoomButtonClick / ZoomInClick / ZoomOutClick / ZoomButtonDraw | 0x08082e80 / 0x08082e00 / 0x08082d80 / 0x08084e90 | Slider release, 0.1 steps and triangle/indicator |
| WorldMapInterface::DrawWorldMapLarge / DrawAllObjects / DrawLocation | 0x08086400 / 0x08086270 / 0x08085390 | Opaque texture, scissor/order, label transforms, marker colours and IP/owner popup |
| WorldMapInterface::ProgramLayoutEngine / ProgramLayoutEnginePartial / CheckLinksChanged | 0x08084220 / 0x08083dc0 / 0x08084880 | Route-first location setup, hidden/unsaved temporary hops and rebuild conditions |
| WorldMapLayout::AddLocation / StartLayout / PartialLayoutLabels / FullLayoutLabels | 0x080883d0 / 0x080888e0 / 0x08088a60 / 0x08088c60 | Candidate/object ownership, occupancy, annealing and 1500-ms initial limit |
| WorldMapInterfaceLabel::SetLabelPosition / CalculatePossibleLabelPositions / Draw | 0x08087510 / 0x08087700 / 0x08087e60 | Eight candidates, map containment and baseline transform |
| WorldMapObjectiveFunction::AddRect / SubRect | 0x08088790 / 0x08088560 | Weighted per-pixel overlap accounting |
| WorldMapInterface::LocationClick / SaveCurrentConnection / LoadConnection / CancelClick / CloseClick | 0x08087060 / 0x08082500 / 0x08082390 / 0x08086be0 / 0x08086ba0 | Route edits, sounds, snapshot and Cancel/Close contracts |
| Connection::AddOrRemoveVLocation / AddVLocation / Reset / GetTarget | 0x08120a90 / 0x08120950 / 0x08120a40 / 0x0811fac0 | Single-hop removal, duplicate rejection, localhost origin and last-hop target |
| WorldMapInterfaceObject::CheckIP / Agent::HasAccount | 0x08088270 / 0x08101b70 | Message/mission colour priority; access outlines require verified remote account records |
| WorldMapInterface::FullScreenClick / RemoteInterface::RunScreen / LocalInterface::RunScreen | 0x08087170 / 0x080ae120 / 0x08079ad0 | Local-pane clear, remote-transition collapse and later local 16/17 collapse rules |
| LinksScreenInterface::LinkClick / DeleteLinkClick / ShowLinkClick | 0x080a1300 / 0x080a0c10 / 0x080a05e0 | Block these actions while expanded |


### Desktop dialling and connection routing

Desktop owns one optional PhoneDialler independently of the active remote and
local pages. DesktopImages preloads LinksImages, eighteen shared keypad images
and three MenuImages before graphics/screen installation. It shares HUD
close images with links. PhoneDialler, Resources, Image/TIFF, fonts, input, click
audio and music ownership remain unchanged. No Common code or save-format fields
are added.

Desktop copies a saved-link release's selected address before resetting route.
The existing expanded-map guard still blocks quick-link/delete/show actions.
Supported quick-connect immediately disconnects the engine's current remote host,
resets route to localhost and creates a fresh keypad at (100,100). It retains the
old remote page until dial completion. On completion it resets again, appends the
original selected address once, connects and routes the destination. Intervening
route edits do not turn a quick-link request into a bounce route.

Map Connect while disconnected preserves the planned route, collapses the large
map without a close sound and dials the last hop at (100,100). Its completion uses
the live route at that moment, matching native AfterPhoneDialler's lack of a number
argument dependency. It can therefore return to localhost if the route was cleared
during dialling. A localhost-only route still runs the keypad and finishes
disconnected on gateway links. The original Connection::Connected compares remote
and physical addresses; the engine's connected flag remains false for localhost.

A new supported request destroys the old keypad before registering the next,
matching App's single-active-dialler replacement. Ordinary remote/local page
replacement leaves pending dialling alive. Desktop::clear, successful logoff and
teardown cancel the widget and remove its controls without a late completion.
The update order is HUD/clock/map, local, remote, then dialler; simulation pause
stops dial progression. Native App updates the dialler after Game and only while
Game::IsRunning is true, which checks speed > 0. The existing strictly-more-than-
109-ms, one-valid-digit-per-update cadence, skipped zeroes/punctuation, highlights
and digit audio are reused. The destination callback runs before keypad removal.
Gameplay callbacks do not add onboarding's ringout/pickup/acknowledgement stages.

The supported final destinations are localhost and the known public-server
address 234.773.0.666. Other hosts can be intermediate route hops. An unsupported
final destination reports Destination unavailable before disconnecting/resetting
or replacing a pending dialler. If a live map route acquires an unsupported final
hop during dialling, completion leaves it disconnected and reports that boundary.
This is an engine implementation limit; native would route to that host's computer
screens. No missing destination is presented as a successful connection, host
failure, guessed authentication screen or native Error 404.

Connecting the public server sets connected/route state and creates
PublicServerRemoteInterface on About us. Gateway links, map overlays and the
HUD address observe the same SessionState. HUD::refresh updates address/map
controls after completion without advancing time again. PublicServerPage owns
the shared About/Menu/Membership rendering and actions; PublicServerInterface
implements onboarding navigation through MainMenu, while
PublicServerRemoteInterface implements navigation through Desktop. Gameplay
pages retain the HUD and omit onboarding_return. Membership Continue reports
Registration unavailable rather than replacing the active agent with a new
onboarding flow. The existing onboarding behavior and page geometry are shared.

Connected map Disconnect clears connected, resets route to localhost and replaces
the remote view with gateway page 1. The blank headings, (50,120), 400x30 message
Connection terminated by Gateway, 2000-ms reveal and OK at (270,380), 100x20 come
from the native DisconnectedScreen. OK/Return opens links page 0. If disconnection
began on the large map, it restores large mode after remote replacement; OK/Return
then collapses it through normal remote navigation. savedRoute is retained.
Native creates and immediately removes page 0 on the way to page 1; the engine
creates the notice directly, without adding transient links controls.
Compact-map disconnection retains compact mode. No extra disconnection sound is
added beyond the ordinary mouse press.

Desktop owns destination/load errors independently of the current remote page.
Replacing that page does not dismiss an unacknowledged desktop error; clear/logoff
does. Public-page registration-boundary messages belong to that page. Pending
dial UI state is transient, and ordinary connection/navigation actions do not
write save files. Successful logoff persists the existing disconnected copy and
savedRoute before destroying the desktop. Failed logoff keeps the live desktop
and its pending widget under the existing error/retry behavior.

Connection effects currently cover route/connected state and destination UI.
Native access logs, trace/security/LAN monitors, unavailable/private-computer
flags and account-revocation messages require their later world models.
Engine-owned persistence is unchanged; original saves remain unsupported.
UI level 2 logs one dial start with mode/address, one completion with hop count/
connected state, and explicit disconnection. No digit, frame, redraw or music
playback traces are added.

Verified retail Linux anchors for this group:

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| LinksScreenInterface::LinkClick / AfterPhoneDialler | 0x080a1300 / 0x080a1200 | Expanded-map guard, reset before dialing and reset/add/connect on completion |
| WorldMapInterface::ConnectClick / AfterPhoneDialler | 0x08086ed0 / 0x08086e80 | Preserve live map route, localhost target, disconnect page 1 and restore large mode |
| App::RegisterPhoneDialler / UnRegisterPhoneDialler / Update | 0x0804cea0 / 0x0804cda0 / 0x0804dad0 | Singleton replacement, completion before removal and game-before-dialler order |
| PhoneDialler::DialNumber / UpdateSpecial / UpdateDisplay / Remove | 0x0807d460 / 0x0807cfa0 / 0x0807cc60 / 0x0807cff0 | Position/number ownership, 109-ms threshold, callback modes 3/5 and control teardown |
| Connection::Connect / Disconnect / Connected / Reset | 0x08120520 / 0x0811fff0 / 0x0811ffa0 / 0x08120a40 | Remote-host assignment, connected predicate and localhost origin; world side effects remain outside the starting model |
| Person::SetRemoteHost / GetRemoteHost / Game::IsRunning | 0x08164b50 / 0x08164380 / 0x0805a590 | Remote lookup and speed-positive update gate |
| RemoteInterface::RunNewLocation / Create / RunScreen | 0x080aed20 / 0x080aea40 / 0x080ae120 | Reset guest/security/page state, run page 0 and collapse expanded map on screen changes |
| WorldGenerator::GenerateLocalMachine / GenerateUplinkPublicAccessServer | 0x081557a0 / 0x08161640 | Gateway links/disconnection pages and supported public-server pages |
| DisconnectedScreenInterface::Create / ReturnKeyPressed / Click | 0x08098e60 / 0x08099370 / 0x080993e0 | Notice text/layout, reveal and page-0 acknowledgement |


### Standalone M11b3a mapping

[Disconnection evidence](docs/evidence/desktop-disconnect.md) maps the supported
connected-map branch to selected desktop.navigation/desktop-disconnect-v1,
catalog-owned notice text and prepared C++ state/control publication. Base 0.40.0/
runtime v40 implement route reset, immediate paused HUD location, expanded-mode
preservation and OK/Return to Links. Normal Connect, destination routing and
pending dialler lifetime described above remain ScummVM source contracts until
their own standalone slices. Native logs/security/trace/LAN/account revocations,
optional revoked-login notice rows and extra connection metadata remain outside
the standalone model. Synthetic checks seed valid connected state; they do not
establish a normal gameplay connection or native execution parity.

### Standalone M11b3b1 dialler mapping

[Gameplay dialler evidence](docs/evidence/desktop-dialler.md) maps native
PhoneDialler timing/byte progression to selected desktop.dialler and its validated
presentation/command hosts. The prepared owner retains controls through one-shot
completion so the caller can route before removal. Base 0.41.0/runtime v41 add
this behavior; normal Desktop Connect, destination composition, singleton and
pending-route lifetime remain subsequent standalone work. Existing onboarding
sequences retain their own policy and share only the keypad presentation. The
uint32 clock adapter is checked separately from native fractional/overflow behavior.

### Standalone M11b3b2 live map connection

[Live connection evidence](docs/evidence/desktop-connection.md) maps Map Connect
through selected desktop.navigation/desktop.dialler to the supported current-route
connection and gateway/public-server pages. Source root/page mappings, immediate
HUD refresh, silent collapse, pending replacement, pause and cancellation now have
standalone consumers. Shared public providers omit onboarding Return in Desktop;
registration remains an explicit unavailable boundary. Base 0.42.0/runtime v42
record the new hosts and embedded-page semantics. Quick-link/account routing and
native logging/trace/security/LAN/plot/remote metadata remain unsupported. Public
UI animations run independently of pause through native idle/Eclipse; the keypad
and Return use positive-speed gating.

### Standalone M11b3c quick-link connection

[Quick-link evidence](docs/evidence/quick-link.md) maps native LinksScreenInterface
LinkClick/AfterPhoneDialler to selected links/connect and connection/quick-complete.
The engine retains the released address, resets before dial and again at completion,
and preserves the current remote until prepared replacement. Map completion remains
live-route based. New scoped hosts use the same selected navigation provider;
unsupported endpoints and preparation errors retain explicit standalone boundaries.
Base 0.43.0/runtime v43 record the contract without a new persisted field or catalog
key. Account/bank routing and native world effects remain pending.

### Gateway saved links

[LinksInterface](../scummvm-uplink/engines/uplink/interfaces/links.cpp) derives from RemoteInterface
and presents gateway page 0. WorldGenerator::GenerateLocalMachine creates this
page as LinksScreen type 2 with no Close target. Desktop selects this presenter
for page 0; GatewayRemoteInterface remains the startup/setup/login dialog domain.
The initial five rows follow SessionState::links exactly: test machine, Internal
Services, bank, InterNIC and public server. Hosts and link ordering are shared
session state; full/filtered address lists, filter text, row offset and scroll
position are transient presentation state and reset on a fresh page entry.

At screen height H, row capacity is trunc((H-265)/15). Row width is native
GetScaledYPosition(375), using the stored float H/480 scale and extended-precision
product until truncation. This intentionally depends on height. At 1024x768,
capacity is 33 and row width is 600. Every slot is registered up front, even when
its filtered row is absent; drawing clears absent rows to Background.

| Control | Native bounds at 1024x768 | Contract |
| --- | --- | --- |
| linksscreen_link i | (30,145+15*i), 600x14 | Address at x+10 and computer name at x+120, both baseline y+10; alternating DarkPanelA/B gradients use filtered absolute index; only highlighted rows receive PanelHighlightBorder |
| linksscreen_deletelink i | (15,145+15*i), 13x13 | Shared close images; immediate saved-link removal, except protected InterNIC 458.615.48.651 |
| linksscreen_showlink i | (634,145+15*i), 13x13 | Normal display uses link images, coloured display uses add images, hidden display clears the icon; blank icon remains clickable |
| linksscreen_iptitle | (15,125), 135x15 | IP Address, ordinary button rendering |
| linksscreen_comptitle | (155,125), 493x15 | Location name, ordinary button rendering |
| linksscreen_topright | (650,125), 15x15 | Blank ordinary corner control |
| linksscreen_filter | (15,645), 135x15 | Apply the current filter caption |
| linksscreen_filtertext | (155,645), 510x15 | Existing byte editor/text-button drawing with an unconditional white border |
| scrollup linksscreen_scroll | (650,145), 15x15 | Shared up/up_h/up_c images; one row per release |
| scrollbar linksscreen_scroll | (650,160), 15x465 | Native gradient track/thumb and PanelBorder |
| scrolldown linksscreen_scroll | (650,625), 15x15 | Shared down/down_h/down_c images; one row per release |

Headers, filter and scrollbar are created only once the full list has at least
row-capacity entries, including the equal-count case. Thus the initial five-link
screen has no headers, filter or scrollbar. These controls remain after filtering
or deleting below the threshold until the view is removed. Link-row press/hover
callbacks act only on valid filtered indices. Delete/show controls retain native
ordinary press/hover behavior even in reserved slots; their actions guard absent
rows. The displayed name is capped at 63 bytes, matching the native draw buffer's
capacity, while the supported host record can retain its longer name.

Deletion removes only the saved-link address. It preserves the host record,
map-display flag, routes and access codes; there is no confirmation or implicit
save. InterNIC still renders its delete icon, but its callback does nothing.
Display cycles hidden 0 -> normal 1 -> coloured 2 -> hidden 0 and immediately
updates the native tooltip. These mutations use existing session fields and are
persisted by the supported logoff/save route without a schema change. The compact
map continues to show only localhost/connected-route state; expanded-map known
locations consume these display flags in the expanded-map renderer.

Filtering is a case-insensitive literal substring of computer name, preserving
full-list order. It does not match addresses or interpret wildcards. Typing alone
does not filter. Filter or Return applies the current caption; Return applies it
whenever the field exists, regardless of which control is highlighted. With no
filter field, Return has no links-screen action. Empty filter restores all links.
The existing text editor supplies Tab, Backspace, Escape, byte limits, cursor and
clipping rather than adding a second input implementation.

Native filtering resets row baseoffset to zero, then SetNumItems can clamp the
scrollbar index and invoke ScrollChange. A repeated filter can therefore leave
rows at zero while an already valid thumb index remains unchanged. Deletion
refreshes the full list, reapplies the caption and restores the old row offset
when the filter control exists, even if the scrollbar index was clamped. The
engine preserves this ordering and keeps the two native values separate rather
than silently normalizing the last page.

[ScrollBar](../scummvm-uplink/engines/uplink/scroll_bar.cpp) is reusable engine-local UI policy.
It borrows the owning Interface's registration/removal API, so it has no second
button registry and can be used by later panes. Existing ScummVM GUI ScrollBarWidget
was checked: its GUI ownership/theme, press/repeat and relative-grab behavior do
not match Uplink's event routing and centered drag rule. Common events, mouse
position, containers and drawing remain shared services.

The thumb height is trunc((totalHeight-30)*window/numItems), capped at track height;
its top is trunc(index/numItems*(totalHeight-30)+top+15). Arrow releases step once
within max(0,numItems-window). A release above/below the thumb pages by window;
the exact thumb bottom does not page. Pressing the track uses the existing press
callback and starts a grab. Subsequent mouse motion, including outside the track,
uses native centered-thumb positioning over the full scrollbar height. Release
clears the grab before normal release-position dispatch, including another
control under the pointer. No global mouse cache, input capture service, wheel
policy or arrow-repeat timer was added. Empty results use a full-track thumb to
avoid the native renderer's division by zero; this is an explicit safe edge-case
policy, not simulated content.

Interface now has an optional event handler. MainMenu/Desktop forward events to
the current view before Return routing; LinksInterface observes scrollbar motion
and release without consuming them. This matches native mousemove's grab update
and mouse's ungrab-before-callback order, including during pause. ScrollBar change
callbacks retain a shared callback handle during dispatch and do not access owned
state after calling out. View destruction removes its rows, editable filter,
scroll controls, animations/selections and owned modal while preserving siblings.

Button::Renderer delegates domain drawing while drawDefault remains available
for image buttons and the filter's existing text drawing. drawImages reuses the
existing clipped state-image selection for icons whose asset set comes from live
host display state; no selected-image cache can disagree with another view. The opposed-corner
quad gradient is now Button::drawBackground and is reused for rows and scrollbar
track/thumb. WorldMapInterface's image-overlay hook is unchanged. No native row,
font, image or gradient code moved into Common. Root preload shares HUD close
images with LinksImages and loads twelve additional link/add/up/down images;
resources are ready before screen/model replacement.

Quick-connect calls Desktop, which copies the selected address before mutation. Native LinkClick
first disconnects/resets, then opens the dialler; supported routes now implement
that sequence and unsupported final screens preserve the current state. This presenter
supports the player's type-2 saved links only; public-directory and LAN listing
modes remain outside this group. No per-frame, redraw, scroll-position, filter-text
or row-rebinding logs were added. Explicit deletion/display changes use UI level 2;
the old routine setImages binding log was removed to avoid per-control image-binding
noise when creating or replacing long lists.

Verified retail Linux anchors for saved links and scrollbar:

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateLocalMachine / LinksScreen constructor | 0x081557a0 / 0x0810f3b0 | Page 0 uses type 2, -1 Close target and native headings |
| LinksScreenInterface::Create / NumLinksOnScreen / CreateScrollBarAndFilter | 0x0809f8e0 / 0x0809e890 / 0x0809eb90 | Slot geometry, height-based width/count and conditional persistent controls |
| LinksScreenInterface::SetFullList overloads / ApplyFilter | 0x0809f670 / 0x0809f780 / 0x0809f080 | Address snapshots, case-insensitive name matching, offset reset and scrollbar callback ordering |
| LinksScreenInterface::FilterClick / ReturnKeyPressed / FilterDraw | 0x080a01f0 / 0x0809f610 / 0x080a02d0 | Explicit application, Return field-presence check and white border over text-button drawing |
| LinksScreenInterface::LinkDraw / LinkMouseDown / LinkMouseMove | 0x080a0e20 / 0x080a0410 / 0x080a0360 | Gradients/columns/highlight and valid-row-only input callbacks |
| LinksScreenInterface::ShowLinkClick / ShowLinkDraw / ShowLinkMouseMove / ::UpdateTooltip | 0x080a05e0 / 0x080a0740 / 0x080a0510 / 0x080a04c0 | Display cycle, mode images, blank active target and tooltip text |
| LinksScreenInterface::DeleteLinkClick / Agent::RemoveLink | 0x080a0c10 / 0x080ff9c0 | InterNIC protection, saved-address-only deletion and filter/offset restoration |
| LinksScreenInterface::LinkClick / Remove | 0x080a1300 / 0x0809e8d0 | Future connection handoff and scoped view teardown |
| ScrollBox::CreateInterface / DrawScrollBar | 0x080b9370 / 0x080b9fd0 | Native names, images, track/thumb geometry and gradient colours |
| ScrollBox::ScrollUp / ScrollDown / SetNumItems / SetCurrentIndex | 0x080b92a0 / 0x080b9250 / 0x080b9320 / 0x080b92e0 | Step bounds, conditional clamp callback and independent index |
| ScrollBox::ClickScrollBar / MouseDownScrollBar / UpdateGrabScroll | 0x080b9dd0 / 0x080b9d80 / 0x080b98c0 | Release paging, grab and centered drag arithmetic |
| mousemove / mouse / GetScaledYPosition | 0x08051490 / 0x08051640 / 0x080520e0 | Motion observation, release ordering and truncating stored-scale product |

Standalone M11a3b mapping: [Links](src/ui/links.h) prepares native gateway type-2
headings and all row/delete/show slots for lists below the filter/scroll threshold.
Default desktop.links Lua owns InterNIC protection, display cycling and connection
intents; C++ validates the clicked identity and stages one effect before mutation.
Deletion preserves host/routes/codes, display changes only its flag, and neither
saves implicitly. Titles/tooltips are catalog-owned and host names retain their
producer-scoped SessionText. Prepared drawing uses candidate rows; start() binds
the GameSession publication revision, independently of RNG/storage generations.
Stale index/address or replaced-session actions cannot affect another row.
Lists reaching capacity reject before registration; filtering/scrolling, other list
types, expired hosts and actual connection/dialler routing remain later work.
Localized names retain complete UTF-8 with horizontal clipping, while reference
ASCII keeps the native cap. EclDrawButton's pressed priority passes highlighted=false,
so pressed rows omit the hover border. See [Links evidence](docs/evidence/links.md) for fresh
native anchors, selected API, validated scope and remaining limits.

[GatewayRemoteInterface](../scummvm-uplink/engines/uplink/interfaces/gateway.cpp) groups the initial
Gateway startup/setup/login pages, reusing RemoteInterface headings, passive text
and themed buttons. LinksInterface owns the saved-links domain. It does not represent native GatewayInterface, the hardware visualizer.
The implemented widget geometry comes from GenerateLocalMachine:

| Entry/page | Headings | Widgets and route |
| --- | --- | --- |
| First boot, 6 | Space-valued main/subtitle inherited from ComputerScreen defaults | UPLINK Operating System successfully started on Gateway at (100,210), 340x15; OK at (300,350), 50x20 opens page 7 |
| Setup, 7 | Gateway / Set up complete | Recovered setup text at (50,120), 400x280; Yes at (300,350), 50x20 requests Tutorial then page 0; No at (200,350), 50x20 opens page 0 |
| Ordinary login, 3 | Gateway / Log on complete | Welcome back to your Gateway at (170,210), 270x15; OK at (300,350), 50x20 opens page 0 |
| Saved links, 0 | Gateway / Click on a link to quick-connect to that site | LinksInterface supplies saved rows, delete/show/filter/scroll; Desktop handles supported quick-connect |
| Disconnected, 1 | Empty headings | Gateway termination notice at (50,120), 400x30; 2000-ms reveal and OK at (270,380), 100x20; OK/Return opens links |

Native DialogScreen construction leaves the Return/Escape widget assignments
null, and AddWidget does not set them. Thus Return does not click OK, Yes or No.
Widget type 2 is passive text; types 5 and 8 retain ordinary button press/hover
rendering and mouse callbacks. Full native widget IDs include page/script data
and localhost where appropriate. Page changes remove the old dialog marker,
headings and widgets before creating the new remote view, preserving local panes.

Script43 invokes TaskManager::RunSoftware("Tutorial",1.0), followed by the
ScriptButtonClick page change to links. The task/tutorial is not implemented:
Yes opens saved links and shows Tutorial unavailable with no task or
fabricated success. No simply opens links. The unavailable message belongs to
Desktop and outlives remote-page replacement until dismissed/cleared. No profile,
mail, mission, inventory or first-boot field changes are made by these page
choices. Ordinary reload opens page 3 even if the previous process left setup.

| Native anchor, retail Linux /Linux/uplink.bin.x86 | Address | Examined contract |
| --- | --- | --- |
| WorldGenerator::GenerateLocalMachine | 0x081557a0 | Pages 0/3/6/7 definitions, exact text, widget data and geometry |
| DialogScreen::DialogScreen / DialogScreenWidget constructor / AddWidget overloads | 0x0810e0b0 / 0x0810d9e0 / 0x0810de50 / 0x0810dd50 | Null keyboard bindings, zero default widget data and explicit callback data |
| DialogScreenInterface::Create / ReturnKeyPressed | 0x08097a80 / 0x080985d0 | Passive/active widget registration and assigned-Return-only routing |
| DialogScreenInterface::NextPageClick / ScriptButtonClick | 0x08098940 / 0x08098820 | Page routing and script-before-page order |
| ScriptLibrary::Script43 | 0x0805f430 | Tutorial software request at version 1.0 |
| App::LoadGame(char*) | 0x0804de90 | Ordinary gateway page-3 entry after restored connection reset |
| Interface::Update / LocalInterface::Update / RunScreen | 0x08062ef0 / 0x080798f0 / 0x08079ad0 | Local-before-remote updates, HUD/pane separation and replacing only the active local pane |
| keyboard | 0x08050e80 | Remote Return and explicit IRC exception |
| LinksScreenInterface::Create | 0x0809f8e0 | Page-0 heading and saved-link control registration, implemented by LinksInterface |

## Agent status and account overviews

[StatusInterface](../scummvm-uplink/engines/uplink/interfaces/status.cpp) is local pane 7. It shares
LocalInterface's panel/title-close route and the section-heading renderer now
used by HardwareInterface. Rating strings are compiled native tables rather than
archive content. Uplink indices 0..16 and Neuromancer indices 0..10 map directly
to those labels; the grade is 17 minus the Uplink index. The native spelling
Veteren is retained. Desktop rejects an out-of-range index before replacing the
current pane. Native getters assert on those values; the engine reports an error
instead. Ratings and legal text use the existing default caption reveals and
passive kText drawing, leaving the panel gradient visible. Bank values use
kTextButton and clear their backgrounds. The pane snapshots on creation, matching
the native no-op Status update.

At 1024x768, Ratings is (778,227), 80x20, with its font-7 baseline at (788,237).
The Uplink text is (728,257), 291x30 and Neuromancer is (728,307), 291x30.
Criminal is (778,377), 80x20; its body is (733,407), 281x60. The native legal
body reads PLAYER's Convictions field and falls back to None when absent.
Initial sessions have no convictions or special-mission awards. The current
engine presents that initial state; criminal records, plot awards and rating
progression are not simulated and have no new persistence fields here.

[FinanceInterface](../scummvm-uplink/engines/uplink/interfaces/finance.cpp) is local pane 9. The
balance body is (728,237), 289x15, the column heading (728,267), 289x15 and
current-account row (728,287), 289x15. The row initially says Logging on...;
the first update replaces it with account number, bank address and balance in
credits, separated into native columns at x+10/65/160/230. The header underline
uses TitleText. The current row reuses Button's opposite-corner gradient in a
cached RGBA surface, grey 0.6/0.4 at alpha 0.85, and ManagedSurface's blending.
Hover/press adds the white border. No new font or pixel blender is introduced.
The columns use the shared native word-wrap rule with width 256 and 15-pixel
line spacing; they are not clipped to an individual column or pane.

Native Finance and AccountScreen updates poll when integer wall time exceeds
the preceding poll by five seconds. Both engine views use the supplied OSystem
UI milliseconds divided by 1000, then the same strict greater-than-five check.
They update immediately the first time and subsequently at least six integral
second boundaries apart. This clock is relative to engine startup rather than
native epoch time; it is independent of game speed and paused updates are
suppressed by Desktop. Finance shows the signed balance change for one poll,
then drops it when unchanged. The native previous-balance sentinel -1 suppresses
a delta for that value. Finance's total is the single modeled account's balance.
Additional accounts, account selection, transactions and interest accrual remain
outside this milestone.

Clicking the current finance row disconnects/resets the active route and starts
Desktop's existing PhoneDialler at (100,100). Desktop owns this account-dial mode
and the copied destination, so the source pane may close or be replaced while
it runs. Completion resets the route, adds/connects the bank and opens native
bank page 3, Manage Existing Account. The original callback looks up the dialled
account number and establishes remote Name/security before opening that page.
The engine has one account and no remote-security model; only this account-dial
path grants access to its overview. Ordinary bank quick links/map destinations
still report unavailable without changing the current connection. Desktop checks
the connected bank before replacing a bank page. The shared HUD address/map
refresh reflects the connection; remote changes preserve the local pane.

[BankInterface](../scummvm-uplink/engines/uplink/interfaces/finance.h) owns the remote bank menu and
View Account page. The menu shares MenuImages and RemoteInterface's option
layout with PublicServerPage. Five icon/text pairs slide from x=-350/-300 to
x=100/140, with 30-pixel row spacing and durations 200/400/600/800/1000 ms.
Both icon and text activate the same route. Main title is the bank's owner
Uplink, not its full host name. The native choices are View Account, View
Statement, Transfer money, Loans and Done. View Account opens native page 12;
the other destinations 11/7/10/0 report an unavailable page, preserve balances
and retain the menu. Done's native destination is the bank's main menu, which
is outside this account-overview slice. No action claims a transfer, loan change
or account operation succeeded.

View Account shows Account Name, Account No., Balance and Loan on rows
150/175/200/225. Labels are standard themed buttons at x70, width100, height15,
with hover/down callbacks and no release action. Values use passive textbutton
drawing at x190, width200 for the name and 100 otherwise. Account owner is the
accepted registration name, established by Script33 through Person and
BankComputer account construction, not the internal Person name PLAYER.
Loan APR at (300,225), 80x15 is 20% through 3000, 40% through 7000, 70% through
10000 and 100% above 10000; zero loan still shows 20%. This is presentation only.
The OK control at (150,300), 100x15 and Escape return to page 3. Return remains
unassigned. Escape dispatch runs after Desktop's pause gate and declines while
a message box is visible. Both pages are removed on remote replacement/logoff;
read-only navigation writes no profile/session records.

Group 12 adds only the existing UI level-2 bank-page transition log. Local pane
and dial mode/target/completion logs reuse existing diagnostics; account values,
agent text, polling, gradients and redraws are not logged.

All anchors below are retail Linux /Linux/uplink.bin.x86, with project, hash,
language and image base rechecked before this investigation.

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| StatusInterface::Create / Update / MiniTitleDraw / TitleClick | 0x0807ed80 / 0x0807ebe0 / 0x0807f550 / 0x0807f5a0 | Rating/legal/award layout, snapshot/no-op update, heading baseline and close |
| Rating::GetUplinkRatingString(int) / GetNeuromancerRatingString(int) | 0x08166800 / 0x08166790 | Bounds assertions and direct label tables |
| UPLINKRATING / NEUROMANCERRATING | 0x0818fac0 / 0x0818fb60 | Native label pointer/score entries, indices 0..16 and 0..10 |
| FinanceInterface::Create / Update | 0x08068430 / 0x08067af0 | Panel/row registration, integral-second cadence and transient deltas |
| FinanceInterface::DrawAccountButton / DrawAccountsTitle / FinanceInterfaceTextDrawSplit | 0x08068e10 / 0x08068fe0 / 0x08068cf0 | Selected gradient, hover border, underline and column positions |
| FinanceInterface::ClickAccountButton / AfterPhoneDialler | 0x08068aa0 / 0x080687c0 | Current-account dial mode 4, account authentication and page 3 |
| WorldGenerator::GeneratePublicBankServer | 0x08157500 | Company heading, bank pages/options, View Account and next-page 3 |
| AccountScreenInterface::Create / Update / CloseClick / EscapeKeyPressed | 0x0808a4a0 / 0x0808a0a0 / 0x0808ab00 / 0x0808ab70 | Fields/callbacks, polling, APR thresholds and OK/Escape return |
| ScriptLibrary::Script33 / Person::CreateNewAccount / BankComputer::CreateBankAccount | 0x08060ea0 / 0x08164460 / 0x08109500 | Accepted username is the bank-account owner |
| text_draw(int,int,char*,int) | 0x080555c0 | Finance token wrapping and baseline/line spacing |
| text_draw(Button*,bool,bool) / textbutton_draw | 0x08054f10 / 0x080554b0 | Status/finance text preserves the background; account values clear it |

## Installed-software launcher

[SoftwareInterface](../scummvm-uplink/engines/uplink/interfaces/software.cpp) derives from Interface
and belongs to HUD, independently of Desktop's local pane and remote page. HUD's
software button toggles its controls. The component borrows GameSession/Desktop,
owns copied program/version entries and its hover deadline, and uses the existing
lazy MessageBox for unsupported tasks. Local/remote replacement keeps it open;
HUD teardown removes all launcher controls, animations and owned messages.
HUD updates it after the world map and skips that update while paused. Existing
ButtonManager animations continue during pause. Desktop forwards events to the
HUD observer before its pause gate, preserving global release handling.

The native menu has seven rows with category IDs 1/2/3/4/5/6/10: File Utilities,
Hardware Drivers, Security, Crackers, Bypassers, LAN tools and Other. Each starts
at (3,H-90), size100x15, then moves to y=H-192+17*row over
498/415/332/249/166/83/0 ms. At 1024x768 the final top/bottom rows are y576/678.
Category mouse-up is null. Unavailable rows retain normal button drawing and
hover feedback, without a down callback or submenu. Available File Utilities also
has no down callback in this binary; other available categories use the default
click callback. The active category forces highlighted drawing through the
existing themed button renderer. Availability does not use invented grey text.

The native program's Data object stores application type 2 and category at
+0x58. The engine's SessionSoftware contains applications only and does not yet
store arbitrary catalogue metadata. This slice derives categories for the
verified starting titles: File_Copier/File_Deleter are category 1, Tutorial is
category 10. Other categories are empty. An unknown installed title reports
Software catalogue unavailable before registering a partial menu. The mapping is
explicitly bounded to the starting inventory; this group adds no catalogue
loader, purchases or save-format migration. Versions of those titles are read
from the session rather than hardcoded to 1.0.

Hovering an available category immediately opens its program rows at the
category's right edge +2, same y. Rows are 140x15. Inventory is read in ascending
memory-slot order, following the source-model adapter. Native scans sparse
file-array indices, distinct from placements; see the standalone M13c2 mapping.
Each title keeps its first encountered position and highest installed version,
retaining the first copy on ties. Rows initially stack at the anchor; row i moves upward by 17*i
pixels over i*trunc(500/count) ms. The caption is title plus v%1.1f. Hovering
another category replaces these rows; an empty category removes open submenus.
No sorting by title or version is introduced.

Hovering a different program closes the version menu, records that row and
starts a UI-clock deadline. Native x87 FISTP truncates the accurate-time value
to integer milliseconds. Update checks strictly more than 1000 ms, verifies
getcurrentbutton still resolves that row, then opens versions only when at least
two copies of its title are installed. The check is one-shot. Revisiting the
same row does not restart it; another program/category hover is needed.
Versions retain every matching copy in slot order, including duplicates, rather
than sorting or deduplicating by numeric version. They are 120x15, anchored two
pixels to the right of the program row, with the same upward movement rule.
Moving among version rows uses ordinary hover and keeps that menu open.

ButtonManager now distinguishes visible highlight from the native current
control name set by button_highlight. Its public hover helper updates that name,
highlight and tooltip; getCurrentButton resolves the retained name on demand.
Blank-space motion clears visible highlight but leaves the name intact, as does
motion over a passive control. Consequently a pending version menu can open
after such motion. Removing a control makes the lookup null; clear resets the
name. Programmatic highlight, including memory blocks and dialler key animation,
does not change this identity. Native link-row/display and map-connect hover
callbacks delegate to button_highlight; their engine counterparts now reuse
hover instead of duplicating highlight/tooltip work. No platform mouse position
or button-state cache was added.

Native mouse-up over no control closes the launcher. SoftwareInterface reuses
the manager's existing frontmost/inclusive findAt lookup to observe this blank
release, then leaves normal dispatch to clear pressed state. Release over any
registered control, including passive labels, keeps the menu unless that
control's action closes it. There is no new Escape, outside-down or generic
click-outside dismissal. Remote keyboard bindings retain their own behavior.

Program drawing reuses Button::drawBackground and the theme's normal/hover/
clicked palette. Title baseline is (x+5,y+3+h/2). Version text, including its
leading space, starts at (x+w-30,same baseline). The native renderer adds no row
scissor, so text is clipped to the screen, not the button. Existing Fonts draw
into a reusable RGBA surface; ManagedSurface applies 0.85 opacity, or full opacity
for hovered/pressed rows and the retained program anchor. Only the text stays
opaque for the retained anchor; its background uses actual hover/press state.
Category drawing uses the existing centered themed-button path.

Opening the main, program or version menu plays sounds/softwaremenu.wav through
the existing AudioManager cache/WAV decoder/mixer. Repeated hover within the
same category does not reopen it or replay the effect. Closing does not play
that sound. The asset joins startup's existing effect preload, now 18 entries.
No new decoder, mixer voice pool, font, gradient or platform-input service exists.

Selection parses the displayed one-decimal version and checks it against a live
installed title/version, matching the native equality check. A removed or
nonmatching rounded version closes the launcher without starting a task. For a
match the native calls TaskManager::RunSoftware, plays runsoftware.wav and closes
the menu. Task execution is outside this milestone: the engine closes the menu
and shows Software unavailable with the selected title/version. It does not
create a task, modify inventory or play the post-run sound. Browsing and
selection write no profile/session records. Explicit logoff remains the save
boundary. UI level 2 logs opening/closing, category ID and entry counts only;
there are no per-frame, timer-step, draw or caption-value diagnostics.

All anchors below are retail Linux /Linux/uplink.bin.x86. Before analysis the
Uplink project, selected program, x86:LE:32:default/gcc, 0x08048000 image base and
imported SHA-256 were rechecked against the reference identity above.

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| HUDInterface::SoftwareClick / Update | 0x0806c780 / 0x0806a710 | Launcher toggle and update after world map |
| SWInterface::Create / Remove / ToggleSoftwareMenu | 0x08080ee0 / 0x08080eb0 / 0x08080760 | Scoped visibility, categories, callbacks, slide timing and open sound |
| SWInterface::HasSoftwareType / HasVersionMenu | 0x0807f810 / 0x0807f770 | Category membership and matching-copy count |
| SWInterface::ToggleSubMenu / ToggleVersionMenu | 0x08080000 / 0x0807f8a0 | Slot scan, highest-version grouping, duplicate versions and row geometry/motion |
| SWInterface::StartMenuItemHighlight / StartMenuItemHighlightUnavailable | 0x08080690 / 0x08080610 | Immediate category transitions and unavailable-row removal |
| SWInterface::SoftwareHighlight / Update | 0x0807fef0 / 0x0807fda0 | Different-row timer, x87 truncation, strict deadline and current-control check |
| SWInterface::StartMenuItemDraw / StartMenuItemDrawUnavailable / SoftwareDraw | 0x08080f30 / 0x08080f10 / 0x08080fb0 | Category selection, palettes, text opacity, baselines and leading-space version pointer |
| SWInterface::SoftwareClick | 0x080812f0 | Displayed-version parse/live equality, task call, run sound and menu close |
| Gateway::GiveStartingSoftware / Data::SetDetails | 0x08113b20 / 0x08111960 | Initial application titles, categories, versions and field assignments |
| mouse / passivemouse / button_highlight / getcurrentbutton | 0x08051640 / 0x08051150 / 0x080538b0 / 0x080521a0 | Blank release, retained current-name semantics and live lookup |
| PhoneDialler::UpdateDisplay | 0x0807cc60 | Programmatic key highlight leaves current control name unchanged |
| MemoryInterface::MemoryBlockHighlight / WorldMapInterface::ConnectMouseMove | 0x0807afa0 / 0x08086de0 | Highlight-only memory behavior versus default map hover |
| LinksScreenInterface::LinkMouseMove / ShowLinkMouseMove | 0x080a0360 / 0x080a0510 | Shared default hover after row/display checks |

## Gateway mail and retained drafts

[EmailInterface and SendMailInterface](../scummvm-uplink/engines/uplink/interfaces/email.cpp)
share Desktop's local-pane slot as native IDs 8 and 11. Desktop::readMail(index)
rejects an absent entry before constructing a reader. EmailInterface owns a
message snapshot and compares its index plus persistent message ID against the
live list before deletion/reply. Update checks that identity immediately and
then at integral UI-second boundaries satisfying last+1<now. These monotonic
OSystem seconds replace native host time() seconds. A shifted/replaced entry
closes the reader. Invalid reply returns after closing instead of continuing
through the native removed-pointer path. No borrowed vector element survives
callback dispatch.

HUD owns one hud_message index control for each session message, including
previously opened mail; there is no read/unread model. Icons start at (222,H-41),
24x24, moving over 1000ms to (W-30-index*30,H-41). New icons request
sounds/newmail.wav through the existing AudioManager. Existing slots do not
move after deletion; excess trailing controls are removed. Hover formats the
native subject/sender tooltip and uses the shared hover handler. Clicking the
selected icon closes the local pane; another opens its reader. A stale
notification warns once and removes its control. The reader's virtual
selectsHUDButton identifies its slot, allowing HUD's existing normal/clicked
image swap to render selection without another cached selector state. HUD
refreshes notifications with its normal unpaused updates and initial create.

Standalone **M11a2b** implements these notification rows in HudNotifications and
HudNotificationsView, with selected desktop.notifications Lua duration/open/close
policy and localized hover. Callbacks and pending requests validate index plus
persisted ID; slot compaction rebinds ownership without moving retained mail icons.
The consumer must prepare an actual pane before acknowledging selection. No reader,
mission detail, new-mail sound, desktop publication or persistence consumer is added.
See [notification evidence](docs/evidence/hud-notifications.md) and the
[pack contract](docs/CONTENT_PACKS.md#implemented-m11a2b-hud-notifications). Other
claims in this section continue to describe the ScummVM source engine.

At 1024x768 both mail panels are (725,187), 296x534. EMAIL title is (728,190),
289x15. Passive From/Date/Subject boxes are (728,210),289x30;
(728,245),289x15; and (728,265),289x30. Their captions reveal over 100ms.
GameDate::getShortString formats HH:MM, D-M-Y with two-digit time and unpadded
day/month. Body outer bounds are (728,300),289x398. Text occupies the left
273 pixels and the existing scrollbar occupies the rightmost 15, separated
by one pixel. Close/Reply/Delete are 95x15 at x728/825/922,y703.
Close/title preserves mail; valid Delete removes only the captured entry.
Body text appends native Links included and Codes included sections. Links
retain list order, codes sort by address like native BTree traversal. Host
names come from SessionHost::name, matching Computer::SetName's +0x14 field.
Unknown addresses are marked (Invalid). For an invalid code the engine uses
that code's address, avoiding native code that indexes the separate links list.
Incoming data attachments are not in the current session schema and are not
fabricated.

Reply opens the composer, animates To to the sender over 1ms, Subject to
RE your email at the existing 50ms/byte default, and body to
RE your email followed by the quoted subject and two newlines over 1000ms.
The existing attachment selection is retained. Body contents are copied before
the callback replaces the reader; only retained manager/Desktop references
are used afterwards. Closing during a reveal stores the visible prefix,
matching native Remove's caption snapshot.

SEND MAIL uses the same title/panel. To/Subject labels are (728,210),50x15 and
(728,230),50x40; fields are (780,210),237x15 and (780,230),237x40. To label opens
the address book; Subject label is passive. Body outer bounds are
(728,275),289x403; file control is (728,683),289x15. Close/Clear/Send use the
reader's footer positions. Text fields have hover focus, byte append/backspace,
Escape clear and Tab cycling in To/Subject/body order. Return first offers the
remote page its binding and appends newline when declined; there is no local
Return-to-Send binding. To/Subject use native textbox_draw's gradient, shared
wrapped/clipped text drawing and DefaultText hover border with the existing
blinking underscore. ScrollText intentionally has no underscore, like native
draw_stextbox. The new Button::kTextBox and themed-background helper are
engine-local and reuse the established gradient/font/pixel conversion paths.

SessionState::draft owns retained text and selected attachment slot. The local
storeState hook snapshots visible fields before pane replacement/clear;
MenuController calls Desktop::storeState before saving a successful logoff.
Failed logoff leaves the composer and draft live. A freshly empty engine draft
uses empty strings rather than native Message's initial single spaces; Clear
sets all three visible fields to native single spaces, cancels their reveals
and removes the attachment. Draft text remains session-backed after later close
and serialization. Editing is bounded to the existing save-format limits of
127 bytes for To/Subject and 32768 for body; the original editor is unbounded.
No schema or version change is needed.

To toggles 140x15 contact rows at (To.x-150,To.y), moving down 20 pixels per
mission index over index*trunc(500/count)ms. Mission order and duplicates are
retained. Choosing a contact animates To with the default byte delay and closes
the list. File toggles 120x15 rows at (file.x-130,file.y), moving up 17 pixels
per file over the same duration rule. Gateway inventory is sorted by slot for
this view; duplicate titles/versions remain. Choosing a title selects the first
matching current file in slot order, then closes the list and refreshes
File: <title>. This is a source adapter; native uses separate file-array indices.
Both pickers may coexist;
view destruction removes their controls/animations. Empty lists show No contacts
or No files. This stores attachment metadata only; no Data copy/transfer or
software task runs. Send presents an explicit unavailable dialog and keeps the
current fields and selection. No mail/world outcome or success sound is invented.

[ScrollText](../scummvm-uplink/engines/uplink/scroll_text.cpp) composes the existing ScrollBar,
borrowing Interface for scoped registration. It wraps through Fonts, caches
caption/lines, and draws into a ManagedSurface restricted to the text rectangle.
Baselines start at left+10,top+10, then advance 15 pixels; the inclusive final
line follows draw_stextbox and is clipped. Hover/press border uses the selected
button palette's B colour. Scrollbar window size is outer height/15. Read-only
range uses native wrapping at outer width plus two lines when text exceeds four
bytes and that count exceeds three, otherwise 15. Initial wrapping occurs at first draw when fonts are
available, before the later-registered scrollbar draws. Editable range follows
current text wrapping at actual text width plus two lines, recalculated only on
caption changes, so long typed drafts remain accessible. Native create_stextbox
fixes its range at creation; this dynamic editable range is an engine policy
difference. Shrinking text clamps through the existing scrollbar. ScrollText
forwards drag/release observation; hit edges, press/hover, release callbacks,
button sounds and cursor state remain shared services. No Common changes.

UI level 2 logs only opened message indices and deleted index/IDs. Message
captions, sender/recipient contents and entered text are never logged.

| Native anchor, retail Linux /Linux/uplink.bin.x86 | Address | Examined contract |
| --- | --- | --- |
| HUDInterface::Update / EmailClick / EmailHighlight / MoveSelecter | 0x0806a710 / 0x0806bf90 / 0x0806c530 / 0x0806b990 | Notification slots, movement, sound, tooltip and selected-icon routing |
| EmailInterface::Create / SetMessage / Update | 0x08065af0 / 0x08065a60 / 0x080658a0 | Reader geometry, body sections, pointer snapshot and strict integral-second poll |
| EmailInterface::EmailClose / TitleClick / EmailDelete / EmailReply | 0x08065950 / 0x08065990 / 0x08066670 / 0x080667c0 | Store/delete distinction, identity guards, reply text/durations and retained draft attachment |
| SendMailInterface::Create / Update / Remove | 0x0807da30 / 0x0807d880 / 0x0807e7d0 | Composer geometry, global Message refresh and visible-caption snapshot |
| SendMailInterface::ClearClick / SendClick / TitleClick | 0x0807d7b0 / 0x0807dee0 / 0x0807e050 | Single-space defaults, native dispatch boundary and close |
| SendMailInterface::ToggleAddressBook / AddressClick / ToClick | 0x0807e090 / 0x0807e370 / 0x0807e3b0 | Mission-order contact rows, movement and animated To |
| SendMailInterface::ToggleFileList / FileClick / AttachFileClick | 0x0807e3e0 / 0x0807e960 / 0x0807e990 | Slot-order file rows, title lookup, retained fields/attachment and dismissal |
| create_stextbox / draw_stextbox / stextbox_scroll / remove_stextbox | 0x08054d30 / 0x08054920 / 0x08052b70 / 0x08052c00 | Body/scrollbar split, text clipping/gradient/border, fixed range and teardown |
| textbox_draw / textbutton_keypress / keyboard | 0x080551e0 / 0x08054280 / 0x08050e80 | Header/field visuals, byte edits, hover focus, Tab and remote Return/Escape priority |
| Date::GetShortString / Computer::SetName | 0x08121b40 / 0x0810b400 | Date format and full host-name field used by body sections |

## Gateway OS download and boot

[GatewayBootInterface](../scummvm-uplink/engines/uplink/interfaces/gateway_boot.cpp) derives from
RemoteInterface. It owns only the temporary view and borrows MainMenu, GameSession
and Profiles. Creation registers the blank dialog-screen marker and space-valued
native title/subtitle, plus the existing engine-only Return to login navigation.
A 100-ms timer starts the download; timer callbacks run only after their deadline,
matching GciMainLoop's strict comparison. Each update executes one due step and
schedules the next relative to the current UI time, without catch-up loops or
world-speed dependence. Native timers precede idle animation updates; MainMenu
update likewise precedes ButtonManager update in the existing engine loop.

The download uses these native controls:

| Control | Rectangle | Presentation |
| --- | --- | --- |
| downloadingUOS_title | (180,180), 300x20 | Downloading UPLINK Operating System..., passive text |
| downloadingUOS | (190,210), initially 0x15 | Standard themed button, resized to 200x15 over 5000 ms |
| downloadingUOS_prog | (150,210), 40x15 | Initially empty caption and 0 % tooltip, passive text |
| downloadingUOS_current | (190,230), 300x15 | Initially a space, passive package caption |

Every 100 ms Script40 samples the previously updated integer bar width. Percent
truncates width*100/200, equivalent here to width/2. The eighteen recovered
package captions follow native thresholds; Global communications spans 60..74%,
and reaching 100% retains the last sampled package caption. Sampling
100% schedules the first check 500 ms later. Progress polling does not resize the
bar itself, and a late frame may skip package captions just as the native timer
and animation order permits. Source disassembly at 0x0805ff83..0x0805ffad confirms
the float expression and truncating x87 conversion.

The first check removes all four download controls. Fourteen lines then appear
one at a time at (20,130 + 20*i), size 400x15. Each subsequent line adds [OK] for
the previous line at (450,130 + 20*(i-1)), size 30x15. Original capitalization,
spelling and the literal CPU/modem/memory claims are retained; they do not alter
the actual session hardware. Each new line plays done.wav once through the
existing WAV cache/mixer. Native SgPlaySound's third boolean is unused and does
not request a loop. Check callbacks use 250 ms; after line 13, one callback only
schedules Script42 for another 250 ms. There is no syscheckUOS_OK_13.

At that entry boundary the view sets bootComplete, saves through GameSession,
removes check controls and emits kGatewayBooted once. MenuController consumes
that request by closing MainMenu and entering Desktop gateway page 6. Native
HUD construction at desktop entry creates the map, toolbar and then header;
local-pane selection is transient and clears with Desktop. Failed saves roll the
live flag back, retain the check rows and show the existing Error box with engine-only Retry at
(300,430), size 100x20. Retry/Return repeats only persistence, without replaying
checks or sounds; there is no per-frame retry. The alternating-record contract
still applies if finalize and cleanup both fail: reload may recover valid new
bytes even though the caller received an error. Native boot has no save-error UI;
this is the engine-owned persistence boundary.

Return does nothing during ordinary download/check phases. Return to login,
New User, quit and teardown cancel pending timers/resizes through view ownership.
No elapsed boot phase is serialized. An unfinished agent restarts the sequence
on selection, while a saved bootComplete agent skips it. Initial session values
and onboarding records are not reconstructed or changed by boot. Main music is
left with the existing AudioManager policy. Boot plays done.wav; map route edits
play addlink.wav. The shared cache contains seventeen startup effects.
No additional decoder or audio owner exists.

| Native anchor, retail Linux /Linux/uplink.bin.x86 | Address | Contract |
| --- | --- | --- |
| ScriptLibrary::Script36 / Script40 | 0x08060500 / 0x0805ff50 | Blank page 5, initial delay, progress and package polling |
| ScriptLibrary::Script41 / Script42 | 0x0805f470 / 0x0805fd80 | Check/OK ordering, sound, two final delays and local/page-6 handoff |
| WorldGenerator::GenerateLocalMachine / ComputerScreen constructor | 0x081557a0 / 0x0810c9e0 | Empty page-5 widgets and space-valued default headings |
| DialogScreenInterface::Create | 0x08097a80 | Marker and passive heading registration |
| EclRegisterResize / EclRegisterAnimation | 0x08178810 / 0x08178450 | Size snapshot, velocities and unchanged origin |
| EclUpdateAllAnimations | 0x08178a20 | Shared queue, size truncation and completion/cancellation behavior |
| GciTimerFunc / GciMainLoop / idle | 0x08176570 / 0x08176200 / 0x08050d10 | Current-time deadlines, strict dispatch before animation/audio/game updates |
| SgPlaySound | 0x08173680 | Cached one-shot sound, unused third boolean |

### Standalone M9c2a mapping

The ScummVM behavior above remains the source reference. Standalone
[GatewayBoot](src/ui/gateway_boot.h) now owns the transient view, selected VM,
strict due timer and float32-velocity resize. Base 0.21.0/runtime v21 map recovered
Script36/40/41/42 policy to `org.hackerelite.base:session.boot`, start/advance() -> nil,
null persisted state and gateway-boot-v1. The script owns thresholds, delays,
check ordering and catalog keys; `boot.*` owns the native strings and typed percent.
The default rule uses the same selected hosts as custom providers.

Timer polling precedes resize, one step per update. Default geometry and fourteen
rows retain prior-row OK ordering and the two final delays. Completion emits one
intent and retains rows until an engine-owned save succeeds. This slice does not
save bootComplete, install the prepared session, route the frontend or enter
Desktop. done.wav remains M10. Cancellation/error stops pending work; provider
errors discard staged changes and preserve the last accepted frame. See
[boot evidence](docs/evidence/gateway-boot.md),
[pack API](docs/CONTENT_PACKS.md#implemented-m9c2a-gateway-boot) and the
[source comparison](docs/source-revisions/2026-11-03-gateway-boot.json).

### Standalone M9c2b frontend mapping

[Frontend](src/app/frontend.h) now owns the stable GameSession and retained
SessionOpening through checked connection completion and entry into selected boot.
It prepares the VM/view and unpresented first frame, publishes a checked session,
then transfers prebuilt owners. The new-world factory runs only for absent records;
restore performs no mask/seed/startup rules. Startup failure retains the accepted
connection and explicit Retry without replaying acknowledgement or rewriting the
connected checkpoint. UI time is rebased after preparation/publication.

The boot intent currently keeps rows and saved bootComplete=false with explicit
desktop-unavailable feedback. Script42's local-interface/page-6 entry and the source
controller's kGatewayBooted branch require a real desktop owner before completion
can be persisted. A restored bootComplete state is left unchanged and rejected
until then. Login restoration routing is next; clock/autosave/logoff and done.wav
remain separate slices. Base 0.21.0/runtime v21 and wire versions remain fixed.
See [startup evidence](docs/evidence/session-startup.md),
[pack contract](docs/CONTENT_PACKS.md#implemented-m9c2b-frontend-session-startup) and
[three-path comparison](docs/source-revisions/2026-11-03-session-startup.json).

### Standalone M11a3c desktop and M9c2c completion mapping

[Desktop](src/app/desktop.h) now composes the prepared HUD/map and selected remote
page. Fresh native Script42/HUD/Interface/Game reads establish local-before-remote
entry and header/notification update dependencies. GenerateLocalMachine and dialog
callbacks prove page 6 Started -> page 7 Setup -> page 0 Links; Script43 requests
Tutorial before the next page. Default `desktop.navigation` Lua owns those
transitions and catalog keys. Tutorial execution and other destinations remain
explicitly unavailable. C++ supplies typed layout, shared input/overlays and state
integrity. The clock runs once in Frontend before UI; each event dispatches the
shared manager once. Positive speed keeps the app loop awake; UI motion can finish
while paused.

SessionCompletion prepares a bootComplete copy and captures original state/revision.
Frontend preflights Desktop and its first frame, saves, then transfers owners with
no Lua/allocation. Failure retains boot rows/candidate/prepared destination for
explicit retry without regenerating the world. Logoff preflights login and saves
a disconnected copy before retiring the session. Native HUD::CloseGame performs
an unchecked save; this stronger failure boundary follows the source controller's
supported contract. It does not adopt native audio, autosave, quit-time saves or
world/task simulation. Booted login restoration remains M7c3b.

Base 0.29.0/runtime v29 add desktop-navigation-v1; wire/API versions and pins remain
fixed. v28 gameplay records reject unchanged. See the [native/source evidence](docs/evidence/desktop.md),
[pack API](docs/CONTENT_PACKS.md#implemented-m11a3c-desktop-navigation) and
[seven-path comparison](docs/source-revisions/2026-11-04-desktop.json). Earlier
component checkpoints above remain historical; they now share this owner.

### Standalone M7c3b booted restoration mapping

[Frontend](src/app/frontend.h) now prepares completed restored state into Desktop
before replacing login or connection. Entry::Restored invokes the existing selected
desktop.navigation start("login"); default page 3 acknowledges Log on complete and
opens Links. Ordinary native App::LoadGame at 0x0804de90 disconnects/resets before
RunNewLocation/RunScreen(3). GenerateLocalMachine at 0x081557a0 defines that page;
ProceedClick at 0x080eaf30 reads Name without Code authentication. Native special
upgrade/dead-agent branches and world import remain outside the supported model.

SessionOpening restores before generation and rechecks saved canonical state before
publication. Entry normalizes active route/connection only, preserves supported
state and writes no record. Missing assets, failed selected start or stale storage
retain login/fields/candidate for explicit retry. New User or another agent retires
pending ownership. Existing checked logoff saves before owner retirement.
Base 0.29.0/runtime v29 and all wire/API/pins remain unchanged. See
[evidence](docs/evidence/booted-restore.md), the [pack API](docs/CONTENT_PACKS.md#implemented-m7c3b-booted-restoration)
and [four-path source comparison](docs/source-revisions/2026-11-04-booted-restore.json).

### Standalone M9e1 autosave mapping

Fresh native Game::Update at 0x0805ab80 checks time() after the speed-gated world/
view/interface work. It calls App::SaveGame at 0x0804d880 after strictly more than
60 seconds, then refreshes the boundary after the attempt, including failure.
App::SaveGame skips NEWAGENT and has open/copy failure returns. Native unchecked
world persistence is not the standalone format or error contract.

[SessionAutosave](src/game/session_autosave.h) maps timing to selected
org.hackerelite.base:session.autosave, due(integer)->boolean with no hosts or saved
locals. Default Lua owns elapsed > 60. Frontend checks after UI and saves through
existing checked storage, independently of speed and modal state. Failure retains
live state; the next interval can retry. A failed provider stops with visible
feedback and no fallback. Idle SDL timed wakes service paused autosave.

In-session saves advance generation without retiring live views. Pending boot
completion permits only that transport change while retaining semantic/revision
freshness and storage checks. Base 0.30.0/runtime v30 change gameplay identity;
wire/API/pins remain fixed. Monotonic ticks, wrap handling and queued failure UI are
standalone conventions. See [evidence](docs/evidence/session-autosave.md), the
[pack API](docs/CONTENT_PACKS.md#implemented-m9e1-session-autosave) and
[three-path comparison](docs/source-revisions/2026-11-04-session-autosave.json).

### Standalone M9e2 save-and-quit mapping

Fresh specialkeyboard at 0x08050d70 proves special key 12 saves a running game and
then calls App::Close at 0x0804d5b0. The source SAVEQUIT mapping explicitly binds
F12. It is save-and-quit, not a save-only shortcut. App::SaveGame at 0x0804d880 has
unchecked open/copy failures; native Close sets the closed flag before teardown.
App::Update at 0x0804dad0 and Script51 at 0x0805e770 also save on special end-game/
return paths; those unsupported world-state branches are not migrated by this slice.

Frontend::requestClose now saves active supported state before accepting F12,
SDL quit/window close or selected login Exit. Failed writes retain live owners and
queue localizable feedback for another explicit quit attempt. No-state close writes
nothing, and unpublished candidates are never saved. Accepted close blocks further
dispatch before RAII teardown. This strengthens native unchecked close according to
the source controller's prepareExit contract. Input repeats/releases/foreign windows
are excluded by the SDL adapter. Logoff retains its separate disconnected-copy save.
No new Lua behavior/host is introduced; base 0.30.0/runtime v30 and wire/API/pins stay
fixed. See [evidence](docs/evidence/session-exit.md), the
[pack guide](docs/CONTENT_PACKS.md#implemented-m9e2-checked-shutdown) and
[four-path source record](docs/source-revisions/2026-11-04-session-exit.json).

### Standalone M8c1 first-time preference transport

Fresh Options::CreateDefaultOptions at 0x080fb980 proves absent game_firsttime is
seeded from ListExistingGames: true for an empty roster, false otherwise. It also
seeds missing game_version. Run_MainMenu at 0x080fda70 uses the flag for current
version 155, enters screen 3 and schedules Script30 after 2000 ms; otherwise it
handles the patch path or enters login. NewGameClick at 0x080ec110 sets true before
loading. Script42 at 0x0805fd80 clears false after local HUD construction and before
remote page 6. The roster scan belongs to absent-option creation; later startup
uses the saved flag.

Standalone Preferences now transports only the flag through a bounded, checked
application-owned JSON record and an installed asset-free probe. No native options
file/backend is imported. The source controller's target-owned writes and explicit
Return/resume clears remain reference policy; standalone startup selection and
transition writes remain M8c2. There is no active routing/default rule in this slice,
no new script host and no v30 save-identity change. See
[evidence](docs/evidence/firsttime-preferences.md) and the
[two-path source record](docs/source-revisions/2026-11-04-firsttime-preferences.json).

### Standalone M8c2 startup selection and transitions

Fresh read-only Options::CreateDefaultOptions 0x080fb980, Run_MainMenu 0x080fda70,
NewGameClick 0x080ec110 and Script42 0x0805fd80 retain the M8c1 findings: absent
flags bootstrap from existing games; saved flags select startup for version 155;
New User sets true; Script42 clears after HUD creation. No native options-file
or patch/Script45 conversion is implemented.

Standalone selected onboarding.startup now owns choose(saved,count) and after(event)
without hosts. Default transition mapping also retains the source controller's
explicit Return/resume/connected/logoff clears. Main uses SDL's application directory
or an explicit preferences directory; direct login can bypass startup selection.
Writes follow successful destination publication. Failure preserves the committed
world/screen and offers a settings-only retry, without a cross-file transaction or
replaying session creation. Startup read/scan/provider errors retain login and wait
for explicit retry. Default/provider error paths never silently fall back.
Base 0.31.0/runtime v31 reject earlier gameplay records unchanged. See
[evidence](docs/evidence/startup-routing.md), the
[pack contract](docs/CONTENT_PACKS.md#implemented-m8c2-startup-routing) and
[two-path source record](docs/source-revisions/2026-11-04-startup-routing.json).

### Standalone M8/M9 local acceptance audit

The [requirement audit](docs/evidence/onboarding-session-audit.md) maps the plan's
onboarding/session contracts to the existing native/source evidence and standalone
checks. A second frontend process now restores UI-generated selected and booted
records with the generation mask absent, preserving profile/session bytes and
full saved state. No native finding, game rule, format or runtime contract changes.
The local acceptance covers the source model and engine-created saves; it does
not claim native save conversion, persistent Lua mission state, audio or other
platform execution.

## Sound effects

ButtonManager borrows AudioManager and requests sounds/mouseclick.wav from
press(), after setting pressed state. Repeated presses still play. Hover,
release, Tab, Return and typing add no mouse-click sounds. Programmatic dialler
highlights request the digit sound explicitly and do not synthesize presses.
Existing default mouse-down handlers on dialler keys still play the mouse click.

AudioManager preloads sixteen named WAVs through Resources: mouseclick,
newmail, newmailreverse, ringout, phonepickup, done, close and digits 1 through 9. One summary reports loaded
and unavailable counts. Missing effects do not stop animation or produce a
per-frame retry loop. loadSound(name, stream) copies bytes into an owned shared
array, validates them through Audio::makeWAVStream and replaces a cache entry
only after success. Invalid replacements leave the existing entry and voices
unchanged. playSound creates a shared-decoder stream with its own cursor over
those immutable bytes and transfers that stream to the mixer. The cache holds
WAV bytes and parses the header per play; native SgPlaySound caches decoded
Mix_Chunk data. No WAV parser, resampler or mixing implementation is duplicated.

Clicks, dial tones and connection effects use one pool of fifteen voices. Each
voice retains its sample array, keeping borrowed MemoryReadStream bytes alive
through cache growth. A successful replacement stops only voices retaining that
entry's previous array; unrelated effects and music continue. Pool exhaustion
skips the new effect. Natural completion frees the stream through the mixer;
the voice can retain its shared data until reuse or teardown. Destruction stops
music and then all owned effect handles before releasing voice/cache references.
Native allocates sixteen SFX channels and reserves one; no extra pool is added
for onboarding or individual assets.

All effects use kSFXSoundType, independent cursors, no unique sound ID, balance
zero and channel volume 64/255, the nearest API representation of native
Mix_VolumeChunk's 32/128. ScummVM's SFX volume/mute applies to every active effect;
music volume remains separate. An unready mixer or uncached effect skips playback.
The existing backend owns the audio device. Native SgPlaySound's bool argument is
unused in this binary, and all examined calls play once, including ringout.wav.

The retail mouse click is 1028 bytes, with 834 unsigned 8-bit mono samples at
22050 Hz and SHA-256
58ed9e9cb6ae82404c5e66ccea8060394e67a4877edfedf728b7a8d4fe8c9737
in both resource sets. The thirteen onboarding effects are also 22050-Hz mono; newmail, newmailreverse
and digit WAVs use signed 16-bit samples, ringout and phonepickup use 8-bit PCM.
Retail files 1/7, 2/8 and 3/9 are byte-identical within both sets. Cache keys remain
separate, matching native filename lookup; runtime validation uses key and buffer
identity as well as hashes rather than assuming each digit has unique bytes.
newmailreverse.wav is 40702 bytes, mono signed 16-bit PCM at 22050 Hz and has
SHA-256 51a0a9899c8adfd508ca397b1efd6a7f1f81e4caee71ea34f5f83b3f285e61b8
in both resource sets.

Native evidence is Linux button_click 0x08053840, SgPlaySound 0x08173680,
SgInitialise 0x081737a0 and SgShutdown 0x08173770. They establish press-triggered
clicks, filename caching, quarter sample volume, zero loops and the shared channel
budget. Script31/Script92/Script32 at 0x080609d0/0x0805cc80/0x0805fce0 place the
server-arrival, ringout and pickup effects. PhoneDialler::UpdateDisplay at
0x0807cc60 selects sounds/1.wav through sounds/9.wav.

## Tracker music

makeUN05Stream checks the UN05 signature with a big-endian stream read and MKTAG,
rewinds the owned or borrowed input to zero, and delegates decoding and sample
rendering to Audio::makeUniversalTrackerStream. Rejected headers, seek failures
and stream errors dispose input only when requested. The shared player retains
the resource stream and frees owned input on destruction or decode failure.
The UN05 factory shares audio.cpp with AudioManager and remains independent of
playlist state. No UNI header/instrument/pattern/sample parser, tracker effects,
resampler or second mixer is implemented in the engine. The factory is independent of resource
lookup and requires the running OSystem's mixer for the shared player output rate.

The MikMod branch of ScummVM's shared player registers only IT. The engine
queries MikMod_InfoLoader, registering IT for an empty loader list and appending
UNI when its identifier is absent. This also handles a prior shared-player
session that registered only IT. The library's registrations survive engine
reloads and MikMod_Exit, so an engine-local static flag cannot represent their
lifetime. UNI remains after IT in the registration list. In libmikmod 3.3.14,
MikMod_RegisterLoader only skips a loader when its next pointer is set; the shared
player attempts IT registration on every stream construction. Leaving IT last
would link it to itself on a later load. MikMod_RegisterAllLoaders appends entries
without duplicate checks, so using it after a prior IT-only session would also
create a cycle. The factory uses the individual loader API and the library's
reported UNI identifier without changing the shared player or MikMod. The UNI
loader supports the retail UN05 format; details are in the upstream [UNI loader](https://raw.githubusercontent.com/sezero/mikmod/libmikmod-3.3.14/libmikmod/loaders/load_uni.c)
and [loader registration](https://raw.githubusercontent.com/sezero/mikmod/libmikmod-3.3.14/libmikmod/playercode/mloader.c).

AudioManager::playMusic explicitly stops its old music channel before opening or
decoding a replacement, matching SgPlayMod. MikMod uses global player state;
constructing two module streams concurrently would replace that state. A failed
open/decode leaves the old music stopped and returns Common::Error. An unready
mixer also returns an error. The shared player uses its no-sound software driver;
PCM reaches ScummVM's kMusicSoundType through the existing mixer. The service
transfers the decoded stream into Audio::makeLoopingAudioStream with loop count
zero, which repeats indefinitely, matching native Mix_PlayMusic's -1 loop count.
The caller supplies the channel volume. ScummVM music volume/mute remains applied
by the mixer. AudioManager supplies the native menu gain and playlist requests.
stopMusic stops only the owned music handle; manager destruction also stops owned
effect voices. Mixer stream destruction releases the shared module and its input
before another module loads.
Click/effect channels remain independent. Login now requests automatic main
playlist playback through AudioManager.

Linux and macOS music.dat members are byte-identical for all six tracks, with no
patch overrides. Current MikMod loads the following module geometry:

| Member | Bytes | Channels | Patterns | Instruments/samples |
| --- | ---: | ---: | ---: | ---: |
| music/a94final.uni | 353825 | 9 | 33 | 33/33 |
| music/bluevalley.uni | 500992 | 16 | 99 | 31/31 |
| music/myst2.uni | 643297 | 12 | 54 | 38/38 |
| music/mystique.uni | 411652 | 10 | 26 | 32/32 |
| music/serenity.uni | 249963 | 14 | 12 | 36/36 |
| music/symphonic.uni | 110951 | 4 | 25 | 31/31 |

Linux x86 anchors rechecked for this slice are SgPlayMod 0x08173630, which stops,
loads, sets musicVol and requests indefinite playback, and SgStopMod 0x081735c0,
which halts and frees the current module. Init_Music 0x080fdff0 registers the six
main tracks and sets playerVolume to 20. ScummVM's low-level stream is now
used by AudioManager for the main playlist request/update behavior below.

## Menu music policy

AudioManager implements the main login playlist only through requestMainMusic,
setMusicEnabled and updateMusic. Its fixed order is bluevalley,
serenity, mystique, a94final, symphonic and myst2, all under music/ with the .uni
extension. Native Init_Music adds these in that order; LList<char*>::PutData calls
PutDataAtEnd. The first request starts index zero. Re-requesting main while it is
already selected preserves both the current index and the mixer handle, including
after an abnormal stop has advanced to a later song. MainMenu forwards requests
from LoginInterface::create, Proceed/Return and New User. Options and retirement
do not request a playlist.

Requests record intent; update starts a track before the first draw and later
runs after caption updates. AudioManager::isMusicFinished matches the native initialized
check: an unready mixer returns false, so the pending request waits without
attempting a load. With a ready mixer it reports whether the owned handle is
inactive. A finished or externally stopped track advances to the next entry and
wraps after the sixth. Normal module endings rewind inside the shared infinite
looping stream, so they preserve the playlist index and handle. Re-requesting
main does not restart a stopped track immediately; the idle update advances it,
matching the native current-playlist identity guard.

The native player volume is 20. musicVol 0x081734b0 loads that integer into x87,
divides by float 20, multiplies by double 85.33333333333333 and converts with x87
round-toward-zero enabled. The result is 85 on SDL_mixer's 0..128 scale. The engine
uses channel volume 170, giving the same 85/128 effective gain at full shared
mixer volume. ScummVM music_volume then scales the channel through the mixer;
SFX volume is independent. There is no separate engine volume slider or copied
volume algorithm for unused fade states.

UplinkEngine::syncSoundSettings calls Engine::syncSoundSettings first, preserving
shared volume and global mute handling, then applies music_mute to the music type
and AudioManager's enabled state. The existing music_mute key maps to the native
sound_musicenabled switch; false enables music. Disabling stops music immediately
and resets the song index. Enabling a requested login playlist starts bluevalley
on the next update. Repeated settings synchronization while enabled preserves
playback. Global mute and a zero music slider keep the channel and playlist
running silently; they do not toggle the native music-enabled state. Music-only
disable leaves click playback and SFX mute/volume unchanged.

AudioManager retains login playlist intent while disabled so re-enabling can service
it without recreating the view. This intent is separate from the native string
currentplaylist, which SgPlaylist_Stop clears; the observable disable/enable
sequence still restarts main at its first track. Engine-owned AudioManager
stops its music stream and then its effect voices before releasing cached WAV
bytes. Resources outlives the audio manager, and local MainMenu and controls have
already unwound. Playlist state, click playback and tracker setup share this one
owner in audio.cpp/audio.h; there is no separate menu music controller.

The native SgPlaylist_Play/SgUpdate machinery also supports switching to a
different playlist through a four-second fade. That branch is unreachable in
this login-only milestone and is not modeled with a generic registry or timer.
Future destination/gameplay work must add it from the native contract. Native
failed loads can be retried on later idle passes; this engine instead propagates
the existing Common::Error to stop the run, preventing a frame-by-frame decoder
failure loop. An unready mixer remains a pending, silent request rather than an
error. No native options or original save files are modified.

## Interactive login milestone

The user-scoped milestone is the interactive login view for existing agents.
New User, Options, and Proceed expose requests to their destination screens;
onboarding, Options contents, saved-game loading, and gameplay are separate
work. Native Proceed does not authenticate the Code caption in LoginInterface.
Do not add credential validation to this screen without evidence from the loader.

The following 12 slices define the milestone. All 12 are implemented. Numbering
starts after the existing image-button work. Completed: 12 of 12. Keep these
identifiers stable; agree scope changes with the user before splitting or
renumbering them.
After each slice, report changes, verification and limits, suggest the commit
with the required attribution. For slices 1 through 11, ask
`Proceed with X of 12 (next slice)?`. Slice 12 closes this milestone and pauses
for review; do not invent a thirteenth slice.
Humans review and commit. Update this section and the implemented contracts in
the same slice. Check the affected native caller again before implementation.

| Slice | Scope and completion boundary | Suggested commit subject |
| --- | --- | --- |
| 1 | Menu screen ownership and lifetime. Move existing logo registration into the menu screen lifetime; remove owned buttons when replacing a screen, including during callback dispatch. | `UPLINK: manage menu screen lifetime` |
| 2 | Native text drawing modes. Add title labels, wrapped text, and Name/Code field drawing through shared fonts and clipping. Preserve per-mode offsets, colours, password masking, and state borders. Keyboard editing follows in slice 4. | `UPLINK: render menu text and login fields` |
| 3 | Login layout and image assignment. Register panel, help, fields, Proceed, sidebar icons and labels, roster heading, and version using native geometry and assets. Prepare normal/highlight/pressed images through engine resource helpers. | `UPLINK: lay out the login screen` |
| 4 | Editable buttons. Route byte input to the highlighted editable field, with native Tab, Backspace, Escape, Return and blinking cursor behavior. Verify wrapped/clipped overflow and masked Code input. | `UPLINK: handle login text input` |
| 5 | Caption animations and tooltips. Service native caption changes for help, fields and the bottom tooltip; cancel pending work when buttons/screens disappear. Keep callbacks safe when they remove their owner. | `UPLINK: animate captions and display tooltips` |
| 6 | Existing-agent roster. Enumerate profile filenames without parsing saves, place rows in native order/spacing, and animate the selected name and literal PASSWORD into the fields. Define active/retired storage ownership using ScummVM filesystem/save services. | `UPLINK: list and select existing agents` |
| 7 | Menu message boxes. Render the native blocking background, title, wrapped animated message, and Yes/No or Close buttons. Verify stacking, input blocking and dismissal before file operations. | `UPLINK: add menu message boxes` |
| 8 | Agent retirement. Check roster membership, show native confirmation/error text, copy active profile files to the retirement destination, remove active files only after the required profile copy succeeds, and refresh the roster. Verify on copied fixtures. | `UPLINK: retire agents from the roster` |
| 9 | Login actions. Wire Proceed and Return to the username load request, New User and Options to explicit destination requests, and Exit to engine shutdown. Destination screen implementations remain outside this milestone. | `UPLINK: route login menu actions` |
| 10 | Mouse click audio. Load sounds/mouseclick.wav through Resources and the shared WAV decoder, and play through Audio::Mixer on native mouse-down paths. Preserve overlapping playback and avoid adding hover sounds. | `UPLINK: play menu mouse click sounds` |
| 11 | UN05 music playback. Verify existing shared tracker APIs against the six retail tracks; implement only the missing engine-local format adaptation if required. Establish decoding, sample playback and stream lifetime before playlist policy. | `UPLINK: play Uplink UN05 music` |
| 12 | Menu music policy and final wiring. Implement the main playlist's native start/repeat, enabled state, volume and teardown through the mixer. Exercise the assembled login view, audio and local actions against native/reference evidence. | `UPLINK: wire the menu music playlist` |

Shared input, cursor, fonts, image blitting, streams, WAV decoding and mixing
remain the reuse points. No Common or other shared-code changes are authorized.
UN05 uses the existing MikMod-backed UniversalTracker stream with engine-local
loader registration. The build requires MikMod and enables universaltracker.
AudioManager connects the service to login requests, enabled state, native gain and
finished-track handling. Loading, onboarding and Options contents remain outside
the completed milestone.

### Confirmed login behavior

These findings belong to Linux x86. The supplied macOS screenshot has version
1.6; the Linux login footer is 1.55. Use the screenshot as a visual reference
without transferring its release string or assuming executable parity.

LoginInterface::Create uses scaled anchor positions followed by fixed pixel
offsets and dimensions. Sidebar icons are 32x32, spaced 40 pixels apart; their
text labels are separate buttons with independent hit regions and callbacks.
Retire uses the loadgame image family. The central userid image is 220x120;
Name and Code fields are 147x15. The logo retains its existing geometry.

Title labels use TitleText, font 7 and a baseline of top + 5 + height/2.
Wrapped text starts at left + 10, top + 10 with 15-pixel line spacing and clips
to the button. Name uses this wrapping path over PasswordBoxBackground. Code
draws one asterisk per stored byte over the same background; its requested
font 2 follows the native fallback to default font 5. Native overflow does not
introduce horizontal scrolling or a text-width limit.

Keyboard editing follows the highlighted editable button. Tab cycles the
editable registration order; Backspace removes the final byte and Escape clears
the field. Login Return invokes Proceed before generic newline insertion.
The Name cursor is a blinking appended underscore, participating in wrapping
and clipping; the Code renderer draws only the mask. Do not invent selection,
arrow-key editing, or sticky click focus.

App::ListExistingGames derives names from directory entries containing .usr,
stripping at the first occurrence and preserving enumeration order. Roster rows
start at scaled Y 300 and advance by 18 pixels. UserNameClick requests caption
changes for the chosen name and literal PASSWORD. Default caption-change
duration is 50 ms times the destination byte count. The tooltip occupies a
500x15 button at the bottom left and also uses caption changes.

Proceed reads the username caption, switches to the loading screen, records
the next profile name, and schedules script 91. It does not read the Code field.
Retire checks exact roster membership before opening its confirmation. Native
App::RetireGame attempts to copy both .tmp and .usr to its retirement destination;
only successful .usr copying permits removal of both active files.

button_click plays sounds/mouseclick.wav on mouse down at native sample volume
32/128. button_highlight updates highlight/tooltip state without a sound.
Init_Music adds bluevalley, serenity, mystique, a94final, symphonic and myst2,
in that order, to main. All six retail .uni headers are UN05. Login starts main
when music is enabled; requesting the current playlist does not restart it.
SgPlayMod passes -1 to Mix_PlayMusic, so playlist order alone does not imply
that a finished track will advance rather than repeat. The low-level service
uses an infinite shared looping stream; menu playlist selection remains separate.

### Login evidence anchors

All addresses are in `/Linux/uplink.bin.x86`, checked on 2026-10-25. These
extend the earlier native anchor table; the milestone section identifies which
contracts are implemented and which remain pending.

| Native function | Address | Contract |
| --- | --- | --- |
| LoginInterface::Create | 0x080eb6f0 | Layout, assets, help text, editable registration, version and music request |
| LoginInterface::IsVisible | 0x080ea980 | Presence of newgame guards duplicate screen creation |
| LoginInterface::Remove | 0x080eb1d0 | Removes login controls, roster and message box |
| LoginInterface::LargeTextBoxDraw | 0x080eab70 | Title text placement and font |
| LoginInterface::UserIDButtonDraw | 0x080ead80 | Name field background, text, clipping and border |
| LoginInterface::CodeButtonDraw | 0x080eabc0 | Code field background, masking, clipping and border |
| text_draw | 0x08054f10 | Wrapped text baseline, spacing and blinking Name cursor |
| textbutton_draw | 0x080554b0 | Background, scissor and state border |
| textbutton_keypress | 0x08054280 | Byte editing behavior |
| keyboard | 0x08050e80 | Return interception, Tab and highlighted editable routing |
| EclMakeButtonEditable | 0x08178130 | Editable registration |
| EclIsButtonEditable | 0x08178340 | Live button plus editable-name membership |
| EclMakeButtonUnEditable | 0x081783c0 | Removes the first matching editable registration |
| EclHighlightNextEditableButton | 0x08178270 | Tab traversal and wrap |
| MainMenuScreen::ReturnKeyPressed | 0x080ec8d0 | Default screen declines Return interception |
| GciFallbackDrawText | 0x08176630 | Missing requested font falls back to default font |
| EclRegisterCaptionChange overloads | 0x08178710, 0x08178780 | Caption animation requests and default duration |
| EclRegisterAnimation | 0x08178450 | Target copy, replacement, minimum duration and float byte rate |
| EclUpdateAllAnimations | 0x08178a20 | Prefix count, completion callback order and slot traversal |
| EclRemoveAnimation / EclIsCaptionChangeActive | 0x08177c30, 0x08177d80 | Cancellation without callback and name-based activity |
| EclGetAccurateTime | 0x08177bb0 | Fractional native millisecond clock |
| EclButtonSendToBack | 0x08178190 | Tooltip stacking behind existing controls |
| tooltip_update / tooltip_callback | 0x08052c90, 0x08052070 | Bottom tooltip placement, cached requests and animation replacement |
| idle | 0x08050d10 | Animation update after event polling |
| Options::CreateDefaultOptions | 0x080fb980 | Animations enabled and faster animations disabled by default |
| App::Set | 0x0804e4d0 | Linux HOME-based active, temporary and retired profile roots |
| App::ListExistingGames | 0x0804d160 | First lowercase .usr marker, enumeration order, duplicates and empty-on-open-failure |
| LoginInterface::CreateExistingGames | 0x080eb560 | Roster row geometry and callbacks |
| LoginInterface::UserNameClick | 0x080ea9a0 | Name/PASSWORD caption changes without a focus change |
| LoginInterface::RemoveExistingGames | 0x080eb0c0 | Removes sequentially named roster controls |
| LoginInterface::ProceedClick | 0x080eaf30 | Username-only loading request and script 91 |
| LoginInterface::ReturnKeyPressed | 0x080eb0a0 | Return invokes Proceed |
| LoginInterface::NewGameClick | 0x080ec110 | Onboarding transition and script 30 |
| LoginInterface::OptionsClick | 0x080eaf00 | Options screen request |
| LoginInterface::ExitGameClick | 0x080eaee0 | App::Close request |
| MainMenu::RunScreen | 0x080ec430 | Removes/deletes the old screen before creating the selected destination |
| App::SetNextLoadGame | 0x0804d750 | Owns a copy of the next profile name |
| App::Close | 0x0804d5b0 | Closed flag, ECL reset and application teardown |
| create_yesnomsgbox / create_msgbox | 0x08052280, 0x08052570 | Visibility guard, fixed geometry, registration order and callback defaults |
| isvisible_msgbox / remove_msgbox / closeclick_msgbox | 0x08052180, 0x080521d0, 0x08052270 | Presence-based visibility, fixed-name removal and default dismissal |
| draw_msgboxbackground / draw_msgboxbox | 0x08052080, 0x08052a20 | Invisible mouse blocker; opposed-corner panel quad with PanelBorder |
| EclRegisterDefaultButtonCallbacks / opengl_initialise | 0x081776f0, 0x08051970 | Ordinary buttons use button_draw, null mouse-up, button_click and button_highlight |
| LoginInterface::RetireAgentClick | 0x080eb300 | Roster membership check and confirmation/error choice |
| LoginInterface::RetireAgentMsgboxClick | 0x080ec090 | Retire selected name and refresh roster |
| App::RetireGame | 0x0804d2f0 | Optional .tmp then required .usr copy; .usr success gates both removal attempts |
| CopyFilePlain / RemoveFile | 0x08050390, 0x08050370 | Raw file copying without stream error checks; unlink result |
| button_click / button_highlight | 0x08053840, 0x080538b0 | Click sound on down; highlight/tooltip without hover sound |
| SgPlaySound | 0x08173680 | Cached WAV, volume 32 and one-shot overlapping playback |
| SgInitialise / SgShutdown | 0x081737a0, 0x08173770 | 16 channels with one reserved; halt effects before audio close |
| Init_Music | 0x080fdff0 | Six-track main playlist |
| SgPlaylist_Play / SgPlaylist_NextSong | 0x08173040, 0x08172ea0 | Playlist requests and ordered track selection |
| SgUpdate / idle | 0x08172f40, 0x08050d10 | Finished-track handling after caption animations; other-playlist fade branch |
| musicVol | 0x081734b0 | x87 truncation of playerVolume/20 * double 85.33333333333333; 20 maps to 85/128 |
| SgPlaylist_Stop / GenericOptionsInterface::ChangeOptionValue | 0x08172d80, 0x080e9ca0 | Stop/reset when sound_musicenabled is zero; otherwise request main |
| LList<char*>::PutData | 0x08055eb0 | Appends playlist entries through PutDataAtEnd |
| SgPlayMod / SgStopMod | 0x08173630, 0x081735c0 | Stop prior module, load/set volume/repeat; halt and free current module |

## New User milestone plan

Completed: 10 of 10. This milestone is closed. Its numbering is separate from
the completed 12-group login milestone. The approved boundary is registration,
gateway connection, an engine-owned onboarding profile, resume of supported
stages, and return to a refreshed login roster with selection and retirement.
At the New User checkpoint, the completion screen identified the next unimplemented gameplay
boundary. Full world generation, native save compatibility and playable saves
require a new scope; there is no group 11 in this plan.

After each completed group, report its changes, verification and remaining
limits, suggest an `UPLINK:` commit subject with the required attribution, and
pause with `Proceed with group X of 10 (next group's scope)?`. Humans review,
stage and commit. Group 10 closes this milestone; do not add an eleventh group
without agreeing a new scope. Maintain current contracts elsewhere in this
document as each group lands, and recheck its native callers before editing.

### Confirmed New User flow

The findings below are from `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc,
base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Project/program identity was checked through MCP for this investigation. Source
symbols from that same imported binary locate the qualified methods. Resource
availability was checked separately in the installed Linux and macOS archives;
macOS executable behavior has not been investigated for these screens.

1. LoginInterface::NewGameClick clears the tooltip, sets game_firsttime, runs
   FirstTimeLoadingInterface, and schedules script 30 after 2000 ms. This screen
   initially registers only a blank status caption at (width - 370, height - 30),
   size 370x20; it does not call the menu-logo creation method.
2. Script 30 reveals the public-server connection caption over 1500 ms, then
   schedules script 31. Repeated script 31 calls add the local computer and key,
   wait 800 ms, add the server/lock at the right and move them left over 500 ms,
   wait another 800 ms, then start the dialler for 234.773.0.666.
3. PhoneDialler has nine image keys with default mouse handlers and a number
   caption. UpdateSpecial advances it after an elapsed interval greater than
   109 ms. UpdateDisplay skips bytes outside '1' through '9', highlights the next
   eligible digit, updates the prefix and plays its WAV. Zeroes and punctuation
   are not dialled as individual keys. Completion invokes script 92 for this
   connection, adds the link, reveals the acknowledgement caption over 800 ms,
   plays ringout.wav once, and schedules script 32 after 900 ms.
4. Script 32 calls Game::NewGame before removing the connection controls and
   menu screen. Game::NewGame generates the world, NEWAGENT player, gateway
   starting equipment, initial events, View and Interface. The new player's
   connection targets the public server; RemoteInterface starts on screen 0.
   Interface::Create suppresses the local HUD while game_firsttime is enabled.
5. GenerateUplinkPublicAccessServer defines the server's pages: About us (0),
   public-server menu (1), membership explanation (2), name/password/confirmation
   form (3), gateway-location map (4), gateway explanation (5), connection status
   (6), code-card branch (9), and a later gateway-failure recovery page (10).
   About us has OK -> menu; the menu offers About Us or Register as an Agent.
   Membership has Cancel -> menu and Continue -> form, with Return selecting
   Continue. Registration has Done and Return, without a separate Cancel button.
6. The form title is Uplink Registration, subtitle Create your agent profile.
   Label rows begin at (80,140), (80,170), (80,200); inputs are at x=270 with
   size 170x20. The name initially contains Fill this in; passwords are empty.
   Explanatory text is at (80,270), size 360x100, and Done at (270,400), size
   100x20. These are fixed native coordinates, not login-screen scaled geometry.
   DialogScreenInterface registers plain text editing for the name and its own
   PasswordBoxDraw for passwords. That draw callback clips to the field, clears
   it, draws stars at x+10/y+10 with font 2 and alpha 0.85, then draws the border
   only while highlighted or pressed. Reusing the login Code draw mode unchanged
   would lose this contract.
7. Script 33 copies the name into 64 bytes and each password into 33 bytes,
   explicitly terminating their final bytes. Disassembly confirms these copy
   sizes and terminators: submitted values are at most 63 and 32 bytes. These
   are submission bounds, not editor length limits. Validation first checks the
   current player is NEWAGENT, then the unchanged name placeholder, prohibited
   name characters, reserved names admin/readwrite/readonly, empty password,
   and password equality. Errors use native message boxes. Script 33 has no
   explicit empty-name or existing-profile-filename check; engine storage policy
   must not be described as native validation. Success changes the player handle,
   creates account/record data, starting rating, welcome mail and test mission,
   then runs screen 4. Main-menu Code authentication remains outside this path.
8. NearestGatewayScreenInterface renders the map and eight location controls.
   The binary contains separate ordinary/DEFCON coordinate tables; the chosen
   map controls their positions. Location click updates the player's local-host
   physical location and advances to screen 9. App's code-card flag starts false;
   CodeCardScreenInterface forwards directly to screen 5 when it remains false.
   Model this observed GOG path, rather than presenting a code-card challenge
   solely because its screen definition exists. Options defaults select DEFCON
   unless graphics_defaultworldmap is nonzero, which selects the original map.
9. The gateway explanation describes allocation and the 300-credit monthly
   rental. Done invokes Script34 before switching to status page 6. Script34
   reconstructs the public-server connection and requests a 700-ms disconnect
   caption before its control exists. The caption-registration guard rejects
   that request on this path. It waits 800 ms, removes the link, then waits
   600 ms. Script35 moves
   the server out over 500 ms, reveals the gateway-connection caption over 600 ms,
   waits 1000 ms, replaces the server with gateway art and moves it left over
   500 ms, waits another 1000 ms, then dials 127.0.0.1. Script 93 adds the link,
   reveals the gateway acknowledgement over 700 ms, and waits 3500 ms for script
   36. Script 36 clears these controls, resets the player's connection and enters
   gateway screen 5, then schedules script 40 after 100 ms. Script 40 begins the
   Uplink OS download; scripts 41 onward run boot checks and later desktop work.
10. Registration success does not directly write a small agent-index entry.
    Native App::SaveGame serializes Game, including World, Interface and View,
    encrypts a temporary file, and copies it into the active .usr file. It skips
    NEWAGENT. Five direct callers cover autosave, close, end-game, F12 and
    save-and-return paths, as recorded under onboarding persistence. No immediate
    save is asserted for Script33 or location selection. Run_MainMenu uses version
    and game_firsttime options for startup entry, rather than testing whether
    the roster is empty.

### Proposed implementation groups

These are implementation boundaries, not a requirement to recreate the native
class tree. Keep flow state and its deadlines with the active onboarding owner;
keep reusable button movement with ButtonManager, audio with AudioManager, and
profile streams with Profiles. Reuse existing captions, tooltips, message boxes,
fonts, images, input, clocks, WAV decoding and mixing. Shared-code edits are not
authorized. Each group includes its focused checks and documentation update.

| Group | Scope and completion boundary | Suggested commit subject |
| --- | --- | --- |
| 1 | Complete. Consume New User requests, replace the login screen with the native initial status view, and service screen-owned elapsed-time updates. Preserve safe replacement, quit/launcher handling and teardown of pending work. Only the initial status phase is enabled at this checkpoint. | `UPLINK: enter the New User connection screen` |
| 2 | Complete. Add engine-local button movement and clipped connection-line drawing from Ecl animation semantics. Wire the local computer, key, server and lock reveal/movement stages with explicit caption durations. Verify interpolation, delayed frames, ordering and removal during animation. | `UPLINK: animate the public server connection` |
| 3 | Complete. Implement the visual PhoneDialler, digit filtering, cadence, highlights and completion callback. Extend the existing audio.cpp/audio.h owner to play onboarding WAV effects, sharing its mixer voice limit and lifetime rules with clicks. Wire the public-server acknowledgement and ready-to-show-server handoff. | `UPLINK: dial onboarding connections and play their sounds` |
| 4 | Complete. Add the native About us page, public-server menu and membership explanation with their text, titles, tooltips, button placement, OK/Cancel/Continue and Return routes. Build only the dialog/menu behavior exercised here, using existing buttons and message boxes. | `UPLINK: present the public server registration pages` |
| 5 | Complete. Add the agent form's labels, name, password, confirmation, explanatory text and Done control. Implement the distinct password draw style and required title styles through existing fonts/clipping; reuse byte editing, traversal and tooltip handling. Verify long names and masked overflow. | `UPLINK: render and edit the agent registration form` |
| 6 | Complete. Route Done and Return through native submission bounds and validation order/messages. Keep an owned registration result for later stages; errors preserve editable state and success cannot register twice. Gameplay account/mail/mission creation remains a documented handoff. | `UPLINK: validate new agent registration` |
| 7 | Complete. Add the native gateway-location map, eight points and labels, help animation, hover/click behavior, selected-location state and forward request. Use each map's native coordinate table and the verified GOG code-card bypass. Decode the default map's LZW/predicted RGBA TIFF and reuse shared bilinear scaling. | `UPLINK: select a new agent gateway location` |
| 8 | Complete. Create/read a versioned engine-owned onboarding profile through SaveFileManager in the agreed target namespace. Preserve registration, selected gateway and stage; distinguish onboarding records from opaque native saves, reject collisions before writes, and report failures with retry/cleanup behavior. Verify round trips and failed writes without modifying original profiles. | `UPLINK: persist new agent onboarding profiles` |
| 9 | Complete. Render the gateway explanation, wire Done/Return through disconnection, server departure, gateway arrival, dialler and acknowledgement, and preserve the recovered blank initial status. Save completion as a validated companion, allow storage retries and emit one gateway/gameplay handoff. Uplink OS download, boot checks and desktop gameplay are separate work. | `UPLINK: connect registered agents to their gateway` |
| 10 | Complete. Integrate first-run policy, return to login and refresh of newly created agents. Make Proceed reload an onboarding profile and resume its implemented stage/handoff, while preserving retirement and opaque-profile handling. Exercise registration, errors, reopen/restart, selection, retirement, repeated screen changes, exit and audio cleanup using Linux/macOS assets. | `UPLINK: resume registered agents from the login roster` |

### Profile and acceptance boundary

Profiles creates and reads the approved versioned ScummVM onboarding record,
with format identification before reading. It stores registration, selected
gateway and stage; listing and retirement still work on opaque files. There is
no gameplay load path. Proceed resumes supported onboarding state without
claiming a playable native save.
Original .usr import, native serialization, initial world simulation, bank and
mission execution require their own implementation work. Full playable saves
remain outside this persistence group.

The added return control and original completion screen are engine-owned milestone
navigation. No return-to-login screen/button is inferred from native registration
success; the original proceeds toward the gateway desktop. First-run policy uses
persistent per-target state; an empty roster alone is not the startup condition.
Cancelling the membership page follows its public-server-menu route.

Both resource sets contain the dialler images, gateway/public-server images,
lock/key art, ordinary/DEFCON maps and connection WAVs. Linux has
start/localhost_linux.tif and macOS has start/localhost_mac.tif; the installed
macOS archive does not provide the Linux artwork. Select available data-set
artwork without claiming the Linux binary establishes native macOS behavior.
Linux patch3.dat supplies DEFCON map art; the macOS graphics archive includes it.
The group-7 checks establish decoding/rendering of both maps with both resource
sets; availability of the remaining unused assets does not establish rendering.

At each group, add focused tests for meaningful state/timing/input/storage
contracts and perform a resource-backed runtime check of the newly wired path.
Use disposable profile fixtures and controllable time for animation checks;
capture intermediate and final views. Keep diagnostics to lifecycle boundaries,
significant stages and failures, with no new per-frame, per-digit, caption or
entered-credential traces. Existing level-3 selection-change logs also cover
programmatic dialler highlights. Build/tests, resource decoding, runtime screen checks and
comparison against original execution remain separate validation claims. This
milestone has not been compared against original onboarding execution. Group 1
checks are recorded in the verification section below.

### New User evidence anchors

All addresses in this table belong to Linux x86 `/Linux/uplink.bin.x86`.

| Native function | Address | Contract examined |
| --- | --- | --- |
| LoginInterface::NewGameClick / MainMenu::RunScreen | 0x080ec110 / 0x080ec430 | First-time flag, entry delay and screen replacement |
| FirstTimeLoadingInterface::Create | 0x080e90f0 | Initial blank status view, music request and geometry |
| FirstTimeLoadingInterface::IsVisible / Remove / GciTimerFunc / GciMainLoop | 0x080e90a0 / 0x080e90c0 / 0x08176570 / 0x08176200 | Visibility guard, status removal, timer registration, strict deadline and event/timer/idle ordering |
| ScriptLibrary::Script30 / Script31 / Script92 / Script32 | 0x0805cc30 / 0x080609d0 / 0x0805cc80 / 0x0805fce0 | Public-server connection stages and new-world boundary |
| PhoneDialler::Create / UpdateSpecial / UpdateDisplay | 0x0807d0a0 / 0x0807cfa0 / 0x0807cc60 | Dialler controls, cadence, filtering, SFX and next scene |
| Game::NewGame / WorldGenerator::GenerateAll / GeneratePlayer | 0x0805b6f0 / 0x08162650 / 0x08155e70 | Generated-world and NEWAGENT dependencies |
| Interface::Create / RemoteInterface::RemoteInterface | 0x080630a0 / 0x080af1c0 | Initial public-server page and suppressed local HUD |
| WorldGenerator::GenerateUplinkPublicAccessServer | 0x08161640 | Page definitions, text, widget layout and transitions |
| DialogScreenInterface::Create / PasswordBoxDraw / ReturnKeyPressed / ScriptButtonClick | 0x08097a80 / 0x08098a50 / 0x080985d0 / 0x08098820 | Form modes, masked drawing, Return and script-before-page ordering |
| MessageScreenInterface::Create / ReturnKeyPressed / Click | 0x080a5400 / 0x080a5890 / 0x080a59e0 | About layout, 2000-ms reveal and OK/Return route |
| MenuScreenInterface::Create / DrawMenuOption / ClickMenuScreenOption | 0x080a4830 / 0x080a5170 / 0x080a5060 | Option movement, image/text states, geometry and page routes |
| DialogScreenInterface::NextPageClick / EscapeKeyPressed | 0x08098940 / 0x08098380 | Membership page change and absent Escape assignment |
| Init_Fonts / GciSetDefaultFont / GciDrawText / GciFallbackDrawText | 0x080fdd70 / 0x08174180 / 0x081742c0 / 0x08176630 | Loaded font IDs and password font 2 fallback to 5 |
| opengl_initialise / clear_draw / border_draw | 0x08051970 / 0x08052ae0 / 0x080529a0 | Disabled blending, themed clear and current-colour outline |
| RemoteInterfaceScreen::DrawMainTitle / DrawSubTitle | 0x080af550 / 0x080af4a0 | Title fonts, colours, baseline and clipping |
| ScriptLibrary::Script33 | 0x08060ea0 | Submission copies/terminators, exact errors, validation order, already-registered handle check and world updates |
| DialogScreenInterface::ScriptButtonClick / create_msgbox / Computer::GenerateAccessCode / Agent::SetHandle | 0x08098820 / 0x08052570 / 0x08109bd0 / 0x081007f0 | Script-before-page routing, visible-box guard, deferred access-code consumer and handle storage |
| NearestGatewayScreenInterface::Create / ClickLocation / DrawLocation | 0x080a5cf0 / 0x080a61c0 / 0x080a6440 | Map geometry, eight locations, white markers/labels, tooltip and selection |
| NearestGatewayScreenInterface::DrawMainMap / DrawBlack / imagebutton_drawtextured | 0x080a63a0 / 0x080a65e0 / 0x08055690 | RGB texture draw, fixed border and Background clear |
| Options::CreateDefaultOptions / Game::NewGame | 0x080fb980 / 0x0805b6f0 | graphics_defaultworldmap=0 selects DEFCON; nonzero selects original map |
| GciDrawText(int, int, char *) / Image::LoadTIF | 0x08174420 / 0x08175900 | Default font overload and libtiff RGBA image loading |
| PHYSICALGATEWAYLOCATIONS / PHYSICALGATEWAYLOCATIONS_DEFCON | 0x0818fc00 / 0x0818fc80 | Separate native coordinate tables |
| App::App / VerifyLegitAndCodeCardCheck / CodeCardScreenInterface::Create | 0x0804ed90 / 0x080fe6a0 / 0x0808e370 | Code-card flag initialization and direct-forward branch |
| ScriptLibrary::Script34 / Script35 / Script93 / Script36 | 0x0805f940 / 0x08060610 / 0x0805cac0 / 0x08060500 | Disconnection, gateway arrival/dialling and handoff |
| ScriptLibrary::DrawConnection / EclRegisterMovement / EclRegisterAnimation | 0x08061560 / 0x08178870 / 0x08178450 | Clipped connection segments and movement setup |
| SgPlaySound | 0x08173680 | Cached WAV, quarter chunk volume and one-shot playback; bool parameter unused in this binary |
| App::SaveGame / Game::Save / ScriptLibrary::Script51 | 0x0804d880 / 0x0805acd0 / 0x0805e770 | Native world save, NEWAGENT exclusion and save/return path |
| Game::Update / App::Update / HUDInterface::CloseGame / specialkeyboard | 0x0805ab80 / 0x0804dad0 / 0x0806c7a0 / 0x08050d70 | Remaining direct SaveGame callers, autosave timing and close/end/F12 paths |
| Run_MainMenu / Options::CreateDefaultOptions | 0x080fda70 / 0x080fb980 | Persistent flag/version selection and missing-option roster bootstrap |
| LoginInterface::ProceedClick / ScriptLibrary::Script91 / App::LoadGame() / App::LoadGame(char*) | 0x080eaf30 / 0x0805ce10 / 0x0804e450 / 0x0804de90 | Name-only routing and native world loader, with no Code authentication |
| ScriptLibrary::Script40 / Script41 / Script42 | 0x0805ff50 / 0x0805f470 / 0x0805fd80 | Later OS download/boot checks and first-time flag clear after HUD creation |

## Initial game experience milestone

Status: 14 of 16 implementation groups complete. Next: group 15. This is a new
milestone after the completed ten-group New User flow. The interface hierarchy
is implemented and existing screens use it. Engine-owned session construction
and versioned persistence are implemented. Download/boot checks run for
unbooted agents and save their completion. Desktop independently owns its remote
page and local pane slot, presents native gateway startup/setup/login pages, and
routes tutorial execution to an explicit unsupported boundary and presents saved links. The HUD
now supplies the top bar, game clock, pause/speed controls, static CPU scale and
saved logoff. Its compact map renders the selected map variant, localhost and
connected routes. Expanded-map editing, hardware/memory inspection and
status/account overviews, installed-software menus and mail notifications,
reader and retained drafts are implemented. Missions are the next domain.

### Scope and acceptance

The target is the initial gateway desktop after creating/selecting an agent:
first-entry OS download/boot and gateway setup, subsequent login welcome, top
bar, small/large world map, gateway links, local toolbar/panes, installed-software
menus, welcome mail and test-mission presentation. These views must read shared
session values and preserve supported changes across logoff/restart. A newly
promoted onboarding profile needs a stored first-desktop/boot state; the current
per-target game_firsttime option alone cannot identify each agent's boot progress.

This is a bounded desktop milestone, not full Uplink simulation. Campaign/world
population, arbitrary remote-server pages, security/tracing/hacking, file-tool
execution, purchases/upgrades, bank transactions, arbitrary mail dispatch,
attachment transfers, test-mission completion/failure evaluation, the full guided
tutorial and native save import remain later work. Connection presentation in
this milestone is restricted to the gateway, implemented public-server
views and the agent's own bank account-management/overview pages. Other host
destinations must have an explicit unsupported boundary;
showing a known link does not establish a working server. Unsupported task,
mail-send, mission-abandon or tutorial actions must not report fabricated success.
Native action availability needs review in the group that exposes each control.

The provided screenshot is a reference for the reloaded gateway welcome. Native
first entry follows a different setup route. Its date/time is world state, not
host wall time or a value to copy from the screenshot. Exact projection,
float-to-integer rounding, event deadlines and per-page keyboard bindings must
be checked in the implementing group before making pixel/timing parity claims.
Linux behavior and macOS resource compatibility remain separate evidence.

### Native desktop ownership and entry

All addresses in this section belong to retail Linux /Linux/uplink.bin.x86,
project Uplink, x86:LE:32:default, gcc, image base 0x08048000. Executable import:
/Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game/uplink.bin.x86.
SHA-256: ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
The GUI's selected demo is not the behavior reference. Program identity and
qualified retail function bodies were verified through MCP for this plan.

Interface owns LocalInterface, RemoteInterface and TaskManager. LocalInterface
owns a persistent HUD and one replaceable local pane. HUD owns the world map,
software menu and hardware-layout visualizer. RemoteInterface independently
owns the current computer page. Replacing a local pane leaves the remote page
and HUD intact. A remote page change closes the large map where the native
caller does so; opening the large map clears the active local pane.

| Screenshot area | Native owner / implementation | Contract |
| --- | --- | --- |
| Date, host address, speeds, logoff | HUDInterface | Address is the current remote host, not always localhost. Pause opens a message box; dismissal resumes speed 1. |
| CPU label/scale | Svb/VanBakel task UI and TaskManager | Initially no task columns; do not invent a changing utilization value. |
| Top-right map and expanded map | WorldMapInterface | Small/large modes share known locations, route and connection state. |
| Center Gateway welcome/setup/links | RemoteInterface, generated Gateway computer pages, DialogScreenInterface / LinksScreenInterface | This is not GatewayInterface, the hardware-layout visualizer. |
| Bottom-left controls | HUDInterface and SWInterface | Hardware, memory, status, finance and compose select/toggle a local pane; software opens a separate menu. |
| Right-side pane below the map | LocalInterface and LocalInterfaceScreen | One active pane, independent of the central remote page. |
| Bottom-right envelopes/mission icons | HUDInterface | One icon per message/mission, not a separate inbox-list window. |
| Mail, contract and draft details | EmailInterface, MissionInterface, SendMailInterface | Local-pane IDs 8, 10 and 11. EventQueueInterface is a different view and outside this milestone. |

The first-created path continues Script36 -> Script40 -> Script41 -> Script42.
Script40 grows a download progress bar over 5000 ms and updates its package text.
Script41 presents fourteen system-check lines with 250-ms scheduling and done.wav.
Only rows 0..12 gain [OK]; row 13 remains unmarked. A further Script41 call
schedules Script42 for another 250 ms, keeping the last row visible for two steps.
Script42 removes the checks, resets/creates the local UI if absent, clears the
native first-time option and opens gateway page 6. Page 6 leads to page 7, setup
and tutorial choice; declining leads to gateway links page 0. The boot strings
are native presentation, not a source for actual hardware inventory values.

Ordinary App::LoadGame restores Game, loads dynamic definitions, disconnects and
resets the player's connection, refreshes the remote location and opens gateway
page 3. That is Gateway / Log on complete with Welcome back to your Gateway at
(170,210), size 270x15, and OK at (300,350), size 50x20, leading to links page 0.
No Return widget is assigned by the examined page generator/AddWidget calls;
do not assume Return activates this OK from its caption or the login convention.
Other native death, gateway-exchange and recovery branches are not initial UI.

HUD registers date at (20,3), host at (170,3), speed icons at x263/280/297/314,
y3, size 15x15; logoff is (3,4), size 13x13. Its software icon is (3,H-70),
size 53x53. Five 24x24 toolbar icons move from x60 to x60/87/114/141/168 at
H-42 over 200/300/400/500/600 ms. Local panes and small-map bounds use 29% of
screen width; they are not login-screen scaling rules. Date::Update advances
world time with speed-specific steps and event-boundary clamping. Game::Update
skips World/View/Interface updates when paused but checks autosave outside that
gate. UI animations and boot timers must not inherit the world-clock speed.

Gateway links page 0 reads the saved-link list. It owns quick-connect, map-display
cycling, deletion, filtering and scrolling; InterNIC link 458.615.48.651
is protected against deletion. Large-map markers come from displayed known
locations and route membership. Selection changes the disconnected route;
Save/Load copies/restores a route snapshot, not a profile. Zoom/pan and node
hover belong to this domain; connection/dialling is a distinct state transition.

### Initial session data and persistence dependencies

GeneratePlayer sets localhost 127.0.0.1, initial ratings, hardware and software,
and grants public-server 234.773.0.666 plus InterNIC 458.615.48.651.
Starting software is File_Copier, File_Deleter and Tutorial. GiveStartingHardware
supplies the actual initial CPU/modem and 24-unit memory; gateway-definition data
must remain authoritative for the visualizer and slot layout.

Script33 adds Welcome to Uplink and the Uplink Test Mission. Their attachments
add Internal Services 128.185.0.8 and test server 128.185.0.4. Delivery copies links
and access codes immediately; reading is not the trigger. GiveLink inserts new
links at the front and sets their map-display flag. Preserve ordering and avoid
duplicating content during reload. No read/unread mutation was found in the
examined Email Create/SetMessage/Close methods.

Registration also creates an Uplink International Bank account with 3000 cash
and 3000 loan. Script33's virtual call arguments were checked in disassembly;
the bank IP is generated-world data, not a hardcoded registration constant.
The engine must establish and persist the supported account/host identities;
seeded data must not regenerate under existing views or change on every login.
The current 116-byte onboarding record stores none of these desktop fields.

Native message icons animate from (222,H-41) to the right edge over 1000 ms,
playing newmail.wav once when registered. Email details have From/Date/Subject,
scrollable body and attached-link/code text; Close, Reply and Delete affect
separate session/draft state. Draft captions survive close/reopen. Mission details
have employer/payment/description and scrollable text; Reply opens a completion
claim draft. Sending or abandoning invokes world/mission effects and must not be
implemented as a cosmetic acknowledgement.

### Implemented desktop session contract

[GameSession](../scummvm-uplink/engines/uplink/game_session.h) belongs to UplinkEngine and owns one
SessionState through ScopedPtr. The state contains the completed profile,
first-boot flag, native-calendar world date, speed, ratings, gateway inventory, account,
hosts/known links/access codes, current and saved routes, mail, missions and a
retained draft. Desktop widgets borrow this shared session; MainMenu retains only
the accepted onboarding snapshot. UI animations and controls are not serialized.
Session opening reads into a temporary and installs it only after loading or
successful initial persistence. Failed opens preserve the previous active model.

Creation uses the accepted gateway's shared coordinate table, with six hosts:
localhost, public access, InterNIC, Internal Services, the test machine and the
Uplink bank. The bank's generated address and account number persist. Initial
known-link order is test, Internal Services, bank, InterNIC, public. Ratings are
Uplink 1 after registration, Neuromancer 5 and credit 10; age is 21. Starting
hardware is a 60-GHz CPU, 1-GHz modem and 24 memory units. Gateway ALPHA's padded
identifier is retained and resolves against the parsed retail catalogue for
hardware/layout presentation.
Software is File_Copier at 14, File_Deleter at 15, Tutorial at 17, with sizes
1/1/4 and version 1.0. The bank starts with 3000 cash and 3000 loan. Welcome mail
and the test contract copy recovered Script33 text, links and access codes;
stable engine-local IDs identify them. Opening existing state never redelivers
or recreates deleted content. There is no mail-read flag in this model.

Creation loads the selected retail graphics/worldmaplarge_mask_defcon.tif or
worldmaplarge_mask_new.tif through Resources and Image and scales to 594x315.
The latter is gray8 black-is-zero LZW, now supported by the isolated TIFFDecoder.
Host positions sample nonzero-red land in native x=0..592/y=0..313 bounds and
avoid a one-pixel neighbourhood until 32 failed candidates. Native libtiff
loads bottom-up and Initialise flips the mask vertically; the engine decoder
already returns top-left rows. No additional flip is applied here.

This initializes the supported desktop data, not the native World. The engine
samples a precomputed land list rather than the native rejection loop, generates
only these hosts and one account, and uses Common::RandomSource. It retains the
resulting seed, not native RNG sequence parity. Starting date advances from
24 February 2010 with native daily/hour/minute bounds until at least 24 March.
Full native world updates, mission creation and their intervening RNG draws are
absent; the exact native startup timestamp and random identities are not reproduced.
Existing date fields/state are loaded without reseeding; version-1 timestamps
are migrated in memory to preserve their displayed date fields. Boot remains false until the
boot view marks and saves completion at the Script42 entry boundary. Gateway success/setup/login pages are implemented. The top-bar HUD is implemented; local panes remain later groups.

[session_save.cpp](../scummvm-uplink/engines/uplink/session_save.cpp) implements Profiles session
persistence using SaveFileManager, Serializer, bounded memory streams and CRC32.
Session slots are compressed by the backend. The decoded envelope is:

| Offset | Encoding |
| --- | --- |
| 0 | UPLKSESS, two big-endian MKTAG values |
| 8 | Version 2, little-endian Serializer version; readers also accept version 1 |
| 12 | Nonzero little-endian generation |
| 16 | Profile name/password as NUL-terminated strings, gateway index/variant, boot flag, seed/date/speed/age/ratings |
| Variable | Gateway/software/account, hosts, links/codes, current/saved routes and connected flag, mail, missions, draft |
| Final 4 bytes | Little-endian CRC32 over all preceding decoded bytes |

Arrays use a little-endian 32-bit count, bounded to 256; strings have at most
32768 bytes, with narrower field limits in SessionState::isValid. Records are
at most 1 MiB. Readers validate envelope, checksum, version, generation, boolean
bytes, exact consumption, completed-profile identity, host references, duplicate
IDs/addresses and inventory bounds/overlap before returning state. Existing
onboarding credentials are storage data and remain unencrypted, as before.

Version 2 stores world/mail dates as GameDate serial seconds. Version 1 used
Gregorian UTC timestamps; readers convert those to fields with Common::DateTime
and then encode those same fields in the native 30-day calendar. Load does not
rewrite the record; the next regular save writes version 2 and preserves the
previous slot. Day 31 and dates outside the serial range cannot be represented
and fail record validation; they are never silently normalized or reseeded.
This is engine-owned schema migration, not original Uplink save support.

No slots means an existing completed onboarding profile may be promoted once.
If slots exist but neither validates, opening fails rather than reseeding. With
one usable slot, load selects it; with two, load chooses the highest generation.
Equal generations are a conflict. A corrupt/unreadable alternate permits recovery
from the valid record with one level-1 UI log. Unknown schema fails validation;
a valid alternate still provides recovery. Backend locks/existence errors are
handled through SaveFileManager, without cache resets or direct filesystem access.

Saving requires the loaded generation still to match the latest valid on-disk
record and rejects generation overflow. It encodes the next generation, writes
and finalizes the inactive slot, checks byte count/errors, then updates the
caller's generation. A failed write removes that destination when possible and
leaves the previously selected slot untouched. If finalize and cleanup both
fail, valid new bytes may exist despite the reported failure; reload is required
before a subsequent save. The generation guard prevents overwriting that record
with stale state. This is an alternating-record recovery contract, not an atomic
multi-file/cloud transaction or a power-loss durability guarantee. Original
Uplink saves remain unsupported; promotion does not modify .usr/.tmp records.

Additional retail Linux anchors checked for this contract:

| Native anchor | Linux address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateInterNIC | 0x0815cb20 | InterNIC identity and fixed address, correcting the earlier planning label |
| WorldGenerator::Initialise / GenerateValidMapPos / GenerateLocation | 0x08162680 / 0x08155fd0 / 0x081564c0 | Mask selection, coordinate bounds and game-address generation |
| Gateway::SetGatewayStart | 0x08114af0 | Padded Gateway ALPHA definition identifier |
| BankComputer constructor / GenerateUniqueAccountNumber | 0x081096f0 / 0x081091b0 | Generated initial account counter and account increment |
| NumberGenerator::RandomNumber | 0x08143e80 | Exclusive upper bound, unlike Common::RandomSource |
| World constructor / Game::NewGame | 0x08171c30 / 0x0805b6f0 | Initial date and warmup loop |
| Data::SetDetails / Connection::Reset | 0x08111960 / 0x08120a40 | Software fields/version and localhost route origin |

### Proposed engine ownership and reuse

GameSession owns agent identity, world time, gateway inventory, known hosts/links,
connection/route, account overview, messages, missions and retained draft. Widget
pointers and captions stay out of that model. Desktop currently owns one remote
page, independent local pane slot and persistent HUD with compact/expanded map;
HUD also owns the installed-software launcher. MenuController remains front-end/onboarding routing and
hands a validated session to desktop entry; it must not grow into a holder for
every game widget. Entry/load failure must leave the previous screen/model usable.

The shared Interface base now owns scoped registration/removal and message-box
lifetime; MainMenuInterface and RemoteInterface supply view-specific layout.
WorldMapInterface and the domain local panes use that hierarchy. Menu logo/return
policy remains in the front-end. Move onboarding's accepted profile
snapshot across a clear session boundary instead of extending MainMenu ownership
through gameplay. Reuse title/text/password rendering, image states, TIFF/fonts,
input, caption/movement animation, PhoneDialler and the existing AudioManager.
Gateway/public-server pages can share a small engine-local remote-page presenter
when it removes actual duplicated layout/routing, without recreating the full
native computer-screen inheritance tree. Add a bounded engine-local scrollable
text widget for mail/mission/draft panes and reuse it across those views.

Do not recreate native View solely for its empty Update implementation. Do not
split cohesive domains to satisfy class/function length metrics. Consolidation
and refactoring belong in the group that benefits from them, with behavior
checks for existing menu/onboarding users. No Common edits are planned.
Preserve native ordering when adding desktop updates: menu/boot timer behavior
and gameplay world/interface updates occupy different points relative to button
animations and music in the native timer/idle path.

### Initial game implementation groups

Each row is independently reviewable. Recover its exact callbacks, layout and
state effects again before implementation. Build and test the affected state
contracts; exercise newly wired paths with disposable Linux/macOS resource-backed
sessions and distinguish engine runtime checks from original-executable parity.
Keep debugC default-off and limited to lifecycle, transition and failure context;
no per-frame clock/CPU, caption, message-body or credential logs.

| Group | Domain and completion boundary | Suggested commit subject |
| --- | --- | --- |
| 1 | Complete. Move implemented views into interfaces/, extract Interface for scoped controls/text/lifetime and MainMenuInterface/RemoteInterface for domain layout, and retain front-end routing outside the base. Preserve existing menu/onboarding behavior; local/world-map subclasses arrive with their domains. | UPLINK: organize screens under shared interfaces |
| 2 | Complete. Establish engine-owned GameSession state; seed and persist supported starting player/gateway, known hosts/links, account, welcome mail and test mission once. Version engine-owned desktop state, promote existing onboarding records safely and retain first-boot state; native save import remains unsupported. | UPLINK: persist initial desktop sessions |
| 3 | Complete. Implement OS download and fourteen boot checks with native text, resize/timing, effects, cancellation and next-entry request. | UPLINK: boot the gateway operating system |
| 4 | Complete. Compose the desktop's independent remote/local owners and implement gateway OS-started/setup and ordinary Log on complete pages, OK routes and tutorial-offer boundary. | UPLINK: enter the gateway desktop |
| 5 | Complete. Add native top bar, current-host address, 30-day game clock, selected speeds, pause modal and CPU title/scale (no tasks yet); persist successful logoff and retain state on failure. | UPLINK: display and control gateway time |
| 6 | Complete. Render the compact ordinary/DEFCON map, localhost and connected-route markers, stipple animation and native bounds; remove only owned controls. Expanded-map behavior is supplied by group 8. | UPLINK: display the gateway world map |
| 7 | Complete. Implement gateway saved links, protected deletion, display cycling, conditional filter/scroll and session-backed ordering. Share host display state with the expanded map; group 9 supplies supported quick-connect. | UPLINK: manage gateway quick links |
| 8 | Complete. Add expanded-map rendering, zoom/pan, clipped hover labels, route editing and route-snapshot Save/Load, Cancel/Close. | UPLINK: edit connections on the world map |
| 9 | Complete. Wire quick-link/map connection requests through the existing dialler, connect/disconnect state and address/map updates. Present gateway/public-server pages and native disconnect notice; other final screens remain explicit boundaries. | UPLINK: connect initial desktop destinations |
| 10 | Complete. Add bottom-left toolbar movement/selection and one replaceable local-pane host, preserving the remote page and persistent HUD/map. | UPLINK: route the desktop toolbar |
| 11 | Complete. Present initial gateway hardware, memory and hardware-layout inspection from shared inventory/definitions, with close/selection behavior. Purchases, upgrades and file-tool execution remain outside scope. | UPLINK: inspect the initial gateway |
| 12 | Complete. Present agent status and account/loan overviews from session values, including native finance-account dialling, bank account-management menu and View Account. Bank transactions and progression simulation remain outside scope. | UPLINK: show initial agent and account details |
| 13 | Complete. Add installed-software categories/version menus, availability, hover timing, selection and menu sound. Keep task-execution boundaries explicit instead of fabricating program results. | UPLINK: browse installed gateway software |
| 14 | Complete. Add mail notifications, scrollable reader, close/delete/reply and retained editable draft, using shared bounded text scrolling. Contact/file pickers retain mission-list and slot order. Sending and attachment transfers require later message/world handlers. | UPLINK: read and draft gateway mail |
| 15 | Add mission notifications and initial test-contract detail, scrolling and reply-draft routing. Execution, completion evaluation and abandon effects remain later work. | UPLINK: inspect the initial test mission |
| 16 | Complete supported logoff/save/login/reopen, error recovery, per-agent isolation and teardown; verify both first-entry and reload routes across supported components with Linux/macOS assets. | UPLINK: preserve the initial desktop across logins |

After each implemented group, summarize its behavior, validation and remaining
limits, suggest the group's human-reviewed commit message with
Assisted-by: Codex:gpt-6, then pause with
Proceed with group X of 16 (next group's summary)?
Groups 1 and 2 provide interface ownership and persisted starting state.
Groups 3 and 4 supply persisted OS boot completion and desktop gateway pages.
Group 5 adds the top bar, clock/speed controls and logoff route. Group 6 adds
the compact map and route rendering. Group 7 adds saved-link management and
reusable scrollbar behavior. Group 8 adds expanded-map route editing and label
layout. Group 9 adds supported destination dialling, disconnection and shared
public-server pages within the desktop. Group 10 supplies toolbar selection and
local-pane ownership/chrome. Group 11 supplies initial hardware, memory banks
and the gateway layout using the retail definition catalogue. Group 12 supplies
status and finance panes plus the current bank account overview. Group 13 supplies
the installed-software launcher and task boundary. Group 14 supplies the mail
reader, notifications and retained draft. Missions remain group 15. The count
remains sixteen.
Do not start another milestone after group 16 without a new agreed scope.

### Initial game evidence anchors and open checks

| Native anchor | Linux address | Examined contract |
| --- | --- | --- |
| Interface constructor / Create / Update | 0x08063250 / 0x080630a0 / 0x08062ef0 | Local, remote and task ownership; first-time suppression and update order |
| LocalInterface constructor / Create / RunScreen / Update | 0x0807a0e0 / 0x08079f80 / 0x08079ad0 / 0x080798f0 | Persistent HUD, selected local pane and replacement |
| HUDInterface Create / Update | 0x0806b010 / 0x0806a710 | Top/bottom controls, current host, notification registration, map/task services |
| HUD PauseButtonClick / UnPauseClick / CloseGame | 0x0806bb50 / 0x0806bbe0 / 0x0806c7a0 | Pause modal/resume and save/logoff routing |
| SvbCreateInterface | 0x0817b9f0 | CPU scale and task columns |
| Date Update / Game Update / idle | 0x08121e00 / 0x0805ab80 / 0x08050d10 | World-clock step/event constraints, pause/save gate and animation/music/game order |
| Script40 / Script41 / Script42 | 0x0805ff50 / 0x0805f470 / 0x0805fd80 | OS download, boot checks and local UI entry |
| App LoadGame(char*) / GenerateLocalMachine | 0x0804de90 / 0x081557a0 | Reload route and generated gateway page definitions |
| RemoteInterface RunScreen / RunNewLocation | 0x080ae120 / 0x080aed20 | Remote page replacement and host-entry reset |
| LinksScreenInterface Create / LinkClick / ShowLinkClick / DeleteLinkClick | 0x0809f8e0 / 0x080a1300 / 0x080a05e0 / 0x080a0c10 | Session-backed links, dialler handoff, map flags and protected deletion |
| WorldMap small/large Create / Draw | 0x08085060 / 0x08083520 / 0x08085ae0 / 0x08086400 | Map bounds, images, modes and route/location rendering |
| WorldMap LocationClick / SaveCurrentConnection / LoadConnection / ConnectClick | 0x08087060 / 0x08082500 / 0x08082390 / 0x08086ed0 | Disconnected route edits, separate route snapshot and dialler request |
| GeneratePlayer / GiveStartingHardware / GiveStartingSoftware | 0x08155e70 / 0x08114c00 / 0x08113b20 | Starting player, links and gateway inventory |
| Script33 / Agent GiveMessage / GiveMission / GiveLink | 0x08060ea0 / 0x081019e0 / 0x08101cf0 / 0x08100cf0 | Starting account/content, delivery-time link/code effects and ordering |
| Script33 call / Person CreateNewAccount / BankAccount SetBalance | 0x08061244 / 0x08164460 / 0x08107980 | Disassembly confirms initial balance and loan 3000 each |
| HW Create / Gateway visualizer Create / Memory Create | 0x0806cea0 / 0x080695a0 / 0x0807ac30 | Gateway inspection and separate visualizer ownership |
| Status Create / Finance Create / SW ToggleSoftwareMenu | 0x0807ed80 / 0x08068430 / 0x08080760 | Initial local-pane/launcher entry points; full behavior recovered in its group |
| Email Create / Mission Create / SendMail Create | 0x08065af0 / 0x0807bbf0 / 0x0807da30 | Independent local detail/draft panes |
| create_stextbox / draw_stextbox / Message Send | 0x08054d30 / 0x08054920 / 0x08163620 | Reusable scrolling and separate world mail-dispatch dependency |

Evidence artifacts, metadata, native symbol inventory and a separate architecture
review diff are under /tmp/uplink-initial-game-plan. No original save files were
read or changed. The planning pass changed no executable code. Subsequent group-1 validation
is recorded below; no actual desktop gameplay is claimed at that checkpoint. Asset presence
was checked for both map variants and the link/close/addlink resources in Linux
and macOS archives; this is not evidence that every planned desktop resource or
callback has been rendered/exercised. The group-2 session contract below covers
the six initial hosts and engine-owned persistence; full world population is
not implemented. Exact map
projection/rounding, account/slot/draft layout and downstream task/server handlers
must be traced before their individual groups; this plan is not a claim that
those systems are fully reconstructed.

## Diagnostics

Channels are registered by detection and defined in
[debug.h](../scummvm-uplink/engines/uplink/debug.h):

| Channel | Level 1 | Level 2 | Level 3 |
| --- | --- | --- | --- |
| `general` | Startup dataset, ready screen format, exit reason including menu Exit | First main request and enabled-state changes | None |
| `resources` | Archive count/root, unavailable effect count | Mounted archive names, effect cache counts, decoded music path/bytes/rate | Individual requested paths and open result |
| `graphics` | TIFF decode failure offset | Image size and cursor installation | None |
| `fonts` | Existing Common::Error messages report failures | Loaded font ID, point size, height | None |
| `ui` | Theme parse/read failure context, retirement copy/removal stage, invalid flat name, profile cleanup result, session slot recovery/write cleanup | Theme summary, image assignment, menu screen creation/clear, first-time/gateway phase transitions, boot entry/check-start boundaries, desktop gateway page IDs, public-server page creation ID, pressed state, nonempty button clear, profile listing count, message-box open/close, retirement result flags, menu request action ID, profile stage/index/map summaries, session generation/boot/counts and save byte count | Registration/removal, hover selection changes, left down/up dispatch |

Existing Common::Error and warning paths remain authoritative. The channels do
not add duplicate failure dumps. Routine frames, draws, mouse-motion events,
glyphs, pixels, and strips emit no trace. Hover logs require a changed selection;
level 3 records internal button IDs, not captions or entered text.
Editable registration logs each internal button ID at level 3. Input characters,
caption changes from typing or animations, and blink updates emit no trace.
Effects add one loaded/unavailable count summary. Playback and channel
exhaustion emit no additional effect or digit logs; existing input dispatch
and pressed-state logs identify the triggering path. Explicit music loads add
one resource summary. Tracker reads, samples, ticks, loops and rewinds add no
engine trace. Open/decode failures return Common::Error alongside any existing
shared decoder warning. Playlist update/finish polling emits no trace; re-requesting
main and repeated enabled-state synchronization do not add logs.
Profile creation and successful explicit reads emit one UI level-2 summary with
stage, location index and map flag. A failed write emits one level-1 cleanup
result. Preflight failures use the returned Common::Error; there are no filename,
name, password, serialized-buffer or per-frame profile logs.
Gateway connection logs only phase dispatches at UI level 2. Completion uses its
existing profile summary and menu request ID. Retry does not create a frame-time
poll, and no dial digit, sample, animation pixel or entered text is logged.

List available channels:

```sh
./build-uplink/scummvm --list-debugflags=uplink
```

For a targeted resource investigation, replace `TARGET` with a configured
launcher target:

```sh
./build-uplink/scummvm --debuglevel=2 --debugflags=resources --debug-channels-only TARGET
```

Use level 1 with `general` for startup/exit, or level 3 with only the relevant
channel when investigating a lookup or dispatch. Keep normal diagnostics off.

## Verification boundaries

The static-engine unit suite is discovered from
[test/engines/uplink](../scummvm-uplink/test/engines/uplink) by [test/module.mk](../scummvm-uplink/test/module.mk).
It covers TIFF rejection/strips, image conversion/clipping, wrapping, theme
reloads, themed/image/text button rendering, and dispatcher/image lifetime behavior.
Text-control tests cover background preservation, the fields' untouched final
column, both state-border paths, borrowed-surface clipping, RGB565 packing and
the degenerate 1x1 border.
Menu lifetime tests cover owned-button/image release, preservation of unrelated
controls and selection, and replacement during mouse-down callback dispatch.
They verify old-screen destruction and control removal before replacement
registration, including reuse of the same button name.
The existing local build uses a Python compatibility wrapper for the CxxTest
generator:

```sh
make -C build-uplink -j12 scummvm
cd build-uplink
PATH="$PWD/test-python:$PATH" make -j12 test
```

Offscreen reference checks established font geometry, text wrapping, button
rendering, and cursor masks against the corresponding native algorithms and
retail assets. OpenGL comparisons used the local AMD Radeon Pro 5300M renderer;
they do not establish Linux GPU behavior or universal driver parity. ScummVM SDL
startup checks reached the first engine frame and quit through Engine::quitGame.
Text-style reference comparisons cover 6192 cases with each of the Windows/Linux
and macOS retail fonts, including title overflow, wrapped baselines, masking,
normal/highlighted/pressed borders, cursor flags, exact wrap-budget boundaries,
narrow/degenerate bounds and borrowed targets.
The reference reconstructs the native GL drawing and FTGL bitmap placement,
reusing the separately verified wrapping component. Maximum RGB channel delta
is 1 on the same local AMD renderer. A 500100-byte Name caption also preserves
the first visible row without coordinate wraparound. These are offscreen
component checks; they do not exercise editing or screen transitions.
The headless SDL driver can fail in backend startup before engine creation.
Filesystem detection can also stall before engine creation; a temporary copy
of the same identified archives permits a separate engine check. Inspect the
stack rather than treating these pre-engine failures as engine regressions.

The image-button wiring check forwards move/down/up through EventManager,
checks the logo's 425x60 bounds and null callbacks, and compares the captured
1024x768 frame against the prior direct-logo path. The menu-lifetime wiring
check repeats EventManager input forwarding, verifies the same logo bounds/null
callbacks, compares the complete captured frame with the prior image-button
frame, and observes logo removal on engine shutdown. The current static test
suite passes 547 tests. Menu tests cover the float-scale truncation boundary,
failed image-load handle preservation, and failed login preload without controls.
Base-layout runtime checks with Linux and macOS resource copies verify 17 base
controls, registration order, bounds, callback availability, icon hover/press/release, and
the overlapping label hit region. The Linux normal, highlighted and pressed
1024x768 frames match an assembled native-layout reference pixel for pixel. That
reference uses independent layout constants with the previously verified shared
font/image drawing components; it is not a native executable replay. Shutdown
removes all 17 base controls. Editable-button tests also cover hover/press routing,
Tab order, byte/control input, repeat events without width truncation, removal,
Return interception and callback destruction, and deadline timing. Linux and
macOS resource runs verify live editing, 2048-byte Name overflow, Code masking,
Return without newline insertion, and visible/hidden Name cursor captures. The
cursor changes pixels only within the Name field; Code does not advance the
shared deadline. Runtime checks force deadline values for deterministic frame
captures; the scalar deadline sequence is tested separately. These checks do
not establish retirement/destination actions, audio, simulation, saves, or
gameplay parity.
Caption and tooltip tests cover the 50/51 ms boundary, explicit/minimum durations,
empty targets, disabled completion, replacement, typing during animation,
callback-owned object destruction, clear/removal, slot reuse and clock wrap.
The live SDL checks with both resource sets exercise empty/partial/settled help,
hover/repeated-hover caching, tooltip replacement, passive controls, Tab without
tooltip changes, outside clearing and screen cleanup with a retained tooltip.
Captured frames use the running engine; debugger calls force the final completion
time for settled captures. Intermediate prefixes use the live OSystem clock.
The settled Linux frame matches the previous settled login capture byte for
byte. These checks establish engine wiring, not a replay of native timing.
A scalar comparison covers 108540 integer timestamp cases against x87
long-double prefix arithmetic, including float-clock rounding boundaries.
Profile unit tests cover backend order, first-marker filtering, duplicate/empty
names, namespace isolation, uppercase extension handling, relisting and backend
error preservation, with no stream opens or writes. A retail-resource component
check exercises 1024x768 and 896x672 row geometry with both resource sets,
including duplicate/empty captions, selection routing, replacement and teardown.
Live SDL runs use synthetic filename-only fixtures in a temporary save folder.
They verify three roster rows, hover/pressed rendering, release-position
selection, field targets/durations, reselection, Tab and screen cleanup with
Linux and macOS resources. Hovered/pressed row captures have identical pixels,
matching the shared TextBorder state path. All seven fixture filenames and
contents remain unchanged. Completion times are forced through debugger calls
for settled captures; intermediate frames use the live clock. The fixtures are
not valid saves, so these checks establish filename/UI behavior only, with no
profile decoding or gameplay claim.
Message-box unit tests cover both layouts, integer center anchors, ignored
replacement, caption lifetime beyond caller-owned heap strings, passive mouse
blocking, default/custom callbacks, callback destruction/reopening, keyboard
routing and screen teardown. A native OpenGL reconstruction of the panel quad
and border matches six engine rectangle cases within one RGB channel level on
the local AMD renderer, including clipped/degenerate rectangles. This checks
panel rasterization only and reuses the existing shared font/button paths.
Live SDL checks with Linux and macOS resources explicitly invoke the screen's
MessageBox API through the debugger. Retirement checks exercise the live login
action bindings separately.
They cover both layouts, long animated/clipped text, duplicate-show rejection,
passive mouse blocking, keyboard/Tab/Return/Escape routing, response palettes,
Close/No/title dismissal and screen cleanup. Outside-panel pixels match the
underlying frame, excluding the independently blinking Name cursor. Debugger
calls force completion for settled captures; intermediate prefixes use the live
clock. Four open/close pairs in each run produce no title/message content logs.
The synthetic profile fixtures remain unchanged. These checks exercise engine
wiring and component rendering, not native executable replay or retirement.
Retirement unit tests use the shared in-memory save-manager
[fixture](../scummvm-uplink/test/engines/uplink/profile_files.h) to verify raw
140000-byte copying, overwrite order, zero-byte .usr files, missing companions,
and source-open/read/short-read, destination-open/write/finalize failures. They
check that required-copy failures preserve both active files, optional-copy
failures do not gate mandatory work, removal failures preserve the retired copy,
and invalid flat names never reach the backend. UI-dependent tests retain the
profile service for the login screen lifetime.
Live Linux/macOS resource runs use separate temporary profile fixtures, including
valid gzip bytes, all-byte payloads, empty .usr data, and a directory at a
required destination to force a real open failure. They check icon/label prompts,
case-sensitive membership, No/empty-Yes cancellation, current-name reread,
byte-identical retired copies, active-file removal, missing optional data,
copy-failure preservation, row refresh and ownership counts, and teardown with
an open confirmation. These checks use synthetic file data and do not exercise native profile
decoding or simulation. The removal-failure unit fixture does not reproduce the
default backend's unlink/cache behavior described above.
Menu request tests cover payload lifetime across field mutation, screen removal,
consumption and MainMenu destruction, replacement of pending actions, empty load
names and removal of non-load payloads. Live runs with Linux/macOS resources
exercise Proceed, Return and keypad Enter, Code-independent requests, empty
names and a 512-byte name, snapshots surviving subsequent edits, both New User
and Options image/text callbacks, and their different tooltip rules. They retain
the login view with a pending destination request and consume requests explicitly
through debugger calls. Exit is exercised through the Linux icon and macOS label;
a later queued Options release is not dispatched. Both exit through the real
Engine::quitGame path with status 0. Profile fixture hashes remain unchanged.
These establish input/request wiring and shutdown, not loading, onboarding or
Options contents. Native script timers remain outside this milestone; playlist
re-requests are covered by the assembled menu checks below.
Click-audio tests use the real shared WAV decoder and MixerImpl under the null
OSystem. They cover source/cache lifetime, quarter-volume one-shot output,
independent overlapping positions, SFX volume/mute, 15-voice exhaustion, teardown
without stopping unrelated audio, failed/successful cache replacement, an unready
mixer, repeated down events and silent hover/up/Return/null/replacement callbacks.
The click tests pass with the configured build. Live SDL software runs with both
Linux and macOS resources forward input through EventManager and verify the
sidebar icon/label, fields, authorization panel, Proceed and roster mouse-down
paths, passive controls and modal blocking/title paths. Both runs check repeated
press overlap, 15-channel exhaustion and Exit with active audio, exiting with
status 0. At 22050-Hz stereo mixer output, all 834 mono source samples duplicated
to both output channels match the retail WAV exactly after click gain and the
configured SFX volume. These runs use SFX volume 192/256 and channel volume 64/255,
which the shared mixer reduces to effective gain 48/256. Output after the one-shot
is silent. SDL uses dummy audio, paused during deterministic mixer capture; these
checks establish decoded PCM, mixing, input routing and teardown, not audible
playback or a comparison with a running native executable. Those click-focused
checks do not exercise menu music policy.
UN05 boundary tests cover rejected/truncated signatures, owned versus borrowed
input on rejection, and seek/read failures. Sound-service tests check unready
mixer and missing-resource errors. The stream tests pass with the configured build.
The existing configure invocation detects MikMod and enables Uplink plus the
universaltracker component. A separate configure run with MikMod and OpenMPT
disabled excludes Uplink with the unmet MikMod dependency diagnostic.
Live SDL software checks use the current libmikmod 3.3.14 and Linux/macOS resource
sets. Each retail module is decoded through its natural end and rewound. For each
track, the first 49152 stereo frames at 22050 Hz match a standalone direct-MikMod
reference exactly, both from the decoder and through the mixer at full gain.
The reference follows the same load/end/rewind/replacement sequence: MikMod's
noise-reduction history survives module replacement and can affect the first
stereo frame. Fresh-process prefixes are not interchangeable with that sequence.
The checks also drive symphonic through a natural mixer repeat, exercise music
mute/zero volume/unmute, stop/replace and missing-file behavior, recover after a
truncated UN05 decode failure, preserve an active click when stopping music, and
exit with music active. The macOS-resource run starts with IT already registered,
matching a prior shared-player session, and additionally verifies that a borrowed
resource stream survives decoder destruction and can be read and released by
its caller. Caller deletion uses a compiled external probe because LLDB's direct
virtual delete expression faults on this stream; the compiled caller passes.
The reference and probes remain outside tracked source in /tmp/uplink-un05.
These are decoder/resource/mixer/lifetime checks, not audible playback or native
SDL_mixer parity. SDL uses dummy audio paused for deterministic mixing. The
reference uses the same installed MikMod library; it does not independently
validate MikMod's tracker effects or compare with the retail Linux library.
Those stream-focused checks do not exercise main-playlist startup or menu policy;
the assembled menu checks below cover that integration.
Menu playlist tests cover no request, disabled and unready-mixer states, the
six-entry native order and wrap, repeated main requests, disable/reset/re-enable,
and which login handoff actions request music. Missing resources drive the
finished-track selection branch without requiring copyrighted assets in tests.
The existing build and all 563 tests pass. Format checks pass.
Assembled SDL software runs with Linux and macOS resources check startup playback
of bluevalley at channel volume 170. At full mixer gain, output after the first
stereo frame matches the direct-MikMod reference scaled by 170/256; the excluded
frame is affected by retained filter history as noted above. The Linux run drives
bluevalley through a natural repeat without changing its playlist index or mixer
handle. Explicit low-level stops drive the ordered advance through all six songs
and wrap. Proceed/Return, keypad Enter and both New User controls preserve the
active channel, including when a later song is selected. Options also preserves
playback without making a music request.
Both full runs select a roster row, settle its animations, type 512-byte Name and
Code captions, and assert that all changed pixels stay inside the corresponding
field. Different 512-byte Code values produce identical masked frames. Captures
include normal, highlighted and pressed sidebar states, the login view and the
retirement confirmation. The retirement check cancels one prompt, opens another
for alex, edits Name to zoe using Tab while the modal box blocks mouse input, and
confirms that zoe's raw profile is retired and the refreshed roster retains alex.
The remaining profile bytes and long Code caption stay unchanged. Synthetic
profiles live only under /tmp/uplink-menu-playlist, not the original game folders.
Live configuration changes call the engine's real syncSoundSettings: music and
SFX slider levels remain separate, global mute preserves the active channel,
music-only disable stops and resets it while leaving click sound enabled; re-enable
starts bluevalley. Separate startup runs cover music_mute=true and mute=true.
Exit routing checks queue another Options release after Exit; all four assembled
runs exit with status zero. After audio consolidation, focused Linux/macOS runs
stop at AudioManager's destructor and its compiled stopClicks entry, confirming
that music stops before the final click and that both streams are owned by the
same manager. Those runs also verify playlist requests, ordered advance,
settings synchronization, music-only disable/re-enable and nonzero mixed PCM.
The tests pause SDL dummy audio for deterministic mixing. They establish input,
render clipping, profile-operation, resource, settings and stream-lifetime wiring;
they do not establish audible playback or full equivalence to a running native
executable. Visual inspection covered the captured Linux login frame; earlier
component oracles remain the rendering comparison evidence. Onboarding, Options
contents, original-profile import, saved-game decoding and gameplay remain outside
the completed 12-slice milestone. Multi-playlist transitions and their fades are
also outside this single-playlist menu contract. Runtime logs, captures and the
separate architecture diff are under /tmp/uplink-menu-playlist.
The audio consolidation preserves the same 563 tests in focused stream, click
and playlist suites, now all using audio.h. The engine archive contains audio.o
and none of the removed music.o, menu_music.o or sounds.o objects. A single
AudioManager replaces the previous sound and playlist objects; shared decoder,
mixer and native behavior contracts remain the same. Consolidation check logs
and its separate architecture review diff are in /tmp/uplink-audio-consolidation.

New User group 1 builds through the existing build-uplink configuration and all
569 tests pass. Its six additional tests cover the passive blank view and fixed
geometry, strict entry deadline, 1500-ms reveal without replay, a late update,
removal before dispatch, replacement during a reveal, and clock wrap. They
exercise MainMenu's active-screen update path through ButtonManager's existing
caption service.

Resource-backed Linux/macOS runs under LLDB activate the actual New User icon
or caption, queue Return after the transition, and verify request consumption,
removal of login controls/selections/animations, preservation of the tooltip and
music handle, status bounds, completed caption and screen removal. These runs
use controlled update timestamps for the reveal and SDL dummy audio; captures
of the initial blank view and final status text were inspected. Linux exits via
Quit; macOS returns to the ScummVM launcher, which receives a subsequent Quit
event to end the test process. Neither run opens or changes original profiles.
A separate Linux run quits with the live status screen's entry delay pending;
stopping through its base destructor verifies that the status control is removed
and no caption animation remains before the process exits with status zero.
SDL dummy video requires SDL_RENDER_DRIVER=software in this environment; the
default renderer could not initialize, and the Cocoa renderer waited for a
display swap during shared graphics initialization. Those attempts did not reach
the new screen. Successful run logs and captures are under
/tmp/uplink-new-user-1/linux and /tmp/uplink-new-user-1/mac; the ignored document's
review diff is /tmp/uplink-new-user-1/architecture.diff. These checks establish
the entry/status phase only, not the connection artwork, later registration,
audible playback or equivalence to native onboarding execution.

New User group 2 builds and all 582 tests pass. Thirteen additional tests cover
negative-displacement truncation and preserved sizes, long clock values,
caption/movement slot order, overlapping movement, disable/zero duration/wrap,
removal and callback-driven replacement, native connection-line pixel coverage,
clipping/degeneracy, timed scene geometry, synchronized movement, delayed stages
and unavailable assets. The existing caption callback/slot regressions still
pass after renaming the caption-only record to ButtonAnimation. The engine
archive contains animation_manager.o and button_animation.o, with neither of the
former caption objects.

Linux/macOS resource runs activate the real New User icon/caption and check the
blank view, local reveal, server arrival, movement midpoint and final positions.
They verify resource loading, preserved menu music, absence of a premature
dialler/central link, and cancellation when removing the screen during a new
movement. Controlled timestamps establish the three server components' exact
250-ms midpoint and 500-ms destination. A separate Linux run uses normal frame
updates and the real OSystem clock, confirms the rendered key/link through the
reveals and the final server position, then quits with the live screen installed.
The macOS run also exercises return-to-launcher, followed by a queued launcher
Quit. All successful runs exit with status zero and use isolated save folders.
Captured raw pixels confirm complete scene images and matching key/link regions;
representative local and final PNGs were inspected. A local CGL/OpenGL reference
establishes horizontal, vertical and square-diagonal coverage, not full native
game execution. Logs, raw/PNG frames and the separate architecture review diff
are under /tmp/uplink-new-user-2. Dialling, connection-specific audio, server
pages, profile creation and native onboarding runtime comparison remain outside
this group.

New User group 3 builds and all 595 tests pass. Thirteen added tests cover
native keypad geometry/input handlers, nine prefix/highlight updates and the
110-ms boundary, immediate first digits, late frames, skipped zeroes/punctuation,
trailing-invalid and empty numbers, redial, removal/destruction, missing images,
acknowledgement timing and a single server-page request. Audio regressions now
exercise the generic named API as well as mixed click/effect voice exhaustion,
cache growth during playback, and replacement of one effect while another plays.
Existing quarter-gain, independent cursor, mute, unavailable-device and teardown
checks still pass.

Linux/macOS resource-backed runs load all thirteen effects and eighteen keypad
images, exercise the complete dialler sequence, and compare every caption and
highlight with the native prefixes. Each voice's buffer pointer is matched to its
cache key and retail-file hash, verifying one newmail, nine digit requests, one
ringout and one pickup alongside the initiating mouse click. This avoids treating
the duplicated digit WAVs as unique assets. With music muted for the measurement,
shared-mixer output contains nonzero effects PCM. The music handle otherwise stays
unchanged through acknowledgement and the single kPublicServer request. Removing
the screen clears its controls; Linux Quit and macOS return-to-launcher followed
by launcher Quit both end with status zero. A separate Linux run uses the normal
OSystem clock, reaches the first digit, then quits during dialling; stepping
through PhoneDialler's destructor verifies that its controls and selected key are
removed before parent-screen teardown completes. These runs use dummy audio and
isolated save folders. They verify playback requests, decoding/mixing and lifetime,
not audible output or native full-game execution. Captured dialler/acknowledgement
frames, runtime logs and the architecture review diff are in
/tmp/uplink-new-user-3. The public-server page remains the next milestone slice;
world generation, profile creation and import are not implemented here.

New User group 4 builds and all 602 tests pass. Seven added tests cover the
fixed About geometry and caption reveal, Return during reveal, the menu's
500/1000-ms arrivals, icon and text destinations, static membership content,
Return versus mouse-up handling, the absent Escape route, release-position
Cancel, removal during movement, image lifetime and unavailable-asset errors.
Formatting and git diff --check pass.

Resource-backed Linux and macOS runs exercise New User through dialling and the
engine's kPublicServer consumer into About us. They compare the full About text
with the recovered native string, capture partial/complete reveal, verify menu
movement timings and coordinates, capture normal/highlighted/pressed icons, and
exercise both icon/text navigation plus OK, Cancel, Continue and Return. Escape
leaves membership unchanged. Continue and Return both leave kRegisterAgent with
membership visible; the existing main music handle remains unchanged. Three
new text modes match direct native-contract font/colour/baseline draws pixel for
pixel in RGB565 under all four highlighted/pressed combinations, including a
narrow title rectangle to check clipping and unclipped menu text. This is a
software rendering reference using the recovered calls, not original OpenGL or
native-game execution. Page teardown removes its controls, and Linux Quit and
macOS return-to-launcher followed by launcher Quit both exit with status zero.
Captures, native function output, isolated configurations/save folders and logs
are in /tmp/uplink-new-user-4; no original profiles are read or changed. Audible
output, full world generation, the registration form and profile persistence
remain outside this group's verification.

New User group 5 builds and all 608 tests pass. Six added tests cover the
form's fixed layout, styles and initial values, three-field traversal and byte
editing, 512-byte input without drawing/submission limits, Return without a
newline, Done callback lifetime during screen removal, white password borders
independent of DefaultText, full-background clearing and clipped RGB565 edges.
Formatting and git diff --check pass. UplinkEngine::handleMenuRequest groups the
three screen transitions while preserving input/timer replacement and load-failure order.

Linux/macOS resource-backed runs reach the form from Membership through Return
and Continue respectively. They verify the initial controls, exact native
explanatory text, three-field Tab traversal, hover versus pressed-field editing,
Backspace/Escape, tooltip text, 256-byte names/passwords, and Return/Done leaving
the form intact without submitting. Initial, focused, overflow and edited
captures are retained. Static title, label, explanation and Done pixels remain
identical through those captures in both resource sets. For 256-byte, five-byte
and embedded-NUL password captions, all four highlighted/pressed combinations
match direct recovered-contract font-5/white/baseline/clipping/border draws pixel
for pixel in RGB565. The references use the engine's existing font service;
they do not establish original OpenGL or native executable runtime parity.
Music retains its original handle. Clearing the form removes its editable
controls and selection state; Linux Quit and macOS return-to-launcher followed
by launcher Quit both exit with status zero. Logs contain control IDs, not the
entered fixture credentials. Configurations/save folders are isolated under
/tmp/uplink-new-user-5 alongside captures, native output and the architecture
review diff. No original profiles are changed. Native submission validation,
profile writing, audible output and later onboarding remain unverified here.

New User group 6 builds and all 618 tests pass. Ten added tests exercise error
precedence and exact messages, all prohibited name bytes, case-sensitive reserved
names, native acceptance of empty/other-punctuation names, byte 63/32 cutoffs,
NUL/high-byte handling, preservation of field/selection state and visible-box
contents, result ownership across field changes/request consumption/form removal,
repeat submission including literal NEWAGENT, and reset on a new flow. The prior
long-input test now also verifies bounded accepted values without modifying the
512-byte editor contents. Formatting and git diff --check pass.

Linux/macOS resource-backed runs reach the form through the implemented pages,
compare all six error texts with live Script33 decompilation, and exercise their
precedence. They verify message-box mouse cover, Return reaching validation while
a box remains visible, preservation of the first box, closing it and correcting
passwords through ordinary mouse/keyboard input, then accepting Done once.
The accepted result and music handle remain unchanged through repeated Return,
field edits and form removal/recreation. The gateway request appears once;
consuming it does not discard registration. A fresh New User request in the Linux
run clears the result and error box. Linux Quit during that new connection and
macOS return-to-launcher with an already-registered error open both exit with
status zero. Captures include username/character/mismatch errors, acceptance and
the repeat-submission error. Isolated configurations, empty save folders, native
function/disassembly output and runtime logs are in /tmp/uplink-new-user-6.
Logs contain no submitted credentials. These runs establish engine flow and
lifetime with both resource sets; original executable parity, gameplay account/
record/mail/mission generation, profile writes, gateway selection and audible
output remain outside this group's verification.

New User group 7 builds and all 632 tests pass. Fourteen added tests cover map
variants and recovered coordinates, help timing, all eight choices and once-only
handoff, hover/release-position routing and inclusive edges, removal/lifetime,
registration/selection reset, unavailable assets, state-independent white markers,
owned image scaling and invalid sizes, TIFF RGBA/predictor byte order and row
reset, LZW dictionary references, Clear/EOI, early width changes through 12 bits,
full dictionaries and malformed/truncated input. Formatting and git diff --check
pass. No shared-code or library dependency changes were made.

Four resource-backed runs exercise Linux/macOS assets with DEFCON and original
maps, through registration and the engine's map consumer. They verify the chosen
asset and scaled size, map/marker/help geometry, completed help, all eight
tooltips, Return without selection, unchanged map pixels during hover/press,
release over Sydney after pressing London, inclusive edges, retained index/map
state and exactly one forward request. Marker/label draws match direct recovered
font/white/baseline calls in all four visual states in RGB565. The main music
handle is unchanged, and teardown removes map controls, animations and selection
without discarding the owned choice. Linux New User resets both results; Quit
and macOS return-to-launcher followed by launcher Quit exit with status zero.
An independent libtiff 4.7.2 RGBA oracle matches every decoded default-map pixel
byte before scaling and menu-alpha preparation, 512x512x4 bytes. LibTIFF was used
only for this temporary comparison, not linked into the engine.

The runs use dummy audio and isolated configurations/save folders under
/tmp/uplink-new-user-7. No profile writes or original-profile changes occur.
Captures, logs, native output, the coordinate oracle, decoded-pixel comparison
and separate architecture review diff are retained there. These checks establish
engine input, resource decoding and lifetime; they do not establish original
executable onboarding parity, exact textured-quad sampling, audible output,
profile persistence or the later explanation/connection stages.

New User group 8 builds and all 642 tests pass. Ten added tests cover all sixteen
index/map combinations, bounded high-byte credentials, reopening and target
isolation, case/backup/companion/cloud-lock collisions, listing failure,
invalid values before writes, short writes/finalize errors, cleanup failure,
every truncation length, identifier/checksum/version/stage/index/map/terminator
checks, filename/body mismatch, unchanged failed-load output, and retirement.
Form tests establish native-error precedence before storage errors, retained
fields and correction. Map tests establish no choice/request on failure, retry,
one successful write/handoff and a collision appearing after form submission.
Formatting and git diff --check pass. Engine changes remain within engines/uplink
and its tests.

Linux/DEFCON and macOS/original resource-backed runs reach the form and reject
an existing opaque case-colliding profile without changing it. After correction,
a directory occupying the new profile path causes a real save-opening failure;
the map shows its error box without selecting a location or requesting the next
page. Removing that obstruction and retrying succeeds. Python independently
decompresses the resulting file and checks the identifier, version, all fields,
exact length and CRC32. The engine's explicit reader also accepts it and rejects
the opaque fixture. Further map clicks and screen removal do not rewrite the
saved bytes. Music retains its
handle. Linux Quit and macOS return-to-launcher/launcher Quit exit with status zero.

Fresh processes reopen each resource set with the saved record, read its
registration/gateway/stage through Profiles, and find it alongside the opaque
fixture in the login roster. Selecting its row fills Name and literal PASSWORD
through existing caption animations. Retirement confirmation copies its complete
compressed bytes into the retired namespace, removes the active file and
refreshes the roster, leaving the opaque fixture unchanged. Both fresh-process
runs exit with status zero. These checks exercise existing roster/retirement
behavior; they do not add a Continue or gameplay consumer.

The runtime checks use dummy audio and isolated save/config folders under
/tmp/uplink-new-user-8. Native decompilation, unit/build output, captures, runtime
logs and a separate architecture review diff are retained there. No original
user profiles are read or changed. This verifies engine-owned onboarding
persistence, not native save compatibility, world generation, Continue/resume,
later gateway connection, audible output or original-executable runtime parity.

New User group 9 builds and all 657 tests pass. Fifteen added tests cover
explanation layout and Return routing, blank initial status from native caller
order, strict disconnect/departure/arrival/dialler/acknowledgement deadlines,
midpoint/destination geometry, digit filtering, single handoff, delayed updates,
removal during movement/dialling, missing platform assets and save-error retry
without repeating the connection. The departure test also verifies position
rechecks and no timer reschedule at the exact x=640 branch. Persistence tests
cover completion round trips,
unchanged selected-stage bytes, idempotence, both-file retirement, open/write/
finalize failures and retry, mismatched values, opaque or malformed companions,
and failed cleanup without overwriting the base or partial companion.

Formatting and git diff --check pass. Engine changes remain in engines/uplink
and test/engines/uplink; no Common changes were made.

Linux/DEFCON and macOS/original runs reach the explanation through the real menu
request consumer, compare its complete text against the recovered generator
string, and verify title/body/button/server geometry. Mouse Done and Return
both start the connection. Controlled updates exercise exact timer boundaries,
movement midpoints/destinations, all four dialler prefixes, 700-ms acknowledgement
and the strictly-greater-than-3500-ms completion boundary. The fourteen cached
sample keys map to voice buffers with one reverse-mail, one newmail and digit
1/2/7/1 requests, with no gateway ringout/pickup. Muting music for a shared-mixer
measurement produces nonzero effects PCM. The original music handle otherwise
remains unchanged. Captures include explanation, disconnect, departure/arrival
midpoints, dialling, acknowledgement, storage error and the cleared handoff view.

A directory at the completion path produces a real open failure in each run.
No handoff or automatic retry occurs, the selected-stage file stays byte-identical,
and dismissal plus mouse Retry or Return succeeds after removing the obstruction.
Python independently decompresses the companion and verifies stage, identity,
index/map, length and CRC32; the engine reader reports stage 2. Later updates do
not rewrite either record or emit another handoff. Linux Quit and macOS
return-to-launcher/launcher Quit exit with status zero. Fresh-process runs read
stage 2 and retire both complete compressed files byte for byte through existing
login controls, leaving the opaque fixture unchanged. A separate Linux run uses
normal frame updates and OSystem time for the entire gateway sequence, reaches
acknowledgement, persists completion, emits one handoff and exits with status zero.

Configurations, saves, native code/disassembly, captures, PCM, unit/build output
and a separate architecture review diff are under /tmp/uplink-new-user-9. Runtime
checks use dummy audio and isolated profiles. No original user profiles are
read or changed. These checks establish engine flow, resource decoding, audio
requests/mixing and persistence, not audible output or original-executable
onboarding/rendering parity. Continue/resume, first-run policy, explicit return
controls, native save compatibility, generated-world mutations and gateway OS/
desktop gameplay remain outside this group's verification.

New User group 10 completes all ten groups. The build and all 664 tests pass.
Seven added controller tests cover missing/saved first-time flags, listing
failure, no config writes on asset failure, owned restoration, preserved state
on stage-1 asset failure, one-time load error handling, completion return/Exit
and navigation teardown. Formatting and git diff --check pass. No shared-code
changes were made.

Linux/DEFCON and macOS/original resource-backed runs exercise the full
registration sequence, storage-error correction/retry, gateway completion and
the new completion screen. Its complete text explicitly identifies the next
unimplemented part of the game. Return/keypad Enter and mouse navigation
reconstruct login, reread both new and opaque roster entries and remove prior
controls, animations and diallers. Repeated cancellation before and during live
dialling preserves saved bytes and the original music handle. Unsupported,
missing and corrupt-companion loads show correctable login errors, consume the
request once and preserve editable fields; restoration of the isolated companion
allows another load. Successful completed loads ignore Code as the native
caller does. No return, resume or exit rewrites a profile.

Fresh Linux and macOS processes reopen completed profiles through Proceed.
Linux verifies the completion screen's Exit before later queued input; macOS
returns to login, retires both complete compressed files byte for byte and
refreshes the roster while preserving the opaque fixture. Both exit with status
zero. Quit and return-to-launcher/launcher Quit also pass in the full-flow runs.
Captures were inspected for completion text/navigation, the refreshed login
roster and the initial automatic-loading view.

Four sequential processes share an isolated policy configuration. A target
without a flag or agents starts onboarding despite a global false value and
persists its own true flag. Return persists false; explicit New User persists
true, which survives quitting. The next process starts onboarding even with an
unfinished profile present, returns to login and resumes that profile at the
explanation with its saved index and original-map flag despite the current
DEFCON default. Cancellation preserves its selected record; resuming again and
finishing creates the companion and completion screen. Return and retirement
remove both active files and preserve their raw retired copies. A third process
with no active agents retains login because its saved flag is false; Exit stops
before later queued New User input. A fourth target with an opaque roster and
no flag seeds its own false value without changing the first target or fixture.
All four processes exit with status zero. The runtime flags are checked from
the actual persisted INI, independently of the engine's in-memory state.

Native startup/default-option, Name-only loader and Script42 flag callers were
rechecked through the qualified Linux x86 program. Configurations, profile
fixtures, decompilation, logs, framebuffer captures and a separate architecture
review diff are under /tmp/uplink-new-user-10. Tests use dummy audio and isolated
save folders; no original user profiles are read or changed. These results
verify supported engine onboarding/resume, target policy, profile persistence
and teardown. They do not establish native executable onboarding/rendering
parity, audible output, native save compatibility, world generation, OS boot,
Options or desktop gameplay. Those paths require a separately agreed scope.

Initial game group 1 builds through build-uplink and all 668 tests pass. Four
new tests establish idempotent scoped registration, rejection of sibling control
removal, owned animation/selection teardown without affecting a sibling, replacing
remote/generic views through Interface, and per-owner message-box destruction.
Existing tests retain login scaling, images, keyboard/mouse routing, screen
replacement callbacks, registration validation, map selection, dialling, profile
errors and resume behavior. Formatting and git diff --check pass. No Common code
was changed.

Linux/DEFCON and macOS/original isolated resource-backed runs exercise registration,
collision correction, map selection, real profile-write failure/retry, gateway
explanation and connection, completion, return to the refreshed login roster,
opaque/missing/corrupt load errors and cancellation before/during dialling. Both
exit successfully with their original music handle retained. Fresh processes
reload completed records through the generic base; Linux uses completion Exit,
and macOS returns to login, retires both raw compressed records without changing
the opaque fixture, then returns to the launcher and quits successfully.

For each resource set, all 63 captured frames match the prior checkpoint above
the bottom tooltip rows. Complete map/completion captures are byte-identical;
the few full-frame differences are confined to animated tooltip prefixes. Remote
title/subtitle pixels also match. This establishes engine rendering/input and
ownership regressions, not original-executable rendering/onboarding parity or
audible output. Dummy audio and disposable profiles were used; no original
profiles were read or changed. Logs, captures, frame comparison, native evidence,
unit/build output and the separate architecture review diff are retained under
/tmp/uplink-desktop-1. Session construction, persistence extension and new desktop
regions remain the later groups in the sixteen-group plan.

Initial game group 2 builds through build-uplink and all 686 tests pass.
Eighteen additional tests cover shared gateway choices and starting values,
seeding failures, immutable onboarding promotion, alternating generations,
changed-state round trips, failed writes/finalization/cleanup, truncated/corrupt
records, stale/conflicting/overflowing generations, profile/target/stage
isolation, invalid references/text/inventory, recovery, orphan/locked names,
raw session retirement and explicit controller Retry/error ownership. Gray8 TIFF
checks cover raw/LZW prediction, row reset, both byte orders and rejection of
white-is-zero interpretation. No Common files changed.

Disposable full engine flows passed with Linux DEFCON and macOS original-map
resources at 1024x768. A real directory obstruction prevented the first session
write after gateway completion; the completion error retained registration,
waited without per-frame requests and succeeded only after explicit Retry.
Both flows created generation 1 and retained its bytes while saving generation 2.
Debugger-injected boot/speed/balance/message-subject/draft changes survived
Return to login, selection and a fresh process restart without rewriting either
slot or onboarding file. An independent Python reader verified headers, CRC,
exact record consumption, initial values/ordering and retained changes. Mail
and mission deletion persistence is verified by the compiled tests, not by
this runtime injection. Engine gameplay/boot UI does not expose these mutations yet.

The Linux real-backend recovery check loaded generation 1 after generation 2
was damaged, reported an error with both slots damaged without reseeding or
writing, and loaded generation 2 after restoring the files. Retirement then
preserved the raw compressed .usr/.tmp/.state0/.state1 bytes in the retired
namespace and removed their active counterparts. The opaque fixture remained
unchanged. Native/original profiles were neither read nor modified.

The default SDL presentation stalled inside Cocoa_GL_SwapWindow while
initGraphics initialized GUI rendering. Runtime checks used SDL_RENDER_DRIVER=software,
SDL_RENDER_VSYNC=0 and disposable INI vsync=false/gui_theme=builtin; no engine
or backend change was made for that environment issue. SDL audio ran during
these checks, but audible output was not assessed. Map and login captures match
the previous group byte-for-byte for both resource sets. macOS completion and
explanation captures also match; Linux differences are confined to animated
bottom tooltip rows 757..765. This verifies engine regressions, not original
executable rendering, RNG/world-simulation parity or interactive desktop gameplay.

Native evidence, build/test logs, runtime
scripts/captures/records, checks and the separate ignored-document review diff
are under /tmp/uplink-desktop-2. Group 3 remains the next implementation boundary.

Initial game group 3 builds through build-uplink and all 698 tests pass.
Twelve added tests cover initial wait/control registration, prior-frame width
sampling, package boundaries, fourteen-row/preceding-OK order, both final timer
steps, late updates without catch-up, wrap, failed boot saves with explicit
Retry, cancellation, resize/movement coexistence and shared animation lifetimes.
A compiled mixer test uses the existing synthetic WAV fixture to verify one
non-looping done sound per check at the existing quarter-volume setting; no
sound plays for the extra scheduling step. Controller checks verify unbooted
entry, boot-complete handoff and reload without replay or writes.

The Linux resource-backed full New User flow reaches boot after the original
onboarding/promotion error-retry regression. The macOS original-map flow resumes
a disposable unbooted profile, cancels a live download and selects it again to
restart from the initial wait. Both resource sets pass all eighteen package
caption and fourteen check-string/position checks against text extracted from
retail Linux Ghidra output. Each run tests strict timer boundaries, retains the
unmarked last row, obstructs .state1 with a directory, retains generation 1 and
live bootComplete=false after failure, and persists generation 2 only after
explicit Retry. Existing main music handle stays unchanged. Fresh processes
reload bootComplete=true into the desktop boundary without replay or writes.
No original profiles were read or modified; the copied profile bytes came from
our earlier disposable fixtures.

Download, complete-check and save-error render captures were inspected at
1024x768 using SDL's software renderer with vsync disabled, as in group 2.
Repeated offscreen draws match. Native executable rendering, fractional x87
clock origins, audible output, full world simulation and the actual desktop/HUD
remain outside this validation. The current final view is still the explicit
desktop placeholder; group 4 implements the independent owners and gateway
startup/setup and login pages.

Native metadata/decompiler/disassembly,
text comparison, build/tests, runtime scripts/logs and captures are under
/tmp/uplink-desktop-3 with separate source and ignored-architecture review diffs.

Initial game group 4 builds through build-uplink and all 706 tests pass.
Eight added tests exercise startup/setup/login widget placement and routes,
absence of Return activation, tutorial decline and explicit unavailable handling,
release-position/inclusive-edge activation, remote/local independence, retained
local selection/animation, local-before-remote updates, remote-only Return and
teardown across both domains plus a modal. Controller coverage now verifies
MainMenu snapshot cleanup at desktop entry and desktop/model preservation when
load or return-preload fails. Existing completion tests were updated to cover
the new first-entry and ordinary-login destinations and error-only view.

Retail Linux metadata, executable hash and exact program identity were rechecked.
GenerateLocalMachine, widget constructors/AddWidget/Create, page callbacks,
Script43, App::LoadGame, keyboard and local/interface update callers were
examined live. The complete setup caption compares exactly with extracted native
text; native widget data defaults are zero and Return/Escape bindings remain null.

Disposable Linux DEFCON and macOS original-map engine flows pass boot into
page 6, mouse-down rendering on OK, page 7, and links-boundary routing. Linux
exercises No; macOS exercises Yes plus the explicit tutorial-unavailable box.
Both test that Return leaves the startup/setup/welcome pages unchanged, that
MainMenu releases its screen/registration/gateway snapshots, and that return to
login clears Desktop/session before ordinary page-3 re-entry. The new pages
leave profile/companion and session-slot bytes unchanged. Existing boot failure,
explicit Retry, generation-1 preservation and generation-2 persistence checks
also pass before the desktop handoff. Fresh processes enter the ordinary welcome
without replaying boot, preserve the same active view/model after a missing-agent
load error, and return/reload without changing session records.

1024x768 startup/setup/welcome captures were inspected. Repeated draws are
identical; Linux/macOS captures match byte-for-byte except ordinary-welcome bottom
tooltip rows 759..763. Runtime used SDL software rendering and disabled vsync,
as in groups 2 and 3. This is engine rendering/input/ownership verification;
native executable execution, audible output, HUD/map/pane rendering and actual
tutorial/hacking gameplay remain unverified or unimplemented. All profile files
were prior engine-generated disposable fixtures; original saves were not accessed.
Local-pane independence uses compiled probe views; no production local pane is
presented until its planned domain group.

Native evidence,
text comparison, build/tests, runtime scripts/logs, inspected captures and
separate source/ignored-architecture review diffs are under /tmp/uplink-desktop-4.

Initial game group 5 builds through build-uplink and all 715 tests pass. Nine new
tests cover the 30-day calendar across all months/year carry and storage range,
native date formatting, strict clock thresholds/speed steps/no catch-up/pause,
logoff failure/retry/disconnected-route persistence, version-1 world/mail-date
migration without writes on load and rejection of day 31, header layout and
address selection, selected art independent of physical press, pause modal/input/
animation behavior and unrelated-modal clock progression. Controller tests use
injected shared HUD images and verify failure consumes logoff once while retaining
the desktop/model; real image loading and save-success routing use runtime checks.

The exact retail Linux program identity/hash was rechecked; HUD, Date carry and
update, CPU draw, connection reset/remote-host, Game load/speed/update and keyboard
callers were inspected, with disassembly for elapsed comparisons and date carry.
Date::AdvanceDay establishes 30-day months; Common Gregorian timestamp arithmetic
therefore remains only in legacy migration. The native next-event branch is
recorded as an implementation limit, not simulated by a fabricated event list.

Disposable Linux DEFCON and macOS original-map sessions pass header geometry and
caption checks, speed 1/2/3 selection/rendering, pause via Close and title,
blocked underlying logoff and no Return dismissal, current-host changes, blocked
inactive-slot save, retained active connection/view, absence of automatic retries,
explicit retry, generation-3/version-2 persistence, login teardown and reload.
Both fresh processes restore saved date/speed/disconnected route without rewriting
slots or replaying boot. A separate Linux first-boot run passes all 18 package
captions and 14 checks, failed boot-save/Retry, version-1-to-2 persistence, selected
speed-3 HUD construction, pause/resume and the gateway setup route.

1024x768 top-bar, speed, pause and logoff-error captures were inspected. Repeated
draws match. A suspected missing-glyph capture did not reproduce in direct pixel
comparison: gateway text pixels and decoded PNG rows match the previous checkpoint
exactly. Runtime uses SDL software rendering and disabled vsync. All sixteen WAVs
load in both resource sets and close.wav is routed through the existing cache/
mixer on successful logoff; audible output was not verified. This is engine
render/input/save/lifetime verification, not native executable or gameplay parity.
Only disposable engine-generated profiles were accessed.

Native evidence, builds/tests,
runtime scripts/logs/captures and separate source/ignored-architecture review
diffs are under /tmp/uplink-desktop-5.

Initial game group 6 builds through build-uplink and all 722 tests pass. Seven
new map tests cover native compact/control bounds at three resolutions, borrowed
image overlay rendering, 3x3 markers, planned-route suppression while disconnected,
background/target clipping, border order/hover/pressed colours, connected hop and
two-pixel stipple rendering, phase across segments, strict step timing, inclusive
release/hidden-corner routing, retained sibling controls/animations, inert hidden
connect strip, explicit connected-operation boundary and map/modal-only teardown.
HUD fixtures now supply map image handles; existing boot/controller tests also
exercise map construction and destruction through their existing desktop routes.

Retail Linux project/program identity, language, image base and imported-file
SHA-256 were rechecked before analysis. Compact creation/draw/update, coordinate
conversion, map mode replacement/removal, border and connection-strip callers
were examined live. Coordinate and size casts were checked against x87 assembly;
pattern initialization/table/cycle were verified in native bytes and assembly.

Disposable Linux DEFCON and macOS ordinary-map sessions pass actual image loading
and selection, initial map placement, disconnected/planned and three-hop connected
rendering, hover/press captures, release at the inclusive far edge, hidden-corner
expansion boundary, retained remote/header controls, paused stipple frame equality,
next-phase change, connected-operation boundary without state mutation, map
retention across gateway-page replacement, unchanged save files before explicit
logoff, owned-control teardown and logoff/reload back to a disconnected map.
The connected route is a disposable fixture injection, not a claim that connecting
is implemented. Captures were inspected at 1024x768 with SDL software rendering
and vsync disabled. No native executable, audible-output or full gameplay parity
claim follows from these engine runs.

Native evidence,
build/test output, runtime scripts/logs/captures and separate source/ignored-doc
review diffs are under /tmp/uplink-desktop-6.

Initial game group 7 builds through build-uplink and all 735 tests pass. Thirteen
new tests cover the initial five-link geometry/order and absent scroll/filter
controls, reserved/valid-row input and release edges, display cycling/tooltips,
immediate deletion with InterNIC protection and retained host/code data, the
exact scroll threshold, explicit literal name filtering through Return/Filter,
filtered deletion and row-offset retention, persisted link/display changes,
view-scoped teardown, scrollbar arrow bounds/callbacks, native thumb ratios,
empty/short lists, out-of-track dragging, release ungrab and owned-button removal.
Existing gateway/HUD/controller tests now construct Desktop with the required
session and shared links images. The test null backend has no EventManager;
release-position paging is therefore validated through real runtime input rather
than adding production fallbacks or changing the shared test backend.

The exact retail Linux project/program, architecture/image base and imported
file hash were rechecked. GenerateLocalMachine and LinksScreen construction
confirm type 2 with Close target -1. Link creation/draw/filter/delete/display,
scrollbox construction/draw/index/callback behavior and mouse routing were
examined live. x87 assembly confirms stored-scale truncation and scrollbar
thumb/drag conversion order. Native evidence is separate from fixture rendering.

Disposable Linux DEFCON and macOS ordinary-map runs pass initial row/image
presentation, hover/pressed captures, InterNIC no-op deletion, all display modes,
immediate deletion without confirmation, unchanged files until logoff, ordinary
save/reload, long-list header/filter/scroll creation, arrow steps, page releases
and the exact thumb-bottom edge, dragging outside the track, release ungrab,
filter/clamp callback ordering and stale-thumb behavior, case-insensitive name
matching, address nonmatching, empty results, shared byte editing/Escape/Return,
filtered deletion, owned-control teardown and long-list logoff/reload. Connected
operations remain explicit unavailable boundaries without route mutation.

Both fresh processes reopen 43 saved links and 46 retained fixture hosts, preserve
display modes on deleted and retained host records, verify live normal/colour/hidden
icon changes without rebuilding the view, reset presentation filter/
offset state, and leave save-slot/profile bytes unchanged on read. The longer
list is an engine-generated disposable fixture, not full-world generation.
Rendered initial/long/filtered/empty views were inspected at 1024x768 with SDL
software rendering and vsync disabled. Native OpenGL pixel parity and audible
output remain unverified. Only disposable engine-owned profiles were accessed.

Native evidence, final build/tests, runtime and
fresh-restart scripts/logs/captures and separate source/ignored-architecture review
diffs are under /tmp/uplink-desktop-7.

Initial game group 8 builds through build-uplink and all 744 tests pass. Nine
added tests cover ordered route append/single-hop removal, protected localhost,
route snapshots and persistence, empty Load, two-stage disconnected Cancel,
connected Save/edit/Load/Cancel guards, hidden/unsaved temporary-hop lifetime,
zoom limits/reopening and native fixed localhost target, candidate containment,
local-pane cleanup, quick-link guards and remote-transition map collapse.
Existing small-map pixel/stipple, input, controller and ownership regressions pass.

The retail Linux project, imported hash, language and base were rechecked before
map analysis. Decompiled callers, x87 instructions and constants establish the
layout, zoom/scroll, route and transition contracts documented above. The macOS
executable was not used to transfer behavior or addresses.

Disposable Linux DEFCON and macOS ordinary-map runs pass expansion by both
targets, actual map/close image loading, location hover/press panels, ordered route
edits, Save/Load, Cancel/Close, slider/step limits, edge pan and inclusive right-edge
input. They also pass connection-boundary preservation, connected-mode guards,
quick-link blocking, remote-transition collapse, logoff/reload and route-snapshot
restoration. Connected guards use an injected engine-state fixture; real dialling
and disconnection are group 9. Captures outside both vertical map edges remain
unchanged through hover and panning. Screens were inspected at 1024x768 RGB565
with SDL software rendering and vsync disabled.

Both fresh processes reopen the saved agent, retain savedRoute, reset the active
route to localhost, restore the route snapshot and zoom the large map. The native
localhost hover target stays fixed. Agent .usr/.tmp/.state0/.state1 bytes remain
unchanged through read-only loading, map actions and process exit. Only disposable
engine-owned profiles were used. Native OpenGL pixel parity, audible output and
unsupported task/account/trace state remain unverified.

Source/native evidence, build/test results, runtime
and fresh-process scripts/logs/captures, plus separate source/ignored-architecture
review diffs are under /tmp/uplink-desktop-8.

Initial game group 9 builds through build-uplink and all 754 tests pass. Ten new
tests exercise quick-link reset/completion cadence, map bounce routes, replacement
and localhost dialling, live-route versus selected-address completion, unsupported
destination state preservation, expanded disconnection/acknowledgement, pause,
remote replacement/teardown, retained desktop errors and shared public-page
navigation. Existing onboarding public-server, keypad, profile/session, map and
UI ownership tests pass. Test fixtures now compose DesktopImages with shared image
handles instead of supplying LinksImages directly.

The retail Linux project/program identity, imported SHA-256, x86 language and base
were rechecked before reading callers, dialler completion, App ownership/order,
connection predicates and generated destination/disconnection pages. No macOS
addresses or executable behavior were inferred from matching resources.

Disposable Linux DEFCON and macOS ordinary-map runtime flows pass supported
quick-connect, native keypad placement/digit prefixes, pause/resume, replacement,
public About/Menu/Membership navigation, registration/destination boundaries,
map bounce routes through an unsupported intermediate host, compact/expanded
disconnection, OK/Return, localhost dialling and immediate HUD/map synchronization.
They pass connected logoff/reload, restored route snapshots and logoff during an
active dial with no late callback. Read-only navigation/connection actions leave
profile/session files unchanged until the explicit logoff boundary.

Both fresh processes reopen a three-hop savedRoute and disconnected localhost,
Load/dial it to the public server, disconnect through the compact notice, use
the inclusive OK right/bottom event edge and quick-connect directly while retaining
the snapshot. The .usr/.tmp/.state0/.state1 bytes remain unchanged through these
actions and process exit. Only disposable engine-owned profiles were accessed.
Runtime scripts drive queued input and the existing update clocks; compiled tests
establish precise cadence separately. Public menus, keypad/paused-keypad, bounce
routes and gateway notices were inspected at 1024x768 RGB565 using SDL software
rendering with vsync disabled. Native OpenGL pixel parity and audible output
remain unverified, as do later access-log/trace/security effects.

Native evidence, build/test
results, runtime/fresh-process scripts/logs/captures and separate source/ignored-
architecture review diffs are under /tmp/uplink-desktop-9.

Initial game group 10 builds through build-uplink and all 761 tests pass. Seven
new toolbar/local-pane tests cover extended-product geometry, passive panels,
replacement/toggle/title-close, inclusive release edges, map independence,
animations during pause, software boundaries, pending diallers and teardown.
The local owner now accepts LocalInterface subclasses; older ownership fixtures
use that contract and failed preload/logoff checks retain a real local pane.

Both disposable Linux DEFCON and macOS ordinary-map runtime runs pass queued
mouse routing, toolbar motion keyframes, native panel bounds/titles, pane toggle
and title close, map expansion and pane-over-map order, software boundary,
pending-dialler preservation, remote-page replacement, logoff and in-process
reload with cleared selection. All five toolbar icons match their loaded assets
pixel-for-pixel at RGB565 in normal/hover/pressed and selected idle/hover/pressed
states. Repeated full redraws are stable. Captures were inspected at 1024x768
with SDL software rendering and vsync disabled. This verifies the engine with
both resource sets, not native OpenGL output or macOS executable behavior.
Audible output and the later pane contents/software menu remain unverified.

Native evidence, build/test output, runtime scripts/logs/captures and separate
source/ignored-architecture review diffs are under /tmp/uplink-desktop-10.

Initial game group 11 builds through build-uplink and all 769 tests pass. Eight
new tests cover padded catalogue names/order, multiline slots, malformed input
and transactional replacement, live inventory/capped bandwidth, native pane and
overview geometry, independent ownership/map restoration, missing definitions,
slot-to-program hover, retained scrolling and teardown. The earlier fixture
crash came from an incorrect scrollbar control name; the final suite passes
with the existing scrollup/scrollbar/scrolldown naming contract.

Both final resource-backed runtime runs pass with Linux DEFCON and macOS ordinary
maps. They exercise queued pointer input, caption values, populated/empty slot
hover, gateway layout placement, compact-map restoration, memory rows and grouped
program outlines, scroll offset across reopen, drag observation while speed is
zero, layout preservation through supported dial completion/remote replacement,
read-only profile records before logoff, and logoff teardown with cleared transient
memory state. The pause/scroll test injects capacity 100 and speed zero, then
restores initial values; the ordinary-map capture temporarily selects that map
variant and restores the accepted profile flag before logoff. Loading copied
profiles directly through MenuController leaves credential validation outside
this group's runtime assertions. Original save files remain byte-for-byte intact.

Captures were inspected at 1024x768 RGB565 using SDL software rendering with
vsync disabled. Full redraws are stable. The HUD Upgrades heading is checked
against Fonts' rendered glyph pixels; this caught and corrected registration
order relative to the overlapping hardware text area. Both resource sets show
the heading after the fix. These are engine runtime checks using native-informed
contracts, not native OpenGL pixel comparisons or audible-output validation.
Native save import, dynamic gateway mods, hardware purchases and task execution
remain outside scope. The architecture/source evidence uses only verified retail
Linux addresses; macOS resources do not establish macOS executable parity.

Native evidence, build/test output, runtime scripts,
logs and captures, plus separate source/ignored-architecture review diffs are
under /tmp/uplink-desktop-11. Final test/build output is build-final.log and each
resource set's successful runtime is runtime-final.log with hardware-passed.

Initial game group 12 builds through build-uplink and all 778 tests pass. Nine
new tests cover rating-table bounds and failed replacement, passive text and
caption lifetime, finance polling/deltas, pending-account dial ownership,
shared menu movement/routing, read-only account identity/balances, loan APR
thresholds, pause/keyboard dispatch, unsupported destinations and disconnect.
Existing public-server/onboarding, toolbar, hardware/memory, profile/session and
connection tests pass with the shared MenuImages and section-heading renderer.

Final disposable Linux DEFCON and macOS ordinary-map runtime runs pass status
and finance toolbar routing, native bounds/captions, selected account hover,
queued account dialling, source-pane/remote replacement during the dial, bank
menu icon/text actions, unsupported page preservation, View Account identity,
balance/loan/APR, label hover, unassigned Return, Escape/OK return, independent
local-pane lifetime, disconnection and saved logoff teardown. Loading a copied
profile directly through MenuController leaves login credential handling outside
these assertions. Read-only actions leave .usr/.tmp/.state0/.state1 bytes unchanged
until logoff. Original profiles still match their recorded hashes. The macOS run
temporarily selects the ordinary map, recreates its controls and restores the
accepted profile flag before logoff; no macOS executable behavior is inferred.

Captures were inspected at 1024x768 RGB565 using SDL software rendering and
vsync disabled. Repeated full redraws are stable. Status and finance-total
pixels outside glyphs match the underlying panel, exercising native text_draw's
background-preserving behavior. Section-heading glyph checks cover both Status
and the reused Hardware renderer, including its overlapping HUD Upgrades text.
These are engine runtime checks against native-informed contracts. Original
OpenGL pixels and audible output remain unverified. Multiple accounts, bank main
menu/statement/transfer/loan-management pages, account transactions, interest
accrual, criminal/award progression and original-save import remain outside scope.

Native evidence, final build/test
output and runtime scripts/logs/captures are under /tmp/uplink-desktop-12, with
separate source.diff and architecture.diff review files. The successful runtime
logs are runtime-final.log and each resource set has a finance-passed marker.

Initial game group 13 builds through build-uplink and all 788 tests pass. Ten
new tests cover category timing/availability, immediate submenus, slot order and
highest versions, duplicate version rows, strict hover deadlines, retained current
control versus visible/programmatic highlight, non-rearming hover, exact displayed
version matching, unavailable tasks, blank-release dismissal, pause and teardown.
The toolbar regression now expects launcher controls instead of its removed
unavailable placeholder. Existing input, links/map, hardware/memory, account,
profile/session and onboarding tests pass with the shared hover helper.

Final disposable Linux DEFCON and macOS ordinary-map runs pass queued category
and program navigation, unavailable categories, highest-version display, version
rows, pause/resume with fresh hover, retained pane/remote controls, passive versus
blank releases, task-boundary messages and logoff cleanup. A second File_Copier
copy at version 2.0 is injected into a free slot for the version-menu checks and
removed before saving. The macOS map flag is also restored before logoff.
Read-only actions leave copied .usr/.tmp/.state0/.state1 files unchanged until
logoff, and the original profile hashes remain unchanged. Loading copied profiles
directly through MenuController leaves credential handling outside this run.

Both actual sound caches contain the decoded softwaremenu.wav. Each run records
six menu-effect requests from queued input and no runsoftware.wav request.
Debugger expressions advance the version deadline; effect calls made inside
expressions are not included in that request count. Existing mixer tests cover
shared WAV lifetime, voices and volume. Audible output remains unverified.

Captures were inspected at 1024x768 RGB565 with SDL software rendering and vsync
disabled. Repeated redraws are stable. Font-pixel checks verify idle 0.85 text
opacity and full opacity for the retained program anchor while hovering versions.
Ghidra/disassembly establishes native menu geometry, callback order, timing and
version-pointer spacing separately from these engine rendering checks. Native
OpenGL pixel parity, arbitrary software catalogue metadata, purchases, task
execution and original-save import remain outside this group.

Native evidence, build/test
results and runtime scripts/logs/captures are under /tmp/uplink-desktop-13, with
separate source.diff and architecture.diff review files. Successful runtime logs
are runtime-final.log and each resource set has a software-passed marker.

Initial game group 14 builds through build-uplink and all 798 tests pass. Ten
new tests cover mail notification movement/toggle and repopulated stale slots,
reader layout/passive fields/body sections, stale message identity before
Delete/Reply, integral polling/removal, reply reveals and retained attachment,
field bounds/Tab/Escape priority, draft save/logoff/reopen, duplicate contacts,
slot-order file selection and Clear. Existing onboarding, profile/session,
button/font/scrollbar, map/links, hardware/memory, status/finance and software
launcher tests pass. clang-format --dry-run --Werror and git diff --check pass.

Final disposable Linux DEFCON and macOS ordinary-map runs pass native-informed
mail icon/reader/composer geometry, hover tooltip/selection, close/reply/delete,
queued text edits/Tab/newline/Escape over the bank account remote view, contact
and file pickers, attachment metadata, pane replacement, unavailable Send,
open-draft logoff and subsequent session reopen. Message deletion and the last
queued edit persist; the attachment remains until Clear. An injected second
message records exactly one queued newmail.wav request, moves to the next slot
and is removed before saving. Read-only actions and in-memory edits leave copied
.usr/.tmp/.state0/.state1 bytes unchanged until logoff. Original profiles still
match their recorded hashes. The macOS run selects the ordinary map and restores
the accepted profile flag before logoff. Profiles load through MenuController;
credential-entry validation is outside these runtime assertions.

Captures were inspected at 1024x768 RGB565 with SDL software rendering and vsync
disabled. Repeated redraws are stable. Pixel checks compare empty and long body
renders outside the entire body/scrollbar rectangle, and scrolling changes the
visible text while staying clipped. A 100-line draft grows its range and reaches
its bottom. Short read-only text exercises both the four-item wrapped range
including the shared wrapper's final blank line, and native's default 15-item
range for text of four bytes or fewer. These engine runtime checks are separate
from Ghidra evidence. Native OpenGL pixel parity and audible output remain
unverified. Mail dispatch, data copy/transfer, incoming attached-data persistence,
mission execution and native-save import remain outside this group.

Evidence, final build/test output, runtime scripts/logs/captures and separate
source.diff/architecture.diff review files are under /tmp/uplink-desktop-14.
Each resource set's runtime-final.log ends in MAIL_RUNTIME_PASS and has a fresh
mail-passed marker.

Update this boundary when the remaining paths are implemented and exercised.
Keep temporary oracle programs and test logs outside tracked source; the
architecture document records contracts and reproducible entry points.

## Standalone M10a UN05 mapping, 2026-11-04

The standalone [Un05Decoder](src/audio/un05_decoder.h) replaces the ScummVM shared
tracker boundary with owned input, one explicit MikMod owner and bounded stereo
PCM reads. [Evidence](docs/evidence/un05-decoder.md) records fresh exact Linux
program identity and SgPlayMod/SgStopMod reads at 0x08173630/0x081735c0. Native
stop/free-before-load and failed replacement remain explicit. Volume and infinite
outer playback are deferred, and no native sample-output comparison is claimed.

Pinned MikMod 3.3.16 loads the authored valid fixture and six optional Linux retail
prefixes with the source-recorded module geometry. Rewind reloads and resets DSP;
local hash-checked fixes reset noise history and remove undefined signed sample
promotion. These are standalone mechanism contracts, not historical ScummVM
validation. Device/effects/playlist and audible acceptance remain M10 work. No
pack behavior, text or persisted gameplay identity changes. The original source
checkout remains read-only; its [dated comparison](docs/source-revisions/2026-11-04-un05-decoder.json)
includes the shared backend paths outside the original engine inventory.

## Standalone M10b WAV/effect mapping, 2026-11-04

[Wave decoding](src/audio/wave_sample.h) uses pinned SDL for complete PCM WAVs,
retaining original rate/channels in owned s16 data. [EffectVoices](src/audio/effect_voices.h)
replaces ScummVM's encoded-byte streams with cached immutable PCM and independent
one-shot cursors, preserving shared 15-voice and selective replacement contracts.
Failure leaves old cache/voices intact. Generational handles protect reused slots;
cache/block bounds are explicit standalone limits. No device or mixer is added.

[Evidence](docs/evidence/wav-effects.md) records fresh Linux SgInitialise,
SgPlaySound and SgShutdown reads at 0x081737a0/0x08173680/0x08173770 and native
22,050-Hz S16 stereo, 16 allocated/one reserved channel, quarter gain and one-shot
requests. Device, gain/mute and live game/UI requests remain later M10 slices.
All 48 optional Linux sounds.dat WAVs match independent PCM bytes; this is a
format/output result, not audible/native device parity. The source
[comparison](docs/source-revisions/2026-11-04-wav-effects.json) remains read-only.
No behavior, catalog, runtime or gameplay save identity changes.

## Standalone M10c SDL output mapping, 2026-11-04

[AudioOutput](src/audio/audio_output.h) composes owned effect/UN05 mechanisms
with SDL3 logical-device and bound-stream lifetime. Control-thread decoding and
bounded queues feed SDL mixing/resampling. Effect EOF retains its slot until
both queued input and flushed output drain. Gain is an independent validated
mechanism input; native defaults and playlist/UI requests remain selected policy
work. The mechanism currently plays one pass and the normal app remains silent.

[Evidence](docs/evidence/audio-output.md) records fresh exact Linux identity and
SgInitialise/SgShutdown/SgPlayMod/SgStopMod reads at
0x081737a0/0x08173770/0x08173630/0x081735c0. Native format/channel budget and
stop-before-replacement inform the owned boundary; no SDL1/SDL3 mix, clipping,
latency or listening parity is claimed. SDL dummy-device postmix tests exercise
overlap/resampling, gain/mute, selective failure/replacement and teardown with
another logical device retained. The [source comparison](docs/source-revisions/2026-11-04-audio-output.json)
remains read-only. No dependency, pack API, catalog, runtime or save identity changes.

## Standalone M10d1 selected menu music, 2026-11-04

Historical mapping; [L1d18](docs/evidence/cpp-menu-music.md) retires the policy VM
and Lua file and records current C++ ownership.

[MenuMusicPolicy/MenuMusic](src/audio/menu_music.h) activate selected menu.music
through ContentSet and execute staged commands with Resources/AudioOutput. The
base Lua provider scripts/menu_music.lua owned the six
track keys, request/enabled/index rule and exact 85/128 infinite-current-track
request. C++ repeats retained input in the same SDL stream without selecting a
track or reopening resources. Inactive/external-stop advances; same-main requests
and enabled sync preserve playback. Disable resets while retaining source intent.

[Evidence](docs/evidence/menu-music.md) records fresh native Init_Music, append
order through AddSong/PutData, Play/NextSong/Update/Stop/Finished, Options enabled
branches and musicVol/SgPlayMod disassembly. Raw x87 float/double constants and
round-toward-zero confirm 85, despite rounded decompiler text. Main request timing
and disabled intent follow the current source model; native automatic failure
retry, Options and different-playlist fades are not claimed. No retail/native
runtime or listening result is added. The [source record](docs/source-revisions/2026-11-04-menu-music.json)
remains read-only. Base 0.32.0/runtime v32 changes gameplay identity; no display
text, save wire or persisted Lua-state API changes. Frontend music is M10d2.

## Standalone M10d2 frontend music, 2026-11-04

[Frontend](src/app/frontend.h) owns one device/selected music instance across its
screens. Constructor completion prepares requested playback before first draw;
login/loading/Load set pending intent. Screen updates service real-time audio
before autosave/preferences, independent of session speed. Active rules wake at
16 ms, including silent custom providers. Accepted close cancels after saving;
failed close retains music; music errors end the run and unwind the owners.

[Evidence](docs/evidence/frontend-music.md) checks native Login/FirstTime Create,
Run_MainMenu, setcallbacks, GciIdleFunc, GciMainLoop and idle. Native animations,
audio and app update order is distinguished from the retained standalone
clock/UI order. The [source record](docs/source-revisions/2026-11-04-frontend-music.json)
remains read-only. No pack/runtime/save identity changes. Physical playback,
listening, effects and saved audio options remain separate acceptance work.

## Standalone M10d3 shared-control click, 2026-11-04

Historical mapping; [L1d19](docs/evidence/cpp-click-sound.md) retires the Lua
configuration and records fixed C++ ownership.

[ClickSound](src/audio/click_sound.h) activates selected ui.click configuration
through ContentSet, validates one staged resource/gain choice, preloads it and
releases the VM. Base Lua chooses sounds/mouseclick.wav at exact native 32/128.
AudioOutput retains per-sample gain separately from the effects master and uses
the shared fifteen-voice budget. Missing/corrupt samples stay unavailable once;
invalid scripts reject without fallback. The source preload model differs from
native retry-on-click after a failed load.

ButtonManager press feedback runs after identity-checked pressed state, including
repeats. Frontend binds its active manager before dispatch, preserving passive
and custom down paths across screens/dialogs/Desktop. Hover, release, activation
and editing add no click. Accepted close stops effects after saving and blocks
late feedback. [Evidence](docs/evidence/click-sound.md) records fresh native mouse,
button_click, EclClickButton, SgPlaySound and channel initialization reads. The
[source record](docs/source-revisions/2026-11-04-click-sound.json) remains read-only.
Base 0.33.0/runtime v33 changes gameplay identity; no catalogs/wire/state schemas
change. Onboarding effects, settings and physical/listening acceptance remain open.

## Standalone M10d4a initial connection sounds, 2026-11-04

The selected initial-loading Lua provider now preloads twelve initial/digit samples
and requests native quarter-gain newmail, accepted digits, ringout and pickup at
its existing phase boundaries. LoadingSequence stages bounded commands and exposes
only successfully accepted requests; failure/cancellation drops queued audio.
Frontend drains before public-server handoff through EffectPlayback and the shared
AudioOutput cache/voices. Reuse preserves active samples; unavailable keys skip
once and full voices do not steal. Pickup survives the old screen's removal.

[Evidence](docs/evidence/loading-sounds.md) records fresh Script31/92/32,
PhoneDialler DialNumber/UpdateSpecial/UpdateDisplay and SgPlaySound reads. Native
world creation is not moved into this UI handoff; the supported source model is
retained. Entry-only preloading differs from source app-wide startup loading and
native failed-load retries. [Source comparison](docs/source-revisions/2026-11-04-loading-sounds.json)
remains read-only. Base 0.34.0/runtime v34 changes gameplay identity; no display
text, wire or persisted-state API changes. Gateway/boot and other UI effects,
settings and physical/listening acceptance remain open.

## Standalone M12a2 gateway layout, 2026-11-06

The standalone View Gateway action now activates selected desktop.gateway-layout
policy through ContentSet. Fresh native Create 0x080695a0, Remove 0x08069240,
draw callbacks and x87 scaling disassembly establish the overlay, local/map
handoff, separate-half centering, intrinsic images, slot occupancy/tooltips and
no-op slot releases. Close restores compact mode and preserves independent
local/remote siblings. Repeated entry does nothing, including no close cue.

Lua owns occupancy, memory division, bandwidth cap, tooltip IDs/arguments and
close intent. C++ owns validated snapshots, geometry, resources/textures and
reversible controls. Hidden map owners survive without polling/drawing; close
resumes compact controls. Source-model numeric CPU/security-label adapters and
lazy selected-image preparation are explicit. Base 0.49.0/runtime v49 version
the new hosts without saved fields/schema changes. See
[evidence](docs/evidence/gateway-layout.md),
[source comparison](docs/source-revisions/2026-11-06-gateway-layout.json) and
[pack API](docs/CONTENT_PACKS.md#implemented-m12a2-gateway-layout).
Synthetic checks do not establish native visual/audio parity or memory/purchase
behavior. Imported ScummVM claims elsewhere retain their original scope.

## Standalone M10d4b gateway and boot sounds, 2026-11-04

Selected gateway-connection/session.boot Lua now owns native departure/arrival,
accepted digits and fourteen check-row cues at quarter gain. Gateway acknowledgement,
boot download and terminal completion remain silent. Shared bounded commands publish
after successful UI updates. Frontend executes only installed owners, checks Return
first and drains before save/handoff; preparation and completion retries cannot
replay discarded or consumed requests.

[Evidence](docs/evidence/gateway-sounds.md) records fresh Script34/35/93/36/40/41/42,
PhoneDialler::UpdateDisplay and SgPlaySound reads. It links the unchanged strict
>109-ms dialler evidence and separates new publication/API decisions from native
behavior. [Source comparison](docs/source-revisions/2026-11-04-gateway-sounds.json)
retains the read-only original checkout. [Native evidence](docs/evidence/cpp-gateway-boot.md)
maps keys, triggers, grants and unsupported boundaries. Base 0.35.0/runtime v35
rejects older gameplay records read-only; API/wire versions remain fixed.

Synthetic checks do not establish audible/native timing, sample/mix parity or
other-platform execution. Saved audio settings and other UI consumers remain M10 work.

## Standalone M10d5 saved audio settings, 2026-11-04

Preferences v2 now stores independent source music/effects master volumes,
global mute and native-mapped music enable. Native Options::CreateDefaultOptions
0x080fb980 defaults sound_musicenabled to one; GenericOptionsInterface::ChangeOptionValue
0x080e9ca0 stops or requests main. Source Engine defaults/synchronization supply
192/256 master volumes and global mute, separately from native 85/128 track and
quarter sample gains. No native sliders or options-file import are claimed.

Frontend applies one checked snapshot before playback, including explicit login
override. Invalid startup reads retain login and require explicit retry. Audio
writes preserve first-time state, including unset, and save before application.
Global mute preserves streams; default music disable stops/resets through the
selected Lua provider. C++ constrains masters independently of custom policy.

[Evidence](docs/evidence/audio-settings.md) records exact native/source boundaries,
format compatibility and synthetic gain/failure checks. [Source comparison](docs/source-revisions/2026-11-04-audio-settings.json)
keeps the original checkout read-only. Base/runtime v35 and gameplay/save identity
remain unchanged. Options UI, physical/listening and other-platform acceptance
remain separate work.

## Standalone M11b2a route snapshot, 2026-11-04

Fresh read-only Linux Ghidra reads of SaveConnectionClick 0x08082630 and
SaveCurrentConnection 0x08082500 establish unconditional ordered deep copy,
including localhost, followed by "Connection saved". EclRegisterCaptionChange
0x08178780 supplies 50 ms per native byte. Neither Save function calls audio or
filesystem persistence. [Evidence](docs/evidence/route-snapshot.md) records exact
program/revision identity, source differences and verification limits.

Standalone ExpandedMap now stages save_route and optional selected status through
the existing desktop.expanded-map provider, validates before publication and
preserves the source's SessionState::savedRoute persistence boundary. Native owns
its list in the map object; native save-file parity is not claimed. Default Lua
owns Save policy/text; C++ owns captured hops, candidate integrity and reveal.
Base 0.38.0/runtime v38 adds desktop-route-snapshot-v1 without changing save wire
versions. Edit/reset/load, addlink and connection/dialling remain later slices.

## Standalone M11b2b route edits and Load, 2026-11-04

Fresh Linux LocationClick 0x08087060, AddOrRemoveVLocation 0x08120a90,
AddVLocation 0x08120950 and LocationIncluded 0x0811fc90 reads establish single-hop
removal from index 1 or append, preserving other order and localhost. Addlink is
requested after mutation at native quarter gain. LoadConnection/Click 0x08082390/
0x08082490 reset then append saved entries without success feedback; connected
Load/location requests use the existing disconnect-first caption. CancelClick
0x08086be0, GetTarget 0x0811fac0 and Reset 0x08120a40 establish supported gateway
Cancel/reset behavior. Remote-host collapse and Reset's two extra native fields
remain unrepresented. [Evidence](docs/evidence/route-edits.md) separates these
native observations from the source's persisted snapshot model and new pack API.

Selected desktop.expanded-map Lua now owns toggling, reset/load choice and cues.
C++ validates captured-address operations, preflights selected presentation and
publishes model/controls/layout/caption/audio together. Temporary numeric controls
capture stable addresses; surviving controls and localhost retain identity.
Frontend consumes published addlink commands through the shared audio owner.
Base 0.39.0/runtime v39 add desktop-route-edit-v1 without new catalogs, persisted
fields or wire formats. Connection/dialling and full native parity remain open.

## Standalone M11b3d1 financial local pane, 2026-11-05

FinancePane/View now implements the first independent local pane over Desktop's
shared controls/dialogs. Selected desktop.finance Lua owns strict polling,
previous-balance/sentinel/delta policy and action intents; selected navigation
owns local selection and close cues. The existing one-account SessionState is
read-only to this provider. Account activation remains explicitly unavailable
until the bank dial/menu slice. This is an M12 prerequisite brought forward for
the native M11 account trigger, not completion of either milestone.

[Evidence](docs/evidence/finance.md) records exact Linux identity, fresh Create/
Update/draw/local-close reads, x87 geometry truncation and the native signed
32-bit delta. The source adapter uses a wider delta; standalone preserves native
wrap. UI ticks replace epoch seconds, typed fields replace caption parsing, and
localized loading stays a whole message. Alpha 217 follows the source RGBA8 adapter,
without claiming native GL raster parity. [Source comparison](docs/source-revisions/2026-11-05-finance.json)
and [native evidence](docs/evidence/cpp-finance-pane.md) identify
what was adapted and extracted. Base 0.44.0/runtime v44 adds local/finance grants
without session-field or wire changes; old gameplay identities reject read-only.
Multiple accounts, bank pages/transactions and physical/native parity remain open.

## Standalone M11b3d2 account dial and bank menu, 2026-11-05

Finance/account now reaches the selected gameplay dialler and bank page 3 menu.
Fresh Ghidra ClickAccountButton/AfterPhoneDialler reads prove retained bank/number,
reset before and after dial, Name/Security restoration and page 3. Person account
creation supplies security 3, permitting the menu's five threshold-10 options.
The record-construction overload 0x08109300 writes Name from the account number;
it is separate from the human owner used by account overview. SetSecurity
0x081080c0 stores the level subsequently copied into the record.
WorldGenerator supplies company heading, captions/tooltips and destinations;
MenuScreenInterface supplies geometry, movement and release routing.

[Evidence](docs/evidence/bank-menu.md) records exact identity/revision and separates
those native contracts from the standalone one-account grant. Selected navigation
and desktop.bank-menu Lua own policy/IDs/order/durations; C++ owns retained
agent/bank/number, mode guards, candidate publication, shared controls/images and
view lifetime. Account dial preserves source expanded-map lifetime until accepted
remote replacement, while local finance may close independently. Every remote
replacement path now retires the bank owner/grant.

[Source comparison](docs/source-revisions/2026-11-05-bank-menu.json) and
[provenance](docs/evidence/cpp-bank-menu.md) retain the read-only
original and map fourteen new contextualized keys. Base 0.45.0/runtime v45 change
gameplay identity without new persisted fields/schema/wire versions. All five
menu destinations currently report unavailable; account overview follows next.
Arbitrary login/accounts, native world/security and full parity remain unimplemented
or unverified. Synthetic and installed checks do not establish native execution.

## Standalone M11b3d3 account overview, 2026-11-05

Historical mixed mapping; [L2a](docs/evidence/bank-loan-terms.md) separates selected
loan terms from C++ polling/presentation/actions.

Fresh Linux AccountScreenInterface Create 0x0808a4a0, Update 0x0808a0a0,
CloseClick 0x0808ab00 and EscapeKeyPressed 0x0808ab70 prove page-12 layout,
owner/number identity, strict >5-second polling and return to generated page 3.
Update disassembly confirms signed inclusive loan thresholds 3000/7000/10000
for 20/40/70 percent, otherwise 100. BankAccount SetOwner 0x08108180 writes
the separate human owner at +4; authenticated Record Name remains numeric.
[Evidence](docs/evidence/bank-account.md) records exact binary/revision and the
source's immediate-first-poll/UI-uptime adaptation to native epoch seconds.

Standalone BankAccountPage/View borrows shared services and reads one captured
snapshot per selected call. desktop.bank-account owns polling/APR/text/return
policy. Selected navigation changes account/menu only behind the accepted
transient grant; preparation/error/retirement preserve local and remote ownership.
Base 0.46.0/runtime v46 capture the bindings without persisted field/wire changes.
Other bank pages, interest/transactions, arbitrary accounts/security/world effects
and full native/other-platform parity remain unsupported or unverified.

## Standalone M11b4a shared scrollbar, 2026-11-05

[ScrollBar/ScrollBarView](src/ui/scroll_bar.h) now provide the scoped C++ mechanism
needed by the next long-Links slice. Fresh ScrollBox CreateInterface/DrawScrollBar,
step/page/grab/setter and mouse dispatch reads confirm geometry and release order.
UpdateGrabScroll disassembly establishes x87 intermediates and truncation despite
misleading float temporaries in the decompiler. [Evidence](docs/evidence/scroll-bar.md)
records exact program/revision, source comparison and native/source API differences.

The widget shares ButtonManager and preloaded arrow images, permits callback-time
retirement, observes an SDL event copy before shared dispatch and restores renderer
state. Bounded setter notifications and the full-track empty thumb follow the
source adapter. Focus loss and invalid coordinates have explicit platform handling.
No Lua/gameplay/save contract changes; current base/runtime remain 0.46.0/v46.
Live Links filtering/scrolling is still pending in M11b4b, and its existing
threshold rejection remains. Native interactive/GL and other-platform parity are
unverified.

## Standalone M11b4b filter recovery and editable replacement, 2026-11-05

Fresh Linux LinksScreenInterface ApplyFilter 0x0809f080, ReturnKeyPressed
0x0809f610, FilterClick 0x080a01f0 and DeleteLinkClick 0x080a0c10 establish
full-name literal substring matching, apply triggers and deletion refresh order.
LowerCaseString 0x0804fee0 folds ASCII A-Z only. SetFullList first applies null;
delete then applies the typed caption and restores the old row offset when the
field exists. Row offset and scrollbar index remain separate. [Evidence](docs/evidence/links-filter.md)
records exact identity/revision, control geometry/strings and source differences.

M11b4b1 adds the standalone prerequisite for an editable remote page: reversible
control replacement also snapshots and restores editable order. Failed editor
preparation leaves the old owner usable; committed retirement preserves reused
IDs and hands SDL input to the new editor only on focus. This is C++ ownership,
without a new native/gameplay rule. Base 0.46.0/runtime v46 remain fixed. Live
filtering and its selected Lua/catalog contract remain M11b4b2. Native parity is
unverified.

## Standalone M11b4b2 live Links filtering and scrolling, 2026-11-06

Historical mixed API; [L2b](docs/evidence/world-link-policy.md) separates selected
permission from C++ filtering/navigation.

Fresh exact-path Linux reads rechecked ApplyFilter 0x0809f080, DeleteLinkClick
0x080a0c10, LowerCaseString 0x0804fee0 and CreateScrollBarAndFilter 0x0809eb90
at the same saved revision. [Evidence](docs/evidence/links-filter.md) now maps the
live consumer. Selected desktop.links Lua owns explicit apply and full-name
ASCII/literal matching; seven new catalog entries own header/filter text.

C++ publishes prepared rows with saved index/address identity, separate row offset
and thumb index, native two-filter deletion refresh and retained threshold controls.
The shared editor/scroll observer dispatch once through Desktop, handle window
lifecycle while blocked, and retire on remote replacement. Notifications retain
the prepared callback rather than allocating a copy during publication. Base
0.47.0/runtime v47 version the new exports/host; API 1 and persisted fields/wire
formats stay fixed. Catalog-only changes preserve gameplay identity. Prior v46
records require explicit migration. Native/other-platform parity, other list types,
expired hosts and new-link storage remain unimplemented or unverified.

## Standalone M12a3 memory inspection, 2026-11-06

Selected desktop.memory now supplies source-model slot grouping, first/last
boundaries, captions and highlight/close intents. Fresh MemoryInterface Create,
Update, Draw, Highlight, Click and Remove reads establish zero-based numbering,
48-row geometry, grouped outlines, first-block captions and retained view state.
DataBank lookup and TaskManager targeting were checked separately; row release
remains read-only until the task subsystem is migrated. C++ owns snapshots,
shared scroll/input, formatting and byte-alpha drawing. Lua owns the rule.

[Evidence](docs/evidence/memory-pane.md) records exact native anchors, source-model
file/type and capacity-refresh adapters, and remaining acceptance limits.
[Source comparison](docs/source-revisions/2026-11-06-memory-pane.json) preserves
read-only source provenance. Base 0.50.0/runtime v50 version new hosts and exact
number styles without saved fields/schema changes. See the
[pack API](docs/CONTENT_PACKS.md#implemented-m12a3-memory-inspection).
Synthetic driver checks are separate from native visual/audio or task parity.

## Standalone M12b agent status, 2026-11-06

Selected desktop.status now owns native label tables, default index bounds,
grade, initial legal text and reveal rates. Fresh StatusInterface Create/Update/
MiniTitleDraw/TitleClick, rating getter/table reads and caption instructions
establish the entry snapshot, no-op update, 17-index grade and float-rate timing.
The 28 native labels map to catalog IDs, preserving Veteren and TERMINAL.
C++ reuses shared reveals, text and reversible local controls; UI animation
continues during pause. Reopening reads changed ratings. Invalid default indices
and provider errors preserve the prior view and never call a fallback rule.

[Evidence](docs/evidence/status-pane.md), [source comparison](docs/source-revisions/2026-11-06-status-pane.json)
and [pack API](docs/CONTENT_PACKS.md#implemented-m12b-status-inspection) separate
native facts, the source adapter and custom presentation. Source legal None and
no awards remain explicit initial-state limits; convictions, awards and rating
progression are not simulated. Base 0.51.0/runtime v51 version the hosts/rule
without new saved fields or schema changes. Synthetic checks are separate from
native visual/audio, retail playthrough and other-platform acceptance.

## Standalone M12c1 launcher input prerequisite, 2026-11-06

Fresh button_highlight/getcurrentbutton, passivemouse, hit-test and launcher
hover/update reads confirm that the delayed version menu uses a retained name,
not visible highlight. Shared ButtonManager now preserves that distinction and
exposes its existing inclusive frontmost query. Map/link/notification hover
delegates to the shared helper; memory and dialler feedback remain highlight-only.
Explicit screen reset/clear still discard interaction as a source-adapter choice.

[Evidence](docs/evidence/launcher-input.md) records native anchors and
[source inputs](docs/source-revisions/2026-11-06-launcher-input.json). No launcher
policy, task execution, script host, catalog or saved-state change lands here.
Base/runtime v51 and gameplay identity stay fixed. M12c2 remains the software UI
slice; native visual/audio and other-platform acceptance remain separate.

## Standalone M12c2 software launcher, 2026-11-06

Selected desktop.software now owns native category availability, first-slot/
highest-version grouping, duplicate-preserving versions, strict one-shot hover
timing, motion durations, menu cues and launch intent. Fresh SWInterface and
starting-data reads establish these contracts. C++ reuses M12c1 retained hover
identity, shared input, gradients and text, with checked slot-ordered snapshots
and reversible publication. The source HUD pause gate is retained while UI
motion continues; native paused playthrough has not been performed.

[Evidence](docs/evidence/software-launcher.md), [source comparison](docs/source-revisions/2026-11-06-software-launcher.json)
and [pack API](docs/CONTENT_PACKS.md#implemented-m12c2-software-launcher) separate
native facts from adapters and custom differences. The source model maps only
three starting titles; unknown metadata rejects before controls publish. Native
one-decimal float selection stays independent of translated captions. Exact
live matches report task execution unavailable, without a run cue, save or
inventory mutation. Base 0.52.0/runtime v52 version the hosts/rule without saved
field/schema/wire changes. Arbitrary catalog metadata, purchases, tasks and
native visual/audio/other-platform acceptance remain separate.

## Standalone M13a mail reader, 2026-11-06

The [2026-11-14 footer recovery](docs/evidence/cpp-mail-reader.md#footer-button-rendering-2026-11-14)
confirms ordinary native Close/Reply/Delete backgrounds and hover/pressed
palettes. MailReader draws backgrounds before captions so retained text clips
cannot hide them. This UI-only correction changes no rule or content contract.

Selected desktop.mail now owns body composition, address-sorted codes, header
reveal duration, identity polling and Close/Delete policy. Desktop prepares and
draws the reader before replacing its local pane and acknowledging notification
selection. C++ captures values, resolves their producer catalogs, supplies shared
scroll/input/rendering and checks slot/ID before publishing deletion.

[Evidence](docs/evidence/mail-reader.md), [source comparison](docs/source-revisions/2026-11-06-mail-reader.json)
and [pack API](docs/CONTENT_PACKS.md#implemented-m13a-mail-reader) record fresh
native anchors and source differences. UI seconds replace host time(), stable IDs
replace pointer equality, and the source pause gate controls polling. Unicode
uses measured scrolling; reference English retains fixed native range/baselines.
Reply remains pending until the retained composer migrates. No read/unread state,
unsolicited save, attached-data transfer or sending is invented. Base 0.53.0/
runtime v53 add hosts/rule without saved field/schema/wire changes. Native visual/
audio parity and other-platform acceptance remain separate.

## Standalone M13b1 retained composer

Fresh Linux recovery establishes SendMailInterface::Create 0x0807da30, Update
0x0807d880, Remove 0x0807e7d0, ClearClick 0x0807d7b0 and TitleClick 0x0807e050.
Message::Message 0x08163530 initializes To/From/Subject/Body to one space; Clear
recreates that message. Remove captures visible captions before teardown.
Native keyboard 0x08050e80 and textbutton_keypress 0x08054280 establish editable
Escape/Tab/Return order, with no Return-to-Send binding.

[MailComposer](src/ui/mail_composer.cpp) replaces the source SendMailInterface
owner. Selected desktop.compose Lua/catalogs own framing and action intent;
ScrollText/WrappedText and TextInputOwner provide shared Unicode editing and
window input ownership. Desktop captures committed draft text on local retirement;
Frontend captures it before autosave/logoff/exit. SessionDraft stays the persisted
owner. SendClick 0x0807dee0 is inspected only to bound deferred sending; no dispatch
is implemented. Reply prefill and pickers remain separate slices.

[Evidence and deliberate adapters](docs/evidence/mail-composer.md) describe native
changed-refresh versus immediate source/standalone updates, single-space reset,
occupied-slot metadata and Unicode behavior. Base 0.54.0/runtime v54 version the
new rule/hosts. The [source comparison](docs/source-revisions/2026-11-06-mail-composer.json)
and [pack API](docs/CONTENT_PACKS.md#implemented-m13b1-retained-composer) retain the
implementation boundary; synthetic checks do not establish native visual parity.

## Standalone M13b2 reply prefill

Fresh EmailInterface::EmailReply 0x080667c0 establishes sender, fixed reply subject,
quoted original subject body and 1 ms/default/1000 ms reveals after composer
refresh. EclRegisterCaptionChange 0x08178780/0x08178710 and animation registration/
update 0x08178450/0x08178a20 establish byte-count default duration, copied targets,
zero-rate empty text and overwrite/completion order. Existing CaptionReveal
implements the shared timing mechanism.

Selected desktop.mail stages copied fields, selected desktop.navigation carries
the captured request and selected desktop.compose schedules validated prefill.
C++ rechecks index/ID before handoff, prepares the new owner before retiring the
reader and stores only visible committed prefixes. SessionDraft and retained
attachment ownership stay fixed. Unicode truncation/reveal uses graphemes;
Subject timing still uses byte count. The source's safe stale-reader return is
retained instead of native continuation through a retired pointer.

[Evidence](docs/evidence/mail-reply.md), [source comparison](docs/source-revisions/2026-11-06-mail-reply.json)
and [pack API](docs/CONTENT_PACKS.md#implemented-m13b2-reply-prefill) record the
boundaries under base 0.55.0/runtime v55. Pickers, routing and dispatch remain
separate; authored checks do not prove native visual parity.

## Standalone M13c1 address picker

Fresh SendMailInterface::ToClick 0x0807e3b0, ToggleAddressBook 0x0807e090,
IsVisibleAddressBook 0x0807d840 and AddressClick 0x0807e370 establish mission-list
order/duplicates, empty/toggle behavior and default-duration To selection.
EclRegisterMovement 0x081788e0/0x08178870 supplies linear movement; row i targets
y+20*i over i*floor(500/count) ms. Remove 0x0807e7d0 closes the picker after draft
capture and composer teardown.

Selected desktop.compose Lua owns row order, timing and selection intent.
MailComposer captures raw source-model contacts and stages publication;
MailPicker owns scoped controls/text/motion. Display labels are separate
from captured recipient values. Selecting To replaces only its reveal, keeping
Subject/Body deadlines and attachment metadata. Transient picker indices do not
enter saved state. Clear keeps the picker open; retirement removes its owned
identities. Native positions remain unclamped, with the existing 256-mission
source-model limit.

[Evidence](docs/evidence/mail-address-book.md), [source comparison](docs/source-revisions/2026-11-06-mail-address-book.json)
and [pack API](docs/CONTENT_PACKS.md#implemented-m13c1-address-picker) record the
adapters under base 0.56.0/runtime v56. File selection, sending and data transfer
remain separate; authored checks do not establish native visual parity.

## Standalone M13c2 file picker

Fresh SendMailInterface::FileClick 0x0807e960, ToggleFileList 0x0807e3e0,
IsVisibleFileList 0x0807d860 and AttachFileClick 0x0807e990 establish file-array
order, duplicate rows, passive empty/toggle behavior and first-title Data copying.
Rows target y-17*i over i*floor(500/count) ms. GetDataFile 0x081128f0,
GetDataSize 0x081119e0, PutData 0x081124a0/0x08112540 and GetMemoryIndex
0x081126c0 establish separate sparse file and memory-placement arrays. Rechecked
launcher scans at 0x08080000/0x0807f8a0 also use file-array order. Earlier
source-model slot-order claims do not establish native order or duplicate choice.

Selected desktop.compose Lua preserves source ascending memory-slot rows and
lowest-current-slot title matching. C++ retains opening/current snapshots and
validates staged rows, closure and start-slot metadata changes. Shared MailPicker
owns prepared labels, scoped controls and motion. Selection captures committed
visible fields without finishing pending reply reveals or saving. File/address
lists coexist; Clear keeps both and retirement removes both.

The source model has no native file indices/holes or copied Data. Missing-title
selection clears metadata; native keeps the old copied attachment. These gaps
remain explicit later model work rather than a native parity claim. Sending and
transfer stay unsupported. [Evidence](docs/evidence/mail-files.md),
[source comparison](docs/source-revisions/2026-11-06-mail-files.json) and
[pack API](docs/CONTENT_PACKS.md#implemented-m13c2-file-picker) record the mapping
under base 0.57.0/runtime v57 without saved schema/wire changes.

## Standalone M14a migration audit

[The historical acceptance record](docs/STATUS.md#historical-checks) maps the
supported source families and all 43 base behaviors at that revision to their
standalone owners, scripts and checks. It inventories all 486 English IDs,
305 pseudo entries and explicit
raw-value/developer-text exceptions. This is a source/implementation audit, not
new native recovery or an executable parity result.

HUD notification arrival sounds remain in scope and unimplemented. Existing
HUD evidence records newmail.wav for newly registered mail/mission controls;
standalone selected notification policy currently has no cue request. M10d6
must establish timing/ownership again and wire that consumer. Newer reference
mission detail files are outside the captured baseline and are not adopted.
Native file-array/copy differences remain documented source adapters, separate
from the baseline's metadata-only mail contract. Cross-platform execution,
native runtime/audio acceptance and migration-document retirement remain open.

## Standalone M10d6 notification arrival cues

Fresh HUDInterface::Update 0x0806a710 confirms that missing mail and mission
controls request newmail.wav immediately after movement registration. Existing
controls and mission reflow do not. SgPlaySound 0x08173680 applies chunk volume
32, chooses an automatic channel once with zero loops and caches successful
loads. Failed loads return without caching; the bool argument has no effect.

Selected desktop.notifications arrive(kind,index,id) now chooses a cue or silence.
C++ stages one request per new control and publishes commands with accepted rows.
Prepared requests wait for successful GameSession publication/start. Frontend
services initial and restored Desktop cues through the shared output; failed boot
completion retains the queue for retry. Source pause gating, retained-slot silence
and mail-before-mission order remain. A bounded 512-command outbox supports both
256-entry lists. Native failed-load retry differs from the shared standalone
executor's once-per-unavailable-key behavior; no fallback or voice stealing is added.

[Evidence](docs/evidence/notification-sounds.md), [source comparison](docs/source-revisions/2026-11-06-notification-sounds.json)
and [pack API](docs/CONTENT_PACKS.md#implemented-m10d6-notification-arrival-sounds)
record the contract under base 0.58.0/runtime v58. No new catalog IDs or saved
fields/schema/wire versions. This closes the M14a source arrival-cue gap; physical/
audible output, native runtime/raster and target-platform acceptance remain open.

## Standalone M14b2 retail login execution

The exact Linux reference now runs against a private copy of its GOG resources
and bundled 32-bit libraries. Fresh Init_Options 0x080fe410 and Run_MainMenu
0x080fda70 reads establish the version/first-time overrides used to reach login.
opengl_initialise 0x08051970 can replace requested dimensions with the closest
screen mode; the comparison uses a 1024x768 Xvfb screen.

The settled native OpenGL and standalone X11/software English frames match
outside the two credential fills. Those 4380 pixels differ only by one green
level. UserIDButtonDraw 0x080ead80, CodeButtonDraw 0x080eabc0 and SetColour
0x0804fe00 confirm float theme colors reach OpenGL directly. Standalone retains
the documented source RGBA8 packing adapter. Both Exit clicks terminate cleanly.
[Evidence and limits](docs/evidence/retail-login.md) record identities, settings,
input/capture hashes, readable pseudo-locale checks and installed Cocoa/Metal
execution. Native macOS/Windows, the rest of the retail flow and audible parity
are not established by this initial-screen comparison.

### Standalone L1a: C++ login help

Base 0.59.0/runtime v59 retires login.help and login-help-v1. The standalone
[LoginHelp](src/ui/login_help.cpp) owns the trigger, qualified catalog lookup and
fixed 50-ms-per-grapheme adapter through unchanged CatalogLogin/CaptionReveal.
Fresh exact-program reads confirm LoginInterface::Create 0x080eb6f0, the default
strlen*50 caption overload 0x08178780 and texthelp removal at 0x080eb1d0.
[Evidence](docs/evidence/cpp-login-help.md) separates these native findings from
Unicode/integer-clock adaptations and the C++ controller/replacement contracts.
Catalog-only help translations preserve gameplay identity. The reduced behavior
selection/runtime identity rejects v58 records unchanged; no converter or wire
change is introduced. Other UX providers and platform/native acceptance remain
separate work. The ScummVM reference checkout stays read-only.

### Standalone L1b1: C++ login Exit

Base 0.60.0/runtime v60 retires login.exit and login-exit-v1. LoginExit binds
both existing icon/label callbacks to an immediate C++ close request, with the
native repeated-close guard and weak cancellation/destruction lifetime. Fresh
exact-program reads confirm Create at 0x080eb6f0, ExitGameClick at 0x080eaee0 and
App::Close at 0x0804d5b0. There is no native field input, confirmation or timer.
Frontend consumes close after dispatch and Main stops before the next queued
event; RAII releases owners. Session save-before-exit remains unchanged.

[Evidence](docs/evidence/cpp-login-exit.md) records native identity, C++ mapping,
API/example retirement and compatibility. Label/tooltip catalog IDs remain;
old gameplay identities reject unchanged without conversion. The ScummVM source
checkout remains read-only, with no new implementation imported.

### Standalone L1b2: C++ login navigation

Base 0.61.0/runtime v61 retire login.proceed, login.new-user, login.options and
login-navigation-v1. LoginActions now owns Name-only Proceed/Return, tooltip-clear
New User and Options requests in C++. Fresh reads confirm Create 0x080eb6f0,
ReturnKeyPressed 0x080eb0a0, ProceedClick 0x080eaf30, NewGameClick 0x080ec110 and
OptionsClick 0x080eaf00. Native Proceed copies Name before replacement and ignores
Code; New User clears tooltip before routing; Options reads no fields.

The existing full validated UTF-8 Name adapter replaces the native 255-byte
assertion. One pending request, per-action validation failure, copied catalog
feedback and weak cancellation/destruction remain. Frontend loading/onboarding/
music and selected game initialization retain their own state/timing contracts;
Options is explicitly unavailable. [Evidence](docs/evidence/cpp-login-navigation.md)
records native identity, API/fixture retirement, compatibility and checks. No
new ScummVM code or save schema is imported; the source checkout stays read-only.


### Standalone L1b3: C++ roster selection

Base 0.62.0/runtime v62 retire login.select-agent and login-roster-v1. LoginRoster
now selects the current row caption in C++ and uses the existing guarded field
animation at 50 ms per grapheme. Fresh exact-program reads confirm
CreateExistingGames 0x080eb560, UserNameClick 0x080ea9a0, textbutton_draw 0x080554b0,
CodeButtonDraw 0x080eabc0 and the default EclRegisterCaptionChange 0x08178780.
Native Code masks PASSWORD byte-for-byte; its fixed eight-character C++ filler
is neither visible prose nor authentication. Unicode animation/masking retain
the existing grapheme adapter.

Rows, validation, refresh, cancellation and catalog feedback retain their owners.
Selection reads no profile contents. Failed selection preserves an earlier
accepted animation; automatic logs/feedback expose no private names or technical
detail. [Evidence](docs/evidence/cpp-login-roster.md) records native/source identity,
API/example retirement, compatibility and checks. No new ScummVM code or save
schema is imported; the source checkout remains read-only.


### Standalone L1b4: C++ agent retirement

Base 0.63.0/runtime v63 retire login.retire-agent and login-retirement-v1.
LoginRetirement now owns bounded prompt membership, confirmation and checked
retirement/refresh in C++. Fresh exact-program reads confirm RetireAgentClick
0x080eb300, RetireAgentMsgboxClick 0x080ec090, RetireGame 0x0804d2f0,
create_yesnomsgbox 0x08052280 and remove_msgbox 0x080521d0. The prompt compares a
255-byte bounded Name with a fresh listing; Yes closes first, rereads full current
Name, skips empty and otherwise attempts retirement before rebuilding rows.

The whole-grapheme UTF-8 bound and existing checked opaque/session storage retain
their standalone adaptations. Storage failure still refreshes without an extra
dialog. Text, unavailable/error feedback and named agent formatting remain
catalogs; translation contributions cannot intercept retirement. Weak callbacks,
owned-box identity, cancellation and field-animation lifetime remain C++.
[Evidence](docs/evidence/cpp-login-retirement.md) records native/source identity,
API/example retirement, compatibility and checks. No source code or save schema
is imported; the ScummVM checkout stays read-only.


### Standalone L1b5: C++ load feedback and restore intent

Base 0.64.0/runtime v64 retire login.load-feedback, login-load-feedback-v1 and
login-restore-v1. LoginLoading now takes CatalogSet and captured gameplay identity
without a feedback VM. Fresh exact-program reads confirm ProceedClick 0x080eaf30,
Script91 0x0805ce10, LoadGame() 0x0804e450 and LoadGame(char *) 0x0804de90.
Native loading reads Name only, consumes pending ownership once and routes after
native save loading. Standalone keeps its synchronous source-engine adapter;
HEONBD01/HESESS01 and UPLKONBD remain separate from native world saves.

C++ maps typed read/compatibility failures to authored catalog IDs. Compatible
selected/connected checkpoints produce one owned intent unless another modal is
open. Later attempts clear earlier intent. Cancellation and owned-dialog identity
remain; Frontend retains checked destination publication and explicit retry.
Legacy/mismatched identities and required provider state reject unchanged, without
conversion or regeneration. [Evidence](docs/evidence/cpp-login-loading.md) records
native/source identity, retained contracts, API retirement and checks. No source
implementation or save schema is imported; the ScummVM checkout stays read-only.


### Standalone L1b6: C++ startup routing

Base 0.65.0/runtime v65 retire onboarding.startup and onboarding-startup-v1.
Startup choice and transition flags now use C++ without ContentSet or a VM.
Fresh exact-program reads confirm CreateDefaultOptions 0x080fb980, Run_MainMenu
0x080fda70, NewGameClick 0x080ec110 and Script42 0x0805fd80. Only an absent flag
uses roster emptiness; current-version saved selection routes directly. New User
sets true and native boot handoff clears false. Existing return/resume/connected/
logoff clear points remain source-engine adapters rather than new native claims.

Frontend retains checked preference reads/writes, post-publication settings-only
retry, newer-transition supersession and published screen/world ownership. The
pending policy-event slot is removed; retry retains a computed bool. Startup
failure catalogs now name settings/roster while preserving IDs. Preferences v1
and checkpoint/session formats are unchanged. [Evidence](docs/evidence/cpp-startup-routing.md)
records native/source identity, API retirement, checks and limits. No native
options/patch converter or source implementation is imported; the ScummVM
checkout stays read-only.


### Standalone L1c1: C++ public-server About

Base 0.66.0/runtime v66 retire onboarding.public-server-about and
public-server-about-v1. C++ PublicServerAbout selects the five qualified catalogs,
native geometry, 2000-ms reveal and menu intent for onboarding/Desktop. Reads
confirm GenerateUplinkPublicAccessServer 0x08161640, MessageScreenInterface::Create
0x080a5400, ReturnKeyPressed 0x080a5890, Click 0x080a59e0 and title/subtitle draw
0x080af550/0x080af4a0. The extracted body equals the English catalog's 541 ASCII
bytes. OK/Return navigate during reveal; source UI-only handoff and standalone
Return remain deliberate adapters without native world generation.

Catalog contributions keep localization without overriding timing/navigation.
Embedded preparation throws before publication; standalone text failures retain
Return/fixed feedback. Shared controls now take catalogs and claim a dialog only
after successful opening, preserving foreign overlays on teardown. Menu,
membership and bank callers adapt only that mechanism argument; their providers
remain unchanged. [Evidence](docs/evidence/cpp-public-server-about.md) records
native/source identity, API retirement, retained contracts and checks. No source
implementation or save schema is imported; the ScummVM checkout stays read-only.

### Standalone L1c2: C++ public-server menu

Base 0.67.0/runtime v67 retire onboarding.public-server-menu and its
public-server-menu-v1 hosts. PublicServerMenu selects the six fixed catalogs,
concurrent 500/1000-ms movement and About/Membership intents in C++, in onboarding
and Desktop. Fresh reads confirm generator 0x08161640, Create 0x080a4830,
DrawMenuOption 0x080a5170, ClickMenuScreenOption 0x080a5060 and movement wrappers/
update 0x081788e0/0x08178870/0x08178a20. Six native strings match English catalog
bytes. Create and displacement disassembly confirm truncation before duration
accumulation/origin addition. Other computer menus/security filtering and native
world generation are outside this slice.

Shared CPU images, bitmap-state rendering, negative-origin suppression, localized
layout, source keyboard suppression/standalone Return and owned cancellation
retain their mechanisms. Text/tooltip/image or embedded preparation failure
keeps checked destination rollback; no custom UI provider is consulted. Catalog
contributions retain translation and gameplay identity. [Evidence](docs/evidence/cpp-public-server-menu.md)
records fresh native/source identity, tests and limits. No source implementation
or save schema is imported; the ScummVM checkout stays read-only.

### Standalone L1c3: C++ public-server membership

Base 0.68.0/runtime v68 retire onboarding.public-server-membership and its
public-server-membership-v1 hosts. C++ PublicServerMembership selects seven fixed
catalogs, immediate body text and Cancel/Menu or Continue/Registration intents.
Fresh reads confirm generator 0x08161640, DialogScreen 0x0810e0b0,
SetReturnKeyButton 0x0810d830, Create 0x08097a80, ReturnKeyPressed 0x080985d0,
EscapeKeyPressed 0x08098380 and NextPageClick 0x08098940. Seven strings match
English catalog bytes, including the reconstructed 579-byte body around integer
3000. Return calls the retained Continue mouse-up callback; no pointer-down or
Escape action is added. The description has no financial effect in this slice.

Onboarding and Desktop share the C++ controller. Text/tooltip failures keep
standalone Return/feedback or throw from embedded preparation for checked
rollback. Cancel reuses accepted menu images with fresh movement; Continue hands
off after dispatch. Desktop retains unavailable-registration feedback and shared
control/dialog ownership. Catalog translation, scoped cancellation and source
Return-to-login extension remain. No public page needs a script-event timestamp.
[Evidence](docs/evidence/cpp-public-server-membership.md) records fresh native/
source identity, API retirement and checks. No source implementation or save
schema is imported; the ScummVM checkout stays read-only.

### Standalone L1c4: C++ registration

Base 0.69.0/runtime v69 retire onboarding.registration and registration-v1.
RegistrationScreen prepares fixed catalogs/form controls, snapshots bounded
fields, validates in native first-error order and publishes one owned draft in
C++. Fresh reads confirm generator 0x08161640, DialogScreenInterface::Create
0x08097a80, ReturnKeyPressed 0x080985d0, ScriptButtonClick 0x08098820 and
ScriptLibrary::Script33 0x08060ea0. Stack-copy/termination disassembly confirms
63/32/32-byte bounds before validation. All 22 native form/validation strings
match the English catalog. Access-code generation and native world mutations
remain outside this form's owned-draft boundary.

Whole-grapheme UTF-8 bounds, selected localized placeholder comparison, portable/
read-only preflight and one-accept NEWAGENT guard retain their extensions.
Configured LoginInput retains editing/masking/IME/keyboard Done and drawing.
Expected errors preserve the editor; unexpected form/feedback failures keep
common feedback/Return and accepted controls/data. Frontend keeps membership
until the screen/editor prepares and owns checked gateway preparation/retry;
later onboarding owns profile publication. Return/shutdown discard pending drafts.
[Evidence](docs/evidence/cpp-registration.md) records native/source identity,
retired hosts and checks. No source implementation or saved schema is imported;
the ScummVM checkout stays read-only.


### Standalone L1c5: C++ gateway selection

Base 0.70.0/runtime v70 retire onboarding.gateway-selection and its UI hosts.
NearestGateway owns fixed gateway.* catalogs, eight markers, 2000-ms help and
canonical index/variant requests. Fresh Create 0x080a5cf0, ClickLocation 0x080a61c0,
DrawLocation 0x080a6440 and DrawMainMap 0x080a63a0 reads confirm passive controls,
map variants, white marker/label drawing and location mutation before RunScreen.
Create disassembly rechecks x87 projection/truncation; retained integer rational
projection matches the 16 earlier recovered points on the fixed canvas.

world.gateway-locations remains selected Lua game data shared with initialization.
All coordinates, text/tooltips and map image prepare before controls publish;
provider errors have no fallback. Frontend still retains registration until model/
texture preparation, writes a checkpoint before committing selection and keeps
failed writes/destinations retryable. No native VLocation mutation moves into the
UI owner. [Evidence](docs/evidence/cpp-gateway-selection.md) records native/source
identity, extensions and checks. No source implementation or saved schema imported.


### Standalone L1c6: C++ gateway explanation

Base 0.71.0/runtime v71 retire onboarding.gateway-explanation and its three hosts.
GatewayExplanation owns five fixed catalogs, immediate text/server art and retained
Done/Return intent. Fresh generator 0x08161640 and Create 0x08097a80 reads confirm
page 5/type-2 passive text and type-8 Done. All five English catalog strings match;
the body remains 601 ASCII bytes, concatenated around descriptive rent 300.
ReturnKeyPressed 0x080985d0 calls retained MouseUp; EscapeKeyPressed 0x08098380
has no route without its configured widget. ScriptButtonClick 0x08098820 runs
Script34 0x0805f940 before page 6; its connection visuals/timers remain with the
separate connection consumer.

All page inputs and the server image prepare before controls/model/view replace
the map. Failure retains saved choice and retry/Return. Failed connection
preparation keeps the accepted explanation and checkpoint; cancellation drops
pending intent. No new financial operation, world mutation or completion write.
[Evidence](docs/evidence/cpp-gateway-explanation.md) records source/native identity,
catalog bytes, extensions and checks. No source implementation or schema imported.


### Standalone L1c7: C++ gateway connection

Base 0.72.0/runtime v72 retire onboarding.gateway-connection and its three feature
flags. LoadingSequence Gateway owns fixed scene/digit/caption/cue phases and
completion intent. Initial loading keeps its separate legacy Lua API. Fresh
Script34/35/93, PhoneDialler and timer/sound reads retain blank entry, strict
800/600/1000/3500-ms waits, previous-sample <640/>640/equality branches, native
current-lock repeated offsets, >109-ms digits and callback-before-widget-removal.
Fresh x87 control-word/FISTP and CMP/JLE confirm truncation/109-ms equality.
Cues retain native quarter gain and silent acknowledgement/completion.

Existing staged presentation, future asset/view preparation, cancellation and
Return remain. Catalogs translate the two fixed status IDs. Frontend retains
checked completion/session/save publication and retry; game initialization/storage
and native Script36 world mutations do not move here. [Evidence](docs/evidence/cpp-gateway-connection.md)
records exact anchors/source identity, extensions and verification limits.
No source implementation or saved schema imported.

## Standalone L1c8: initial loading in C++

LoadingSequence now owns both Initial and Gateway choreography. Fresh native
NewGameClick/Create, Script30/31/92/32, PhoneDialler, timer-order and sound reads
retain the scene/waits/digits/cues. UpdateSpecial disassembly confirms x87
truncation and >109-ms gating. Catalogs translate fixed status IDs; Return,
staged failure handling and Frontend About handoff retain their existing owners.

The Initial UI behavior/module, five feature flags and remaining LoadingSequence
VM/hosts retire under base 0.73.0/runtime v73. Native Script32 world creation
stays outside this ownership change; standalone still publishes a session later.
[Evidence](docs/evidence/cpp-initial-loading.md) records exact anchors, source
comparison, adaptations and verification limits. No source code or save schema
is imported.

## Standalone L1c9: gateway boot in C++

GatewayBoot now owns download/package/check/cue timing and completion intent.
Fresh Script36/40/41/42 reads preserve previous-frame width sampling, eighteen
package bands, fourteen check rows with prior-row OK and two final delays.
Script40 disassembly confirms truncation; native timer-before-idle and quarter
gain/zero-loop sound reads agree with the retained mechanisms.

First download text/tooltips preflight before candidate publication; later text
errors retain accepted controls/feedback and discard staged effects. Frontend
keeps checked session saves, Desktop preparation and retry without replay.
Fixed boot.* catalogs remain localizable. The UI behavior/module, two feature
flags and VM/hosts retire under base 0.74.0/runtime v74. No world mutation or
save schema is imported. [Evidence](docs/evidence/cpp-gateway-boot.md) records
anchors, source comparison, standalone adaptations and limits.

## Standalone L1d1: Desktop header in C++

HudHeader now owns fixed speed selection, pause/resume and logoff intent. Fresh
HUD Create/Update, PauseButtonClick/UnPauseClick, SpeedButtonClick/Draw and
MainMenuClick/CloseGame reads confirm geometry, state and native dispatch. Fresh
Game::SetGameSpeed 0x0805a570 only writes speed; header input does not reset the
clock boundary. Rendering, calendar/date and route-address presentation retain
their existing C++ mechanisms.

Fixed hud.* catalogs remain translatable. Pause preparation precedes speed-zero
publication; shared modal guards, weak callbacks and identity-scoped cancellation
remain. Clock updates, checked logoff/save/disconnect and audio keep their separate
owners. The behavior/module, feature flag and VM/hosts retire under base
0.75.0/runtime v75. [Evidence](docs/evidence/cpp-hud-header.md) records exact anchors,
source comparison, standalone failure handling and verification limits. No source
implementation or save schema is imported.

## Standalone L1d2: Desktop toolbar in C++

Fresh exact-program HUD Create, highlight/unhighlight, five local clicks and
SoftwareClick/ToggleSoftwareMenu reads confirm fixed 200..600-ms movements,
same-button closing, native selected-image swaps and independent software toggle.
Fresh Ecl registration/update reads and movement disassembly confirm stored float
rates, truncated displacement and deadline snap. HudToolbar retains the integer
UI-clock adapter and its documented fractional-time limit.

HudToolbar now owns that dispatch/movement without a VM. Fixed hud.toolbar.*
catalogs remain translatable. Shared-modal guards, one pending intent, destination
acknowledgement and cancellation retain their existing ownership. Desktop/pane
consumers remain separate. The behavior/module/flag and duration/activate hosts
retire under base 0.76.0/runtime v76. [Evidence](docs/evidence/cpp-hud-toolbar.md)
records the mapping and verification boundaries. No source code or save schema
is imported.

## Standalone L1d3: Desktop notifications in C++

Fresh exact-program HUD Update, EmailClick/MissionClick and EmailHighlight/
MissionHighlight reads confirm mail-before-mission slots, 1000-ms arrivals,
300-ms deferred mission reflow, selected-icon close and live subject/sender or
mission-description hover. Fresh SgPlaySound confirms native volume 32 and
one automatic non-looping channel per new control. Existing shared playback
retains the quarter-gain mapping and unavailable-key retry difference.

HudNotifications now owns fixed durations, toggle requests and arrival cues in
C++. Catalogs still resolve generic/hover text and saved producer-scoped content.
Kind/index/persisted-ID and publication guards, atomic preflight, queued-cue
publication, save retry, selected rendering and cancellation retain their owners.
The behavior/module, two feature flags and all notification VM hosts retire
under base 0.77.0/runtime v77. [Evidence](docs/evidence/cpp-hud-notifications.md)
records native anchors, source comparison, checks and integer-clock/renderer/
audio limits. Message delivery and mission simulation remain separate.
No source implementation or save schema is imported.

## Standalone L1d4: Desktop compact map in C++

Fresh exact-program small creation, Update/CycleStipplePattern, FullScreenClick
and ConnectDraw/MouseDown/MouseMove/Click reads confirm the fixed controls,
strict 100-ms small-mode threshold, one phase per update, expansion and connected-
only disconnect routing. Update assembly sets truncation before integer comparison
at 0x08084b84/0x08084b8d/0x08084b96 and branches strictly greater at 0x08084b99.
Native route reset and remote-screen work remain with the separate consumers.

CompactMap now owns that pacing/input without a VM. Existing geometry/projection,
selected bitmap, drawing, map.* catalogs, route/publication guards and Desktop
phase/boundary handoff retain their owners. The component emits intent without
mutating route/time/RNG/saves. Its behavior/module/flag and VM hosts retire under
base 0.78.0/runtime v78. [Evidence](docs/evidence/cpp-compact-map.md) records native
anchors, source mapping, checks and retained integer-clock/raster limits. No source
implementation or save schema is imported.

## Standalone L1d5: Desktop expanded map in C++

Fresh exact-program reads confirm route-first/saved-node layout, referenced green
before orange/white markers, strict >200-ms large-mode pacing, float zoom steps,
location toggle/addlink, connected rejection, saved-route copy/load, Cancel and
Close. SaveCurrentConnection 0x08082500 copies all hops, including localhost;
SaveConnectionClick 0x08082630 reveals Connection saved without a connected guard
or sound. LoadConnectionClick 0x08082490 rejects while connected; LoadConnection
0x08082390 resets then appends saved hops. LocationClick 0x08087060 toggles one hop
and plays addlink. Native caption duration uses strlen * 50 at 0x08178780.

ExpandedMap now owns these UI decisions without a VM. Frozen map.* catalogs,
whole-grapheme reveal, validated candidate state and control/cue preflight precede
publication. Desktop retains connection/mode consumers and phase/camera handoff.
The existing source-derived SessionState snapshot persistence remains an adapter;
native map-owner lifetime and save-file equivalence are not claimed. Behavior,
module and three flags retire under base 0.79.0/runtime v79 without a new rule or
save schema. [Evidence](docs/evidence/cpp-expanded-map.md) records full anchors,
source mapping, retained numerical/rendering adapters and verification limits.

## Standalone L1d6: Desktop dialler in C++

Fresh exact-program PhoneDialler construction/DialNumber/Create, UpdateSpecial/
UpdateDisplay/Remove, App registration/update, Game::IsRunning, map connection
caller/continuation and SgPlaySound reads confirm fixed (100,100) origin, zero
boundary, one valid digit per eligible update, skipped bytes, quarter-gain cues
and completion-before-removal. UpdateSpecial sets x87 truncation at 0x0807cfbb,
converts at 0x0807cfc4 and compares/JLE at 0x0807cfcd/0x0807cfd0, excluding 109-ms
equality. Invalid tails consume an update before later completion. Desktop speed
pause retains the accepted boundary; the existing uint32 adapter remains.

DesktopDialler owns this sequence in C++ through the shared PhoneDialler view and
bounded cue publication, without ContentSet or a VM. Desktop retains checked live
route/destination publication, singleton replacement and completion routing before
retirement. Missing control ownership fails instead of emitting native's late
completion. Nine preload cues remain a standalone preparation choice; native
loads on demand. Protocol digits remain untranslated. No game rule, catalog key
or save schema is added. Behavior/module/flag and hosts retire under base 0.80.0/
runtime v80. [Evidence](docs/evidence/cpp-desktop-dialler.md) records full anchors,
source mapping and the retained numerical/audio/validation boundaries.

## Standalone L1d7: Desktop gateway layout in C++

Fresh exact-program GatewayInterface::Create 0x080695a0, Remove 0x08069240,
CloseClick 0x08069570 and title/background/picture/populated/empty drawing reads
confirm fixed read-only layout and Close. CPU/security slots compare installed
counts; memory uses integer memory/8; modem and power are populated. Native CPU/
security tooltips use stored labels. Gateway::GetBandwidth 0x08113700 confirms the
minimum of installed modem and selected definition bandwidth. imagebutton_draw
0x08055b00 clips and draws intrinsic images; HUDInterface::MoveSelecter 0x0806b990
does not retire the overlay. Existing stored-float scaling/truncation evidence and
numeric source-model CPU captions remain adapters rather than new game rules.

GatewayLayout now prepares fixed catalog text and slot presentation in C++, without
a VM. Close emits one guarded intent; Desktop retains map/local/sibling publication,
phase/camera retention and close audio. Required text/images prepare before scoped
registration; failure preserves the accepted view. The nine gateway.layout.* IDs
remain translatable. No purchase, simulation effect, saved field or provider state
is added. Behavior/module/flag and hosts retire under base 0.81.0/runtime v81.
[Evidence](docs/evidence/cpp-gateway-layout.md) records native anchors, source mapping,
retained geometry/resource adapters and verification limits.

### Standalone L1d8 Hardware pane ownership

Fresh exact Linux-program reads on 2026-11-07 confirm HardwareClick/RunScreen,
CreateHWInterface, GetCPUSpeed/GetBandwidth, caption overloads and Close/View Gateway
callbacks. HardwarePane now owns totals/caps, ordered/empty captions, UI-clock
reveal and fixed intents in C++; base-qualified catalogs retain display text.
The numeric CPU/ordered saved-label model remains an adapter for native hardware
identities/upgrade flags. Desktop keeps separate navigation/layout/map publication.
The old hardware Lua behavior/flag retire under base 0.82.0/runtime v82. See
[evidence](docs/evidence/cpp-hardware-pane.md) for anchors, preparation/lifetime
contracts and validation limits. This is no native execution or world-rule result.

### Standalone L1d9 Memory pane ownership

Fresh exact Linux-program reads on 2026-11-07 confirm Memory create/update/scroll/
removal, block drawing/highlight/click, title/toolbar callbacks, DataBank lookup and
separate TaskManager targeting. MemoryPane now owns slot grouping, captions,
first/last outlines, hover and Close in C++. Frozen base-qualified catalogs retain
text; full-page preparation preserves snapshot/offset/thumb rollback. Desktop
keeps retained view state and navigation/map/sibling publication. The software-only
source model, wider refresh comparison and source pixel adapters remain qualified;
native task targeting and other file types stay unsupported. The memory Lua API
retires under base 0.83.0/runtime v83. [Evidence](docs/evidence/cpp-memory-pane.md)
records anchors, mappings and checks; this is no native execution/game-rule result.

### Standalone L1d10 Status pane ownership

Fresh exact Linux-program reads on 2026-11-07 confirm Status creation/no-op update,
heading/title/toolbar callbacks, both rating tables/getters, all 28 labels and
caption overloads. StatusPane now owns stored-index label mapping, grade 17-index,
legal None, fixed reveal and Close in C++. All 35 catalog IDs remain; native
Veteren/TERMINAL spellings and source record/award gaps stay explicit. Desktop
keeps navigation/map/sibling publication. The status Lua API retires under base
0.84.0/runtime v84. [Evidence](docs/evidence/cpp-status-pane.md) records mappings,
checks and retained rendering/clock adapters. No rating progression or native
execution is added.

### Standalone L1d11 Software launcher ownership

Fresh exact Linux-program reads on 2026-11-07 confirm software category/program/
version menus, grouping/visibility, hover/update, drawing, selection and starting
Data fields. SoftwareLauncher now owns menu policy, strict one-shot >1000-ms hover,
fan motion, cues and selection/dismissal in C++. Frozen catalogs and existing
staged publication preserve failure isolation. The three-title metadata adapter
and source slot ordering remain qualified; native catalogue data needs a separate
base-pack/model contract. No task, purchase or run cue is fabricated. The software
Lua API retires under base 0.85.0/runtime v85. [Evidence](docs/evidence/cpp-software-launcher.md)
records mappings, checks and remaining native/render/clock limits.

### Standalone L1d12 Mail reader ownership

Fresh exact Linux-program reads on 2026-11-07 confirm captured message selection,
headers/body framing, 100 ms reveals, strict polling, Close/Delete/Reply, scrolling
and local retirement. BTree key/value conversion helpers traverse root/left/right;
the source/standalone address-byte sort is an explicit adapter, not native tree
order. MailReader owns presentation and guarded player actions in C++, retaining
producer-stamped text, catalogs, shared local-pane publication and composer handoff.
Index/ID and integral UI-second/pause adapters remain. The reader Lua API retires
under base 0.86.0/runtime v86; Desktop's shared navigation flag remains. No delivery,
mission rule or incoming data support is added. [Evidence](docs/evidence/cpp-mail-reader.md)
records new helper anchors and the data-order recovery boundary.

### Standalone L1d13 Mail composer ownership

Fresh exact Linux-program reads on 2026-11-07 confirm composer controls, visible
field capture, Clear's one-space fields, reply deadlines and picker order/fan
pacing. MailComposer owns fixed actions, prefill and row/selection preparation in
C++, retaining shared UTF-8/IME editing, caption reveal and staged publication.
Catalogs remain independently translatable. SessionDraft/immediate publication
replace global Message/changed-refresh. Ascending source memory slots and
lowest-current-slot raw-title attachment lookup remain adapters to native sparse
file indices and copied Data; missing-title handling differs explicitly. Five
exports and 29 hosts retire under base 0.87.0/runtime v87; three legacy Desktop
navigation hosts retain the shared flag. No delivery or mission rule is added.
[Evidence](docs/evidence/cpp-mail-composer.md) records native anchors, source
comparisons, localization and ownership/failure limits. Earlier M13 composer
provider mappings above remain historical.

### Standalone L1d14 Finance ownership

Fresh exact Linux-program reads on 2026-11-08 confirm initial framing/loading,
strict host-second polling, sentinel/equal delta suppression, native column and
selected-row drawing, Close and current-account dial callbacks. Update disassembly
confirms signed JG/JL selection and 32-bit SUB for both delta patterns. FinancePane
owns presentation/polling/actions in C++, retaining catalogs, full-page preparation,
scoped controls/dialogs and the shared view. Unsigned C++ subtraction preserves
native wrapping output without signed overflow. One source-model account, UI
ticks, stored previous balance and RGBA8 rendering remain explicit adapters.
Desktop keeps account dial/navigation and sibling lifetimes. The provider,
exclusive feature, three exports and five hosts retire under base 0.88.0/runtime
v88. No interest, transaction or other economic rule is added.
[Evidence](docs/evidence/cpp-finance-pane.md) records anchors, source comparison,
localization/failure checks and remaining native-model limits.

## Standalone tutorial recovery, 2026-11-09

The completed [standalone tutorial work](docs/STATUS.md) adds gameplay beyond the
ScummVM migration. [The initial evidence](docs/evidence/tutorial.md) re-verifies
retail Linux identity and traces Tutorial::RunTutorial1/2/3 at
0x080e14f0/0x080e03d0/0x080dfd10, HasCompletedCurrentSection at 0x080ddd40 and
Tick at 0x080e2000. Chapter branch ranges are 1..29, 1..75 and 1..29, including
menu-return branches. Entry uses Script43 and the common software-task path;
Skip returns to the chapter menu and Close removes the task.

Lua will own lesson progression and game rules. C++ will own presentation and
validated mechanisms. Part 2 requires actual purchase, authentication/trace,
copy and mission/mail systems, not narration-driven success. Task cadence and
native restore details require further recovery before implementation. Both
checkouts still leave Tutorial unavailable; no tutorial runtime or native parity
is claimed by the planning slice.

### Tutorial T1a ledger

[The complete transition index](docs/evidence/tutorial-transitions.md) and
[JSON inventory](docs/evidence/tutorial-steps.json) record 133 step branches,
141 entry variants and 150 hash/address-checked original strings. Completion
predicates preserve inherited flags, actual cursor redirects, optional-mail and
mission skips, route-reset retries and the native version-at-least/negative-version
ContainsData contract. Tick is suppressed in menu mode; Next does not wait for
caption completion. The [evidence](docs/evidence/tutorial.md#t1a-complete-transitionstring-ledger-2026-11-09)
separates structural extraction/disassembly checks from native execution.
Native task Close can leak hints on other controls; scoped presentation cleanup
is a documented standalone adapter. Task scheduling and restore remain T1b.

### Tutorial T1b task lifecycle

[The recovered task contract](docs/evidence/tutorial-task-lifecycle.md) identifies
TaskManager/Svb CPU dispatch, allocation, target and view ownership. Positive
speed gates tasks; one eligible 100-ms wall-clock cycle uses CPU speed/10 without
catch-up. x87 conversion truncates and dispatch requires work strictly above one;
priority compensation is not normalization. Portable numeric boundary checks
remain required during implementation.

TaskManager Save/Load 0x080dbaf0/0x080dbb30 contain no task payload. Game load
constructs/reset tasks and connection state. Default tasks are transient and a
later Tutorial launch starts at 1.1; durable provider-world state is separate.
Enhanced tool resume would be an explicit extension. T1b recovery is complete;
no runtime task, hacking or tutorial parity is claimed by this documentation.

[The standalone view mapping](docs/evidence/tutorial-task-lifecycle.md#standalone-task-view-recreation)
connects the CPU column's show action to a live handle. Desktop reattaches
missing views and the selected Tutorial rule handles the restart.

[Gateway launch](docs/evidence/cpp-desktop-navigation.md#gateway-tutorial-launch)
maps the Setup Yes callback to the Script43 admission path before Links opens.

[The installed Software launch](docs/evidence/cpp-software-launcher.md#installed-tutorial-launch)
retains the live exact version match and launch cue. Desktop attaches the same
selected Tutorial task before the menu closes.

[Standalone mission details](docs/evidence/mission-details.md) maps native
MissionInterface geometry, captions, scrolling and current-identity reply into
MissionPane. Desktop now supplies the Mission observation and Close control
for chapter one. Mission-failure effects remain a separate gameplay contract.

## Standalone L1d15 bank-menu ownership, 2026-11-09

[The bank-menu evidence](docs/evidence/cpp-bank-menu.md) records fresh Linux
MenuScreenInterface Create/click/draw and bank-generation reads at the verified
reference revision. BankMenu now owns fixed row/action preparation, native
movement geometry and scoped controls/dialogs in C++. Catalog IDs remain
translatable; Desktop retains the supported authenticated-account adapter and
remote handoff. View Account opens the overview; other bank destinations remain
explicitly unavailable. Loan terms remain in Lua pending their separate split.
Base 0.89.0/runtime v89 retire the menu VM, feature and four hosts; no saved
field/schema/wire change or native interactive parity is claimed.

## Standalone L1d16 Desktop navigation ownership, 2026-11-09

[The current evidence](docs/evidence/cpp-desktop-navigation.md) maps fresh Linux
gateway generation/callbacks, HUD/local dispatch, map mode changes, remote
replacement, account dial/completion and local/remote/task update order. Desktop
owns the fixed dispatcher in C++; Started/Setup/Login/Links use frozen catalogs
and current page identity. Captured targets, mode/grant validation and staged
component/audio publication retain their owners. Gateway registration and
Tutorial-unavailable notice preparation precede old-page retirement.

Base 0.90.0/runtime v90 retire desktop.navigation, its two exports/28 hosts and
thirteen shared UI flags. Bank terms/protected-link policy remain separate Lua
rules pending L2. Native Yes starts Tutorial before opening Links; the standalone
still reports unavailable until T3b supplies that task. No tutorial execution,
new world/authentication model or native interactive parity is claimed.

## Standalone L1d17 autosave ownership, 2026-11-09

[Current autosave evidence](docs/evidence/cpp-autosave.md) records fresh Game
Update/App SaveGame recovery and Update disassembly. Native autosave is outside
the positive-speed gate, requires strict current time > last+60, and refreshes its
boundary after the attempt. SessionAutosave now implements the fixed timer in
C++ without ContentSet/VM dependency. Existing monotonic phase/wrap, published
session ownership, checked storage, cancellation and modal-safe retry adapters
remain. This changes automatic persistence ownership and adds no game rule.

Base 0.91.0/runtime v91 retire the autosave provider/export/feature; no saved
field/schema/wire change or native runtime/save-format parity is claimed. The
required recurring custom-gameplay/save/restart acceptance remains open.

## Standalone L1d18 menu-music ownership, 2026-11-09

[Current music evidence](docs/evidence/cpp-menu-music.md) records fresh main-list,
append, playback/update/stop, volume/options recovery, raw gain constants and x87
truncation. MenuMusic now owns fixed C++ request/enabled/index/order and exact
85/128 infinite current-track repeat. Resources and AudioOutput retain decoding,
owned input, independent refill, effects and master gain. Real failures/cancellation
close only the music owner; Frontend retains pre-first-draw and screen/close lifetime.

Base 0.92.0/runtime v92 retire menu.music, three exports/two hosts/feature and its
Lua file. The resource-only probe uses the same C++ owner. Native fade/failed-load
retry, decoder/loop-seam adapters, listening and platform limits remain explicit;
no gameplay rule or saved field/schema/wire change is added by this slice.

## Standalone L1d19 click ownership, 2026-11-09

[Current click evidence](docs/evidence/cpp-click-sound.md) records fresh mouse,
button_click/EclClickButton, callback registration and sound/channel reads.
ClickSound now preloads fixed sounds/mouseclick.wav at exact 32/128 gain in C++.
ButtonManager/Frontend keep press order/repeats, passive/keyboard silence and
accepted-close guards. Resources/AudioOutput keep precedence, owned decoding,
independent gains, cache and the shared fifteen voices. Missing/corrupt data stays
unavailable until a fresh owner retries, retaining the source preload adapter.

Base 0.93.0/runtime v93 retire ui.click, configure/click_sound, ui-click-v1 and its
Lua file. No catalog, game rule, saved field/schema/wire change is added. Physical
playback/listening, native failed-load retry and platform parity remain separate.

## Standalone L3a recurring loan-interest recovery, 2026-11-12

[The native contract](docs/evidence/loan-interest.md) and
[byte/numeric ledger](docs/evidence/loan-interest.json) establish
NotificationEvent::AddInterestOnLoans at 0x0816c590 in the hash-verified Linux
reference. Type 9 starts at the world date before warm-up and recurs from its
preceding deadline plus 43,200 minutes. Strict world/event gates, stable equal-date
insertion and at most two scheduler passes bound catch-up. Known accounts are
visited in list order; positive loans compound using binary80 intermediates and
truncating integer conversion. Cash/logs stay unchanged. Each charge sends an
immediate dated inbox notice, including a zero-truncated charge.

The event list, type/date, account loan and inbox are durable native state.
Registration occurs after player generation/warm-up, so the first paid deadline
cannot be inferred from current time alone. Standalone new/legacy seeding remains
an explicit L3b decision, not a recovered saved date. Implementation is pending:
reuse selected bank.loan-terms, put charge/successor policy in Lua and validated
canonical state/publication in C++. No provider, host, catalog or saved field
changes in this recovery. Native runtime/interactive timing and other variants
remain unverified.

## Standalone L3b1 loan-interest candidate mapping, 2026-11-12

[BankLoanInterest](src/game/bank_loan_interest.h) maps the recovered charge and
successor to selected bank.loan-interest. It borrows the same selection's
BankLoanTerms; the Lua provider contains no duplicate threshold table. Existing
extended numeric mechanisms preserve native multiplication/division without a
binary64 product store. C++ validates amounts/deadline and returns owned subject/
body recipes with a bank producer reference. No cash, log, loan or inbox is
published here. Native wraparound is outside the supported nonnegative domain.
Default English preserves the original missing body separator, with attributed
catalog provenance; custom keys and a five-credit cap are deliberate extensions.
Base 0.122.0/runtime v121 add the context and eighteenth provider; numeric patches
and body 8 stay fixed. [The contract](docs/CONTENT_PACKS.md#l3b1-loan-interest-candidates)
and [evidence](docs/evidence/loan-interest.md#l3b1-selected-candidate-rule) record
the mappings and checks. Live persistence/publication and recurring acceptance
remain L3b2/L3b3/L3c.

## Standalone L3b2 pending interest deadline, 2026-11-12

The native type-9 event date maps to canonical SessionState.loanInterestNext,
required as loan_interest_next in body 9. Older standalone bodies retain unknown
on inspection; selected preparation alone supplies missing state. The default
host-free initializer chooses the first native monthly 24th at midnight at or
after current time, preserving the recovered phase without guessed back-charges.
This is an explicit standalone new/legacy policy; native interactive first-paid
timing remains unverified. Known overdue/custom phases survive unchanged.

Base 0.123.0/runtime v122 require bank-loan-interest-v2 with initialize/evaluate,
retiring v1. Original bytes bind restored SessionOpening publication, so older
unknown state is not re-encoded or written merely to open it. Codec/storage reads
execute no Lua; ordinary saves require preparation and emit body 9. Eighteen
providers, numeric patches and unsupported provider-state schemas remain fixed.
[The contract](docs/CONTENT_PACKS.md#l3b2-persisted-loan-interest-schedule) and
[evidence](docs/evidence/loan-interest.md#l3b2-canonical-schedule) separate native
facts, selected policy and bounds. Live dispatch/publication remains L3b3.

## Standalone L2a bank loan terms/account ownership, 2026-11-09

[Current evidence](docs/evidence/bank-loan-terms.md) records fresh account
Create/Update/Close/Escape and signed threshold/strict time disassembly.
Session-owned BankLoanTerms activates selected bank.loan-terms with host-free
annual_rate(integer) -> integer. Default Lua retains 3000/7000/10000 inclusive
thresholds for 20/40/70, otherwise 100. GameSession supplies the same terms outside
the view. C++ BankAccountPage owns fixed catalogs, first/strict refresh and actions,
retaining native geometry and the source's immediate-first/UI-uptime adapter.

Base 0.94.0/runtime v94 retire the mixed bank-account VM/API and add the game rule.
No interest is charged, no persisted rule state or native save import is added,
and catalog-only changes preserve gameplay identity. Default/native numeric
checks remain separate from the custom 17% example. Broader native/physical/
platform and recurring gameplay/save/restart acceptance remain open.

## Standalone L2b link permission/view ownership, 2026-11-09

[Current evidence](docs/evidence/world-link-policy.md) records fresh DeleteLinkClick,
Agent::RemoveLink, ApplyFilter/LowerCaseString, ShowLinkClick and LinkClick reads.
Default Lua world.link-policy protects InterNIC through host-free can_remove.
GameSession owns the selected rule and prepares/commits checked saved-list
removals; C++ Links preserves ASCII name matching, two-pass deletion refresh,
separate row/thumb offsets, display cycling and connection intent/lifetime.

Base 0.95.0/runtime v95 retire the mixed desktop.links API and add the game rule.
All six providers are game rules/data. The custom example changes protection
through the same game API; ordinary save/reload persists its accepted deletion.
No world host, catalog or saved schema/wire format changes. This one-shot rule
is separate from recurring gameplay/save/restart and full tutorial acceptance.

## Standalone T2b: chapter-1 tutorial rule, 2026-11-10

[The progression evidence](docs/evidence/tutorial-progression.md) rechecks the
retail Linux project/program identity and RunTutorial1, completion predicates,
Tick, NextClick and RunMenu. Base Lua implements all 29 chapter-1 branches,
inherited flags, one-transition Tick, Next latching and missing-mail/mission
redirects. Semantic lesson/narrative outcomes replace native caption/button
calls. C++ validates/stages an opaque transient token and catalog-authorized
outcome, tied to the borrowed GameSession revision and frozen content identity.

Native subject/employer literals map explicitly to stable qualified SessionText
keys, keeping objective decisions independent of translation. All 29 narrative
catalog entries match the ledger and original ELF bytes, with authored en-xa
entries. Original wording is not re-licensed. Reveal durations and widget hints
remain evidence for the later C++ daemon, with no presentation Lua hosts.

Base 0.96.0/runtime v96 add tutorial.progression/tutorial-progression-v1 and the
public default/custom API. Saves keep their fields/formats; v95 rejects unchanged.
Saving preserves a live rule context, session publication retires it and fresh
construction/recreation starts 1.1. These headless contracts do not implement
task registry destruction, scheduling or live launch, which remain T3a/T3b.
Chapters 2/3, mission pane and underlying hacking/copy/mission mechanics remain
open. The recurring custom gameplay/restart gate remains separate. No native
execution, Ghidra mutation, visible/audible tutorial or other-platform parity
is claimed by this mapping.

## Standalone T3a1: task arithmetic prerequisite, 2026-11-10

[The arithmetic ledger](docs/evidence/task-arithmetic.md) rechecks native
SvbCycle and add/remove/change/compensate priority operations. It records every
binary64 store and live x87 boundary, including redistribution's actual
multiply order and deficit-only compensation. Comparing a stored double can
change strict work dispatch relative to the live intermediate.

ExtendedFloat provides finite binary80 operations with a 64-bit significand,
nearest-even arithmetic, explicit binary64 storage and signed-32 truncation,
using hash-pinned Berkeley SoftFloat 3e. Exact-rational vectors and a separate
x87 hardware oracle pass locally. The retail process's ambient control word
has not been observed; this validates the chosen numeric profile, not native
runtime parity. T3a2 must keep allocation/work rules in selected Lua and use
these numeric boundaries. Shared task ownership/dispatch and live controls
remain T3a3. Base/runtime/providers and saved formats/identity stay unchanged.
No task behavior, new Lua host, recurring-state acceptance or other-platform
execution is established by this prerequisite.

## Standalone T3a2: selected Lua CPU policy, 2026-11-10

[The CPU policy evidence](docs/evidence/task-cpu-policy.md) rechecks native
Game/TaskManager updates, SvbCycle, allocation/compensation and priority clicks
against the exact retail Linux identity. Lua now owns positive-speed/100 ms
eligibility, CPU-speed/10 budget, add/remove redistribution, +/-0.2 adjustment,
deficit-only compensation and per-task work eligibility/count. The numeric
ledger preserves explicit stores and multiplication order, including a fixed
one-ULP redistribution counterexample. Retail ambient FPU mode is unmeasured.

TaskCpuPolicy activates tasks.cpu-policy through ContentSet::activate. Its three
exports stage bounded candidates; C++ supplies numeric mechanisms, immutable
inputs, validation and cancellation. Fourteen hosts include ten expiring numeric
operations. Base 0.97.0/runtime v97 add the eighth game-rule provider; saved
fields/formats stay fixed and v96 saves reject unchanged. No new display text
or persisted rule state is introduced. The installed custom example separately
changes cadence/rate/allocation/work through the same API.

Local headless policy, focused regressions, installation and shell smoke pass.
No live task registry/dispatch, CPU-row wiring, visible Tutorial launch or durable
recurring-gameplay/restart acceptance is established. T3a3 owns shared handles,
ordered callbacks/publication, monotonic clock transport/shared timestamps and
reset/load teardown. T3b owns the C++ daemon. Both plans remain open; there is
no other-platform, audible or full native runtime parity claim.

## Standalone T3a3a: registry and session dispatch, 2026-11-10

[The registry evidence](docs/evidence/task-registry.md) rechecks native
registration/removal, live-index dispatch, TaskManager launch/update/constructor/
Save/Load and SoftwareClick admission against the exact retail Linux identity.
TaskRegistry now owns ordered transient payloads and consumes the selected Lua
CPU policy. It publishes accumulated work before one Tick and remainder only to
the same surviving handle. Callback priority changes affect later tasks;
live-index removal/append order is preserved with retained callback ownership.
Freed-wrapper access and reset leaks are deliberately replaced by safe lifetime.

GameSession prepares/transfers the empty registry, owns actual selected Tutorial
contexts and supplies headless clock/typed observations. Installed launch checks
live canonical title/exact finite float version; Script43's direct path remains
separate. Save preserves live work/cursors; successful restore/reset/logoff drops
them, and relaunch starts 1.1. Owner/instance handles never cross a registry reset.
No task state, timestamp or VM enters records. Base 0.97.0/runtime v97, all eight
scripts/bindings and saved identity/formats remain fixed.

Default/custom dispatch, mutation, clock, lifetime and save/load contracts pass
locally. Desktop clock/observation wiring, CPU columns and view/target lifecycle
remain T3a3b; visible launch/daemon remain T3b. The p64 arithmetic profile's retail
ambient FPU mode is still unmeasured. No native process, other-platform,
visual/audio or durable recurring-rule/restart acceptance is established.

## Standalone T3b1: replay flag and C++ daemon, 2026-11-10

[Replay evidence](docs/evidence/tutorial-replay.md) records fresh exact-path
native reads of Tutorial creation, Next feedback, menu, movement, closing,
text drawing and positive-speed right-release handling. The authored CLI flag
uses Script43-style fresh admission after Desktop publication. It does not
claim a corresponding native command-line switch.

Frontend consumes the request once. Desktop supplies real observations and the
shared monotonic task clock; TutorialDaemon owns controls/reveal/menu/dragging,
leaving all lesson transitions and CPU decisions in the selected Lua providers.
Native reference geometry and durations remain; localized panels may expand to
200 pixels and oversize text rejects. Blank-canvas pointer tracking is separate
from hover/current-name identity. Existing v97 save/gameplay identity is retained.

CPU columns, hide/show recreation, scoped highlights, ordinary gateway/software
launch and mission details remain queued. Later chapters are explicitly
unavailable. Synthetic UI/SDL checks do not prove retail visual/audio parity,
physical input, other-platform behavior or the complete chapter-1 walkthrough.

## Standalone movable task windows, 2026-11-10

Ghidra reads cover Tutorial, TaskManager update, mouse input, two other task
title callbacks and fixed message-box registration. C++ TaskWindowMovement preserves native title-click
pickup/right-release drop. Tutorial also opts into a held-drag UX extension
with grab-offset preservation and captured release. The controls, text and menu
move together. Close/Yes/No boxes have fixed placement and dismiss on title click.
See [movement evidence](docs/evidence/task-window-movement.md).

## Standalone tutorial button hints, 2026-11-10

Tutorial chapter one publishes semantic hint targets from Lua. Desktop draws
native-style halos around the bound live controls. Ghidra established the
three-pixel border, two-second pulse, background layer and per-lesson changes.
Closing the daemon releases its hints, addressing the native leak on surviving
buttons. The v2 binding belongs to the existing progression provider. See
[the hint evidence](docs/evidence/tutorial-hints.md).

## Standalone chapter-one acceptance, 2026-11-10

[T5a evidence](docs/evidence/tutorial-chapter-one.md) rechecks RunTutorial1's
first-mail and first-mission branches. Desktop replay now covers missing,
different and removed records through the actual views, including welcome-mail
deletion, with checked world/storage effects. Complete default restored and
Gateway Yes routes reach the chapter menu. A selected custom Tutorial launches
through Software using the same public task/rule contracts.

Native Links Create/LinkDraw/clear_draw and ECL highlight/list traversal explain
why reserved rows obscure most of the map Close halo after Gateway Yes. Tests
retain that layer order and verify its exposed gaps. This is an inference from
native control flow, not an observed native frame. Optional installed-content
replay passed on Intel macOS/Cocoa/Metal with both retail resource layouts.
Physical walkthrough/listening remains T5b; later chapters and the original
migration acceptance are still open.

## Standalone Internal Services entry recovery, 2026-11-10

[The T6a1 record](docs/evidence/internal-services-entry.md) maps native host
generation, Script33's registered-agent record at security 5, UserID validation,
known-code prefill, Guest/10 reset on new location and main-menu thresholds.
The lookup sanitizes semicolons before case-sensitive matching; saved access
codes fill fields without authorizing a session. C++ owns the form/navigation;
selected Lua must own authentication/permission decisions. The standalone
authentication model, grant lifetime and route remain unimplemented. No new
runtime, pack API or save format is implied by this read-only recovery.

## Standalone welcome-mail sender correction, 2026-11-10

Fresh Message::SetFrom at 0x081630f0 writes offset 0x90, which RunTutorial1
compares at step 1.22. Message::SetSubject at 0x08162f70 writes offset 4.
The earlier subject mapping was incorrect. The transition ledger now names
first_message.from, and C++ passes SessionMessage.from.key through the v3
Tutorial binding. Default Lua compares session.mail.welcome.from. An altered
subject cannot bypass the welcome sender gate; another sender takes the generic
branch even with the welcome subject. Translated sender captions do not change
reference identity. [Evidence](docs/evidence/tutorial-chapter-one.md#sender-mapping-correction)
records regressions, the custom input check and old-save compatibility.

Base 0.99.0/runtime v99 version the changed argument meaning. v1/v2 feature
requirements retire; hints, primitive types/arity and saved fields stay fixed.
The custom Finance example uses v3. Physical/listening and later tutorial/
migration gates remain open.

## Standalone session authentication, 2026-11-10

T6a2 adds selected world.authentication under base 0.100.0/runtime v100.
The [entry evidence](docs/evidence/internal-services-entry.md#session-owned-authentication)
maps ProceedClick/RecordBank matching, Script33's level-5 agent and native menu
thresholds to WorldAuthentication and the default Lua provider. The actual
profile supplies the initialized account subset; known-code text is not the
credential authority. GameSession owns checked grant and connection publication;
Desktop no longer writes connection fields directly. Same-route reconnect,
disconnect and session replacement invalidate access. Save keeps live grants;
restore disconnects and starts fresh without changing saved fields.

Default/custom, failure and lifetime checks cover this backend. The C++ UserID
form/main-menu route, login logs, record-bank/admin/trace models and later remote
operations remain unimplemented. No UI Lua host or durable provider state is added.

## Standalone Internal Services UserID/menu, 2026-11-10

T6a3 connects map/saved-link dialling to the real Internal Services host. C++
InternalServicesPage owns fields, known-code prefill, Return, failure reveal,
menu controls and 125..1000-ms movement. The selected authentication rule still
owns credential and permission decisions. Desktop preflights all menu work
before committing a grant and publishing the success cue. Failed preparation
retains the form without access. Known-code parsing uses saved protocol bytes,
independently of translated display text. Field bounds, editing, masking and
prefill preserve whole graphemes; reference English retains retail form art.

[Evidence](docs/evidence/internal-services-entry.md#userid-and-main-menu-route)
records the additional native callbacks and C++ adapters. The 34 new catalog IDs
add no Lua binding, provider or saved field, preserving base 0.100.0/runtime v100
and gameplay identity. Menu destination pages, tool targeting, access logs,
admin/trace models and chapter-two progression remain unsupported.

## Standalone test-machine entry

T6b recovers WorldGenerator::GenerateUplinkTestMachine at 0x0815efb0 and connects
its page 0 welcome → page 1 UserID → page 2 menu route. MessageScreenInterface
Create/Click/ReturnKeyPressed at 0x080a5400/0x080a59e0/0x080a5890 establish the
two-second reveal, Start the test button and Return routing. The shared
RemoteComputerPage owns this presentation in C++; selected world.authentication
owns the fixed initialized administrator record and three ≤10 permissions.
Native menu arrival intervals are 333 ms, ending at 999 ms.

The welcome action retains native button_draw at 0x08054490, including its
button-sized scissor, state gradient and centred DefaultText caption. The
[clipping correction](docs/evidence/test-machine-entry.md#welcome-button-clipping-2026-11-13)
sets that scissor before the standalone background draw so the preceding message
body cannot clip it away. C++ owns this presentation; no rule or catalog changes.

[Evidence](docs/evidence/test-machine-entry.md) records exact identity, text,
fields, operation/page mappings and adapters. Base 0.101.0/runtime v101 extend
the same rule interface with files.list, logs.read and console.open, adding no
saved field or provider. Native admin authentication also logs and calls
BeginTrace; those effects remain explicitly unimplemented with tracing/access
logs. Entry does not imply working hacking, file transfer or chapters 2/3.

## Standalone file-bank recovery, 2026-11-11

T7a1 [records](docs/evidence/file-banks.md) fresh Data/DataBank reads from the
hash-verified Linux reference. Data copy and Save/Load preserve a title and six
numeric fields, with no payload buffer. DataBank separates sparse file indices
from memory positions, reuses holes and serializes both arrays plus Formatted.
The latter is persistent history, not a dirty flag or a derived empty test.

IsValidPlacement/FindValidPlacement at 0x08111ac0/0x08111b80 establish first-error
status ordering and first-fit lookup. Ordinary PutData does not grow capacity;
InsertData at 0x08112a50 is a different randomized operation that can grow it.
RandomizeDataPlacement at 0x08112720 can reassign file indices to the same Data.
Stable engine instance identity therefore cannot be a native index or slot.

Gateway/Test generator metadata, launcher file-order scanning and Memory's
slot-based grouping are mapped in the evidence. Native mail copies Data, retains
the previous attachment after a missing title, and omits attached Data from
Message::Save/Load at 0x08162cb0/0x08162d60. A saved standalone draft copy needs
an explicit extension/legacy-slot conversion. This documentation checkpoint
does not replace SessionSoftware, add an API/save version or enable file tools.

## Standalone gateway file-bank migration, 2026-11-11

T7a2 replaces the standalone SessionSoftware authority with FileData/FileBank,
selected Lua initial metadata, native memory/file ordering and owned composed
attachments. HESESS01 now writes body version 2 and converts valid version 1
records without writes, RNG draws or initialization. Missing legacy metadata and
historical indices use the explicit adapter in the
[file-bank evidence](docs/evidence/file-banks.md#t7a2-standalone-mapping).
Persisted draft copies extend native Message serialization. Remote banks,
randomized placement and actual file tasks remain separate work.

## Standalone remote file banks, 2026-11-11

T7a3 persists the computer-owned DataBank recovered through Computer::Save/Load
0x0810a340/0x0810a570 and supplies native test-machine definitions through selected
Lua initialize_files. C++ owns checked one-time candidate preparation and storage.
Record version 3 preserves remote banks and initialization state; versions 1/2
upgrade during session preparation without rerunning the world or delivery.
Existing empty/deleted banks remain intact. The
[evidence](docs/evidence/file-banks.md#t7a3-remote-bank-mapping) distinguishes
native persistence from the standalone upgrade API and unsupported file tools.

## Standalone software-market recovery, 2026-11-11

T7b1 [records the native sales contract](docs/evidence/software-market.md) and
the [complete ordered catalogue](docs/evidence/software-catalogue.json).
GenerateCompanyUplink 0x081622c0 and UpdateSoftwareUpgrades 0x08154f50 build
27 sales/73 versions from SOFTWARE_UPGRADES at 0x0818fd00. AcceptClick 0x080b5770
checks placement, funds and category prerequisites, then installs ordinary Data
or a HUD bit before charging. Duplicate purchases remain allowed. HUD purchases
do not consume memory but retain the recovered placement-dependent failure quirk.

Person::GetBalance 0x081642c0 totals all accounts; ChangeBalance 0x08164610
debits the current account and can generate an overdraft fine. BankAccount::
ChangeBalance 0x08107ff0 appends a saved AccessLog with date, source, owner,
type/suspicious values and description, without an amount field. The current
single-account model has no such log or purchase operation yet. Planned Lua
catalogue/rules and atomic C++ publication are mapped in the evidence and pack
guide. Recovery alone adds no provider, schema or functional shop. T7b2/T7b3
remain required before the tutorial can buy or use its tools.

## Standalone software purchases, 2026-11-11

T7b2 implements selected software.market catalogue, pricing/prerequisites and
semantic outcomes. The base preserves all 27 products/73 versions and native
description bytes. C++ owns validated FileBank placement, canonical HUD ownership,
live authorization and a prepared account/gateway transaction. Repeated HUD
purchases charge/log again without duplicate ownership. Default failure order,
including the unaffordable-HUD memory branch, remains in Lua.

Record body version 4 adds an immutable purchase-log subset: date, source,
owner, type/suspicious values and producer-scoped description. Native null
data2/data3 and unchanged originals are implicit until log tools need a mutable
model. Versions 1/2/3 decode with empty logs without inventing history or writes.
The single-account ordinary purchase is supported; aggregate/current-account
charging, overdraft fines and mutable/original logs remain unimplemented.

[Evidence](docs/evidence/software-market.md#t7b2-implementation) and the
[public API](docs/CONTENT_PACKS.md#software-market-contract) record the mapping.
Default/custom headless purchases and save/restart do not establish a visible
market, runnable tools, native runtime or other-platform parity. T7b3 owns the
C++ sales page and full catalogue-label integration.

## Standalone C++ software market, 2026-11-11

T7b3 connects Software upgrades through the authenticated Internal Services menu
to SoftwareMarketPage. C++ owns selection/version/scroll state, captions, reveal,
feedback/audio and same-host menu return. The selected software.market rule
continues to own all products, prices, prerequisites and outcomes. Presentation
preflights before the atomic purchase commit. Failed view preparation preserves
the accepted page and world; stale callbacks cannot purchase.

[The evidence record](docs/evidence/software-market.md#t7b3-c-market) maps fresh
DrawSWButton/DrawDetails, generic button/text and sound reads to logical geometry,
colors, baselines, timing and quarter-gain failure audio. The launcher resolves
installed names through the same selected catalogue without changing canonical
file/task identity. C++ localized layouts are explicit extensions; native English
geometry stays fixed. Memory and Finance consume committed inventory/balance.
No new Lua API, saved field, base/runtime or gameplay identity change is added.
Buying a tool does not implement it, finish chapter two or prove physical/native
raster/audio parity. Missing CPU-row acceptance remains separate under T5b.

## Standalone Password Breaker recovery and storage, 2026-11-11

[T8a1 evidence](docs/evidence/password-breaker.md) records the actual tool's
account/field targeting, security modifiers, visible-only work, character counters,
RNG order, retarget cursor, completion and known-code insertion. Tick fills the
code field and gives the discovered code, then removes the task. It does not log
in or open the menu. Proceed remains a separate authentication path. Targeting a
monitored host starts the shared trace, still pending in T8b.

RandomNormalNumber's first eleven sums are reloaded from binary32 stores; the
twelfth remains live in x87 after FST. ApplyVariance uses that live result before
signed truncation. ExtendedFloat::toFloat now supplies the direct binary32 store
without double rounding, host-FPU changes or game policy. Exact rational/x87
checks cover it. T8a1 added no Lua binding or saved field. T8a2 now implements
selected tasks.password-breaker work and a shared authentication credential query
under base 0.105.0/runtime v105. The query shares login account definitions;
GenerateUplinkInternalServicesSystem (0x0815f5e0) confirms difficulty 300, while
the test machine supplies 30. C++ stages copied progress/RNG in bounded quanta;
Lua owns numeric order, work, retargeting and outcomes. T8a3 adds checked
task/code publication and scoped targets; T8a4 supplies C++ presentation. The
limited account authority, session RNG adapter and rejection of native unsafe
field-ID reuse are explicit; the player-facing tool now works without a full
gameplay-parity claim.

## Standalone remembered codes, 2026-11-11

[T8a3a evidence](docs/evidence/access-codes.md) recovers Agent::ParseAccessCode
(0x08100f20), GiveCode (0x08101540), generation bounds and the equal-key tree
traversal/removal used by code lists. Two quotes use the one value as storage
key and code; UserID prefill separately supplies admin. Four quotes use the first
field as key and the second as code. Labels are not parsed. Exact duplicates
are ignored, matching parsed keys are removed/reinserted and other accounts
accumulate for one host. New standalone C++ storage preserves per-host order,
UTF-8 bytes, bounded failure atomicity and the distinction between remembered
text and authentication authority.

HESESS01 body 5 keeps address/value entries and versions their expanded validity.
Versions 1–4 retain original uniqueness validation and read without writes.
Runtime v106 captures expanded initialized-bank output validity without new
Lua hosts or providers. T8a3b now publishes installed task progress/RNG and
discovered codes through the shared registry after C++ presentation preflight.
Scoped targets reject replaced forms, connections and session owners. UI
integration is supplied by T8a4. See [the task mapping](docs/evidence/password-breaker.md#t8a3b-task-ownership-and-checked-discovery).
No retail execution or other-binary parity is claimed.


## Standalone Password Breaker presentation, 2026-11-11

[T8a4 mapping](docs/evidence/password-breaker.md#t8a4-c-tool-and-userid-route)
records the native window/control callbacks, selection/recreation behavior,
caption timing and standalone Unicode/viewport adapters. PasswordBreakerWindow
owns prepared C++ rendering and character-lock cues; RemoteComputerPage owns
UserID targeting and LoginInput's prepared Code reveal. Desktop uses one order
for task drawing and hit controls. Lua retains byte work, RNG and outcomes.
Security tracing remains T8b; no native raster/audio parity is claimed.

## Connection tracing recovery, 2026-11-11

[T8b1 evidence](docs/evidence/connection-tracing.md) establishes the shared
Connection/Player trace contract, strict world-date dispatch, validated relay
accounts, binary80 delay arithmetic, per-hop variance and terminal ordering.
The test-machine action mask is 1, so its caught branch disconnects without
legal penalties; recent-hack counters still change. This is not a tutorial timer.

The same record separates SecurityMonitor's scan phases from Trace Tracker's
wall-clock captions, prediction and cues. It records native save omissions,
relay-revocation disassembly and the supported generators' default security.
Selected Lua security rules and C++ session/view integration remain T8b2 onward.
No runtime, retail execution, native raster/audio or other-binary parity is
claimed by this recovery.

## Selected security candidate mapping, 2026-11-11

[T8b2a](docs/evidence/connection-tracing.md#t8b2a-selected-security-candidates)
maps native host data, scan/trace transitions, account delays and variance to
world_security.lua. WorldSecurity activates that selected provider and validates
copied context/state/RNG candidates. The practice pack changes first-hop timing
and RNG use without another C++ rule. Runtime/base v107 expose the candidate API;
live session dispatch, durable caught effects and Trace Tracker remain pending.

## Session security authority and saved counters, 2026-11-11

[T8b2b mapping](docs/evidence/connection-tracing.md#t8b2b-session-authority-and-durable-counters)
connects Agent::HasAccount's parsed credential lookup to the existing selected
authentication owner. It publishes no remote grant. SessionSecurity owns the
selected rule and transient connection/monitor/sweep state; GameSession prepares
and validates outcome/RNG/counter publication. Selected Lua owns caught effects
through world-security-v2. Default action 1 prepares disconnect without legal
penalties; unsupported masks reject without partial world changes.

Body 6 persists native Computer +4/+8/+c counters. Older bodies gain zeros
without inspection writes. Restore retains the existing disconnected policy
and drops transient deadlines. Base/runtime v108 add the caught contract;
Desktop event/presentation wiring remains T8b2c, then the tracker observer.

## Live connection security mapping, 2026-11-11

[T8b2c evidence](docs/evidence/connection-tracing.md#t8b2c-live-dispatch-and-disconnect-presentation)
maps connection, accepted UserID and Password Breaker setup to the shared selected
rule. Desktop dispatches it after calendar advancement and before interface/task
work. Lua owns disconnected sweeps as well as connected tracing through the
v3 idle/evaluate exports. The C++ disconnected-page preflight precedes publication
of RNG, counters, route and access revocation; errors preserve accepted state.
Base/runtime v109 add that contract and the distinct page-2 remote-termination
catalog entry without changing body-6 saves.
T8b3 supplies the C++ observer described below. Non-test legal/account/log
consequences remain unsupported. This is not full-world or native runtime parity.

## Trace Tracker standalone mapping, 2026-11-11

[Focused evidence](docs/evidence/trace-tracker.md) maps TraceTracker constructor,
Tick, CreateInterface, MoveTo, TraceDraw and audio callbacks to C++
TraceTrackerState, the GameSession-owned task and TraceTrackerWindow. Selected Lua
still owns shared trace/monitor progression and CPU allocation; no tracker rule
or UI host is added. The view reads accepted tracing, retains native timer/mute
state across hiding/recreation and cannot stop tracing when closed. It admits
purchased versions 1..4 and rejects other versions explicitly. Status templates
and tooltips map to trace-tracker.ui catalogs with named integer arguments.
Base/runtime v109, gameplay identity and body-6 saves are unchanged. The
evidence documents clock bounds, native numeric sites and remaining physical,
audible and raster acceptance. [T8b4](docs/evidence/connection-tracing.md#t8b4-installed-trace-acceptance)
now verifies installed direct targeting and the prescribed three-relay route,
observer independence and supported caught/save effects with controlled input
and game dates. Chapter-2 file/mission work remains separate.

## File-server row mapping, 2026-11-11

[T9a1 evidence](docs/evidence/file-server.md) recovers FileServerScreenInterface's
memory-order file/free intervals, fifteen-row viewport, metadata rendering and
mixed click/target/log/firewall path. The native row-count wrapper preserves
EAX despite its void decompilation. C++ fileServerRows projects the existing
owned FileBank into stable file IDs and memory ranges, without changing game
rules, strings or persistence. Empty positive-capacity memory is one free run;
unmapped zero-sized files do not appear. The authorized screen, localization and
target publication remain T9a2. No file-server UI or copying is enabled by T9a1.

T9a2a [splits the firewall predicate](docs/evidence/file-server.md#t9a2a-selected-file-target-permission)
from target integrity/presentation. Native FileClick checks IsRunning_Firewall
before row or selected-task lookup; the active predicate is enabled, non-bypassed
type 2. Selected world.security owns file_target_allowed under v4/base/runtime
v110, with bounded read-only computer/system getters. C++ retains bank/session,
FileId/memory and task lifetime checks for T9a2b. Default/custom and failure
checks cover the query; body 6 is unchanged. The page and actual target dispatch
remain pending, including the explicit unsupported remote-access-log effect.

T9a2b [implements the authorized file server](docs/evidence/file-server.md#t9a2b-authorized-page-and-targeting)
in C++. FileServerPage preserves memory-order rows, native headers/viewport,
scrolling and Close/Escape. SessionFileTarget binds live bank/FileId/memory,
grant/session/security and task identities around selected permission and
presentation preflight. Tutorial/Trace Tracker inherit empty bank-target
handlers; Password Breaker returns before work for this type. C++ keeps typed
lifetimes rather than native object pointers. Sixteen remote.files catalogs
localize presentation without changing v110/body-6 gameplay identity. Remote
access logs, File Copier/storage and mission effects remain unsupported.

## File Copier native/candidate mapping, 2026-11-11

[T9b1 evidence](docs/evidence/file-copier.md) recovers FileCopier source references,
phases, work/bandwidth arithmetic, visible-only progress, last-target selection,
late metadata cloning and view recreation. Disassembly proves the retained
binary80 ratio after a non-popping binary32 store and MoveTo tail-call arguments.
Required zero retains its first-unit counter behavior; exact zero-denominator
progress conversion/raster remains C++ presentation work. Selected tasks.file-copier
under file-copier-v1/base/runtime v111 owns pure game candidates. C++ validates
facts and effect capabilities, with no bank mutation or runnable task yet.
Body 6 is unchanged; the new provider raises the count to thirteen. T9b2 task/view
and T9c/T10 store/attachment publication remain pending, along with L3 acceptance.

T9b2a's [fresh target-selection recovery](docs/evidence/file-copier.md#t9b2a-last-target-ownership)
maps TaskManager's selected/last/completed fields to transient TaskRegistry state.
Checked remote bank and surviving UserID targets record completion separately
from explicit drops. Selection/admission, empty drops and retired handles prevent
later pickup. No Lua, catalog, save or v111 gameplay identity changes are added.
T9b2b connects the runnable copier task/window. Its
[presentation evidence](docs/evidence/file-copier.md#t9b2b-runnable-task-and-c-window)
maps native view recreation, separate caption/movement, conditional pickup and
signed progress. Binary80 arithmetic precedes the truncating FISTP; the portable
view models masked integer-indefinite for zero work and clips reversed geometry
without overflow. The native process exception mask remains unmeasured.
C++ retains remote bank/slot references and preflights selected target/work
publication; Lua still owns phases/work. Seven catalog keys add no VM host or
saved field. T9c/T10 placement/attachment remain pending, as do native raster,
physical/listening and platform acceptance.

T9c1 [connects bank placement](docs/evidence/file-copier.md#t9c1-bank-placement-2026-11-12).
MemoryBlockClick forwards any absolute slot; ready SetTarget rereads/clones the
source, resolves first fit for -1 and stores only after IsValidPlacement returns
zero. C++ now stages/validates that bank and its view before publication. Lua
retains store/reset decisions. Source/destination identity guards reject stale
commands; bank-scoped IDs and existing body-6 storage preserve the copied Data.
Local sources and authorized remote destinations use the same selected rule.
T10 mail targets and T11's actual tutorial observation remain pending. No Lua
surface, catalog, runtime v111 or saved-field change is added.

T10a's [copied-file attachment check](docs/evidence/mail-files.md#t10a-copied-data-attachment-2026-11-12)
reverifies ToggleFileList/AttachFileClick against the real stored test Data.
The existing C++ picker preserves sparse order, first raw-title match and owned
metadata. Mission Reply fields and the independent attachment survive standalone
draft save/reload. This adds no Lua API or schema and does not send/evaluate mail.

## T10b1 native mission mail recovery, 2026-11-12

[The dispatch/evaluation evidence](docs/evidence/mission-mail.md) follows SendClick
through Message::Send, the ordinary internal@Uplink.net Person queue and its
world-update mission scan. Matching uses contact plus the full description as a
case-sensitive body substring; subject is ignored. The test evaluator accepts
the exact raw file title with encryption zero and does not check source or type.

The zero-credit test still creates an Anonymous benefactor bank log. Difficulty
adds one Uplink score point, promoting a fresh Registered agent to Beginner.
Completion mail precedes promotion mail; type-1 Neuromancer delta is zero.
Mission removal prevents a later queued duplicate from awarding it again.
Tutorial's send/complete narration does not verify those effects.

Native world updates use a strict date gate and process at most one message per
recipient per update. Person queues and score totals are serialized, but attached
Data and the next world-update date are omitted. T10b2 through T10b4 must specify
localized claims and standalone persistence, then implement selected Lua policy,
checked state publication and C++ Send. This read-only recovery changes no runtime
or save contract and claims no native execution or platform parity.

T10b2a [maps the file predicate](docs/evidence/mission-mail.md#t10b2a-selected-file-acceptance)
to selected missions.file-copy. C++ validates an owned captured mission claim and
full Data, then transports primitive inputs to Lua. Lua owns exact matching and
acceptance. A bounded literal-search host preserves strstr semantics without
enabling Lua patterns. The ALL marker returns unsupported in the default rule.
Default/custom and failure checks exercise candidates only; queue processing,
scores, mail/rewards and C++ Send remain T10b2b through T10b4. Base/runtime v112
adds the fourteenth provider, with no body-6/catalog changes.

T10b2b [maps routing and result policy](docs/evidence/mission-mail.md#t10b2b-routing-and-result-candidates)
to selected world.mail. Fresh rating/response recovery establishes integer score
thresholds, exact-Skilled information, payment-status branches and native mail
order. The rule delegates file acceptance, preserves live-list removal order,
and emits owned balance/rating/log/narrative candidates. C++ validates resource,
identity and text-authority constraints. It publishes nothing into a live session.
Deferred employer/rank references preserve localization; sender identity stays
separate from the From caption. Twenty-two catalog keys map native text and the
authored custom-rejection exception. Base/runtime v113 adds the fifteenth provider.
T10b3 must join the existing shared world-update gate and persist these values;
there is no second timer or body-6 change. Send and actual dispatch remain pending.

T10b3a stores queued Data/claims, score totals, raw sender, payment/targetable
facts and deferred text references in body 7. Fresh Person/Message/Rating/World
Save and World Update reads at the addresses in
[the mail evidence](docs/evidence/mission-mail.md#t10b3a-durable-mail-records)
confirm the native omission of queued Data and next-update date. Standalone
explicitly preserves both. SessionSecurity now publishes the saved shared cursor
through SessionState; no independent mail timer is added. Structural older-body
conversion runs no rules and leaves missing scores/targetability explicit. Live
selected preparation/dispatch and Send remain pending.

T10b3b1 [binds the prepared world backend](docs/evidence/mission-mail.md#t10b3b1-prepared-world-dispatch)
to selected scores/targetability and the existing computer update. Fresh reads
confirm MissionCompleted calls VLocation::SetDisplayed(false), not link deletion;
the current three-mode host display becomes hidden while its saved link remains.
Skilled information tests Gateway::HasHUDUpgrade(2), mapped to the existing
HUD_ConnectionAnalysis tag. UpdateBTree uses a node/left/right array conversion,
so general native recipient sorting is not claimed. The supported default has
one recipient; custom mailbox raw-key order is an explicit API choice.
World-mail-v2/base/runtime v114 retain fifteen providers and body 7. Missing facts
initialize through selected queries without writes/RNG. The prepared result binds
and publishes security/cursor and mail/mission/account/rating/display effects once.
Desktop preflight/adoption and actual Send remain T10b3b2/T10b4.

T10b3b2 [connects prepared results to Desktop](docs/evidence/mission-mail.md#t10b3b2-desktop-publication).
Fresh SgPlaySound 0x08173680 reads confirm quarter gain and best-effort WAV
playback. StatusInterface::Update 0x0807ebe0 is empty; FinanceInterface::Update
0x08067af0 retains its strict last-poll-plus-five-seconds gate. C++ preflights
prospective views and notifications before publishing the combined world, without
changing those snapshot/poll timings. Success commands precede HUD arrival cues.
Dropped preparation leaves queue, rewards, security/RNG and cursor untouched,
including a late disconnect-screen failure. No Lua/API/body/version changes are
needed. Authored queues exercise default/custom results and selected save/reload;
real Send remains T10b4. These checks do not prove native execution, listening,
physical-window or cross-platform acceptance.

T10b4a [maps actual composed claims](docs/evidence/mission-mail.md#t10b4a-composed-mission-claims).
Fresh MissionInterface::ReplyClick 0x0807c5e0 reads confirm the live mission
identity check and exact description copied into the body. C++ now captures that
description and stable mission ID together, retains them through the composer
and body-7 save/reload, and clears them with Clear or an unrelated email reply.
Selected Lua still performs literal body matching; metadata alone never awards
a mission. Locale/catalog changes preserve the saved snapshot. This adds no
Lua host, provider/schema identity or save version. Raw sender initialization/
reply routing and actual Send remain T10b4b/T10b4c.

T10b4b [recovers and prepares raw senders](docs/evidence/mission-mail.md#t10b4b-raw-sender-facts-and-reply-routing).
Script33 0x08060ea0 sets the welcome sender to Uplink public access system,
distinct from the mission contact internal@Uplink.net. EmailReply 0x080667c0
copies raw offset 0x90 into sendmail_to. The selected initializer's new v4
message_sender query supplies missing standalone facts without hosts, writes,
RNG or world regeneration. Known saved facts survive content changes; unsupported
references remain explicitly unknown. C++ Reply keeps this raw identity separate
from localized From/reply framing and leaves the reader/draft usable on unknown
facts. Base/runtime v115 retains fifteen providers, body 7 and existing numeric
patches. This new query is a standalone data contract, not a native export.
Admission and actual Send remain T10b4c; no physical, audio or native runtime
parity is established.

T10b4c1 [binds checked mail admission](docs/evidence/mission-mail.md#t10b4c1-checked-mail-admission).
Fresh SendClick/Message::Send/GiveMessage/Save reads distinguish immediate player
delivery/bounce from deferred recipient processing and confirm the native Data
serialization omission. C++ now prepares and publishes an owned draft/queue/inbox
candidate once against the captured session/world, using existing selected Lua
routing and bounce policy. Claim capture precedes later Lua acceptance. Literal
player text uses the new mail.authored catalog recipe; incoming player attachments
reject explicitly. Body 7, fifteen providers and base/runtime v115 remain.
Composer Send and full installed acceptance remain T10b4c2.

T10b4c2 [connects composer Send](docs/evidence/mission-mail.md#t10b4c2-composer-send).
Fresh SendClick 0x0807dee0 reads confirm visible caption capture followed by
Message::Send and a fresh draft/local-screen-zero handoff. C++ snapshots the
committed prefix, claims and Data, preflights notification/UI publication, then
commits once and closes without storing old fields. Failure rolls controls/draft
back and retains explicit retry; failed custom providers never fall back.
Actual copy/Memory/Reply/attachment/Send and default/custom/localized restart
checks complete T10b4 locally. No new Lua surface, schema or gameplay identity;
body 7 and base/runtime v115 remain. T11 still owns the committed-file observation
and chapter-two progression. Physical/native/platform gates remain separate.

T11a's [chapter-two owner mapping](docs/evidence/tutorial-chapter-two.md) rechecks
RunTutorial2 0x080e03d0, HasCompletedCurrentSection 0x080ddd40 and its lookup
callees against the current standalone mechanisms. Title presence uses
DataBank::GetData(char*) 0x08112f40; it is distinct from memory-slot GetData
0x08112640. ContainsData 0x08112ea0 accepts a minimum version or negative stored
version. The first matching copier and current selected task are distinct.
Step 2.61 observes a committed gateway file; 2.68 observes live attached Data;
2.69 observes pane zero without proving mission acceptance. T11b/T11c/T11d now
separate observations, progression/presentation and full hack acceptance. No
runtime, catalog, provider or save contract changes in this recovery.

T11b [implements semantic observation snapshots](docs/evidence/tutorial-chapter-two.md#t11b-semantic-snapshot-implementation)
under tutorial-progression-v4 and base/runtime v116. Fourteen bounded read-only
hosts expose accepted connection/route, sparse-order file metadata, registry-order
tasks/phases/current selection and published page/launcher/live attachment facts.
Lua retains native title/threshold/first-match decisions; C++ owns validation and
invocation lifetime. Current positive-version FileData/storage limits remain
explicit. The default still runs chapter one; T11c adds progression/daemon and
T11d retains complete hack acceptance. Fifteen providers and body 7 remain.

T11c [implements chapter-two progression](docs/evidence/tutorial-chapter-two.md#t11c-progression-and-daemon)
under tutorial-progression-v5/base/runtime v117. Lua owns all 75 entry/completion
branches, inherited flags and retries through the existing snapshot queries.
C++ dispatches select-hack, binds six semantic hints and retains native reveal
durations. Fresh EclRemoveButton 0x081790e0 confirms Send highlight removal with
its control; later narration drops that hint. Seventy-five new narrative entries
match the recorded English/ELF hashes, with authored pseudo-localization. The
headless policy and real menu/reveal checks do not prove the actual hack: T11d
still must verify purchase, direct failure, bounced success, copied-file
observation and independently evaluated submission through the installed engine.

T11d [checks the whole chapter-two hack](docs/evidence/tutorial-chapter-two.md#t11d-whole-hack-acceptance)
through actual Desktop controls and the selected session clock. Default, pseudo
and custom-market paths perform both purchases, a caught direct attempt, the
three-relay crack/Proceed, copier/Memory placement and Reply/attachment/Send.
Download readiness does not satisfy stored-file possession; Send admission does
not complete the mission inline. The later zero-payment/log/promotion/mail result
and fresh Tutorial after restore are checked separately. This adds no production
API, pack or save change and does not establish native execution/raster/audio or
the remaining physical/platform and chapter-three gates.

The [2026-11-14 ordinary mission recovery](docs/evidence/ordinary-missions.md)
extends this board contract through native startup/recurring generation,
automatic acceptance, negotiation, failure, expiry and NPC uptake. The
[implementation plan](docs/MISSIONS_PLAN.md) begins with supported automatic
acceptance and targets a paid single-file mission through save/reload. The
recovery changes no runtime, rules, pack API or saved format.

MS1 now implements [automatic admission](docs/CONTENT_PACKS.md#automatic-admission)
for supported named-file offers. Fresh AcceptClick/GiveMission/GiveLink reads
confirm distinct acceptance rank, same-object transfer, signed upfront payment,
prepending/deduplicating link grants and location display. Selected Lua owns
admission/payment candidates; C++ preflights board/notifications and publishes
once under captured world/access guards. The [board evidence](docs/evidence/mission-board.md#automatic-admission)
records the adapter limits. Body 9 is unchanged; generation and Contact remain open.

MS2a1 adds canonical company/computer persistence in body 10. The
[focused construction recovery](docs/evidence/ordinary-missions.md#company-and-computer-facts)
distinguishes raw ownership, mailbox, credentials, targetability, running state,
external access and security. C++ validates and stores those facts independently
of display recipes. Bodies 1..9 retain unknown company state without Lua, RNG
or writes. This is storage validation, not generated-world/gameplay parity.

MS2a2 adds [selected company population](docs/evidence/ordinary-missions.md#selected-company-population).
Fresh reads confirm pool reload/removal, discarded names, password source,
normal-number stores/conversions and location draw order. Lua owns those choices
through world.companies; C++ stages the complete population/RNG with checked
references. Name paths/pools can be replaced with other resources or Lua tables.
The application prepares only unknown worlds, preserving known/empty saved facts
without rerunning a provider or reading its resources. Base 0.127.0/runtime v126
add company-world-v1; body 10 is unchanged. Public/internal computers are present,
but their general access/routing and ordinary employer delivery remain MS2b/MS2c.

MS2b1 connects [canonical target authority](docs/evidence/ordinary-missions.md#canonical-target-authority)
to selected authentication-v3/security-v5 under base 0.128.0/runtime v127. Login,
Password Breaker, remembered-code validation, tracing and file permission use
owned saved facts. Known record banks do not fall back to initialized credentials.
Fresh GetRecordFromName recovery also corrects credential lookup's semicolon
sanitization while preserving the requested name. Body 10 is unchanged;
ordinary target navigation is implemented for canonical type-2 computers.

MS2b2a [recovers connection admission and gateway error screens](docs/evidence/ordinary-missions.md#connection-admission-and-error-screens).
Selected authentication-v4 supplies running/private-company decisions under base
0.129.0/runtime v128. The immediate preceding hop supplies trust. C++ stages
Connect security first, then admission, route reset and offline/private screen
publication. Raw companies of initialized adapter hosts remain unknown; canonical
public computers provide ordinary company relays. Body 10 is unchanged.

MS2b2b [maps ordinary target screens](docs/evidence/ordinary-missions.md#ordinary-target-interface)
under base 0.130.0 with unchanged runtime v128/body 10. Canonical type-2 targets
open UserID and the four native menu entries, with the company title, native
page identities and selected permissions. File Server reuses the actual bank,
password/copier tasks and Memory placement; return uses ordinary page 1.
Public type-1 destination screens and record/link/admin mechanics remain
unsupported. Canonical employer delivery is mapped below.

MS2c [connects canonical employer mailboxes](docs/evidence/ordinary-missions.md#employer-mail-delivery)
to selected world-mail-v3 under base 0.131.0/runtime v129. Lookup follows raw
saved IDs independently of missions and display text. Send queues the owned
claim/Data; the existing world gate and evaluator publish payment, mail, target
hiding and removal once. Body 10 is unchanged. Cross-recipient raw-key ordering
remains a standalone adaptation to the omitted native people tree. Ordinary
offer generation is mapped in MS3 below.

MS3 [recovers initial supported offers](docs/evidence/ordinary-missions.md#ms3-initial-supported-offers),
including the eleven rank-weight tables, x87 conversions, name generation,
DataBank insertion/shuffle and backdating. Selected missions.generate owns those
choices under base 0.132.0/runtime v130, mission-generation-v1. C++ validates and
stages actual Data, capacity/indices/placement, offers/IDs/text and RNG before
new-world opening publication. Existing saved boards never regenerate. The
default retains 20 attempts and enables unencrypted named-file theft without
rerolling unsupported branches. Omitted population/tree order, other family
draws, warm-up and starter A/B generation remain explicit differences. Body 10
and numeric patches are unchanged; the generated paid UI/restart milestone is MS4.

MS4 [checks the generated paid UI/restart journey](docs/evidence/ordinary-missions.md#ms4-paid-mission-ui-and-restart).
Default company/mission rules supply real targets and Data. The shop, earned
starter rank, board Accept, remembered-code reconnect, copier/Memory and deferred
company Send produce the paid result through C++ controls. Default/custom cash,
logs, score/rank, reply, hiding, stable identity and unrelated offers are checked
independently of captions. A fresh process compares the whole saved record before
frames advance and presents Finance/Status/MailReader again. Retail graphics/fonts
also present those saved synthetic worlds on macOS. This changes no game rule,
host API or save field; recurring generation and broader native world behavior
remain pending.

MS5a [recovers scheduled generation and the native event-aware clock](docs/evidence/ordinary-missions.md#ms5a-scheduled-generation).
Type-2 generation makes one attempt, then schedules from its captured date +720
minutes. The supported type-2/type-9 queue preserves insertion order, detached due
prefixes and the conditional second dispatch pass. Date::Update mutates the head
by one second and reaches its original date+2 when fast time crosses a future
head; overdue/equality branches differ. Selected Lua owns those timing decisions
and generation policy. C++ owns the bounded ordered queue, body-11 persistence,
borrowed bank lifetime and combined checked world/UI publication. Other native
events, warm-up, NPC uptake and expiry remain separate work.

MS5b [recovers offer ageing](docs/evidence/ordinary-missions.md#ms5b-offer-ageing).
NotificationEvent::ExpireOldStuff removes available offers strictly older than
30 days and schedules type 8 from its captured date plus one week. The native
backward loop skips index zero; the default Lua provider retains that exception.
Mission destruction does not remove target Data or scan assigned player jobs.
Selected missions.expire under base 0.134.0/runtime v132 owns removal/age/cadence;
C++ validates captured IDs and publishes the board and body-12 queue with the
whole world candidate. Known schedules restore unchanged. Old log/news cleanup,
NPC uptake and assigned-job failure remain separate work.

MS6a [recovers assigned-mission failure](docs/evidence/ordinary-missions.md#ms6a-assigned-mission-failure).
MissionFailed applies minus twice difficulty through ChangeUplinkScore before
employer failure mail. Negative changes are ignored below rank 3; score floors
at 2. Failure's raw sender is the employer company name, separate from completion's
contact mailbox. Selected world-mail-v4 under base 0.135.0/runtime v133 owns the
outcome, with shared Lua rating policy. C++ prepares one captured assignment and
publishes mail/score/removal together while preserving Data, offers and old claims.
Body 12 is unchanged. The pane confirmation/publication workflow remains MS6b;
fine/legal branches and other failure triggers remain separate recovery.

MS6b [connects abandonment confirmation](docs/evidence/ordinary-missions.md#ms6b-abandonment-controller).
The second release rechecks the captured assignment and prepares the selected
failure. C++ preflights notification/control replacement and the native local-none
close cue before committing, then retires the pane. Stale selection applies no
penalty; presentation failure preserves the armed pane for explicit repair/retry.
Default/custom outcomes persist and appear through existing Finance, Status and
MailReader in fresh processes. No game API, VM, export, schema or body-12 change
is added. Native close and notification arrival cues remain separate from success.

MS7a1 [stores recovered Contact facts](docs/evidence/ordinary-missions.md#ms7a1-contact-fact-storage).
Mission stores the signed negotiation ceiling and three optional information
strings independently of the active chat. Contact reads the actual Convictions
field and counts newline bytes; registration explicitly creates None. C++ body 13
preserves optional Contact terms and raw player convictions without inferring
legacy values, running Lua or changing RNG. Selected producers, eligibility,
negotiation and the Contact controller remain subsequent slices. Base/runtime,
21 behaviors/46 exports and provider-state schemas are unchanged.

MS7a2 [supplies selected Contact facts](docs/evidence/ordinary-missions.md#ms7a2-selected-contact-facts).
The native theft ceiling uses an x87 product with binary64 1.1, then signed
truncation; the starter's -1 sentinel copies payment. Selected Lua
missions.contact-facts supplies those terms, optional owned answers and the
explicit registered-player Convictions value. C++ prepares only unknown fields
in copied creation/opening/generation candidates, preserving known values and
RNG. Base 0.136.0/runtime v134 adds the provider and bindings, with 22 behaviors,
48 exports, null state schemas and unchanged body 13. Contact eligibility,
negotiation and presentation remain pending.

MS7a3 [implements selected Contact negotiation](docs/evidence/ordinary-missions.md#ms7a3-contact-eligibility-and-negotiation).
Fresh trigger/question/retirement/GiveMission reads preserve separate minimum
and automatic-Accept gates, newline-based criminal refusal, inclusive conditional
RNG, shared upfront attempts, stored information fallbacks and unchanged public
details. Selected Lua emits game outcomes; C++ captures offer/access and original
terms, retains attempts, validates atomic publication and retires interrupted
contexts without restoring terms. Explicit refusal is distinct. Partial terms
survive body-13 reload without resuming chat. Base 0.137.0/runtime v135 adds
missions.contact with 23 behaviors/50 exports and null state schemas. MS7b still
owns the controller, input/navigation and native reveal/timing mapping.

MS7b [implements the C++ Contact controller](docs/evidence/ordinary-missions.md#ms7b-contact-controller).
Create/AddUser/PutMessage/Update/AddQuestion and their draw/callback paths establish
fourteen FIFO transcript rows, one strlen-times-five-ms reveal at a time, choice
input during reveals, native columns and inert mission-mode Return/Escape.
MessageDraw's grey is overwritten by clear_draw's theme Background; the border
is white and choice labels use TextBorder on hover/press. Desktop prepares text,
controls, board and notifications before publishing selected game outcomes.
Explicit refusal restores terms through Lua; page interruption does not. Rejected
starts retain the board. Base 0.138.0 versions 28 UI catalogs without changing
runtime v135, the 23 behaviors/50 exports, null schemas or body 13. Local synthetic
and retail-asset checks cover controller publication and default/custom paid
reloads, without establishing native execution or physical-input/audio parity.

MS8a1 [recovers File Deleter and single-file deletion prerequisites](docs/evidence/file-deleter.md).
SetTarget/Tick establish size*9 work, visibility/phase guards, positive-unit
completion and later reset. Vtable/assembly checks resolve visibility and the
1000-ms move beneath the selected row. Selected tasks.file-deleter supplies only
work cost and progress/delete candidates; C++ retains task/UI and checked bank
ownership. Base 0.139.0/runtime v136 add this provider and its two exports, for
24 behaviors/52 exports with null schemas and unchanged catalogs/body 13.
Native type-2 named-file completion checks exact target-bank absence without
attachments/backups and adds five Neuromancer score. ALL depends on news and
retaliation. Task, UI, mission storage/evaluation and generation remain pending.

MS8a2 [implements the live deletion task/window](docs/evidence/file-deleter.md#ms8a2-task-and-window).
C++ retains native visibility/phase/reset/source-loss and last-target behavior,
with typed source snapshots preventing deletion of replacement Data. Task work
still uses selected Lua. Desktop prepares tool captions and Memory/File Server
rows before checked bank removal. FileToolWindow shares the native four-control
renderer and x87 progress helper with Copier. Fresh launch reads confirm the
Deleter follow-mouse branch; input time now anchors target motion after idle gaps.
Base 0.140.0 adds six catalogs without changing runtime v136, the 24 behaviors/
52 exports, null schemas or body 13. Type-2 mission lifecycle remains pending.

MS8a3a [connects named-file deletion claims](docs/evidence/file-deleter.md#ms8a3a-named-file-claims).
Person::Update routes the captured description to IsMissionComplete_DestroyFile;
named targets use exact title absence, without attachment/backup checks. Selected
missions.file-delete consumes a copied deferred target-bank observation. Lua mail
policy retains retry/payment order and adds five Neuromancer score with signed-32
wrap, without clamping stored score. Named consequences consume no RNG. C++ owns
validated types 1/2, body-14 storage and the existing checked queue/world publication.
Contact-facts selects the deletion-specific explanation above difficulty 4.
Base 0.141.0/runtime v137 add the predicate and world-mail-v5, for 25 behaviors/
53 exports with null schemas. Default/custom policy, storage and deferred/retry/
stale/failure/reload checks pass locally. Default generation and the paid UI/fresh-
process journey remain pending; ALL stays gated on news mechanisms.

MS8a3b [adds generated named-file deletion offers](docs/evidence/file-deleter.md#ms8a3b-generated-deletion-missions).
Fresh Generate_DestroyFile/Generate_DestroySingleFile reads establish branch,
owner-match no-job, numeric/RNG and text contracts. Assembly proves binary32
payment storage but direct extended size truncation before +1, unlike theft.
Selected Lua preserves these differences, the type weights, conditional draws
and placement/backdating order. C++ file_offer accepts an explicit supported
objective type and stages Data/offer/ID/RNG changes together. Base 0.142.0/runtime
v138 require mission-generation-v3, retaining 25 behaviors/53 exports, null schemas
and body 14. ALL, mainframe targets, starter A/B and full native warm-up remain
outside this generation subset. Twenty-one independent numeric/placement vectors,
default/custom paid deletion UI/fresh-process restoration, migrated theft and
expiry checks pass locally. These are synthetic automated checks, without native
execution, retail-font layout or audible parity.

MS8b1 [recovers Decrypter work and outcomes](docs/evidence/decrypter.md).
SetTarget establishes size*90 work. Tick advances by one or the toward-zero
version/encryption difference, keeps crossing-unit overshoot, and succeeds only
when version meets the level. A weaker tool spends full work before failing.
Selected tasks.decrypter owns that policy; C++ validates candidate bounds and
lifetime without bank/UI access. Base 0.143.0/runtime v139 add two exports, for
26 behaviors/55 exports with null schemas and unchanged catalogs/body 14. Local
per-unit, fractional/zero/large, custom and failure/cancellation checks pass.
Task/window and generated encrypted-theft acceptance remain MS8b2/3.

MS8b2 connects installed Decrypter to C++ Memory/File Server targeting and the
shared file-tool renderer. Tick reads the live level, fails a vanished source,
removes a disconnected remote task and resets terminal fields without changing
the caption/width. Typed IDs guard replacements; preflight protects source,
selection, session and affected bank views before changing only encryption.
Default/custom work and outcomes, rollback, controllers and exact fresh-process
records pass locally, alongside affected Copier/Deleter/catalog checks. Base
0.144.0 adds seven plain strings; runtime v139/body 14 and 26/55 behaviors/exports
remain. [Task/callback evidence](docs/evidence/decrypter.md#ms8b2-task-and-window).
Generated encrypted theft and its paid journey remain MS8b3.

MS8b3 [recovers encrypted theft generation](docs/evidence/decrypter.md#ms8b3-generated-encrypted-theft).
After naming, difficulty 2 retains zero; otherwise the extended normal result is
truncated directly and capped at 7 before Data placement. Full briefs distinguish
levels 1..4 from heavier encryption. Selected Lua now publishes this metadata
through mission-generation-v4 and selects the two new ICU recipes. C++ keeps
range/identity/text validation and copied-world publication. Base 0.145.0/runtime
v140 retain body 14 and 26 behaviors/55 exports, with 1,232 English messages.
Thirty-four independent vectors, authored metadata/rollback, expiry and catalog
checks pass locally. Paid default/custom copy/decrypt/retry/completion, Finance/
Status/reply and fresh-process continuation pass case-wise, with unchanged
restart storage. The deletion guard now permits same-ID encryption changes
between ticks while rejecting changed publication snapshots.

MS8c1 [recovers shared record storage](docs/evidence/academic-records.md).
RecordBank append/sorted insertion, exact field keys, missing/empty distinction
and ChangeField creation map to one C++ computer bank. Account observations
project its Name/Password/Security records. Body 15 preserves bank order and
stable standalone IDs; bodies 10..14 convert accounts without rules or writes.
Lua APIs, runtime v140/base 0.145.0 and catalogs stay unchanged. Native academic
accounts and person records share this bank. Population, permissions/screens,
complete type-4 recovery and paid jobs remain unfinished.

MS8c2a [recovers academic qualification rules](docs/evidence/academic-records.md#ms8c2a-selected-record-rules).
Ability and college grades use direct extended truncation. College count draws
at age 16 even with bound zero; subject removal, degree/qualification age gates,
raw spacing and the registration record remain Lua-owned. Selected
records.academic prepares fields/RNG around scoped C++ declarations and identity
validation. Base 0.146.0/runtime v141 add two exports, for 27 behaviors/57 exports
with null schemas and unchanged catalogs/body 15. This is record preparation;
world population, record UI and type-4 jobs remain separate unfinished work.

MS8c2b1 [recovers person and personal-owner references](docs/evidence/academic-records.md#ms8c2b1-person-and-owner-storage).
Personal computers create plain owner companies without service endpoints.
People retain independent local/remote/phone VLocation identities. Body 16 now
preserves the generated-human cohort, stable standalone IDs/counter, optional
agent facts and an academic-host role. Present services still validate; absent
company mailboxes do not become routing entries. Existing company-world-v1
requirements, Lua runtime/base and catalogs remain unchanged. Script33 confirms
that registration's academic record is named by the entered handle, correcting
the earlier real-name wording. Selected population production/opening, academic
screens and type-4 jobs remain unfinished.

MS8c2b [recovers selected academic population](docs/evidence/academic-records.md#ms8c2b-selected-population).
GeneratePerson/GenerateAgent fix name/alias consumption, home/phone order,
extended age/rank truncation and record sequencing. Lua world.population now
supplies the supported Government pair, academic database, 50 humans and 30
agents, their devices and selected academic records. C++ stages IDs, references,
bank insertion and nested RNG with new-object writes only. Opening fills unknown
population after company preparation and before initial attempts; known facts
skip activation/resources and restore writes only on explicit save. Base
0.147.0/runtime v142 add one behavior/export and one catalog identity entry,
for 28 behaviors/58 exports with null schemas and unchanged body 16. Other record
families/draws, full native startup, academic UI/type-4 and NPC simulation remain
unfinished. This is not native seeded-world parity.

MS8c3a [recovers academic search and commit contracts](docs/evidence/academic-records.md#ms8c3a-academic-edit-kernel).
The native dialog feeds an ASCII-folded exact-name scan at intervals strictly
over 100 ms. Commit is visible below security 3 and writes three qualification
fields only after the Proxy gate. Lua academic-access owns edit/commit outcomes;
C++ stages stable-record changes with complete-world/access checks before one
bank swap. Noncredential data changes no longer invalidate authentication's
account/security snapshot; changed credentials still do. Base 0.148.0/runtime
v143 add one provider/export for 29 behaviors/59 exports with unchanged body 16
and catalogs. Actual dialog/scan/photo controls and UI preflight remain MS8c3b;
MS8c3 and paid academic jobs are not complete.

MS8c3b [implements academic screens](docs/evidence/academic-records.md#ms8c3b-academic-screens).
Desktop follows the canonical academic role, including custom addresses, through
welcome/UserID/menu into a C++ dialog and retained-clock bank-order scan. Generic
Return inserts LF in the three fields; focused Escape clears, while unfocused
Escape/Done returns without commit. Default callbacks retain heading gradients
and hover/press focus; DetailsDraw keeps name/qualification borders visible.
C++ stages field/photo replacements and result presentation before checked bank
publication. Base 0.149.0 adds 34 English messages; runtime v143, 29 behaviors/59
exports and body 16 remain unchanged. Default/custom UI edits survive a fresh
process. View Logs, live bypass tools and paid type-4 jobs remain separate work.

MS8c4a [stores typed record-change objectives](docs/evidence/academic-records.md#ms8c4a-record-objective-storage).
Mission::SetCompletion at 0x08104e80 caps each of its five slots at 63 bytes.
Type 4 uses completion address, record name, field and two fragments in that
order. SessionMission.target and SessionRecordChange retain those raw facts.
Body 17 admits typed type-4 assignments/offers; file identities remain exclusive
to file missions. Bodies 1..16 decode under their earlier type limits without
lookup, rule invocation or state creation. Base 0.149.0/runtime v143 and catalogs
are unchanged. Selected authoring/claims and generated paid jobs remain open.

MS8c4b1 [adds the selected record predicate](docs/evidence/academic-records.md#ms8c4b1-selected-record-predicate).
RecordBank::GetRecords 0x0811cfe0 retains exact Name bytes without trimming;
GetRecord 0x0811d590 returns the first bank-order duplicate. Lua owns semicolon
correction and ASCII folding before the two independent substring checks from
IsMissionComplete_ChangeData 0x08131810. C++ scopes fresh read-only queries to a
captured bank and objective field. Missing computer/record returns unsupported
instead of reproducing native aborts; missing field returns unchanged. Base
0.150.0/runtime v144 add one provider/export for 30 behaviors/60 exports, with
unchanged body 17, catalogs and numeric patches. No mail/award path is enabled yet.

MS8c4b2 [connects authoring and deferred claims](docs/evidence/academic-records.md#ms8c4b2-authored-and-delivered-claims).
MissionCompleted's type-indexed Neuromancer table at 0x0818fbc0 supplies -5 for
type 4, with the existing signed-wrap/rank behavior. The incomplete sentence at
0x081b4d14 has an ordinary ASCII apostrophe and no trailing period. Lua supplies
the new typed objectives/Contact facts and evaluates delivery-time canonical-bank
snapshots through the selected predicate. Existing C++ full-world/queue guards
retain failed claims and reject stale or repeated publication. Base 0.151.0/runtime
v145 add initializer v6, board v3 and mail v6 host semantics, one English message,
and no new exports, schemas or body-17 fields. Default/custom deferred rewards
survive a fresh process; generated academic UI/recurring journeys remain MS8c5.

MS8c5a [recovers academic generation](docs/evidence/academic-records.md#ms8c5a-academic-generator-recovery).
Generate_ChangeData at 0x0813a850 selects one of three record families before
Generate_ChangeData_AcademicRecord at 0x08138f10 chooses its four subtypes.
Bank-order case-sensitive filters precede a single record draw; selecting the
player ends the attempt. Degree subjects draw after person selection, while
professional qualifications draw before it. The latter pool includes Registered
Uplink Agent rather than the population generator's Systems Engineering diploma.
Payment is stored as binary32 and truncated to hundreds; its maximum truncates
an extended product with binary64 1.1. Live generation still consumes both
backdating draws. These rules belong in missions.generate Lua; C++ retains
canonical observations, validation and publication. No runtime/API or generator
changes are made by this recovery checkpoint.

MS8c5b maps the [academic generation contract](docs/evidence/academic-records.md#ms8c5b-selected-academic-generation)
to generation v5 under base 0.152.0/runtime v146. Lua owns all four academic
subtypes, native record-family gating, case-sensitive bank filters, person
exclusion, distinct subject/qualification pools, numeric conversions, terms
and insertion order. C++ exposes bounded canonical observations and candidate
record offers/Contact terms. The saved academic role replaces native's fixed
English computer lookup; unknown roles skip the academic branch before normal
draws, and unsupported social/criminal family choices produce no offer. No
bank, body-17 field or export is added. Paid academic UI/recurring acceptance
remains MS8c5c.

MS8c5c [checks paid academic play](docs/evidence/academic-records.md#ms8c5c-paid-academic-journey)
through the existing C++ board, Contact, Password Breaker, academic record,
mail, Finance and Status controllers. Default/custom jobs use the recovered
contracts above. The custom fixture changes the academic endpoint, reward,
live qualification selection and cadence through public Lua providers. Exact
saved records, data edits and three controlled world/RNG/queue boundaries survive
process restart with changed display catalogs. No shipped code, rule API,
runtime/pack version, catalog or record schema changes in this acceptance slice.

MS8d1 [recovers the next social-security family](docs/evidence/social-security.md).
WorldGenerator::GenerateInternationalSocialSecurityDatabase 0x0815dbe0 creates
the protected Government role with Proxy/Monitor level 1. RecordGenerator's
social fields and registration use different insertion keys; the controller
scans the canonical bank and commits four fields only after the Proxy check.
Generate_ChangeData_SocialSecurity 0x081380e0 selects one of two Personal Status
objectives without rerolling the player. Existing type-4 evaluation/rewards apply,
and ConsequenceGenerator::MissionCompleted has no type-4 callback. Population,
Proxy Disable, social UI and generation remain unimplemented. The mission plan
splits those prerequisites before enabling playable jobs; no API or save change
is introduced by this recovery. MS8d2a now adds selected ordinary/registered
social field/RNG candidates under social-security-record-v1. The default follows
RecordGenerator::GenerateRecord_SocialSecurity 0x08153260 and registration at
0x08153720; C++ validates captured identity/field bounds through the shared
PersonRecordRule mechanism. No bank insertion, social host, Proxy task or mission
generation is enabled. [API and checks](docs/evidence/social-security.md#ms8d2a-selected-record-rules)
record the bounded mapping.

MS8d2b1 [stores the social preparation fact](docs/evidence/social-security.md#ms8d2b1-social-role-storage)
under body 18, independently of existing population/academic data. The canonical
computer retains the one bank for credentials and social fields. Unknown,
prepared absence and a role reference survive inspection and saves separately;
older bodies retain unknown state without native initialization. Role separation
and the known/missing marker are standalone integrity/save choices, not native
field-layout claims. No social initializer or mission branch is enabled here.

MS8d2b2 [connects selected social preparation](docs/evidence/social-security.md#ms8d2b2-selected-world-preparation).
The same world.population provider now requires world-population-v2 with separate
initialize and social_security exports. The default social export maps
GenerateInternationalSocialSecurityDatabase 0x0815dbe0 to the recovered endpoint,
security, login accounts and Social Security=-1 account fields. It invokes selected
records.social-security for captured people in saved order, inserting by Social
Security, then inserts the registered record by Name. C++ validates new-computer
writes, stable person references and nested records/RNG in the opening candidate.
Known roles/absence skip providers and resources; failed later preparation leaves
earlier staged academic/person changes unpublished. Custom sources, identities,
accounts, cohort filters, sort keys and nested record rules have no default fallback.
Base 0.154.0/runtime v148 have 31 providers/63 exports, unchanged body 18 and
catalogs. The supported startup appends social after academic preparation to
preserve saved facts. Native earlier fixed-service creation, interleaved record
families and warm-up remain omitted, so seeded full-startup parity is not claimed.
The Proxy task and its supported initialized-target acceptance are implemented.
MS8d4a now maps SocialSecurityScreenInterface::Create/CommitClick
0x080b4300/0x080b49a0 to a selected social permission rule and checked C++ four-field
publication. The native account threshold controls Commit availability, not local
draft editing. IsRunning_Proxy/IsRunning 0x0811e400/0x0811e310 observes enabled,
nonbypassed type-1 systems. Academic CommitClick 0x08089cb0 uses the same predicate;
both standalone gates now observe transient live security and capture its epoch.
Base 0.162.0/runtime v155 add one provider/export with unchanged body 20 and catalogs.
Social screens and generated jobs remain pending. [Edit mapping and checks](docs/evidence/social-security.md#ms8d4a-edit-permissions-and-checked-publication).

MS8d4b [connects social welcome/search/edit screens](docs/evidence/social-security.md#ms8d4b-social-screens).
PersonRecordPage shares the academic scan and checked result owner while
preserving native SocialSecurityScreenInterface geometry, four single-line
fields, permanent value borders and its independent presentation tick.
RemoteComputerPage and Desktop select the saved social role and own welcome,
UserID/menu/replacement. The social title is fixed catalog text; raw identity
and selected admission/edit/Proxy rules remain gameplay data and Lua decisions.
MessageScreenInterface::Create 0x080a5400 also corrects academic Log in to its
80-pixel native button width. No runtime, save or rule API changes. View Logs,
generic Records and generated social jobs remain separate.

MS8d5a now maps Generate_ChangeData_SocialSecurity 0x081380e0 to selected
missions.generate. The family dispatcher at 0x0813a850 keeps academic/social/
criminal draws 0/1/2; criminal remains a no-job branch. Social policy retains
case-sensitive Personal Status filtering, one bank-order random choice, no
player retry, both ordinary status objectives and the recovered payment/date
stores. C++ exposes the canonical social role through generation v6 and stages
typed offers/Contact terms without editing records. Runtime v156/base 0.163.0
add eight English recipes with unchanged provider/export counts and body 20.
The existing type-4 deferred evaluator/reward path remains authoritative.
[Native arithmetic and mapping](docs/evidence/social-security.md#ms8d5a-selected-social-generation)
remain separate from acceptance. MS8d5b1 now checks default/custom paid social
play, exact fresh-process records, four saved fields and three controlled
world/RNG/queue projections through the existing controllers and selected rules.
[Paid journey evidence](docs/evidence/social-security.md#ms8d5b1-paid-social-journey)
records the synthetic checks and their limits. MS8d5b2 checks actual recurring
assignments before/after restart, catalog-only captions and both saved origins
under a new Lua objective/payment/cadence. Full future records and live assigned
briefs match; local retail-asset saved views pass without writes.
[Live acceptance](docs/evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection)
adds no runtime/API/schema change and does not establish native executable parity.

MS8e1 [recovers the criminal record foundation](docs/evidence/criminal-records.md).
GenerateRecord_Criminal 0x08154470 owns conditional ordinary/agent conviction
draws; GenerateRecords_Player 0x08153720 inserts exact registered-player None.
Generate_ChangeData_CriminalRecord 0x08136de0 has three type-4 subtypes and minimum
difficulty 5. The database at 0x0815e470 requires UserID plus cypher entry, not a
password-only page. HighSecurityScreen and MenuScreenOption Save/Load persist
completed challenge levels until the final Proceed resets them. Lua will own raw
record lists/outcomes and work rules; C++ will own canonical records, saved
challenge facts, checked authority, controllers and task lifetime. No role or
offer is enabled by this recovery; cypher/lifetime and arrest consequences retain
separate gates in the mission plan.

MS8e2 maps GenerateRecord_Criminal and the registered-player criminal fields to
selected records.criminal under criminal-record-v1. Lua owns lists, conditional
draws and signed 32-bit count wrapping; C++ transports name/age/rating through
the shared name-bound field/RNG candidate validator. Runtime v157/base 0.164.0
have 36 providers/72 exports with unchanged catalog and body 20. The independent
234-vector rule check, custom lists and affected academic/social/selection checks
pass. [API and checks](docs/evidence/criminal-records.md#ms8e2-selected-criminal-record-rules)
do not enable a criminal role, insert records, grant access or generate offers.

MS8e3a maps the database identity and distinct password/cypher difficulty to
C++ SessionCriminalDatabase and optional SessionComputer.cypherDifficulty.
Body 21 preserves unknown/absent/canonical roles and independent challenge setup;
legacy decoding infers neither and runs no Lua/RNG. Canonical banks remain their
single owner. The unchanged playerConvictions carrier awaits explicit history
projection ownership before activation. [Storage contract and checks](docs/evidence/criminal-records.md#ms8e3a-role-and-cypher-storage)
add no new rule, authentication grant, controller or offer.

MS8d3a1 [recovers the complete Proxy/reset dependency](docs/evidence/proxy-disable.md).
ProxyDisable::Tick 0x080d7b20 ignores admitted CPU units and advances one unit per
visible call, with separate NumSystems*50/*100 phases. It starts monitored tracing
at the phase boundary and retains successful disables even when a higher-level
Proxy fails. Close/terminal retirement does not re-enable systems. The normal
reset paths are exposed-account Connection::Disconnect 0x0811fff0 and the
NotificationEvent::CheckForSecurityBreaches 0x0816cd70 sweep. The latter recurs
from its prior event date +480 minutes and resets any running computer with a
disabled system. ChangeSecurityCodes 0x0810ac40 enables all systems on every
path and rotates the recovered account sets where applicable. Complex-password
generation consumes a discarded pool draw before the copied word and byte
mutations. The planned selected work and reset rules need canonical/derived
security, copied authentication and saved queue publication before the task UI.
No implementation, runtime/pack version or schema changes in this recovery slice.

MS8d3a2a now maps ProxyDisable::GoClick/Tick work to selected
org.hackerelite.base:tasks.proxy-disable under proxy-disable-v1. The default
retains all-system 50/100 budgets, one-unit calls, monitored analysis completion
and ordered level-aware partial disables. C++ ProxyDisableRule returns captured
index/work/trace candidates only; it changes no live or saved system. Replacements
can choose other work, outcomes and captured systems through the same checked
API. Base 0.155.0/runtime v149 add one provider/two exports for 32/65, with unchanged
body 18 and English catalog. [Contract and checks](docs/evidence/proxy-disable.md#ms8d3a2a-selected-work-rule)
separate this rule from the pending system/reset publication and playable task.

MS8d3a2b adds checked canonical system-disable publication in SessionSecurityChange.
The selected Proxy rule supplies indices and trace requests; C++ changes only
enabled flags, re-describes through selected world.security, and preflights the
active trace and authentication copy. Valid grants/password targets and canonical
bank addresses survive. Complete-record/lifetime guards prevent stale, foreign,
consumed, failed or cancelled publication. Default trace-request follows
Connection::BeginTrace 0x0811fe60 without resetting its deadline or applying a
second Monitor gate. systems-changed preserves progress until the normal monitor
scan observes new flags. These event names are standalone API choices, not native
protocol strings. Base 0.156.0/runtime v150 require world-security-v6 with unchanged
exports, body 18 and English bytes. [Default/custom and restart checks](docs/evidence/proxy-disable.md#ms8d3a2b-consistent-system-publication)
cover the bounded mechanism; credential resets and the playable task remain pending.

MS8d3a3a maps ChangeSecurityCodes/GenerateComplexPassword and disconnect/breach
selection to selected world.security-reset under security-reset-v1. Lua owns
account sets, password pool paths/parsing, byte mutations/draw order, captured
route selection, raw-name-tree preorder and initial/eight-hour deadlines. C++
SecurityResetRule validates and returns owned record-ID/password, enable,
lost-login and RNG candidates without changing a live session. Base 0.157.0/
runtime v151 add three exports, for 33 behaviors/68 exports with unchanged body 18
and English catalogs. Custom-role addresses are a documented standalone extension;
offline repair/news/Revelation remain unsupported. Runtime source ownership,
canonical/derived authority publication and saved recurrence still precede the
playable task. [Mapping and checks](docs/evidence/proxy-disable.md#ms8d3a3a-selected-reset-candidates).

MS8d3a3b2 now connects selected reset policy to checked bank/security/authentication
publication. LinksScreenInterface::AfterPhoneDialler 0x080a1200 disconnects and
resets before establishing the new route; WorldMapInterface::ConnectClick
0x08086ed0 disconnects before returning home. HUDInterface::CloseGame 0x0806c7a0
disconnects/resets before App::SaveGame. Standalone prepareConnection, caught
return and logoff follow those boundaries with staged reset RNG and post-reset
redial authority. Sweep publication is available without a saved recurring event
yet. Stable banks/IDs, transient bypasses, stale remembered codes and the retained
resource mount have C++ owners. Endpoint credential changes retire standalone
access/password-target scopes; native forced-logout UI is not inferred.
[Mapping and checks](docs/evidence/proxy-disable.md#ms8d3a3b2-checked-reset-integration).

MS8d3a3c adds saved security resets. ScheduleStartingEvents 0x0816b5a0 registers
type 3 after type 2 and before types 8/9 at the current date. The rechecked
CheckForSecurityBreaches 0x0816cd70 visits the converted computer tree and
reschedules from its prior event date plus 480 minutes. C++ retains strict prefix/
equal-date order, the fast-clock head alias and two-pass bound. Lua owns sweep,
account/password and cadence decisions. Body 19 admits the new tag; body 18
rejects it. Opening supplies only a missing phase; pure decoding changes no
fields/RNG. [Contract and checks](docs/evidence/proxy-disable.md#ms8d3a3c-saved-breach-recurrence).

MS8d3b1 connects the selected work rule and publication mechanism to a canonical
task/window. Rechecked ProxyDisable::CreateInterface 0x080d7780 places Go at
265,422, the border at 285,422 and the zero-width progress/Close controls at
285,423 and 405,423. ProgressDraw 0x080d8290 uses width/100 and a white font-5
caption; BorderDraw 0x080d8450 selects the recovered normal/hover/press palettes.
GoClick/Tick 0x080d8080/0x080d7b20 retain prior presentation on restart, defer
hidden endpoint/timer checks and remove a visible terminal task only after the
strict time(NULL)+2 boundary. C++ maps that timer to scoped monotonic whole
seconds; Lua retains game work/outcomes. Mutable initialized adapters and the
local gateway remain the next prerequisite, not successful empty targets.
[Mapping and checks](docs/evidence/proxy-disable.md#ms8d3b1-canonical-task-and-window).

MS8d3b2a [recovers initialized computer facts](docs/evidence/initialized-computers.md)
before enabling mutation on those targets. Constructors 0x0810b920/0x0810bb80
leave ordinary TYPE/speed/action zero and empty banks/security, with open/running
true. Local Gateway therefore has zero-system Proxy work. Fixed public/Internal/
test services retain TYPE 0, while the bank is TYPE 8. Script33 0x08060ea0 adds
a security-5 Internal member separately from the generated admin. Bank insertion
0x08109300 uses the decimal account number as Name and the customer's Security 3.
ChangeSecurityCodes re-enables these fixed services without rotating those
credentials. PasswordScreen secrets remain separate. The recovery also records
native specifics/player/random-world order and the unknown historical Created
field on old saves. MS8d3b2b1 now persists independent initialized roles in body 20,
referencing the same canonical banks/security and preserving unknown historical
fields. Its local gateway/public-host exceptions are explicit role checks, not
raw-name/type inference. [Storage mapping](docs/evidence/initialized-computers.md#ms8d3b2b1-role-storage)
records the standalone integrity choices. MS8d3b2b2 now adds selected Lua candidate
preparation for initial metadata/accounts/roles, using the same canonical owners.
Date::GetMonthName 0x081215b0 and its twelve-byte full-English month table supply
raw new-world Created formatting; restored historical dates stay unknown.
[Candidate mapping](docs/evidence/initialized-computers.md#ms8d3b2b2-selected-initialized-candidates)
records default fields, supported order/draws and replacement checks.
MS8d3b2c1 now copies initialized phase/roles into canonical authentication/security,
suppresses known-absent compatibility adapters, retains TYPE-0 service permissions
and forwards initialized roles through reset publication. HasAccount and
ChangeSecurityCodes were rechecked at 0x08101b70/0x0810ac40. [Core mapping and checks](docs/evidence/initialized-computers.md#ms8d3b2c1-core-initialized-authority)
distinguish that authority integration from the playable UI/tool paths.
MS8d3b2c2 now binds C++ service pages/domain guards through saved roles and runs
selected initialized preparation during new/missing-state opening. Local canonical
Proxy observation/publication retains the separate gateway owner and creates no
remote connection. GoClick/Tick 0x080d8080/0x080d7b20 were rechecked for current-
endpoint lookup and zero-system work. [Opening/tool mapping and checks](docs/evidence/initialized-computers.md#ms8d3b2c2-role-routing-local-tool-and-opening)
record default/custom local windows, built-in remote work, relocated Help and
opening rollback/preservation. MS8d3b2c3a now checks real local/public/test/Internal
Desktop work and exact default/custom fresh-process recurrence. Bank Finance
covers Go setup/cancel. [UI acceptance and native entry findings](docs/evidence/initialized-computers.md#ms8d3b2c3a-supported-initialized-ui-and-recurrence)
include the bank customer UserID difficulty 100, distinct from admin PasswordScreen
300. The [Lua metadata correction](docs/evidence/initialized-computers.md#bank-customer-userid-correction)
now supplies 100 for missing banks, preserving older/custom known facts.
PublicServicePage now implements the bank public menu and InterNIC welcome/menu,
with Desktop map/link routing and atomic replacement. GenerateInterNIC,
GeneratePublicBankServer and the shared MessageScreen/MenuScreen callbacks
establish the page order, captions, reveal, motion and icon-only hover rendering.
Bank titles retain Lua's canonical company name; entry creates no account grant.
Financial/admin/search destinations remain explicitly unavailable. [Entry mapping and checks](docs/evidence/initialized-computers.md#public-bank-and-internic-entry).
MS8d3b2c3c now checks full bank/InterNIC Proxy work, exposed/unexposed disconnect,
recurring re-enablement, exact fresh-process records and changed live Lua policy.
The default TYPE-8 reset enables systems without rotating customer credentials.
Unknown/empty role restoration retains distinct UI outcomes. These
checks close the supported initialized-target gate without implementing the
unavailable destinations or PasswordScreen secrets. [Continuation mapping and limits](docs/evidence/initialized-computers.md#ms8d3b2c3c-bank-and-internic-continuation).

T12a1a [recovers the Internal Services mission board](docs/evidence/mission-board.md).
BBSScreenInterface reads CompanyUplink's available list, separately from assigned
player missions. Native startup can populate it before the tutorial; view entry
does not generate jobs. Creation date/order, public details, minimum viewing rank
and automatic-accept rank require standalone offer state that body 7 lacks.
Selected Lua must own offer data/eligibility around a C++ saved bank; the C++ page
follows that prerequisite. No board implementation, catalog, API or format is
added by the recovery, and T12a1 remains incomplete.

T12a1b implements [selected board data and visibility](docs/evidence/mission-board.md#t12a1b-selected-data-and-saved-bank)
under missions.board/mission-board-v1, base 0.118.0/runtime v118. C++ owns the
optional available bank, validated type-1 payloads, producer-authorized public
versus assigned text, monotonic mission IDs and body-8 storage. Codec inspection
leaves older missing state unknown; selected preparation fills it without writes.
Known banks survive provider changes. Default visibility matches the native
inclusive Uplink-rank comparison. Its explicitly empty supported bank does not
reproduce NewGame generation; the custom example supplies authored offers and
changed permission separately. The C++ page/session-bound live permission,
Accept/Contact and native generation remain future work.

T12a1c adds the [authenticated C++ board](docs/evidence/mission-board.md#t12a1c-authenticated-c-page).
GameSession owns live selected visibility; MissionBoardPage owns native rows,
dates/colors, scrolling, public-details reveal and same-computer menu return.
Fresh Escape/keyboard/IsRunning reads prove the positive-speed Escape gate.
Prepared Desktop replacement and stable-ID/epoch checks preserve rollback and
stale-request safety. Accept/Contact report unsupported without world effects.
New UI catalogs and formatting metadata preserve runtime/base v118, sixteen
providers and body 8. Chapter-three progression and other pages remain separate.

T12a2a [recovers Internal Services Help](docs/evidence/internal-services-help.md):
29 reachable pages, five menus, 24 documents and six mail-enabled documents.
The [content ledger](docs/evidence/internal-services-help-pages.json) records
ordered native edges, text hashes/ELF locations and proposed semantic IDs. Message
Return uses its configured parent; both Help screen types inherit no Escape
route. MailMeClick creates a server-authored PLAYER message from the complete
document, with no navigation/reveal/draft effect. Help/ is the exact tutorial
root predicate. C++ owns the future view and receipt mechanism; selected existing
permission/delivery policy and catalog/reference authority remain explicit.
The recovery itself introduces no runtime change. T12a2b now maps this graph to
`HelpPage` and the `org.hackerelite.base:remote.help.` catalogs. Desktop owns
checked entry/return; each frame owns controls, native menu motion, document
reveal and prepared text. Native English uses the recovered rectangles. Localized
pages measure bounded body/footer layout before replacing the prior page.
Document Return works during reveal and requires positive game speed; menu Return
and all Help Escape keys remain inert. Current principal/route/access and frame
generation checks reject stale actions. Existing selected ReadHelp remains the
game-rule boundary; no Lua UX behavior is added.

T12a2b left six mail controls explicitly unsupported. T12a2c now uses the current
ReadHelp grant to prepare complete source-document receipts. Existing selected
session.initialize-v4 data supplies the raw computer sender, separately from its
localized display recipe; selected world.mail must route PLAYER to the inbox.
C++ retains qualified Subject/Body references with the source initializer's
namespace authority, and preserves draft/Data/claims, reveal, clock/cursor and
economic/mission state. Desktop preflights notification controls/glyphs and
prepares the normal arrival command before one-shot publication. Repeated clicks
create distinct messages; stale world/access/cancellation or preparation failure
publishes nothing. Known raw identities and localizable references survive reload.
Base data advances to 0.119.0, while Lua signatures/VM surface, runtime v118,
sixteen providers and body 8 remain unchanged.

Current tutorial snapshots report Help as Other; chapter-three's exact Help/
root observation and the remaining plan gates are still future work.

T12a3a [recovers the gateway catalogue](docs/evidence/gateway-catalogue.md),
Internal Services page 8/interface type 32. Native creation selects the current
exact padded gateway name, with ten row slots, selected thumbnail/stats and
1500-ms description reveal. Scroll offset is process-global and does not change
selection. Return is false; Escape invokes same-computer Close. Quotes subtract
the truncated 75-percent current-definition credit, including negative/current
gateway quotes. Assembly proves no intermediate binary32 store despite the
decompiler cast. World admission sorts valid definitions by cost/name, preserving
their source image identity; loading corrects the VIRTUANET anonymity claim.

Both retail layouts contain the same ten-definition table. T12a3b1 now retains
cost, upgrade capacity and raw description bytes in the resource parser/probe,
without applying the native semantic rewrite or reordering source image indices.
The same-line description allows up to 255 bytes after leading ASCII whitespace;
larger input rejects atomically. Existing unsigned numeric/parser restrictions
remain deliberate differences from native. T12a3b2 now defines selected
catalogue/quote/text contracts; T12a3c binds the authenticated C++ view.
It preserves native row/selection/scroll/reveal/input contracts and clips opaque
source-sized thumbnails. Measured localization and atomic failed-preparation
rollback are standalone mechanisms. See [the page mapping](docs/evidence/gateway-catalogue.md#t12a3c-authenticated-page).
Native purchase/event completion and dynamic definition discovery remain separate
unsupported work. Recovery/resource retention add no Lua API, provider, catalog
or saved field; runtime v118, base 0.119.0, sixteen providers and body 8 remain.

T12a3b2 maps fresh VerifyCorrectness, GatewayDefComparator and price/disassembly
reads to [GatewayCatalogue](src/game/gateway_catalogue.h) and selected
[gateway_catalogue.lua](packs/org.hackerelite.base/scripts/gateway_catalogue.lua).
Lua skips unusable definitions, sorts cost then unsigned name bytes and subtracts
the exact truncated three-quarter credit. C++ owns resource snapshots, identity,
usable-capacity integrity, catalog authority and bounded signed outputs. Catalog
IDs `gateway.catalogue.definition.<id>.name/description` own native captions and the
VIRTUANET correction. Raw descriptions remain separate; replacing raw text alone
does not replace its catalog entry. Unknown usable names need explicit mappings.

The [public contract](docs/CONTENT_PACKS.md#gateway-catalogue-contract) versions
source indices, five hosts and stateless catalogue/quote exports through base
0.120.0/runtime v119. The seventeenth provider adds no saved field or numeric
patch. The custom example deliberately changes order, trade-in credit and an
authored description. A headless catalogue/quote is not interface type 32 and does
not satisfy the tutorial's page observation. Purchase/exchange remain unsupported.

## Standalone tutorial chapter three

T12b maps RunTutorial3 0x080dfd10 and HasCompletedCurrentSection 0x080ddd40 to
[the selected Lua graph](packs/org.hackerelite.base/scripts/tutorial.lua), using
[chapter-three evidence](docs/evidence/tutorial-chapter-three.md). The 28 captions,
inherited flags and final menu return preserve native conditions. MenuScreen's
GetOBJECTID at 0x0810fad0 returns 33, so Help root/categories satisfy the two
object-type gates; exact Help/ and Internal Services Main Menu remain distinct.
Published C++ observations expose that distinction through semantic page tags.

C++ owns both picker labels, reveal timing and speed-control hints. It removes
temporary unsupported-chapter feedback. Lua owns completion predicates; no
narrated money, mission, rating or exchange effect is performed. Feature v6/base
0.121.0/runtime v120 version the new intent/page vocabulary while retaining the
same primitive exports/hosts, seventeen providers, numeric patches and body 8.
The chapter token stays transient. Native runtime/raster/platform acceptance and
full-world generation/exchange remain separate from this mapping.

## Standalone combined tutorial acceptance

T13a's [combined sequence](docs/evidence/tutorial-sequence.md) joins all three
chapters without recreating the session or resetting views between chapters.
Fresh SWInterface reads confirm category availability is installed at menu
creation; an unavailable callback and Update do not refresh it after a purchase.
The test preserves the open menu from chapter one, checks its unavailable
Crackers category, then closes/reopens it through the toolbar before launch.
This preserves the existing C++ mechanism and native lesson predicate.
No game rule, Lua host, catalog, runtime or save contract changes.

## Standalone canonical computer names

L3b3a maps the bank generator, Computer::SetName and interest notice sender to
host-free selected computer_name data, independent of translated labels.
GenerateCompanyUplink passes Uplink into GeneratePublicBankServer, which uses
NameGenerator::GenerateInternationalBankName before storing the result.
Computer names have a 64-byte native buffer; the supported maximum is 63 bytes.
AddInterestOnLoans uses that stored name for BANK and Message::SetFrom.
[The evidence](docs/evidence/loan-interest.md#l3b3a-canonical-computer-data)
records qualified functions/addresses and ELF bytes. The same selected initializer
owns both raw-name data and name catalog references; C++ authorizes static
references and validates returned UTF-8. The message_sender query retains its
existing producer boundary. session-initialize-v5/base 0.124.0/runtime v123 add
the fifth export without a new provider or saved field. Live interest publication
and recurring save/restart/UI acceptance remain separate.

## Standalone live loan-interest publication

L3b3b joins the retained selected interest rule to the shared world candidate
after computer and recipient mail updates. Fresh World::Update 0x081702f0 and
EventScheduler::Update/UpdateProcessEvents 0x08169ce0/0x08169b70 reads recheck that
order, strict admission and the two-pass limit. Lua owns charge calculation and
successor selection; C++ owns event dispatch, validated inbox metadata and atomic
publication. The bank's raw sender comes from the selected canonical-name query,
separately from its localized From/body reference. Retained terms and interest
share a lifetime and the account page uses the same terms instance.
[The publication evidence](docs/evidence/loan-interest.md#l3b3b-shared-world-publication)
records candidate failure/stale/cancellation, C++ preflight and scoped tests.
Base/runtime, numeric patches, eighteen providers and body 9 remain unchanged.
L3c recurring restart/UI and native physical/platform acceptance remain open.

## Standalone recurring-interest acceptance

L3c compares native-backed default interest and the public five-credit Lua cap
across four due dates with fresh session/VM restores, then two OS-process resumes
against uninterrupted full-record snapshots. Existing Desktop bank/account/mail
controls display retained and live charges through another restore. Catalog-only
changes preserve canonical state and raw sender facts. The native policy authority
remains the existing [loan-interest recovery](docs/evidence/loan-interest.md);
no new native behavior, address or runtime execution is claimed. See
[the acceptance record](docs/evidence/recurring-interest.md) for source mappings,
controlled-clock limits, state/error checks and remaining physical/platform gates.
