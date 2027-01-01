# Focused development checks

Choose verification from the behavior changed in the slice. Before running it,
state the owning contract, the selected commands and what each command proves.
Use the local macOS host. The [platform policy](../ARCHITECTURE.md#development-verification)
also applies to acceptance work.

The [Lua test migration](ENGINE_PLAN.md#gameplay-tests-in-lua) describes
which assertions move with each gameplay domain and which stay in the engine.

## Standalone pack engine

From the repository root, build and test the [pack entry point](content/runtime.md#standalone-applications).

```sh
cmake -S . -B build/engine -G Ninja -DPACK_ENGINE_ONLY=ON -DBUILD_TESTING=ON
cmake --build build/engine --target pack-engine
ctest --test-dir build/engine -R '^pack-engine-contract$' --output-on-failure
```

To check an installed host, stage the engine component and run the same
fixture against the installed executable. The component includes ICU data
under `share/pack-engine/icu`.

```sh
cmake --install build/engine --prefix build/engine-stage --component pack-engine
SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software \
  python3 tests/pack_engine.py build/engine-stage/bin/pack-engine
```

The [contract](../tests/pack_engine.py) boots the greenhouse fixture, drives
a real SDL timeout and uses `--replay` for deterministic input. Replay reads
one `key Space`, `click X Y`, `wake`, `repaint` or `quit` per line from stdin.
[Gesture entries](content/runtime.md#application-entry) also accept
`press X Y`, `move X Y` and `cancel`. It prints the SHA-256 of each complete RGB frame before presentation. A
`repaint` presents the retained display list without invoking the pack.
The test checks normal and deferred frames and saved results across fresh
processes, an entry edit, a rule and schema change, and rejected operations.
It uses dummy video and software rendering. Physical input remains a separate
check.

## Iteration benchmarks

Run these separately from acceptance checks. Use a clean disposable source
copy under `build/` for the [native edit driver](../tools/benchmark_native_edit.py).

```sh
cmake --preset dev
cmake --build build/dev --target help-page-contract recurring-interest-contract
HE_BENCHMARK_EDITS=1 ctest --test-dir build/dev -V -R '^(help-page-contract|editable-pack-contract)$'

mkdir -p build/pack-source
git archive HEAD CMakeLists.txt cmake src/engine src/scripts src/content tests/pack_engine.py tests/fixtures/engine-packs | tar -x -C build/pack-source
cmake -S build/pack-source -B build/pack-only -G Ninja -DCMAKE_BUILD_TYPE=Debug -DPACK_ENGINE_ONLY=ON -DBUILD_TESTING=ON
python3 tools/benchmark_native_edit.py build/pack-only
```

- [Help](../tests/help_page.py) alternates the replacement guide's button x
  coordinate between 155 and 205. Each edit includes the write, F5 and first
  software presentation. The driver checks the published bounds and session.
- [Interest](../tests/editable_pack.py) writes the 17% rule and launches the
  same driver against the same pre-charge checkpoint. The end time comes
  from the first presented notice showing 3,042. Use the frame measurement
  for comparison. The separate process duration includes shutdown.
- Both pack checks verify the executable digest and use dummy SDL. Neither
  measures physical display latency. The native driver alternates punctuation
  in an application diagnostic with two build jobs and ccache disabled.
  Each edit recompiles `application.cpp`, relinks `pack-runtime` and
  `pack-engine`, then runs `pack-engine-contract`.

Baseline on `128a67bc` with the benchmark instrumentation, macOS 26.7.3,
Intel i7-9750H, Ninja Debug. Times in seconds exclude trial zero.
The native total uses paired trials.

| Workload | Five trials | Median |
| --- | --- | ---: |
| Help | 0.612, 0.551, 0.560, 0.512, 0.458 | 0.551 |
| Interest | 2.744, 2.365, 2.351, 2.512, 2.508 | 2.508 |
| Native build | 3.074, 3.294, 3.329, 3.330, 3.990 | 3.329 |
| Native test | 1.398, 1.730, 1.421, 1.343, 1.923 | 1.421 |
| Native total | 4.472, 5.024, 4.749, 4.673, 5.913 | 4.749 |

The first game-entry build ran under heavy load. Its Help, interest and
native medians all increased, including paths that never open Help.

| Workload | Five trials | Median |
| --- | --- | ---: |
| Help | 0.927, 1.100, 0.858, 1.230, 1.039 | 1.039 |
| Interest | 4.059, 4.386, 4.488, 4.347, 4.075 | 4.347 |
| Native build | 5.549, 5.852, 5.677, 5.282, 5.189 | 5.549 |
| Native test | 2.258, 2.238, 2.238, 2.125, 2.084 | 2.238 |
| Native total | 7.807, 8.090, 7.915, 7.407, 7.274 | 7.807 |

For a closer comparison, run one pack workload at a time in adjacent
checkouts with the same settings. These runs compare the benchmark commit
`95101d9e` with the Lua Help route in the order shown. Both pairs overlap.
The useful change is that routing and key edits now use F5.

| Workload | Five trials | Median |
| --- | --- | ---: |
| Help before | 0.939, 0.961, 1.009, 0.878, 0.906 | 0.939 |
| Help after | 0.948, 0.939, 0.916, 0.884, 0.823 | 0.916 |
| Interest after | 3.361, 3.392, 3.614, 3.590, 3.450 | 3.450 |
| Interest before | 3.484, 3.568, 3.472, 3.494, 3.320 | 3.484 |

### Remote navigation edit

Build the scenario driver once, then run the benchmark against the editable
source pack. The following commands use the Release build directory.

```sh
cmake --build build/release --target desktop-scenario
SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy \
  python3 tests/internal_services.py build/release/desktop-scenario \
  build/release/_deps/icu_source-src/source/data/in/icudt79l.dat packs/hacker-elite \
  --test-machine --benchmark-navigation
```

The [runner](../tests/internal_services.py) copies the pack and creates one
synthetic save. The [Lua replay](../tests/lua/scenarios/remote_navigation_edit.lua)
restores that save in each fresh process and clicks Console on the Test Machine.
The bundled route presents Console. The same click presents Files after editing
only the pack's child-selection script. The replay checks the observed screen,
connection and access state. The driver compares save bytes and timestamps,
gameplay fingerprints, and the executable digest.

Measured on `1f2a6830f` with benchmark instrumentation, macOS 26.7.3,
Intel i7-9750H and Ninja Release. Each duration includes the script write,
process startup, restore, synthetic input, and the resulting SDL presentation.
Fixture setup, shutdown, and physical display latency fall outside the sample.
The trial order alternates and the table excludes each workload's first trial.

| Route | Five trials in seconds | Median |
| --- | --- | ---: |
| Bundled Console | 0.610, 0.606, 0.598, 0.606, 0.606 | 0.606 |
| Lua-edited Files | 0.620, 0.607, 0.645, 0.635, 0.608 | 0.620 |

The two routes draw different screens. These measurements establish the
rebuild-free edit loop for each route.

## Select the checks

| Change | Starting scope | Expand when |
| --- | --- | --- |
| Documentation or provenance | Links, structured-data syntax and diff review. | A documented command or installed file layout changes. |
| Catalog text or pack paths | Owning catalog/selection check. Inspect installation when packaging changes. | Formatting signatures, authority, lookup or replacement semantics change. |
| Lua game rule | Owning rule contract and the affected outcome. | Its host API, provider selection or persisted effects change. |
| C++ controller or rendering | Affected controller scenario; inspect pixels for drawing changes. | Input ownership, cancellation, shared controls or another controller changes. |
| Save format, VM or shared API | Owning codec/API checks and affected consumers. | Compatibility, numeric semantics or several domains change. |

Follow calls and state ownership to identify affected consumers. A shared helper
filename or a moved fixture does not by itself require every test that imports
it. For fixture-only moves, compare retained bytes, validate manifests and run a
representative loader or replacement check. Recheck custom providers when the
slice changes an extension point.

`remote-text-rendering` checks that caption drawing restores the caller's clip
and leaves the next button drawable. The gateway boot and hardware checks sample
the Return and Show Gateway backgrounds. The mission and mail reader checks
sample normal, hovered and pressed footer backgrounds.

The `comment-ratchet` CTest checks the C/C++ files in
[tools/comment_baseline.json](../tools/comment_baseline.json). It counts legacy
comments by exact text and file, with an exemption for the standard SPDX header
on line one. A deletion requires shrinking the allowance so the same comment
cannot be reintroduced. Run `python3 tools/comment_ratchet.py --prune` to drop
unused allowances and `python3 tools/comment_ratchet.py` to check the tree.
Review baseline changes for scope expansions or removed allowances.

Use a named scenario or unittest method when it covers the changed outcome.
Build the executable that check needs with `cmake --build --preset dev --target
TARGET`. A full Dev build, install, retail journey, sanitizer run or complete
CTest suite needs a reason tied to the changed contract or an explicit acceptance
checkpoint. Test labels and names help locate checks; they do not establish
that every check in that group is necessary.

## Build and run a focused selection

After configuring this worktree, use the generated test-to-target map:

```sh
cmake --preset dev
python3 tools/check.py --list session-record-contract
python3 tools/check.py session-record-contract
```

Pass exact CTest names. The helper builds the union of executable targets in the
registered commands, then runs only those tests through CTest, retaining their
environment, working directory and timeout. Python-only checks need no build
target. It never defaults to the full suite. `--list --json` includes authored
commands for selecting a narrower driver scenario when appropriate.

The map comes from CMake's File API and generated CTest commands, including
executables that are not built yet. No second target registry is maintained.
The first lookup may reconfigure the existing build to request File API metadata;
configure again when changing CMake test/target registrations. `--build-dir PATH`
must belong to this checkout. Multi-config builds require `--config Debug` (or
another configured name). The helper discovers executables passed as command
arguments; if a driver starts additional tools internally, their build ownership
must be made explicit in its registered command or handled separately.

Matching build/test presets provide a few common starting selections:

| Preset | Checks |
| --- | --- |
| `check-catalog` | Base English inventory and catalog provider selection. |
| `check-record` | C++ record ownership, round trip and malformed field/file-bank inputs. |
| `check-startup` | Asset-free window lifecycle and default-launch behavior. |

For example:

```sh
cmake --preset dev
cmake --build --preset check-record
ctest --preset check-record
```

The record preset does not run the separate CLI validation matrix. Select that
matrix when the executable's parsing/output or the wire validation changes.
Existing `dev`, `release` and platform test presets retain their full selections;
an unfiltered `ctest --preset dev` runs the complete registered suite.

[Test labels](../cmake/TestLabels.cmake) assign one `domain:NAME` to every check.
The `extended` label identifies broad matrices and journeys; other checks have
no promised runtime. Inspect a domain before choosing its relevant checks:

```sh
ctest --preset dev -N -L '^domain:bank$'
cmake --build --preset dev --target bank-loan-interest-contract
ctest --preset dev -R '^bank-loan-interest-contract$'
```

Some checks use a Python fixture driver plus several executables. Inspect them
with `python3 tools/check.py --list --json TEST_NAME`; all executable arguments
are mapped to their build targets. New registered tests need an owning domain
in TestLabels.cmake.

## Gameplay tests in Lua

Follow the [test retirement criteria](ENGINE_PLAN.md#retire-superseded-gameplay-tests)
when moving a feature into Lua.

Run `python3 tools/check.py mission-board-page-contract mission-contact-page-contract`
for desktop scenarios. The [desktop runner](../tests/desktop_scenario.cpp) loads
[Mission Board](../tests/lua/scenarios/mission_board.lua),
[Contact](../tests/lua/scenarios/mission_contact.lua),
[Test Machine and connections](../tests/lua/scenarios/test_machine.lua),
[InterNIC passwords](../tests/lua/scenarios/remote_password.lua),
[Criminal Database](../tests/lua/scenarios/criminal_entry.lua),
[Internal Services](../tests/lua/scenarios/internal_services.lua) and
[administration](../tests/lua/scenarios/administration.lua) cases from disk.
Run `python3 tools/check.py internal-services-contract uplink-administration-contract`
for login, challenge, menu selection and return. The [fixture driver](../tests/internal_services.py)
also runs the remaining native Rankings, log and tool checks.

`cases(synthetic)` selects packs, locale and seed. Each `run(name, synthetic)` gets
its own profile, game session and test VM. Drive SDL input and elapsed time
from Lua. Compare opaque snapshot IDs within one case to check for changes
to the record, files, offers or assignments. `host.reopen()` creates a new session
and desktop from the saved profile. For a process restart, `host.checkpoint()`
saves the session and an independent copy of the encoded record. The
[Contact driver](../tests/mission_contact_page.py) invokes `resume(name)` in a
fresh process for each checkpoint. Compare `host.record()` with `host.expected()`
there.

The [voice scenario](../tests/lua/scenarios/voice.lua) runs inside the bank,
mainframe and LAN journeys. It shares [desktop controls](../tests/desktop_input.h)
with the runner and [uses the current session](../tests/voice_scenario.h) to
load and play a sample. Run all three with
`python3 tools/check.py bank-administration-contract mainframe-access-contract lan-main-server-contract`.

Run `python3 tools/check.py financial-customer-contract --case deny` to check
[customer menu routing](../tests/lua/scenarios/bank_menu.lua) across F5,
including a replacement that opens statements with Space. Use `--case default`
for account polling, transfer edits and fresh-process restore. Use
`--case current`, `--case repay-only` or `--case borrow-only` for overview
shortcuts with both loan providers or just one. Run
`python3 tools/check.py bank-contract bank-account-contract bank-account-opening-contract`
for Finance, paused input, failed overview entry and registration.
To run one [registration journey](testing/recipes.md#additional-bank-account-opening),
use `python3 tools/check.py bank-account-opening-contract --case bank-opening`
or `python3 tools/check.py stock-market-browsing-contract --case stock-registration`.
Append `-custom` to either case name to test the replacement rule. Each case
reopens the profile in a fresh process.

Run `python3 tools/check.py bank-transfer-page-contract --case default` for
[transfer editing and single settlement](../tests/lua/scenarios/bank_payment.lua).
Use `--case repayment` for stale quotes, `--case borrowing` for restored credit
or `--case persist` for a saved transfer reopened with a different access rule.
See the [payment checks](testing/recipes.md#financial-claims) for capture options.

Run `python3 tools/check.py public-service-entry-contract stock-market-browsing-contract`
for [public welcomes and menus](../tests/lua/scenarios/public_services.lua).
The [service topic scenarios](../tests/lua/scenarios/service_topics.lua) check
the notebook, bulletin, game server and personal computer. The first two
exercise F5 during caption reveal and row movement, rejected navigation and
return from a topic to the replacement index. The notebook scenario also
adds and removes a note in a temporary copy of the pack while signed in.
The game server checks the first clickable launcher frame, F5 during both
reveals, a moved launcher and rejected requests from the hints page.
The [exercise journey](../tests/lua/scenarios/signal_exercise.lua) measures
overlapping outlines in the rendered frame, checks cue commands and replaces
the grid during play. It covers failed and declined completion and reopening
a completed save in a new process.
The [Mail Settings journey](../tests/lua/scenarios/personal_mail.lua)
compares rendered pages through F5 and delivery. It also checks visit
membership, cancellation rollback and repeated copies after reopening.
Use `hud-toolbar-contract` for the [LAN View button's replacement layout
and attachment rollback](../tests/hud_toolbar.cpp).
`software-market-page-contract` checks its visibility after purchase and
restore in the [upgrade scenario](../tests/lua/scenarios/connection_analysis.lua).
Run `python3 tools/check.py lan-router-entry-contract` for the
[router journey](../tests/lua/scenarios/lan_router.lua) with and without LAN
View. It adds and removes buttons on F5 during a reveal and a held click,
checks rollback on an ID conflict and swaps Back and Reset. It also tries
Connect on an unreachable node and Reset at entry, then checks anchored
wires and one-pixel targets after resizing the map. It measures replacement
colors on discovered links and one-sided markers. The replacement can
ignore an unknown node or inspect a reachable hub without staging a hop.
`lan-probe-task-contract` checks inspection immediately after a link reveals
its unknown far end. [Lua view cases](../tests/lua/ui/screens/lan_preview_test.lua)
check that only clicks request tool targeting.
Run `python3 tools/check.py lan-subnet-contract` for subnet traversal and Probe
redials. Use `--case lan-hop-default`, `--case lan-hop-custom` or
`--case lan-hop-error` to select a [LAN hop scenario](../tests/lua/scenarios/lan_hop.lua).
These check lock and subnet refusal, replacement policy, and route preservation
when the replacement fails.

Use `lua-gameplay` for [radio signal decisions](../tests/lua/ui/screens/lan_radio_test.lua)
and `lan-radio-contract` for [terminal notes, tuning and timer
delivery](../tests/lua/scenarios/lan_radio.lua). The latter replaces the
welcome before login, checks note order after authorization and rejects a
broken layout during reveal. It checks a named pending variant, rejects
an invalid button and a request for per-node status before admission,
and exercises keypad entry through the retained replacement.
It also checks a replacement sequence during
a pending wait, an invalid delay, repeated Test, cancellation, retuning and
a reply on a pursuit tick.
Use `lan-locks-contract` and `lan-bridge-contract` for [authentication, lock
and bridge messages](../tests/lua/scenarios/lan_locks.lua). Both change
reveal timing on F5 and reject invalid replacement buttons. Both try
the replacement controls after a hop leaves the dialog visible on
another node. The bridge replay rejects an invalid confirmation catalog
before a path reset and checks the replacement confirmation in both directions.
Use `lan-pursuit-contract` to [reload during a chase](../tests/lua/scenarios/lan_pursuit.lua)
and check that invalid viewport or layer declarations preserve the working
layout and pursuit. The replay measures a replacement drawing a followed
wire above the node and its pursuit marker behind the node background.
It also measures recolored staged and followed wires and the administrator
marker, and rejects an out-of-range color.
Use `lan-menu-contract` for [reload over a granted
menu](../tests/lua/scenarios/lan_menu.lua), `lan-status-nodes-contract`
for [fax clues, saved notes
and retained pages](../tests/lua/scenarios/lan_status.lua) and
`lan-modem-contract` for [direct dial, wired entry and a retained password
field](../tests/lua/scenarios/lan_modem.lua). It also rejects an invalid
arrival command on F5 and checks a replacement that defers the password
screen. Use `lan-generated-entry-contract` for the default and deferred
bridge resets to a dialled modem and password-form preparation failure.
Use `python3 tools/check.py stock-market-browsing-contract --case stock-default`
for [guest browsing and chart checks](../tests/lua/scenarios/stock_market.lua).
Use `--case stock-trading` for settlement and rollback or
`--case stock-trading-custom` for a new quote after restore.
For live routing changes, use
`python3 tools/check.py company-contact-contract --case public-preview` for
company welcome text or `--case directory-preview` for moving InterNIC rows.

Run `python3 tools/check.py company-contact-contract --case shared` for
[bank contacts](../tests/lua/scenarios/company_contacts.lua) with one number
and two independent Add buttons. Use `--case public-persist` to add a number
and call it after a process restart. Omit `--case` for all contact scenarios,
link publication checks and the InterNIC directory.

For [phone calls](../tests/lua/scenarios/phone.lua), run
`python3 tools/check.py voice-phone-contract --case default` to check answered
and unanswered calls, recording and map routing. Use `--case routed` for
a replacement selected by the entry or `--case invalid` for a rejected
connection. The [driver](../tests/voice_phone.py) accepts `--capture DIR`.

For headless rule and view tests, select a case with the usual helper.

```sh
python3 tools/check.py lua-gameplay --case game/bank/loan_terms.tiers
```

For the edit loop, run the binary directly or use CTest for the full group.
Neither command builds or stages files.

```sh
build/dev/lua-gameplay build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat \
  packs/hacker-elite tests --case game/bank/loan_terms.tiers
ctest --test-dir build/dev -V -R '^lua-gameplay$'
```

Add a `*_test.lua` file under [tests/lua](../tests/lua). The
[loan terms suite](../tests/lua/game/bank/loan_terms_test.lua) shows how to
export `cases` and one function per case. Inside `cases`, call
`host.test(name, target, fixture)`. Use a qualified behavior ID and either
an empty fixture string or a replacement ID under
[rule-packs](../tests/fixtures/rule-packs). The case ID is the relative
path without `_test.lua`, followed by a dot and the function name.

The [runner](../tests/lua_gameplay.cpp) discovers files in path order.
Each case gets a fresh test VM and a separate selected rule instance. Call
the rule's declared operations through `host`, assert the results and
explicitly return `nil` from every export. Only the test VM sees the test
bindings. Write game-specific scenarios and expectations in Lua. Keep native
checks scoped to engine behavior with synthetic inputs.

For a rule that calls the host, set up its bindings before the first operation.
Supply read-only answers with `host.stub_flag(name, key, boolean)` or
`host.stub_integer(name, key, integer)`. A case can
change an answer between calls. For providers that activate a new VM per
operation, call `host.fresh_invocations()` before the first operation. Supply stubs
for each call since the runner discards them with the rule instance. Queue effects
before each operation with
`host.expect_integer(name, value)`, `host.expect_string(name, value)` or
`host.expect_integer_string(name, amount, key)` for [advance payment](../tests/lua/game/missions/board_test.lua).
For [Contact](../tests/lua/game/missions/contact_test.lua), use
`host.expect_string_integer(name, key, value)` for a reply argument and
`host.expect_terms(name, payment, status, moneyRequested, upfrontRequested)`
for a proposed change.
These operations return nil in the rule VM. The runner checks
the order, arguments and number of effects. See the [market decisions](../tests/lua/game/software/market_test.lua)
and [checkout order](../tests/lua/game/software/checkout_test.lua). Run
`python3 tools/check.py lua-gameplay --case game/software/checkout.replacement`
to exercise a replacement with its own placement policy.

For [Console rules](../tests/lua/game/security/console_test.lua),
`host.stub_boolean(name, value)` supplies a no-argument flag.
`host.expect_call(name)` checks a no-argument effect and
`host.expect_log(name, slot, source, owner, type, suspicion)` checks one replacement.
For [Rankings](../tests/lua/game/world/agent_rankings_test.lua), supply a
no-argument count with `host.stub_count(name, count)` and indexed facts with
`host.stub_index_integer(name, index, value)` or
`host.stub_index_flag(name, index, value)`. Use `host.expect_integers(name,
index, rank)` for a row and `host.expect_draw(name, bound, sample)` for a
draw. The draw checks its bound and returns the supplied sample at that
point in the expected call order.

Suites under [tests/lua/ui](../tests/lua/ui) select view targets and optional
[view fixtures](../tests/fixtures/view-packs). Use `host.open()` and
`host.handle(state, action, running)` to exercise routing. Inspect the proposed
command and argument with `host.command()` and `host.argument()`. For a
[list view](content/runtime.md#list-views), use
`host.input(state, action, running, value, count)` as in the
[News suite](../tests/lua/ui/screens/news_test.lua). For the
[Software Market](../tests/lua/ui/screens/software_market_test.lua), use
`host.choice(state, action, running, value, count, selected, version, versions)`.
For the [Hardware Market](../tests/lua/ui/screens/hardware_market_test.lua),
use `host.browse(state, action, running, slot, count, selected, category)`.
For the [Gateway Catalogue](../tests/lua/ui/screens/gateway_catalogue_test.lua),
use `host.review(state, action, running, value, count, selected, offset, quote, balance, mode)`.
For the [CPU widget](../tests/lua/ui/widgets/hud_cpu_test.lua), use
`host.step_row("compose", state, index, title)` with the expected calls to
`mask`, `label`, `scale`, `meter` and `arrow`. The
[two-task scenario](../tests/lua/scenarios/hud_cpu.lua) runs as part of
`tutorial-replay-contract` against the live desktop.
For the [Mission Board](../tests/lua/ui/screens/mission_board_test.lua),
use `host.list_input(state, action, running, value, count, selected)` with a boolean selection.
For [Contact](../tests/lua/ui/screens/mission_contact_test.lua), use
`host.resolve(state, action, running, outcome)` to check questions and terminal navigation.
For [public welcomes](../tests/lua/ui/screens/public_welcome_test.lua), use
`host.resolve(state, action, running, site)` to check the destination and pause policy.
For [customer bank menus](../tests/lua/ui/screens/bank_menu_test.lua), use
`host.permissions(state, action, customer, manage, account, statement)` to check
independent denials and legacy Finance navigation.
For [account overviews](../tests/lua/ui/screens/bank_account_test.lua), use
`host.actions(state, action, running, repay, borrow)` to check Escape and
the two independent loan offers.
For [Console](../tests/lua/ui/screens/remote_console_test.lua), use
`host.dispatch(directory, action, value, deleted)` with ordered `expect_queue`,
`expect_text`, `expect_message` and `expect_effect` calls.
For [Logs](../tests/lua/ui/screens/remote_logs_test.lua), use
`host.list_input(state, action, canClose, index, count, current)` for row
and scrollbar limits, Escape and the retained LAN close action.
For [stock quotes](../tests/lua/ui/screens/stock_market_test.lua), use
`host.list_input(state, action, detail, offset, count, trading)` to check
page boundaries, selection and guest restrictions.
For [registration](../tests/lua/ui/screens/account_registration_test.lua), use
`host.resolve(state, action, confirmed, service)` to check actions before and
after account creation for both services.
For [transfer and loan forms](../tests/lua/ui/screens/bank_transfer_test.lua),
use `host.form(state, action, running, mode, phase, amount, destination, placeholder)`
to check parsing, loan pause guards and result navigation.
For [company contacts](../tests/lua/ui/screens/company_contacts_test.lua), use
`host.handle(state, action, bank)` to check role selection and bank-only navigation.
For [phone calls](../tests/lua/ui/screens/remote_phone_test.lua), queue
`host.expect_cue(phase, fragment, sound, delayMs)` in order, then invoke
`host.schedule(state, "start", answered, voice, ringRoll, speechRoll)`.
The runner never submits the command. Try
`python3 tools/check.py lua-gameplay --case ui/screens/software_market.checkout`.
The [entry test](../tests/lua/ui/entry_test.lua) uses `host.lookup(operation)`,
`host.collection()`, `host.snapshot()`, `host.event(operation, kind, key, x, y)` and
`host.observe(operation, role)` to check the selected target, requested
data source, input and tutorial tags. The
[Desktop check](../tests/help_page.cpp) exercises rendering, mail publication,
rollback and an F5 switch to a [different route and key map](../tests/fixtures/view-packs/router.lua).

## Edit a source pack without rebuilding

Run `python3 tools/check.py editable-pack-contract` once to build the
recurring-interest driver. Repeat the check directly with the same binary.

```sh
ctest --test-dir build/dev -V -R '^editable-pack-contract$'
```

The [driver](../tests/editable_pack.py) copies the source pack into a temporary
directory and saves just before the first charge. Each fresh process restores
the same checkpoint, dispatches the update and opens the notice in Desktop.
The subject edit preserves the gameplay digest and loan of 3,050. The 17%
rule changes the digest and loan to 3,042. A principal cap changes the loan
and its displayed notice to 3,025. A syntax error must identify the provider
and source line without writing the profile. Timings include process
startup, restore, dummy SDL presentation and exit. They exclude fixture setup
and do not measure physical display latency.

The desktop replay exercises a registered Lua form, its pack action and
the resulting inbox notice with a fixed executable:

```sh
python3 tools/check.py editable-desktop-pack-contract
```

The [replay](../tests/mail_reader.py) forks the same starting save for each
edit. It moves the form control and changes the notice text while checking
the gameplay fingerprint and queued date for equality. A Lua action edit
changes the delay from 60 to 120 game seconds. Fresh processes restore the
queued event, open the revised notice after its deadline and verify the
saved inbox. The replay checks the original save bytes and executable hash.

For interactive work, run from the checkout with retail data in `game-data/`.
Point `--dev-pack` at the editable base pack **root**. Use dedicated directories
to keep ordinary profiles and settings separate.

```sh
mkdir -p build/play/profiles build/play/preferences
./hacker-elite --play --dev-pack packs/hacker-elite \
  --profiles build/play/profiles --preferences build/play/preferences
```

On Login, open Options and toggle music without applying. Move the Apply
button in [options.lua](../packs/hacker-elite/src/ui/screens/options.lua)
and press F5. Check the new position and unchanged draft. Press Escape and
reopen Options. The new layout should remain and music should match the
saved setting.

Connect to the Test Machine. In [main.lua](../packs/hacker-elite/src/app/main.lua),
set the welcome's `keys` to `{ Space = "return" }` and press F5. Return should
leave the welcome open and Space should open the [UserID form](content/authentication.md#remote-userid-form).
Restore the mapping after the check. Edit `remote_welcome.lua` for the layout
or `remote_userid.lua` for the form. For a single password field, open Admin on InterNIC
and edit [`remote_password.lua`](../packs/hacker-elite/src/ui/screens/remote_password.lua)
or the `internic.password` route in `main.lua`.
Successful reloads clear the inputs on either form. A failed edit preserves them.
After login, edit `remote_menu.lua` on the main menu or `remote_security.lua`
on the administrator Security page. For the high-security list, open a mainframe
and edit `remote_challenges.lua`. On a cypher, move the surface in
[`remote_cypher.lua`](../packs/hacker-elite/src/ui/screens/remote_cypher.lua)
while Decypher runs. Check that F5 preserves locked cells, countdown and work.
During voice playback, edit [`remote_voice.lua`](../packs/hacker-elite/src/ui/screens/remote_voice.lua)
or its site route in [`main.lua`](../packs/hacker-elite/src/app/main.lua) and
press F5. Check that the waveform and sentence continue and that a match
still requires clicking Access.
On a [public welcome](content/authentication.md#public-welcome-view), edit
[`public_welcome.lua`](../packs/hacker-elite/src/ui/screens/public_welcome.lua)
and press F5 during the reveal. Text should continue from the original start
time. Try Return before the last character appears. Change the `public_welcome`
key map in [the entry](../packs/hacker-elite/src/app/main.lua), reload and
verify the new shortcut on the current site.
On a [topic index](content/authentication.md#service-topic-indexes), reorder
rows in [`service_topics.lua`](../packs/hacker-elite/src/app/service_topics.lua)
or [add a note](content/authentication.md#read-only-service-topics).
Press F5 during the slide. Open the new first row. Edit
[`service_topic.lua`](../packs/hacker-elite/src/ui/screens/service_topic.lua)
and reload during the reveal. The caption should keep advancing. Return to
the edited index without another sign-in.
Open a long message in [Mail Settings](../packs/hacker-elite/src/ui/screens/personal_mail.lua).
Page down, edit the reader buttons and press F5. Verify that the page stays
in place and Back shows the same pending rows.
On the [signal grid](../packs/hacker-elite/src/ui/screens/signal_exercise.lua),
click a node, move it in the source and press F5. The first pulse should
finish where it began. The next click should pulse at the new position.
On the public menu for a bank, InterNIC or the Stock Market, edit
[`public_menu.lua`](../packs/hacker-elite/src/ui/screens/public_menu.lua).
Press F5 while the rows move. Check that the slide continues and that
returning from a child page shows the edited menu. On an administrator
menu, verify that denied rows still ignore clicks on their icons and labels.
On Manage Existing Account, edit
[`bank_menu.lua`](../packs/hacker-elite/src/ui/screens/bank_menu.lua) and press F5
during the slide. Open a statement and close it. Check that the edited menu
returns on the same account and that denied rows remain inert.
On Account, edit a field position in
[`bank_account.lua`](../packs/hacker-elite/src/ui/screens/bank_account.lua)
and press F5 between polls. Check the new position, unchanged account and
balance, and the original refresh deadline. The default financial customer
scenario changes the underlying balance to make an early poll visible.
For [bank and company records](../tests/lua/scenarios/host_records.lua), run
`python3 tools/check.py bank-administration-contract --case default` or
`python3 tools/check.py ordinary-target-contract --case host-pages`.
Both reject a broken layout, then load a [replacement entry](../tests/fixtures/view-packs/ledger/src/app/main.lua)
that maps F9 to Next. Check that returning to the original view keeps the
selection and leaves the access log unchanged. The bank cases `proxy-records`
and `empty-records` exercise refusal and failed Commit.
In Console, run `cd sys`, submit `dir` and start typing another command.
Move the prompt in [the layout](../packs/hacker-elite/src/ui/screens/remote_console.lua)
and press F5. Check the draft, focus and unbroken sequence of output.
Run `python3 tools/check.py console-page-contract --case desktop-test` for
the [Lua journey](../tests/lua/scenarios/console.lua) through failed reload
and a [replacement entry](../tests/fixtures/view-packs/terminal/src/app/main.lua)
that swaps the edit and submit actions. Use `--case program` for a pending
launch at its deadline and `lan-menu-contract --case console` for retained
Guest access. Omit `--case` to include the campaign simulations.
On Logs, scroll down and move the row origin in
[`remote_logs.lua`](../packs/hacker-elite/src/ui/screens/remote_logs.lua).
Press F5. Check the same physical entry and thumb position. Repeat on a
statement. The [log journey](../tests/lua/scenarios/remote_logs.lua) and
[customer journey](../tests/lua/scenarios/bank_menu.lua) load a
[replacement entry](../tests/fixtures/view-packs/logbook/src/app/main.lua)
where F9 scrolls to the newest computer log or closes the statement.
Run `remote-logs-contract`, `log-deleter-ui-contract` and
`financial-customer-contract` to check reload and physical tool targets.
On [File Server](content/security.md#authorized-remote-file-server), scroll to
a free run and select a tool. Move the rows in
[`remote_files.lua`](../packs/hacker-elite/src/ui/screens/remote_files.lua)
and press F5. Check the same interval and selection, then click the new row.
Run `python3 tools/check.py file-server-page-contract --case scroll` to
check rollback, offset retention and free-space targeting. The
[Lua scenarios](../tests/lua/scenarios/file_server.lua) also include
`observations` for tutorial changes across F5 and `default` for copying
a file, sending it and reopening the saved game.
On Browse quotes, filter and advance one page, then type without submitting.
Edit [the market layout](../packs/hacker-elite/src/ui/screens/stock_market.lua)
and press F5. The draft and current results should remain independent. Reload
a purchased position and check the same chart, holding and single receipt.
On Create Account, edit the field layout in
[`account_registration.lua`](../packs/hacker-elite/src/ui/screens/account_registration.lua)
and press F5. Verify that focus stays with the same field, both passwords
remain masked and Return submits once. Reload the confirmation and continue.
On Transfer, type part of an amount, edit the field position in
[`bank_transfer.lua`](../packs/hacker-elite/src/ui/screens/bank_transfer.lua)
and press F5. Continue typing without clicking again. Reload during result
reveal and check that the text continues and only one transfer was recorded.
On bank About Us, add one phone, edit
[`company_contacts.lua`](../packs/hacker-elite/src/ui/screens/company_contacts.lua)
and press F5. The other available Add button should remain usable, even for a
shared number. Escape should return to the bank menu.
On a phone call, move the transcript in
[`remote_phone.lua`](../packs/hacker-elite/src/ui/screens/remote_phone.lua)
or edit `phone.call` in [`main.lua`](../packs/hacker-elite/src/app/main.lua).
Press F5 while ringing and again while recording. Check that the transcript
continues without repeated sounds. A changed delay should leave the old call running.
To change shared title selection,
edit the [shared helper](../packs/hacker-elite/src/ui/remote.lua).
Other supported screens include
Help, News, Software upgrades, Hardware upgrades, Gateway upgrades,
Mission list, Contact, Rankings and the unlocked campaign report. Edit the Lua
file in `src/ui/screens/` or a message in `locales/en.json`. Save it
and press **F5**. These screens reopen at their initial state. A failed edit leaves
the last working screen available. Read the terminal diagnostic, dismiss the
dialog and retry. For gameplay changes, relaunch and restore your checkpoint.

Edit `src/ui/widgets/hud_header.lua` and press **Shift+F5** to reload the header.
Run `python3 tools/check.py desktop-contract` for the
[header reload scenario](../tests/lua/scenarios/hud_header_reload.lua).
Run `python3 tools/check.py status-contract` for
[Status pane reload](../tests/lua/scenarios/status.lua), including failed
layout preparation and closing over the expanded map.
Run `python3 tools/check.py finance-contract` for
[Finance pane reload](../tests/lua/scenarios/finance.lua), including failed
balance preparation, pause and the replacement close action.
Run `python3 tools/check.py memory-contract` for
[Memory pane reload](../tests/lua/scenarios/memory.lua), including rejected
layout, viewport retention and pending file deletion.
Run `python3 tools/check.py mail-reader-contract` for
[document and notification strip reload](../tests/lua/scenarios/mail_reader.lua),
including failed edits, queued messages, selection and held input.
Use `mission-pane-contract` for
[reload during an abandonment confirmation](../tests/lua/scenarios/mission.lua).
Use `mail-composer-contract` for
[Send Mail reload](../tests/lua/scenarios/mail_composer.lua), including live
field focus, an open file picker, a pending reply reveal and mission claim retention.
Use `map-handoff-contract` for
[compact and expanded map reload](../tests/lua/scenarios/expanded_map.lua).
The replay checks failed layouts, held input, phase handoff, expanded-map zoom
and selection, pending feedback and route editing.
Use `tutorial-replay-contract` for [CPU HUD reload](../tests/lua/scenarios/hud_cpu.lua)
with two live task windows, a selected task, unequal priorities and a rejected row.
Use `software-launcher-contract` for [launcher reload](../tests/lua/scenarios/software_launcher.lua)
with a pending dwell, rejected version menu and held release.
Use `hud-toolbar-contract` for [toolbar reload](../tests/lua/scenarios/hud_toolbar.lua)
with a selected pane, both upgrade layers, a rejected section and held input.
`software-market-page-contract` exercises [Connection Analysis reload](../tests/lua/scenarios/connection_analysis.lua)
across a pending scan, a rejected edit and a task with an active target.
`quicksave-contract` exercises [desktop slot reload](../tests/lua/scenarios/quicksave_reload.lua)
with saved headers, a rejected layout, held input and a later storage refresh.
`gateway-layout-contract` exercises [Gateway overlay reload](../tests/lua/scenarios/gateway_layout.lua)
with an equipment snapshot, a rejected edit, held input and the compact map handoff.
`hardware-contract` exercises [Hardware pane reload](../tests/lua/scenarios/hardware.lua)
with a retained modem snapshot, a rejected edit, held input and a fresh Gateway overlay.
`file-copier-task-contract` runs the [File Copier lifecycle](../tests/lua/scenarios/file_copier_lifecycle.lua)
with bundled and replacement rules, including hidden work, storage and save
restore. The [window replay](../tests/lua/scenarios/file_copier.lua) checks reload
during source movement and a download, rejected artwork, held release and
storage after reload.
`file-deleter-task-contract` exercises a [replacement Deleter window](../tests/lua/scenarios/file_deleter.lua)
through Memory selection, progress, F5 and cancellation. The same contract
runs [Defrag's Lua lifecycle scenario](../tests/lua/scenarios/defrag.lua)
with bundled and replacement windows. It exercises launch, progress, F5,
early close and completed Memory publication. The native fixture checks file
identity, transaction rollback and save restoration.

Normal launch reads the staged pack. `--pack` adds a provider in either mode.
The [reload contract](content/runtime.md#development-reload) is exercised by
`python3 tools/check.py help-page-contract news-reader-contract software-market-page-contract hardware-market-page-contract gateway-catalogue-page-contract mission-board-page-contract mission-contact-page-contract internal-services-contract test-machine-contract uplink-administration-contract criminal-entry-contract mainframe-menu-contract lan-menu-contract decypher-task-contract public-service-entry-contract remote-password-contract bank-administration-contract voice-analyser-contract voice-phone-contract company-contact-contract stock-market-menu-contract stock-market-browsing-contract`
with disposable packs and profiles.

## Played-save benchmark

Use the opt-in command on local macOS with a quiescent profile and an explicit
`.state0` or `.state1` slot. Set the four shell variables to the paths for
your chosen slot, retail resources, ICU data and base pack.

```sh
cmake --build build/release --target hacker-elite-played-save-benchmark
build/release/hacker-elite-played-save-benchmark \
  "$save_slot" macos "$retail_resources" "$icu_data" "$base_pack"
```

The command copies the selected slot and its matching `.usr` and optional
`.tmp` files to a private temporary directory. It restores the same slot for
each iteration. Add `--redial` to connect a disconnected restore to the player's
bank before measurements of the record and due event.

The benchmark reports median and nearest-rank p95 from 20 iterations after one
warmup. It verifies encode/decode world equivalence and advances the clock to
dispatch the first due batch, prints its queued event kinds and checks that
the first queued event was consumed. Compare
the two SHA-256 digests across builds using the same slot, content and redial
setting. The digests cover encoded state immediately before due preparation and
after commit. The timings cover session operations and exclude frontend
presentation, rendering and frame pacing.

## Background mission replays

On the local macOS host, launch a foreground replay command in a private job
directory. From the working directory the command expects, run
`python3 /path/to/tools/replay_job.py start --checkpoint INPUT -- COMMAND ARG...`.
Use a separate output save for the replay. The printed path is the job ID.
Keep it in the current handoff while other independent work runs.

To recover a job ID, run `python3 tools/replay_job.py find --checkpoint INPUT`.
This lists jobs for that resolved path newest first, including running jobs and
failures. `checkpoint_matches` compares the current bytes with the launch digest.
Check the command and working directory in `request.json` and verify the relevant
source, binary, pack and fixture revisions before relying on an earlier result.
Use repeatable `--input FILE` options before `--` to capture additional files
such as the built executable, a selected pack script, or a fixture. Lookup
reports `inputs_match` for jobs with declared files and `reference_matches`
for paired jobs. Match flags cover the recorded files. Lookup never launches
a replay.

`python3 tools/replay_job.py wait JOB` blocks until the worker exits and returns
its result and trace path. Use `status JOB` for a single nonblocking inspection
when resuming. The job retains its command, working directory and input SHA-256
in `request.json` and combined output in `trace.log` under ignored
`evidence-local/replays/`. A nonzero exit, lost worker, or changed checkpoint
or declared input fails the job. Check the finished producer’s output against
the independent expectation.

For the Linux seed-7 native and standalone Arunmor ending probes, add
`--against STANDALONE_LOG` before `--`. The worker snapshots that completed
reference at launch. On completion it compares stage dates, starting cursors,
ordered scheduler callbacks and their cursors, queued deadlines, phase,
ending cursor, balance, board count and news count. It checks both ending
markers. Use the separate save-readback check for persisted fields and the
board comparison for individual offer contents.

A failed paired replay keeps its producer exit code. If the input checkpoint
still matches and the completed stages establish a mismatch, its result also
includes the first `divergence`.

`python3 tools/replay_job.py compare NATIVE_LOG STANDALONE_LOG` checks existing
logs without launching either replay. A divergence names the last matching
stage and callback, the first observed differing field and both RNG cursors.
If a trace stops early, comparison can still report a divergence in the
completed stages shared by both logs. An incomplete matching prefix remains
an error. Divergent, incomplete and unsupported traces exit nonzero. Use
`--through STAGE` on either command for a bounded comparison ending at the
next stage header or the producer's completion marker. Reproduce the first
difference from the nearest validated input save. After correcting the
operation, verify the continuous path from the checkpoint that earned it.

When changing the harness's x87 conversion, run the existing isolated
criminal-difficulty probe on its seed 3568646717 input first. Check the resulting
log with `python3 tools/replay_job.py calibrate LOG`, or supply
`--calibration LOG` to `start`. The expected native difficulty is 5. The
uncalibrated emulator produced 6. Keep that log paired with the harness
revision that generated it. [Darwin conversion evidence](evidence/session-start-date.md#calibrating-the-darwin-to-leader-replay).

### Compare opening generation requests

To observe a new standalone game at the same boundary, use a mounted resource
set and an explicit seed. The probe uses the New Game Linux-compatible stream
and captures the prepared world before initial offers, registration and warm-up.
It creates no profiles or save slots. Use `defcon` or `original` to select the map.

```sh
hacker-elite-session-probe --observe-new-opening macos RESOURCES defcon SEED ICU_DATA PACK
```

Given a prepared standalone record from before initial offer generation and its
matching profile, run the session probe with the same selected packs and mounted
resource variant for each observation.

```sh
hacker-elite-session-probe --restore RECORD PROFILES NAME ICU_DATA PACK \
    --observe-initial-offers macos RESOURCES
```

The restore mode runs the initial batch at the saved date, rank and random
state. It reports the SHA-256 digest of the exact input record without writing
the record or profile. Both modes list resulting offers and retain up to 128
parent RNG requests and 128 preorder index requests in call order. Separate
limits keep index setup from exhausting the RNG trace. `first` and `second`
are inclusive bounds for `random` and `random31`. For `company_index` and
`computer_index` they are the requested one-based position and the index extent.
The result is the returned sample or canonical index. Both modes include
company and computer registration order, known banks with their account counts, and
`financial_account_order` with each bank's account numbers in selector preorder.
Each computer row identifies the one-based slot returned by the index and records
the name, owner company, type, running status and targetability. The roster
includes slots beyond the request limit. A roster mismatch reports the first
differing slot before the request comparison.
The account order omits holder names, balances, credentials and histories.
Unknown financial state reports null. Older reports can still be compared
with a note when either side omits the computer roster or account order.
Child factory requests and the rest of opening are outside this trace. Align
company and bank facts and the sample stream before attributing a mismatch to
a constructor.

Save two probe outputs as JSON to compare their recorded inputs and requests.

```sh
python3 tools/opening_trace.py LEFT_JSON RIGHT_JSON
```

The comparison checks recorded inputs first, then walks the requests in recorded
call order. A request mismatch identifies its position within its category.
An interleaving mismatch identifies its position in the combined trace. When
one report has no remaining request in that category, the comparator reports a
shorter prefix. Equal requests lead to a comparison of offers and final RNG
state. Equal observed prefixes cover only the recorded requests.

## Finish verification

Stop after the selected checks pass. Run another check only for a new change,
a failure or an unresolved question. After a fix, rerun the failed check and
checks affected by that fix. Preserve passing results whose inputs did not
change. Investigate a relevant failure before finishing the slice.

Report the commands, outcomes and scope limits in the checkpoint. Explain any
broader run. A focused automated result proves only its assertions; physical
input, audible output and native gameplay parity need their own evidence.

## Domain recipes

### Authored mission packs

Run `python3 tools/check.py mission-packs-journey-contract` to exercise the
base starter job, each synthetic pack alone, both together, and a restart
with reversed pack arguments and a different locale. Use `--case restart`
for the restart alone. Use `--case file` for the
[author walkthrough](content/mission-authoring.md), including an accepted
assignment reopened in French with an English briefing fallback. The packs
share a local mission name and an employer.
The journey uses the Desktop board, file tool, mission pane, mail and
Finance. It checks partial progress, a rejected report, a single payment per
job and byte-identical final saves between the two-pack runs. Run
`python3 tools/check.py mission-expiry-contract mission-pane-contract`
to check expiry and abandonment.


The [domain recipes](testing/recipes.md) cover fixture lifetime, controller
assertions and owner-specific checks. Use the runtime inventory to find the
affected owner before selecting a recipe.

<a id="add-or-remove-coverage"></a>
[Add or remove coverage](testing/recipes.md#add-or-remove-coverage)

<a id="session-fixture-lifetime"></a>
[Session fixture lifetime](testing/recipes.md#session-fixture-lifetime)

<a id="controller-assertion-ownership"></a>
[Controller assertion ownership](testing/recipes.md#controller-assertion-ownership)

<a id="social-record-screens"></a>
[Social record screens](testing/recipes.md#social-record-screens)

<a id="financial-claims"></a>
[Financial claims](testing/recipes.md#financial-claims)

<a id="financial-account-values"></a>
[Financial account values](testing/recipes.md#financial-account-values)

<a id="criminal-record-candidates"></a>
[Criminal record candidates](testing/recipes.md#criminal-record-candidates)
