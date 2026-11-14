# Map label placement

M11b1b1 adapts the source's WorldMapLayout owner before the expanded-map renderer
and controls. It supplies geometry and collision layout, not a game rule or screen.

## Identity and source

Fresh read-only Ghidra project Uplink at /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86; x86:LE:32:default/gcc, base 0x08048000, 6,710 functions,
analyzed and idle. Imported options and freshly hashed disk input agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances and doctor were checked. Doctor retains its known qualified-name mismatch;
MCP project/program metadata identify the exact open program, PID 9614. No Ghidra
annotation or native execution was performed.

The clean ScummVM source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
[Three hashes](../source-revisions/2026-11-04-map-label-layout.json) match the
original working-tree inventory. The adapted .cpp/.h retain source notices.
Standard containers/SDL rectangles, an owned UI RNG and injected time replace
Common/OSystem services. No test framework, font service or game owner is copied.

## Recovered mechanics

| Qualified Linux anchor | Address | Adopted contract |
| --- | --- | --- |
| WorldMapInterfaceLabel::SetLabelPosition / CalculatePossibleLabelPositions | 0x08087510 / 0x08087700 | Eight ordered placements; keep only rectangles fully contained by map bounds. |
| WorldMapInterfaceLabel::GetExtent / CalculateWidth | 0x080873c0 / 0x08087e40 | Fixed height 13 and externally measured caption width. |
| WorldMapInterfaceObject::GetExtent | 0x08088530 | Fixed 7x7 marker extent. |
| WorldMapObjectiveFunction::AddRect / SubRect / GetCost | 0x08088790 / 0x08088560 / 0x08087400 | Clip occupancy to map bounds; adding count n adds n when n>1; removal reverses it. |
| WorldMapLayout::AddLocation / ResetLayoutParameters | 0x080883d0 / 0x080879a0 | Ordinary additions invalidate completion/start; temporary additions preserve them. |
| WorldMapLayout::StartLayout | 0x080888e0 | Randomize labels, add labels then 7x7 markers and 21x21 exclusion rectangles; temperature 10/log(3). |
| WorldMapLayout::PartialLayoutLabels | 0x08088a60 | Up to 20 proposals, weighted-cost acceptance, bounded rounds and 10 percent cooling. |
| WorldMapLayout::FullLayoutLabels | 0x08088c60 | Stop on completion or elapsed >=1500ms; partial work remains available. |
| WorldMapLayout::ResetTemp / DeleteLocationsTemp | 0x08087410 / 0x08087820 | ResetTemp is empty; deletion removes temporary object/label pairs without repairing objective occupancy. |
| NumberGenerator::RandomNumber / RandomUniformNumber | 0x08143e80 / 0x08143e60 | Native libc rand, scaled index and uniform samples. Standalone uses an independent UI sequence. |

For base x,y and width w, candidates are top-left offsets:
(-w/2,-14), (-w/2,7), (7,7), (8,0), (7,-12), (-w,-12), (-w-2,0), (-w,7).
The integer half truncates. Marker exclusion starts at base-7 with extent 21.
For coverage count n, the cell contributes n(n+1)/2-1 when n>0, otherwise zero.
The marker and its own exclusion region therefore have a nonzero baseline cost;
completion does not promise a zero-cost or globally optimal placement.

Each proposal removes a label, selects another fitting candidate and adds it back.
Improved cost is accepted. Otherwise a float uniform sample <=1-exp(exponent)
rejects and restores the preceding label; exponent is -delta/temperature clamped
to -700..700. After each batch, a round ends at 5*N improvements or 10*N attempted
slots, where N is the current location count. Cost zero, no improvements or
round>20 marks completion.
Temperature cools even at completion. No-candidate entries safely skip proposals.

Disassembly confirms float cost/delta stores, a float uniform sample before the
comparison, a double exponent passed to exp, and a float temperature store after
wider division/cooling. StartLayout calls log(3.0), divides without an intermediate
float log store at 0x080889ec..0x080889f4, then stores temperature. Full layout uses
truncating FISTP for its starting accurate time and rejects elapsed >=1500.
The standalone follows source wrapping uint32 UI time through an injected clock;
the deadline is checked between batches and may be exceeded by the current batch.
Native long-uptime clock-wrap behavior is not established. Temporary label/object
destructors at 0x08087bc0/0x08087c00/0x08087c30 and
0x08087b30/0x08087b60/0x08087b90 only free owned captions/IPs; they do not repair
objective occupancy during DeleteLocationsTemp.

## Standalone boundary and deliberate differences

[WorldMapLayout](../../src/ui/world_map_layout.h) stores only stable identities,
base points, fitting rectangles and transient solver data. Width zero or no fit
omits a label; the location remains available for its marker. Invalid/duplicate
identities, negative widths and bounds outside the existing image budget reject.
Coordinate clipping uses wide intermediates, occupancy uses uint32 and total cost
uses int64; source uint16/signed-cost overflow is not preserved. The occupancy
allocation happens during construction, so bounded updates allocate nothing.

An explicitly supplied seed owns an mt19937. Indices use modulo; uniform samples
use 31 bits divided by 2^31, then a float store. This differs from both native
libc rand and source Common::RandomSource. Exact random choices/native layouts
are not claimed. No session RNG, Lua or system-clock singleton is touched.
Full-layout timeout retains the current placement and subsequent updates continue.

Temporary occupancy addition/removal follows the source correction. It preserves
completed known labels and completion state while updating actual cost/energy;
an active layout may still optimize all labels. New permanent entries restart
the objective. Native deletion leaves counts for temporary entries that participated
in that objective; these stale counts are not reproduced.
Empty/oversized labels never index a zero-length candidate array.

The solver does not choose visible hosts, resolve/localize names, truncate UTF-8,
draw labels/markers/hover or own controls. Those remain the selected consumer's
work. The default height is the recovered fixed 13 pixels; alternate-font visual
acceptance remains pending. No behavior, host, catalog, schema or pack bytes change.
Base/runtime v35 and gameplay/save identity stay fixed.

## Checks

world-map-layout-contract uses authored points and measured widths, without a
display or retail inputs. It independently recomputes the complete overlap cost,
checks all eight candidates and exact edge containment, exercises omission and
extreme-coordinate safety, reduces a crowded layout, verifies seeded copies and
termination, and checks temporary updates during/after annealing. Fake-clock
checks prove one-batch timeout continuation and exact 1500ms wraparound rejection.
Rejected input must retain both placement and future UI random choices.
Exact local builds/check counts are recorded in [historical slice log](../STATUS.md#historical-checks).
