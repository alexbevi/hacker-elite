# Installed retail onboarding and restoration

Historical acceptance record. Its command-line startup/tutorial overrides are
retired; current launches use saved startup preferences and in-game controls.

M14b3 runs the installed Linux application through the default-content New User
flow, boot, Desktop Links and fresh-process restoration. Both Linux/DEFCON and
macOS/ordinary resource layouts pass. The latter is a dataset check on Linux,
not a macOS application run. [Metadata](retail-onboarding.json) records commands,
installed hashes, record/capture hashes and observations. No production code,
catalog, script, dependency or save contract changes.

## Environment and inputs

Use the x86_64 Ubuntu 24.04.5 installation built at `2721812`, documented in
[the Linux build record](linux-build.md). It runs from `/tmp` without the source
tree or build SDK. SDL 3.4.18 uses X11, the software renderer and dummy audio;
Xvfb advertises 1024x768x24 without a window manager. Xdotool generates pointer
and keyboard events for the real application event loop. Query the current
mapped `Hacker Elite` window by PID after startup, since SDL can replace an
early window during renderer creation.

The private retail copies have the [previously recorded archive hashes](retail-login.json).
Select `windows-linux` with `--world-map defcon`, or `macos` with
`--world-map original`. Each case has separate empty `--profiles`,
`--retired-profiles` and `--preferences` directories and used a startup override that is now retired.
Only the installed `org.hackerelite.base` is selected. All 110 installed pack
files match their checkout inputs, including provenance and notices. Base 0.58.0,
runtime v58 and the resolved gameplay digest remain unchanged. No custom timing,
direct frontend calls or probe-created
records substitute for the UI flow. Reference English uses the retail font.

## Procedure and results

1. Click New User. Let the default connection/dialling policy reach About, then
   click OK, Register and membership Continue. Enter disposable credentials in
   the actual registration fields and submit Done. The macOS-layout run also
   asserts that the accepted draft has written no profile yet.
2. Select London, index 0. DEFCON uses marker center `(511,176)`; ordinary uses
   `(490,166)`. Both show the gateway explanation and publish the onboarding
   checkpoint. Click Done and allow the default connection and boot sequence to
   complete. No clocks or Lua rules are accelerated.
3. Inspect the Desktop started page, click OK and decline the unimplemented
   tutorial. Inspect Links, then press F12 to save and quit. This key means
   save-and-quit, not save-only. The process exits with status 0.
4. Launch a new installed application process with the same arguments. Enter
   the disposable credentials and click Proceed. The welcome-back page appears
   without replaying boot; OK opens Links. Before the next explicit save,
   compare every active record's SHA-256, size and nanosecond mtime with the
   pre-launch snapshot. They remain unchanged.
5. Press F12 again and wait for status 0. Read the result with the installed
   `hacker-elite-session-storage-probe --load PROFILE_DIRECTORY NAME ICU_DATA_FILE
   PACK_DIRECTORY`. The probe only inspects UI-created records. Compare its
   complete JSON model before and after restoration, excluding generation,
   date, age and storage-slot metadata. Every remaining field is equal.

| Observation | Linux/DEFCON | macOS/ordinary resources on Linux |
| --- | --- | --- |
| Selected gateway | London, index 0, defcon=true | London, index 0, defcon=false |
| Boot-complete session before restore | true, generation 3 | true, generation 3 |
| Hosts / Links / mail / missions | 6 / 5 / 1 / 1 | 6 / 5 / 1 / 1 |
| Restore reads without rewriting records | Pass | Pass |
| Generation after explicit restored exit | 4 | 4 |
| Random state before/after restore | 2460980477, unchanged | 543289326, unchanged |
| Date advance during restored run | 4 seconds | 4 seconds |
| Age before/after restored run | 21 / 21 | 21 / 21 |
| First and restored exit statuses | 0 / 0 | 0 / 0 |

The records have HEONBD01 checkpoint and HESESS01 session magic. Application logs
are empty, retired directories stay empty, and captures show the expected map,
started page, welcome-back page and five Links rows. Existing focused
[opening/storage contracts](onboarding-session-audit.md) establish the stronger
no-initializer and failure-path guarantees; this installed run confirms the
supported flow with default rules and retail assets. Clock advancement is
expected, so it does not claim byte equality after saving a live session.

All 153 captured source files, source HEAD/status and all 41 original retail
input hashes, sizes and nanosecond mtimes remain unchanged. Retail images,
credentials, records and captures stay in private temporary directories and the
owned disposable container. Only metadata and this procedure are tracked.

## Limits and next check

This accepts the supported onboarding/Links/restoration path, not native full-game
parity. No native executable is run for this slice. Tutorial execution, full
simulation, tasks, mission execution, sending mail and native saves remain
unsupported. Dummy audio establishes no audible result; generated X11 events
establish no physical/IME input result. The full journey has not run on Cocoa,
Windows or in a pseudo-locale. Earlier Cocoa login checks remain separately scoped.

Next, exercise installed retail Desktop navigation and inspection, including
expanded map, connections, bank, hardware/status/software and mail, with the same
isolated profiles. Actual Windows/MSVC, hosted CI, physical/audible and remaining
localization gates still prevent migration retirement.
