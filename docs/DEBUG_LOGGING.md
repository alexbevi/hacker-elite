# Debug logging

Approved design, 2026-11-13. The C++ core, CLI and Lua bridge are implemented.
Component instrumentation is tracked in
[the slice plan](DEBUG_LOGGING_PLAN.md).

Debug output is off by default. Numeric verbosity is cumulative, from 1 through
5. It is independent of error severity; essential errors remain visible when
debugging is off.

| Command | Debug output |
| --- | --- |
| No debug options | Off |
| -v | All components, level 1 |
| -vvv | All components, levels 1–3 |
| --debug | All components, level 1 |
| -vv --debug graphics,sound | Graphics and sound, levels 1–2 |
| -vvvvv --debug scripts | Scripts, levels 1–5 |

Repeated -v options add together. More than five, unknown component names, empty
comma-separated entries and invalid Lua levels are rejected. --debug=NAME,NAME
is equivalent to --debug NAME,NAME. Repeated component selections form a union;
a bare --debug selects all. An explicit verbosity overrides the level-1 default
of --debug. Debug options are parsed before existing launch-mode options.

## Components

One central registry supplies the C++ enum, CLI names and descriptions, and Lua
lookup. C++ logging accepts the enum rather than arbitrary component strings.

| Name | Scope |
| --- | --- |
| general | Startup choices, initialization and shutdown. |
| resources | Mounts, precedence, resource origins and decode failures. |
| content | Dependencies, replacements, selected providers, catalogs and identity. |
| graphics | Renderer/viewport, texture/font preparation and layout bounds. |
| sound | Devices, track/effect transitions, failures and starvation/recovery. |
| scripts | VM/export lifetime, rejected hosts, cancellation and budgets. |
| ui | Screens, panes, controls, modals, movement and semantic hints. |
| input | Focus/composition and targeted pointer dispatch/coordinate conversion. |
| saveload | Profile discovery, record stages, generations and autosave. |
| connections | In-game routes, authentication, tracing and disconnects. |
| tasks | Task lifetime, CPU allocation, targets and work phases. |
| tutorial | Chapter/lesson transitions, objectives, replay and cleanup. |
| world | Initialization, time changes, purchases, mail and recurring interest. |
| mission | Assignment, progress, outcomes and stats as each mechanic exists. |

Mission instrumentation initially covers the supported offer and training-file
mission paths. Registering a component does not implement future assignment or
campaign mechanics.

## Useful output

Level 1 records lifecycle, failures and significant outcomes. Level 2 records
meaningful state transitions and reasons. Level 3 adds targeted identifiers,
bounds and validation context. Levels 4 and 5 are available without initial call
sites. Never log each frame, mouse move, clock tick, work iteration or audio
refill. Log a blocked tutorial objective on a relevant action or changed state,
not on every predicate poll. Report a failure at the owner that can explain it;
do not repeat the same error at every layer.

Output goes to stderr, with elapsed time, component and numeric level. Messages
from C++ and Lua share the same stream. Disabled C++ messages avoid formatting.
The small standard-library core introduces no SDL dependency into resources or
scripts, and no new third-party dependency. Output must not throw into gameplay.
No formatting, allocation or console writes belong in real-time audio callbacks.

Use stable internal IDs and counts. Do not log entered text, passwords, cracking
guesses, message bodies, attachment contents or complete save records. Diagnostic
strings are developer text and do not enter player catalogs. Escape line breaks
and control bytes so a script cannot forge another log record.

## Lua contract

The binding is host.debug(component, level, message), returning nil.
It uses the registered names and integer levels 1..5, with bounded messages and
the existing host-call/instruction limits. It is available to selected custom
providers through the same path as base rules. The host adds provider/behavior
and current export identity; script text cannot override those fields. The
existing sandbox still excludes print, warn, io and Lua's debug library.

Logging configuration never enters saved state, gameplay fingerprints or RNG.
Changing this exposed host surface versions scriptRuntimeContract and content
requirements. Rule source changes retain their normal content identity. Verify
matching outcomes with logging off and on, and custom-provider attribution and
failure separately. Diagnostics are not an alternate publication path.
