# Tutorial button hints

The tutorial's flashing Hardware button is a halo outside its bounds. Lua
selects the target when it publishes the lesson. C++ binds the target to the
current control and draws the halo behind the screen's controls.

## Native evidence

Ghidra 12.2 with MCP 7.0 read the analyzed `/Linux/uplink.bin.x86` in
`/Users/alex/Uplink.gpr`. Language is x86:LE:32:default, compiler gcc, image base
`0x08048000` and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The manager reports the program basename and MCP confirms the exact open path.
The evidence comes from read-only decompilation and the chapter transition ledger.

| Native function | Address | Observed behavior |
| --- | --- | --- |
| `Tutorial::RunTutorial1` | `080e14f0` | Lesson 1.3 highlights `hud_hardware` and disables Next. Entering 1.4 removes that highlight. Welcome and completion target `tutorial_text <pid>`. |
| `EclSuperHighlight` | `08179840` | Requires an existing named button and coalesces duplicates. Registers an expanded rectangle with null mouse callbacks and sends it behind the controls. |
| `opengl_initialise` | `08051970` | Registers `superhighlight_draw` with border width 3. |
| `superhighlight_draw` | `080539a0` | Fades from black on the outer edge to `(p,p,p/2)` on the inner edge with alpha 0.85. A shared deadline resets to current time plus 2000 ms after expiry. The intensity peaks halfway through the cycle. |
| `EclUpdateSuperHighlights` | `08178980` | Updates the halo's position from the live target and removes it when that target is missing. |
| `EclRemoveButton` | `081790e0` | Removes a registered button's highlight. |
| `Tutorial::RunMenu` | `080dfc50` | Clears highlights on entry to the menu. |
| `Tutorial::CloseClick` | `080e31d0` | Removes the task. The native removal path can leave highlights on other surviving controls. |

The remaining chapter-one hint entries are Memory (1.7), Status (1.9), Finance
(1.12), Compose (1.14), Software (1.15), date and location (1.16), four speed
buttons (1.17), first task priority (1.18), open map (1.19), close map (1.21),
first welcome mail (1.22), first Uplink mission (1.25) and mission Close (1.27).
The generic mail branch leaves the notification unhighlighted. These are
entry effects. The following lessons remove or replace the previous targets.
See [the chapter transition ledger](tutorial-transitions.md).

## Standalone mapping

The selected `org.hackerelite.base:tutorial.progression` provider calls
`hint(target)` after `lesson(...)` in the same `advance` invocation. Each
outcome carries a complete list of up to eight distinct semantic targets.
The VM result token, observations and objective completion predicates keep
their existing shapes. Hints live with the transient lesson. Invalid targets,
duplicate hints and script failures reject publication through the existing
staged outcome boundary. See [the pack contract](../CONTENT_PACKS.md#tutorial-progression-chapter-1).

`TutorialDaemon` resolves the typed targets to the current button instances.
Missing targets leave that lesson without the corresponding halo. Detached
controls contribute no geometry. A different instance registered under the
same name cannot inherit the halo. Positions and sizes come from live bounds,
including movement and localized layout. Skip, close and task retirement release that task's hints.
Other tasks keep their own hints. Desktop coalesces coincident bounds and draws
the halos behind its controls with SDL geometry. This keeps halo geometry out
of hit testing. The C++ clock advances during pause, and the bevel and blend
are checked on SDL renderers. Native OpenGL rasterization remains unverified.

The first task priority and mission Close targets resolve once the corresponding
views exist. Their current requests have no visible target. The custom Finance
pack chooses `finance` through the same API. The new binding is
`tutorial-progression-v2` in base 0.98.0 and runtime v98. At landing, the
compatibility check rejected older gameplay identities. The
[current save policy](../CONTENT_PACKS.md#saves-and-compatibility) allows them.

Source comparison verified ScummVM HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` and all 153 captured file hashes.
The implementation uses Ghidra findings and the existing standalone controls.
