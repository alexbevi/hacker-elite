# Debug logging slices

The user approved [the logging contract](DEBUG_LOGGING.md), including the mission
component. Each completed row has a local Conventional Commit, useful checks and
a PROGRESS.md entry. Keep unrelated catalog/test-fixture cleanup separate. Run
native local macOS checks only; do not start Windows/Linux or hosted tests.

| Slice | Observable result | Status |
| --- | --- | --- |
| D0 | Record approved registry, levels, CLI and Lua design. | Complete |
| D1 | Shared C++ logger and CLI accept only registered components/levels; off by default. | Complete |
| D1a | Diagnostic argument failures cannot unwind a game operation. | Complete |
| D2 | Bounded Lua messages join C++ output with host-owned attribution and versioned contract. | Complete |
| D3 | general logs explain startup and shutdown choices. | Complete |
| D4 | resources logs explain mounts, precedence and resource origins/failures. | Complete |
| D5 | content logs explain pack/provider/catalog selection. | Complete |
| D6 | graphics logs explain renderer, texture/font and layout preparation. | Complete |
| D7 | sound logs explain playback transitions and output failures without refill chatter. | Complete |
| D8 | scripts logs explain VM/export failures, cancellation and budgets. | Complete |
| D9 | ui logs explain screen/control ownership and transitions. | Complete |
| D10 | input logs explain focus/composition and targeted dispatch, without entered text. | Complete |
| D11 | saveload logs explain profile/record/autosave stages and conflicts. | Complete |
| D12 | connections logs explain actual in-game route/authentication/trace transitions. | Complete |
| D13 | tasks logs explain lifetime, CPU changes, completed targets and failed work. | Complete |
| D14 | tutorial logs explain lesson/objective/replay transitions, including Lua output. | Complete |
| D15 | world logs explain committed clock/economic/mail events without tick spam. | Complete |
| D16 | mission logs explain supported offer/claim outcomes and stats. | Complete |
| D17 | Preserve concurrent cleanup, audit docs and verify the installed application locally. | Complete |

Foundation checks cover option parsing, default silence, cumulative levels,
component filtering, concurrent complete records and disabled formatting. Lua
checks cover validation/bounds, shared filtering, attribution and unchanged
outcomes. Each component uses an existing meaningful contract or a focused
diagnostic acceptance check; do not add tests that enumerate call sites or copy
log prose. Finish with a local build/install and bounded default-launch check.
