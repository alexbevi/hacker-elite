# Installed localized Desktop

## Checkpoint, 2026-11-13

L4b4c checks the installed application at 0559bcc with both retail resource
layouts on Linux. Default rules, en-xa and a catalog-only pack run through
the real application event loop. No production, content API or storage change
is needed. [Metadata](installed-localized-desktop.json) records the executable,
catalog inputs, selected identity, saved-fact comparisons and capture hashes.

The executable SHA-256 is
f169bd732eed7cb3435f0c2dbebae255feaa4638653259447269834ace7c9b94.
Base 0.124.0, runtime v123 and body 9 remain unchanged. The
[platform record](current-platforms.md) establishes the preceding build/install;
[L4b4b](hud-cpu.md#tutorial-task-caption-localization-2026-11-13) records the
subsequent caption change and 202-file Linux installation verification.

## Environment and inputs

Use the [installed journey's launch](installed-localized-journey.md#environment-and-launch)
with Xvfb :105 at 1024x768x24, SDL X11/software/dummy audio, en-xa, localized
layout and explicit DejaVuSans.ttf. Run the installed executable from /tmp as
ubuntu in he-m14b2-comparison, which has no mounted source tree. Xdotool sends
generated input to the actual window. No direct controller calls, accelerated
rules, test clocks or diagnostic executables advance this journey.

| Case | Assets and map | Disposable agent root |
| --- | --- | --- |
| linux-desktop | windows-linux, defcon | /home/ubuntu/l4-linux-desktop |
| macos-desktop | macos, original | /home/ubuntu/l4-macos-desktop |

The second case uses macOS **assets on Linux**, not Cocoa or Apple Silicon.
Each root starts as a copy of the previous chapter-one agent. The original
private agents still match their complete inspected baselines after this check.
All profiles, assets, captures and event helpers remain outside Git.

For each case, launch with the base pack, then append
`--pack /home/ubuntu/l4-desktop-catalog` on a fresh process. Finally launch without
that option again. The macos case also uses a separate corrected custom-draft
process as described below. All seven application processes exit zero through
F12 with empty stdout/stderr logs. No game process remains running.

## Catalog selection

The private org.example.desktop-catalog 1.0.0 depends on base 0.124.0 and contributes
ten plain en-xa messages to the base namespace. It explicitly replaces only the
three IDs already supplied by base en-xa: desktop.finance.title and the welcome
mail subject/body. The remaining seven contributions fill English fallbacks.
It supplies no behavior, Lua code or default locale.

| Qualified ID suffix in org.hackerelite.base | Text |
| --- | --- |
| desktop.finance.title | Comptes |
| desktop.memory.title | Mémoire |
| desktop.mail.title | Courrier |
| desktop.mail.close | Fermer |
| desktop.mail.reply | Répondre |
| desktop.compose.title | Rédaction |
| desktop.compose.to | Pour |
| desktop.compose.close | Fermer |
| session.mail.welcome.subject | Bienvenue pilote |
| session.mail.welcome.body | Vos données sont conservées. followed by a newline and Ce courrier utilise une traduction externe. |

Selection retains all eighteen default providers and gameplay SHA-256
0e54ea5804bab651882b16fc48d32f77250f4d9a10504e1134d25bc835d56de6.
Read-only installed session-storage-probe inspections with the custom pack resolve
the saved welcome subject to Bienvenue pilote. After excluding only rendered
display strings, those results equal the preceding default-pack inspections.
Inspection leaves the saved files and mtimes unchanged.

## Observed controls and persistence

| Flow | Result on both layouts |
| --- | --- |
| Hardware and gateway layout | Settled captions show 60 GHz, bandwidth 1 Gq/s, memory 24 Gq and no devices/upgrades. View Gateway opens the component view; its Close returns. |
| Memory, Status and Finance | The three installed programs, occupied memory, registered/neutral ratings and 3000-credit balance match the saved facts. The custom Memory/Finance titles appear. |
| Bank account | The Finance account row dials its saved bank. View Account shows the saved owner/number, balance and loan 3000, and APR 20%. Close and Disconnect return to Gateway. No loan mutation is requested. |
| Expanded map | Zoom in/out, select public server, Save, Cancel, Load and Connect retain the expected route. About leads to the public menu; Disconnect returns to Gateway. The public markers are 116,125 and 319,326 for these particular worlds. |
| Software inspection | File Utilities shows File_Copier and File_Deleter v1.0. An outside click dismisses the menu. No software is launched in this check. |
| Mail and Reply | The custom subject/body render from the existing saved recipe. Reply opens the composer with the raw sender and quoted translated subject. |
| Contacts and files | The first contact chooses internal@Uplink.net. The File picker attaches File_Copier, size 1, software type 1, version 1, uncompressed and unencrypted. |
| Draft lifetime | Replacing/reopening the composer, HUD logoff/login and a fresh process retain the edited draft and attachment. Removing the custom catalog preserves the same raw fields. |
| Delete | Only the welcome message disappears. The initial mission remains; the deleted mail stays absent after the final fresh login. |

The final draft has recipient internal@Uplink.net, subject L4-draft and exact
UTF-8 body `Texte conservé.\nSecond line.`, where `\n` denotes one LF. No Send
action occurs. Route Save survives as localhost → public server; the final live
route is localhost with connected=false.

Read-only probe comparisons cover 26 top-level fact groups. Twenty-one match
each starting baseline exactly, including account, gateway/software, hosts,
ratings, links, missions, interest deadline and RNG. The five differences are
date, generation, draft, messages and saved_route. Generation totals depend on
normal autosave timing. This is equality of the inspected facts, not every
private SessionState field or the entire encoded world.

## Text fit and input limits

The ten custom messages fit their observed fields. Enlarged raw crops show the
accented titles, welcome body and edited draft. Memory/Status pane crops, Finance
title/total, custom welcome body and final draft-body regions are RGB-identical
between the two asset layouts; bounds are recorded in the metadata. This is a
comparison of these application frames, not a native renderer comparison.
Expanded map controls show complete bracketed Save, Load, Cancel and Connect.

Base English has 1,129 entries and en-xa has 950, leaving 179 English fallbacks.
The custom pack reduces that count to 172. Hardware/Status captions, software
categories and composer Clear/Send still visibly use English fallback. This is
not a complete translation or proof that arbitrary longer captions fit. The
fixed CPU-label width and unclipped task-caption limits remain documented in
[the CPU evidence](hud-cpu.md).

Initial bulk xdotool Unicode/newline input drops some intended characters.
Assigning eacute to an existing key before sending input, then sending Return
explicitly, produces the exact saved UTF-8/multiline draft above. The temporary
mapping affects only the owned Xvfb server and is restored afterward. Those
earlier attempts do not establish an application input defect or physical/IME
acceptance. Another generated step clicks New Mail while a composer is open,
which correctly toggles it closed; subsequent edits do not occur. Reopening
the composer and repeating the edits/logoff gives the accepted round trip.

No full rebuild or dummy regression suite is needed for this evidence-only
checkpoint. Original source HEAD/status and 153 guarded input hashes remain
unchanged, as do sixteen original retail archive sizes/hashes. Both plans stay
active. Next is the installed chapter-two hack/mission journey, then chapter
three. L4b/M14b5, T13c/T5b physical/IME input, listening/intro continuity, the
unexplained original CPU-row report, Windows/MSVC, hosted CI, Apple Silicon and
native runtime/raster parity remain open.
