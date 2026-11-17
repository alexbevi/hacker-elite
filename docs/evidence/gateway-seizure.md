# Gateway identity and delayed seizure

## Scope and identity

Read-only recovery on 2026-11-17 uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base `0x08048000`, imported
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Responses retain revision `1792877132011:770c9b27:4`, unsaved false. No native
execution, annotation or binary mutation was performed.

This extends the [passive caught boundary](npc-trace-publication.md#passive-caught-consequences).
Body 34 stores only the optional current gateway identity. Seizure events, warning
proximity, replacement/destruction, score/mail outcomes and game-over presentation
are not enabled by that storage contract.

## Native gateway identity

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Gateway::Gateway | `0x08115520`, `0x08115620` | Initializes the four-byte instance counter at offset 0x34 to zero, separately from the definition and hardware. |
| Gateway::GenerateNewID | `0x081135d0` | Increments that counter by one. |
| Gateway::Save | `0x08113810` | Writes those four bytes independently of the gateway definition and hardware. |
| Gateway::Load | `0x081143b0` | Reads the saved four-byte counter; failed reads fail loading. |
| Gateway::Nuke | `0x081152c0` | Restores starting gateway/hardware, advances the ID, then resets proximity. |
| Gateway::ExchangeGatewayComplete | `0x08114cc0` | Advances the ID during completed exchange and resets proximity. |

GenerateNewID's recovered callers are Nuke and ExchangeGatewayComplete. The ID
is a saved counter, not the gateway definition, hardware inventory, resource name
or a newly generated random identity. Native construction does not establish the
identity of an older standalone world that never captured the counter.

## Native seizure event

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| ConsequenceGenerator::CaughtHacking | `0x08122ff0` | The Player seizure branch captures the current gateway ID in an event due 180 minutes later, with its warning two minutes earlier. |
| SeizeGatewayEvent::SeizeGatewayEvent | `0x0816e630` | Initializes captured ID to zero, reason pointer to null and the bounded name buffer to empty. |
| SeizeGatewayEvent::SetGatewayID | `0x0816dd40` | Stores the supplied raw four-byte ID at event offset 0xac. |
| SeizeGatewayEvent::Save / Load | `0x0816de30`, `0x0816deb0` | Persist name, reason and captured gateway ID after the base event. Failed required reads fail loading. |
| SeizeGatewayEvent::RunWarning | `0x0816e1d0` | Increments the current Player gateway's proximity by two without checking the captured ID. |
| Gateway::IncrementProximity | `0x081135e0` | Adds the supplied integer directly to the proximity counter at offset 0x40. |
| SeizeGatewayEvent::Run | `0x0816e210` | Resolves the captured name, asserts it exists, calls the consequence hook, then compares IDs only for protocol name PLAYER. |
| ConsequenceGenerator::SeizeGateway | `0x081221c0` | Asserts a nonnull Person; otherwise does no work in this binary. |

Run returns after the consequence hook for a non-Player name. For PLAYER, equal
captured/current IDs call Game::GameOver with the current date and captured reason
in the disavowal message. Different IDs send the Player a Gateway seizure message
about the old gateway, then change Neuromancer score by +150 and Uplink score by
-30. The escaped branch performs no game-over call. The warning method contains
no matching-ID guard. A later executor must preserve that ordering and must not
invent gateway, account or inventory confiscation in the empty consequence hook.

The event handler alone does not establish how scheduler warnings are saved,
how game-over state is persisted/presented or how replacement/destruction is
admitted. Those boundaries need recovery before live events can publish.

## Standalone mapping and checks

[SessionGateway::instanceId](../../src/game/session_state.h) owns the optional raw
signed-int32 value. [Body-34 storage](../content/sessions.md#gateway-instance-identity)
preserves it independently of definition/hardware and includes it in complete-world
comparison. Unknown remains unknown during pure inspection; no rule, RNG, default
initialization or identity advance occurs. This adds no Lua export, feature,
provider state or runtime-contract change. Game rules will own event decisions and
outcomes; C++ owns validated identity/storage and presentation mechanisms.

Record checks cover missing/null/zero/negative/extreme values, strict malformed
fields, older-body rejection and complete-world comparison. Slot/restart checks
cover ID changes, failed publication and changed/erroring-provider inspection
without writes or initialization. These checks prove storage, not native gameplay,
seizure execution or visual/audible parity.
