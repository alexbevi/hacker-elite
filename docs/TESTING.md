# Focused development checks

Choose verification from the behavior changed in the slice. Before running it,
state the owning contract, the selected commands and what each command proves.
Use the local macOS host. The [platform policy](../ARCHITECTURE.md#development-verification)
also applies to acceptance work.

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

Use a named scenario or unittest method when it covers the changed outcome.
Build the executable that check needs with `cmake --build --preset dev --target
TARGET`. A full Dev build, install, retail journey, sanitizer run or complete
CTest suite needs a reason tied to the changed contract or an explicit acceptance
checkpoint. Test labels and names help locate checks; they do not establish
that every check in that group is necessary.

## Finish verification

Stop after the selected checks pass. Run another check only for a new change,
a failure or an unresolved question. After a fix, rerun the failed check and
checks affected by that fix. Preserve passing results whose inputs did not
change. Investigate a relevant failure before finishing the slice.

Report the commands, outcomes and scope limits in the checkpoint. Explain any
broader run. A focused automated result proves only its assertions; physical
input, audible output and native gameplay parity need their own evidence.

## Add or remove coverage

Give each assertion an owner. Test parsing and state transitions at the owning
API, CLI parsing/output at the executable boundary, and cross-owner publication
or persistence in an integration scenario. Keep regressions, failure rollback,
callback lifetime and compatibility coverage where those contracts live.

Before adding a test, identify the failure it would catch and check whether an
existing scenario already catches it. Before removing one, identify the retained
owner of every meaningful assertion. Do not replace an independent expected
result with a value computed by the implementation under test. Test count and
elapsed time alone are not reasons to delete assertions.
