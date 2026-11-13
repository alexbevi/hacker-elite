# Execution queue

The active goal is to execute [the tutorial plan](TUTORIAL_PLAN.md) and finish
outstanding migration work. Each verified slice gets a local commit and progress
entry. Continue while the goal remains active. This queue orders the existing
contracts; it does not replace their acceptance criteria.

The [local-only development policy](../ARCHITECTURE.md#development-verification)
supersedes earlier platform gates. Use native macOS checks. Do not run Linux or
Windows tests, start test containers/VMs, discover remote hosts or trigger hosted
CI unless explicitly requested. Missing other-platform results do not block this
queue or plan retirement. The earlier Windows-host/CI requests are withdrawn.

## Current checkpoint, 2026-11-13

Implementation and local automated acceptance cover all three tutorial chapters
and their required supported mechanics. L1/L2 ownership corrections, L3 recurring
gameplay and L4a inventory are complete locally. L4b4a through L4b4f now cover the
installed Linux default/localized/custom journeys. T13c/T5b and L4/M14 retain the
remaining acceptance below. Historical slice details are in PROGRESS.md and the
linked evidence; do not treat their old next-work statements as the current queue.

| Completed work | Evidence and boundary |
| --- | --- |
| C++ UI/UX ownership, L1/L2 | [Ownership inventory](script-boundary.md) and [runtime inventory](runtime-inventory.md): eighteen selected game-rule/data providers, no mixed/UI providers. C++ owns navigation, presentation, audio cues and storage. |
| Tutorial mechanics and progression, T1..T12 | Native recovery and default/custom contracts cover tasks, purchases, authentication, tracing, copying, mail and the real Internal Services pages. [Tutorial plan](TUTORIAL_PLAN.md) retains the mappings and unsupported operations. |
| Combined tutorial and custom result, T13a/b | [Sequence](evidence/tutorial-sequence.md) and [custom gameplay](evidence/tutorial-custom-gameplay.md) check real controls, deferred results, saved facts and transient-task cancellation. |
| Recurring default/custom gameplay, L3c | [Interest acceptance](evidence/recurring-interest.md) compares full records across due boundaries, session/process restarts and existing bank/mail UI. Separate from the one-shot training reward. |
| Current build/install/contracts, L4b2 | [Platform record](evidence/current-platforms.md): full 177/177 Dev suites on Linux/GCC and Intel macOS at 0101351; focused caption checks on both at 0559bcc. Hosted jobs are unexecuted. |
| Installed onboarding/chapter one, L4b4a/b | [Localized journey](evidence/installed-localized-journey.md) and catalog-backed CPU caption; both retail layouts on Linux, fresh login and actual --run-tutorial. |
| Installed Desktop/catalogs, L4b4c | [Desktop record](evidence/installed-localized-desktop.md): panes/navigation/mail, custom catalogs and exact UTF-8 draft restoration after catalog removal on both layouts. |
| Installed default chapters two/three, L4b4d/e | [Actual mission](evidence/installed-second-tutorial.md) and [page tour](evidence/installed-third-tutorial.md), both layouts on Linux; complete body-9 comparisons retain saved consequences across fresh login/replay. |
| Installed custom mail, L4b4f | [Selected replacement](evidence/installed-custom-gameplay.md): actual file submission, 25-credit reward, Novice rank and training response through the unchanged C++ UI and fresh process. Linux/windows-linux assets only. |
| Current install/content/notices, M14b6 | [Install audit](evidence/installed-content-audit.md): fresh macOS installation matches out/dev, common data matches Linux, notices match configured inputs, all fifteen example selections resolve, loader dependencies resolve and retail/save inputs are excluded. Remaining local runtime checks and publication decisions are separate. |

## Next work

1. **L4b5a: installed Cocoa input and walkthrough.** Establish usable observation
   and input for the exact installed app, then check default/custom views, focus,
   daemon movement, cleanup and restoration with disposable profiles/preferences.
   [L4b5a1](evidence/cocoa-input-readiness.md) now attaches and observes the exact
   bundle, but generated clicks reach unexpected SDL positions. L4b5a2's verified
   focus-before-click check also misses the intended control.
   F12 shutdown works; the walkthrough is incomplete. Resolve input delivery or
   use physical input without changing native release-position dispatch.
   Record generated versus physical input separately. A screenshot alone is
   insufficient.
2. **Physical/IME and T5b's missing row.** Check actual typing, composition,
   cancellation and focus. Revisit the CPU/Finance lesson in the user's launch
   path. Current final-frame checks show the row; the supplied failure remains
   unexplained. Change production code only after reproducing a contract defect
   and grounding its behavior in Ghidra.
3. **Listening and intro continuity.** Listen to new-agent intro/music and UI
   audio on a real device. Dummy-audio acceptance does not establish audible
   continuity or close the reported stutter.
4. **Final reconciliation and retirement.** Check the remaining local migration/
   tutorial requirements, accepted ownership correction, installed content/notices
   and proprietary-input exclusion on the resulting revision. M14b6 now verifies
   the current Linux/Intel
   macOS install portion; rerun affected parts if artifacts change. Update the
   durable migration record, architectures, README and skills/instructions before
   removing PLAN/PROGRESS in a final slice. Retain both plans until their own
   required acceptance passes.

Use [the acceptance ledger](tutorial-acceptance.md) for current proof and limits.
Keep portable code and the existing cross-platform build/CI configuration.
Historical Windows/Linux results remain evidence; further execution, hosted CI
and other architectures are deferred until explicitly requested.

## Boundaries retained

Native/default comparisons and custom extension checks stay separate. Lua owns
payment, scores, mission outcomes and gameplay timing. C++ owns UI/UX flow,
validated publication, storage and mechanisms. Narration cannot award a mission.
Use the shared world-update cursor and preserve computer-before-recipient order;
do not add a second scheduler or a UX Lua API.

The tutorial does not require retail-save import, arbitrary tools, mutable log
banks, later mission families, campaign generation or gateway purchasing. Those
remain future recovery/implementation work. Multi-account charging, overdraft
fines and gateway exchange are not prerequisites for the supported ordinary
single-account tutorial purchases. Full native raster/audio parity, arbitrary
stateful providers and online pack distribution remain unverified or unsupported
as documented; do not invent operations to satisfy narration.
