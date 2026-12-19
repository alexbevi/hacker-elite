# Bounded Lua contexts

M5a implements the per-owner [ScriptProgram](../../src/scripts/program.h) and a
standalone probe. It adds no game rule, pack behavior declaration, UI callback or
save format. This is a mechanism slice; native help recovery and default/custom
provider checks remain M5b/M5c.

## Selected build

[Lua 5.5.1](https://www.lua.org/download.html) is the current official release
checked on 2026-11-03. [Lua.cmake](../../cmake/Lua.cmake) pins the official archive
and SHA-256 `1c4b4068d67061f2a2231ad2b5422e77acea1487ea9890f6320af614f4373dce`.
The downloaded bytes matched. CMake builds the core and selected libraries as
static C11, using upstream's default 64-bit integer/double configuration checked
at compilation. No interpreter executable, standalone compiler, dynamic loader,
IO, OS, package, coroutine or debug library is built. Linux links the system math
library. Existing compiler/CMake floors and the MSVC static CRT remain unchanged.
There is no system-Lua fallback or Lua installation prerequisite. Cancellation
uses a shared `atomic_bool` to retain the existing libc++ floor;
[upstream status](https://libcxx.llvm.org/Status/Cxx20.html) lists stop-token support
as complete only in LLVM 20. The flag is one-way: request with `store(true)` and
do not reset it.

The [official bug list](https://www.lua.org/bugs.html) identified two reachable
numeric issues. We reproduced NaN loop entry and loss of negative zero before
applying the upstream fixes linked in [Lua notices](../../LICENSES/Lua-NOTICES.txt).
[The patch script](../../cmake/patches/Lua551Numeric.cmake) checks original and
resulting file hashes, applies only those edits, and accepts an already-patched
file without rewriting it. Fresh/idempotent patching and changed-source rejection
are checked locally. Regression cases cover NaN start/limit values with both
step directions and signed-zero subtraction. The published GC-parameter and
coroutine-close reproducers require facilities absent from this context. Review
those issues again before expanding libraries or changing collector parameters.
The release README contains the full MIT notice; it and the patch notices install
beside the probe and inside the macOS bundle's license directory.

## Execution and ownership

Each ScriptProgram owns one independent VM, globals, library tables and exports.
A source chunk returns a table of named functions; raw export lookup ignores
metamethods. Host calls are disabled during module initialization. Calls are
synchronous on the owning thread; reentry into the same program is rejected.
Callbacks borrow arguments only for their call and return an owned value.
No Lua state, stack index or userdata enters the binding interface; scripts
receive no C++ object pointers.

[The C bridge](../../src/scripts/detail/context.c) contains all error-capable Lua
API operations inside protected calls, including initialization, argument/result
conversion and host-result allocation. C++ callbacks never call Lua. They return
success/failure only after destructors unwind; the C bridge then raises Lua errors.
The [manual's error model](https://www.lua.org/manual/5.5/manual.html#4.4) explains
why this separation matters for a C-built Lua library's long jumps.

An export takes up to 16 primitive arguments and returns exactly one primitive:
nil, boolean, signed 64-bit integer, finite double or a byte string up to 65,536
bytes. Host bindings declare exact argument/result kinds and arity; there is no
implicit string/number or integer/double coercion. The transport preserves NUL
and non-ASCII bytes. Actual host operations must validate UTF-8/qualified IDs or
external encodings where their semantics require them. UI text remains catalog-
owned; Lua string/UTF-8 library indices are not grapheme editing/reveal positions.

External Lua input is source text limited to 1 MiB. The internal compiled chunk
path used by ContentSet is described in the [activation contract](../content/runtime.md#implemented-m5b2-selection-and-activation).
There are at most 128
host bindings, named with 1..64-byte ASCII identifiers. The source diagnostic name
has 1..256 bytes without NUL/line breaks. Default per-context/per-call limits are:

| Resource | Default | Configurable range |
| --- | --- | --- |
| Lua-accounted live heap per VM | 8 MiB | 256 KiB..64 MiB |
| VM instructions | 100,000 per initialization/export invocation | 1..10,000,000 |
| Host calls | 256 per invocation | 1..65,536 |

Direct source loading accounts for compilation and libraries in one VM.
Provider activation gives compilation and execution separate VM heap budgets
of the declared size. The retained chunk has its own byte cap of that same size.

The allocator handles new-object type tags, successful reallocations and Lua's
required shrink behavior. Any limit denial is fatal even if Lua's GC retry could
recover space. Instruction/cancellation checks run at every VM instruction and
host-call boundaries. `cancel()` is owner-thread-only and defers destruction
until an active call returns; external callers can request cancellation by setting
a retained shared atomic flag.
A Lua/host/limit/cancellation failure closes the VM. Later invocations reject it;
there is no retry or default-provider fallback. Caller preflight errors leave it
untouched. A failed VM is discarded; previously applied host effects are not
rolled back. Compound state changes need staged domain operations when those land.

The heap cap counts Lua allocation requests, not process RSS, host-owned C++
objects or allocator overhead. Compilation, GC, standard-library C work and trusted
host callbacks are outside VM instruction counting. These limits are not a hard
wall-clock deadline or process isolation; host operations must bound their work.

Base, math, string, table and UTF-8 libraries are opened privately. The wrapper
removes loading/filesystem/output/GC controls, metatable access, protected calls,
math RNG and bytecode dumping; pattern matching is omitted because a VM hook
cannot interrupt its C matcher. Removing script protected calls and metatable
creation also prevents catching quota failures or installing Lua finalizers.
The precise deny lists are in the C bridge and tested. Time/RNG and game commands
must come through future validated host operations. Lua hash seed is fixed at zero;
`pairs` order remains unspecified and must not establish gameplay event order.

## Checks and remaining integration

```sh
cmake --build --preset dev
ctest --preset dev -R '^script-|^window-lifecycle$'
```

The contract executable exercises isolated globals/libraries, all primitive kinds,
integer limits, source-only loading, signed zero/NaN regressions, load/invoke heap
and instruction failures, typed host rejection, callback destructor cleanup,
allocation failure after callback return, cancellation-flag lifetime, reentry and terminal
failure behavior. The probe checks relocated Unicode paths, strict typed JSON,
integer precision, source/argument bounds and useful error context without assets.

Dev, Release and ASan/UBSan checks run locally on Intel macOS; the existing CI
matrix configures the same tests and an installed-probe check for all three OSes.
Other platforms/minimum toolchains and full gameplay remain untested. The app
continues to use the static catalog preview. M5b must resolve declarations and
fingerprints from an immutable content snapshot, including this Lua release/
patch contract. M5c must prove default/custom help, timing and owner cancellation
through the real UI before M5 is complete.
