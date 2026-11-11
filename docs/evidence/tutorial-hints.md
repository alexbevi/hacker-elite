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

The first task priority target resolves to the live CPU row in T3a3b1.
Mission Close binds to the T4 pane. Its halo is covered by the opaque panel
under the recovered rendering order. [Mission evidence](mission-details.md#mission-close-hint)
records the draw-order inference and the standalone check. The custom Finance
pack chooses `finance` through the same API. The new binding is
`tutorial-progression-v2` in base 0.98.0 and runtime v98. At landing, the
compatibility check rejected older gameplay identities. The
[current save policy](../CONTENT_PACKS.md#saves-and-compatibility) allows them.

The corrected v99 Tutorial binding is `tutorial-progression-v3`. It passes the
first mail sender reference and retains these hint operations unchanged. v1/v2
feature requirements retire. [Sender evidence](tutorial-chapter-one.md#sender-mapping-correction)
records the native field layout and default/custom checks.

Source comparison verified ScummVM HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` and all 153 captured file hashes.
The implementation uses Ghidra findings and the existing standalone controls.

## Expanded map Close

Fresh reads from the same analyzed Linux program confirm that
`Tutorial::RunTutorial1` at `0x080e14f0` reveals the existing “Click the close
button” caption over 3000 ms in step 21 and calls
`EclSuperHighlight("worldmap_close")`. The completion query at `0x080ddd40`
waits for compact mode. Step 22 clears the highlight.

`WorldMapInterface::CreateWorldMapInterface_Large` at `0x08083520` registers
the captionless 13×13 Close icon immediately to the right of Connect and gives
it the tooltip “Close the World Map screen.” `CloseClick` at `0x08086ba0`
returns to compact mode and plays the close cue. The separate Cancel button
has the full caption “Cancel” and uses `CancelClick` at `0x08086be0` for
route changes and context-dependent closing.

`button_draw` at `0x08054490` uses the measured text width for centering and
the whole button for the scissor. The retail macOS Dungeon font at 7 pt measures
“Cancel” as 29 px, with the last glyph at offset 29. The previous standalone
scissor stopped before that glyph. ExpandedMap now clips to the button bounds.
The existing Lua target `close-map` maps to `worldmap_close` in TutorialDaemon.

With Links underneath the map, reserved row clears cover most of the Close
halo. Its sides remain visible through the one-pixel row gaps. The restored
welcome page leaves its top visible. [T5a evidence](tutorial-chapter-one.md#map-close-visibility)
records the fresh native draw-order inference and checks for both routes.
