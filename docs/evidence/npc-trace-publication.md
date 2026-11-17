# NPC investigation publication

## Scope and identity

Read-only recovery on 2026-11-17 uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function responses retain revision `1792877132011:770c9b27:4`, unsaved false.
No native execution, annotation or binary mutation was performed.

This establishes the state adapter and publication requirements around the
existing selected [log-attempt candidates](../content/logs.md#target-bank-attempts).
It does not enable a due NPC event or define a new Lua/save API.

## Native call order

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Agent::AttemptMission | `0x08100b10` | Dispatch queue index zero by type, then destroy/remove that head. Type 6 invokes AttemptMission_TraceUser; types 3/4 have no attempt branch but still lose the head. Empty queues have no mission effect. |
| Agent::AttemptMission_TraceUser | `0x08100200` | Resolve the captured hacker and first link, use that Computer's logs and investigator rating, retain cumulative recovery/clearing, then invoke the consequence dispatcher on attribution. |
| ConsequenceGenerator::MissionCompleted | `0x08123d90` | Dispatch type 6 directly to MissionCompleted_TraceUser. This is separate from MissionGenerator::MissionCompleted and its player claim/reward path. |
| ConsequenceGenerator::MissionCompleted_TraceUser | `0x08123be0` | Resolve the first-link computer and attributed hacker, then invoke CaughtHacking only when the hacker's status is zero. |
| ConsequenceGenerator::CaughtHacking | `0x08122ff0` | Increment target recent-hack counters before interpreting action bits. Perform warning/code changes and request legal events according to those bits. |

The investigator receives no completion payment or rating award through this
call path. CaughtHacking may separately penalize the attributed culprit's ratings.
Do not reuse the player claim publisher to finish an NPC investigation.

An exhausted attempt retains earlier evidence recovery and paired suspicion
clearing, then loses the queue head. An attributed attempt can replace the
mission's hacker with another person's name before consequences. The name must
fit 63 bytes. All consequence requests occur before the outer queue-head removal.
A standalone late failure must retain the accepted queue and every original
bank, rather than publishing just recovery or deleting the mission first.
The [attempt record](access-log-tracing.md#investigation-attempts-and-attribution)
describes the physical-slot scan and nested lookup in detail.

## Complete attribution cohort

The primitive lookup deliberately accepts a captured creation-order list. A live
caller cannot reconstruct the native people tree by placing Player first or last
in the current standalone population vector.

| Qualified function | Address | Observed creation |
| --- | --- | --- |
| WorldGenerator::GenerateAll | `0x08162650` | GenerateSpecifics, GeneratePlayer, GenerateRandomWorld, then LoadDynamics. |
| WorldGenerator::GenerateSpecifics | `0x081625e0` | Creates fixed companies/services, including Introversion, SJGames, OCP and Uplink, before GeneratePlayer. |
| World::CreatePerson(char*, char*) | `0x08170be0` | Construct a Person, insert it into the people tree under the supplied name, and set both local and remote host to the supplied address. |
| World::CreatePerson(Person*) | `0x081709e0` | Person-pointer insertion used by GeneratePlayer, GeneratePerson and GenerateAgent. |
| WorldGenerator::GenerateIntroversion | `0x0815ae30` | Creates `internal@Introversion Software.net` as a Person and marks it untargetable. |
| WorldGenerator::GenerateSJGames | `0x0815b650` | Creates `internal@Steve Jackson Games.net` as a Person and marks it untargetable. |
| WorldGenerator::GenerateCompanyUplink | `0x081622c0` | Creates untargetable Person `internal@Uplink.net` at local/remote host `128.185.0.8`. |
| WorldGenerator::GeneratePlayer | `0x08155e70` | Creates Person name PLAYER, keeps the registered handle separate, sets local host `127.0.0.1`, marks it untargetable and inserts it before random-world generation. |

Untargetability excludes these records from investigator selection; it does not
remove their nodes from attribution's converted people-tree array. The fallback
attribution loop in `0x08100200` compares local hosts without a targetability,
rating, status or Agent-subclass filter. Mailbox people can affect tree shape and
the first matching host. A Player insertion index among ordinary generated people
alone would not capture that complete order.

Current SessionPopulation owns generated people in creation order. Player and
company mailbox adapters retain separate owners. The current model does not
capture their combined insertion order, every mailbox Person's local-host/status
and caught-effect facts, or a canonical attribution reference spanning those owners. Existing
type-6 validation accepts PLAYER or a population name, so an attributed mailbox
also needs an explicit identity/validation mapping. Do not duplicate Player as a
population entry, derive a mailbox's local host from its public server, sort by
name/PersonId, or fill a missing order during pure decoding.

The next state contract must preserve the complete cohort and resolve references
through their canonical owners. Lua owns declarative cohort preparation and any
explicit policy for missing historical facts. C++ owns identity, order, coverage
and save validation. Existing private primitive vectors remain valid; they do not
prove a canonical live cohort has been captured. A new schema/API still requires
its own concrete design and default/custom checks.

The existing primitive accepts at most 257 captured people, derived from the
current 256-person population plus Player. A complete canonical cohort can also
contain mailbox people. Its revised bounds and VM/host-call budget must be proved
before extending that API; silently dropping actors to fit the old bound would
change attribution.

## Passive caught consequences

The [shared caught contract](connection-tracing.md#host-defaults-and-caught-effects)
also applies to passive attribution. Do not treat a passive finding as an
unconditional disconnect. Bit 1 disconnects only when the culprit's connection
currently targets this computer. Bit 2 sends the warning and changes security
codes. Raw action values at least 4 also update criminal history when its record
exists and penalize the culprit's Uplink/Neuromancer scores before the individual
bit branches. Bit 4 creates the Player fine and changes security codes. Bits 8/16 schedule legal work
and do not themselves rotate codes.

The retail public-bank generator uses action 9. For an attributed status-zero
PLAYER, CaughtHacking therefore requests the current gateway's seizure at current
date plus 180 minutes, with a warning two minutes before it. It captures the
gateway ID when constructing the event. This is a delayed request, not proof of
the eventual event's execution or gateway-replacement semantics. Those event
handlers and their standalone persisted identities still require recovery and
implementation. Current active-security support for none/disconnect cannot
silently stand in for this path.

SessionGateway currently owns hardware/files and a definition key, with no saved
instance ID corresponding to this capture. A definition name alone does not
establish whether the delayed event still targets the same gateway.

Native exhausted/nonzero-status cases and custom alternatives must be checked
separately from caught effects. Unsupported warnings, code rotation, connection
facts or legal work must preserve the whole accepted candidate, including its
evidence and queue. Only after these effects and the canonical cohort are owned
can scheduled attempts and type-7 completion publish their full transactions.
