# Portable task arithmetic

## Native basis, 2026-11-10

The standalone baseline is 4f02f0d. Fresh read-only MCP metadata, Program
Information and analysis status verify `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, analyzed with
6710 functions and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances show the ready Uplink GUI; doctor's known basename/path
mismatch does not prevent exact-path reads. No Ghidra mutation or retail process
execution occurred. The source CPU display was compared
[read-only](../source-revisions/2026-11-10-task-arithmetic.json); it supplies no
task scheduler or numeric implementation to import.

Fresh decompilation and full disassembly of SvbCycle 0x0817b060,
SvbChangePriority 0x0817b150, SvbCompensatePriorities 0x0817b380,
SvbCalculatePriorities_Remove 0x0817b4b0 and Add 0x0817b590 refine
[T1b](tutorial-task-lifecycle.md). Names/algebra alone hide intermediate rounding.

## Evaluation and storage ledger

`E` below is one x87 arithmetic operation at a 64-bit significand with
nearest-even rounding. `D` is an explicit binary64 store. Values reloaded from
those stores are exact extended inputs. This is the implemented numeric profile;
the ambient control word has not been observed in a running retail process.
It must not be presented as measured native runtime parity. The conversion
sequence explicitly changes rounding toward zero and restores the old control
word. A program instruction search finds 700 FLDCW instructions in 350 adjacent
pairs, at most 12 bytes apart, and no FINIT/FNINIT. That static observation does
not establish what a dynamically linked library may do to the ambient mode.

| Native path | Ordered operations and boundaries |
| --- | --- |
| Cycle, 0x0817b086..d4 | FILD signed work; E(work * priority); E(product + old accumulator). FST stores D(total) without popping the live intermediate. Compare live total > 1. If eligible, truncate E(total - 1) toward zero to signed 32 bits and add one. Tick runs once. Reload the stored accumulator, subtract the integer count, then D(remainder). |
| Change, 0x0817b1ac..e9 / 0x0817b2bb..e9 | Compare E(delta + old priority) with 1 and 0. Clamp only outside those limits. The unclamped priority stores D(sum), with actual delta equal to the original double parameter. Upper clamp stores D(E(1 - old priority)) as actual delta; lower clamp stores D(E(0 - old priority)). Subtraction preserves positive zero when the old priority is positive zero. |
| Redistribution, 0x0817b261..84 | First E(actual delta * other priority). Separately E(N / (N-1)) from integer loads, negate that ratio, then E(negative ratio * first product). Store D(delta), then call Change without further redistribution. The decompiler's left-associated factor * delta * priority is not this evaluation order. |
| Add, 0x0817b5ba..c6 / 0x0817b600..12 | Compute D(E(1/N)) once. Each old task gets D(E(-stored share * old priority)) through Change without redistribution. The new zero-priority task gets the stored share. Then compensate. |
| Remove, 0x0817b4f0..503 / 0x0817b534..47 | Compute D(E((N+1)/N)) once for N survivors. Each delta is D(E(E(removed priority * current priority) * stored ratio)); apply Change without redistribution, then compensate. |
| Compensate, 0x0817b3cf..444 | Sum in list order, D(E(sum + priority)) at every iteration. Store deficit D(E(1 - sum)); only deficit > stored double 0.05 runs one correction pass. Each delta is D(E(deficit * priority)), followed by Change without redistribution. It is not normalization. |

In particular, with work 1, priority 2^-63 and old accumulator 1, the live
extended total is greater than 1 while its binary64 store is exactly 1. The
recovered sequence dispatches one unit and leaves zero. Comparing the stored
double would delay that dispatch. Tests preserve that distinction without
running Tutorial once per work unit. Native invalid integer conversion/overflow
is not a useful gameplay contract; the standalone helper rejects out-of-range
conversions. The upcoming task owner must validate its supported work domain.

## Implementation decision

[ExtendedFloat](../../src/math/extended_float.h) is a finite numeric value with
addition, subtraction, multiplication, division, negation and numeric ordering.
Each arithmetic operation rounds to a 64-bit significand. fromDouble/fromInteger
are exact promotions; toDouble is a nearest-even binary64 store; truncate is a
signed-32 conversion toward zero. Signed zero and gradual underflow remain
supported. Nonfinite input/results, division by zero and unrepresentable stores/
conversions throw. Numeric ordering treats signed zeros as equivalent. Read-only
bits expose the significand and sign/exponent fields, with no padded-memory or
native-pointer serialization contract.

The implementation uses [Berkeley SoftFloat Release 3e](https://www.jhauser.us/arithmetic/SoftFloat.html).
The official archive's SHA-256 is
`21130ce885d35c1fe73fc1e1bf2244178167e05c6747cad5f450cc991714c746`, pinned in
[SoftFloat.cmake](../../cmake/SoftFloat.cmake). The static C11 subset uses 43
source/support files, 8086 specialization, standard 64-bit integer operations
and no compiler int128/intrinsic helpers. The project platform header follows
[upstream source guidance](https://www.jhauser.us/arithmetic/SoftFloat-3/doc/SoftFloat-source.html):
derive target byte order, keep the FAST_INT64 declaration consistent and use
per-thread state. C++ extern TLS declarations use constinit to match constant
C TLS initializers without requiring nonexistent C++ initialization wrappers.
MSVC's C declaration uses __declspec(thread); other C compilers use _Thread_local.
No upstream source is patched.

Arithmetic and conversion select the documented software rounding/precision and
clear their private thread's exception flags. Hardware FPU state stays untouched.
The [upstream interface](https://www.jhauser.us/arithmetic/SoftFloat-3/doc/SoftFloat.html)
documents extended precision and mode variables. The existing GCC 12,
Clang/AppleClang 15 and MSVC 19.36 floors, CMake 3.28 and C11/C++20 remain fixed.
Installation preserves COPYING.txt as SoftFloat-LICENSE.txt in shared and macOS
bundle license paths. The original copyright/redistribution terms remain intact.

This helper contains no task allocation, work eligibility, deficit threshold,
clock or registry policy. It is not a new Lua host and does not execute from the
game loop yet. T3a2 will define selected Lua policy and bounded arithmetic bindings
using this ledger. T3a3 will implement shared ownership/dispatch/CPU controls.
T3a is still incomplete; the live Tutorial launcher remains unavailable.

## Verification and limits

[The contract](../../tests/extended_float.py) uses only Python's standard library
to generate exact Fraction references, rounding each operation explicitly. Five
hundred arithmetic triples check full binary80 bits and binary64 stores for
add/subtract/multiply/divide and separate multiply/add, plus ordering. 505
work cases check the recovered live comparison, stored total,
truncated count and post-Tick remainder. Fixed boundaries cover ties-to-even,
early double rounding, signed zeros, extended overflow/gradual underflow,
binary64 subnormal storage and conversion range errors,
host-rounding independence, signaling-NaN rejection without hardware exceptions
and four concurrent arithmetic threads.

On supported x86 GCC/Clang hosts the C++ test separately executes hardware x87
arithmetic under control word 0x037f and compares its full result bits with the
rational reference. Native long double is used only inside that test oracle,
with its format asserted, never as the production implementation. The hardware
oracle passes on this Intel macOS/AppleClang host. This is independently compiled
hardware arithmetic, not execution of the retail game or recovered machine code.

The focused driver, full build, populated offline configure/rebuild, relevant
regressions and install checks pass locally. A retained pre-slice v96 save still
loads at generation 1 without changing file hashes/mtimes. Base 0.96.0/runtime
v96, all seven providers and resolved gameplay SHA-256 stay unchanged. No Lua
numeric patch, binding, schema, saved field or wire format changes in T3a1.
The Linux/GCC and Windows/MSVC jobs are configured, not executed evidence for
this change. No live scheduling, native FPU-mode measurement, other native-build
equivalence, visual/audio or persistent recurring-gameplay acceptance is claimed.

## Binary32 storage for Password Breaker

T8a1 adds ExtendedFloat::toFloat through direct extF80_to_f32, using the same
finite-value, nearest-even, per-thread software-mode contract. It supports signed
zero and gradual underflow and rejects unrepresentable overflow. It does not
convert through toDouble or alter the original value after a failed store.
[Password Breaker's ledger](password-breaker.md#numeric-and-rng-ledger) identifies
its binary32 accumulation stores and still-live final x87 value.

The pinned 3e subset now includes extF80_to_f32, s_roundPackToF32,
s_shiftRightJam32 and 8086/s_commonNaNToF32UI, for 47 unmodified C sources.
No dependency version, platform/compiler floor, Lua binding, gameplay identity or
saved format changes. The future rule must explicitly expose/version a numeric
host; this C++ method does not add one silently.

The existing exact-rational driver adds 590 binary32 sum/store cases, covering
normal and subnormal ranges, midpoint sides, even/odd ties and overflow. The x87
oracle independently uses FLDT/FSTPS under control word 0x037f. Fixed checks
cover a double-rounding counterexample, signed zero, gradual underflow,
rejection/source preservation, hardware-rounding independence and thread-local
mode/flag isolation. [historical slice log](../STATUS.md#historical-checks) records checks and platforms. This validates
the numeric profile, not the retail process's ambient mode, libc RNG or gameplay.
