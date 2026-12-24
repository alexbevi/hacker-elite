# Expanded-map route snapshot

Save Connection copies the ordered route into a separate saved list. Later
edits to the live route do not change that copy.

## Native evidence

Read-only Ghidra checks on 2026-11-04 establish project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base 0x08048000 and
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis is idle/analyzed with 6710 functions. Reads report saved revision
1792877132011:770c9b27:3 without unsaved changes. Manager status/instances respond;
doctor still reports its known basename/qualified-program mismatch. Exact MCP
project, open-program and Program Information responses establish the identity.
No binary execution, symbol mutation or annotation was performed.

| Function | Address | Observed contract |
| --- | --- | --- |
| WorldMapInterface::SaveConnectionClick | 0x08082630 | Resolve the map owner, call SaveCurrentConnection, then register the caption "Connection saved". There is no connected-state guard, resource read or sound call. |
| WorldMapInterface::SaveCurrentConnection | 0x08082500 | Delete the previous saved-list data, empty it, then copy every connection hop in order into separately allocated 24-byte address buffers. Localhost is included. No filesystem/save call occurs. |
| EclRegisterCaptionChange | 0x08178780 | Call the timed overload with strlen(text) * 50 ms and the supplied callback. |

Native stores the route snapshot in the map owner. Standalone persists it in
SessionState::savedRoute. This deliberate lifetime/storage choice does not
establish native save-file compatibility.

<a id="pack-and-host-mapping"></a>

## Standalone behavior

The [expanded view](../content/runtime.md#expanded-map) requests a checked copy
of the full route, including localhost. The caption is prepared before
publication. This action keeps the current connection and writes no profile
file. A later normal save persists the copied route.

## Verification boundary

The expanded-map and Desktop handoff checks exercise route order,
replacement, localhost-only routes and display feedback. They use synthetic
resources and do not establish native visual or physical-input parity.
