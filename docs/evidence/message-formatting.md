# Typed message formatting

M4c1 implements an independent C++ formatter and installed developer probe.
Its strings are original test content. No native rule, caption, retail input,
script entry or saved state was recovered or changed. Catalogs remain plain;
M4c2 will connect formatting to the resolved owner/provider/locale selection.

## Library and build decision

Checked the official [ICU 79.1 release](https://github.com/unicode-org/icu/releases/tag/release-79.1),
[build guidance](https://unicode-org.github.io/icu/userguide/icu4c/build.html),
[message guide](https://unicode-org.github.io/icu/userguide/format_parse/messages/)
and [stable C++ MessageFormat API](https://unicode-org.github.io/icu-docs/apidoc/released/icu4c/classMessageFormat.html)
on 2026-11-02. ICU supplies named arguments and language-specific cardinal/ordinal
rules without an engine-defined interpolation grammar. The same library offers
Unicode services for later slices; those services are not implemented by this
checkpoint. MessageFormat 2 remains outside this versioned contract.

[ICU.cmake](../../cmake/ICU.cmake) pins the release source archive:
`https://github.com/unicode-org/icu/releases/download/release-79.1/icu4c-79.1-sources.tgz`,
SHA-256 `06fa63ecb521048f8082f12ad988f6b678d90cbd88aafce24cbc94902b191d99`.
The included `source/data/in/icudt79l.dat` is 33,558,160 bytes, SHA-256
`208a8392975e81a351fd9e3759f7a2c7a5659c97ef258c7a7435e2d9c31a61ce`.
CMake verifies both pins; runtime size/CRC-32 `45c22bb2` detects damaged installed
data before ICU reads it. CRC is not an authentication boundary. The file is
trusted engine data, never a replaceable content-pack resource.

ICU documents Autoconf/GNU make on Unix and MSBuild on Windows. Its source requires
C++17; this project remains C++20. The 79.1 Windows properties support VS 2022,
but the supplied common/i18n projects build DLLs with the dynamic CRT by default.
We use a project-owned CMake adapter for static common/i18n plus upstream stub
data, consuming the same `sources.txt` lists as ICU's Makefiles. No source patch,
parallel hand-maintained file list, MSYS installation or system ICU fallback.
This is our adapter, not an upstream-supported CMake build. OS/toolchain evidence
must accompany it; configured CI alone does not validate Windows static linking.

ICU file I/O and dynamic loading are disabled, with UTF-8 as its implicit charset.
Only the explicit data owner initializes ICU. Private implementation macros match
the library components; internal deprecation attributes are disabled as in ICU's
Windows project because upstream still calls compatibility APIs. The wrapper
hides draft APIs. The static targets retain the project's MSVC `/MT[d]` contract.
The supplied data is little-endian; configuration rejects big-endian targets.
No compiler, CMake, Ninja or deployment minimum changed.

The full upstream `LICENSE`, including third-party notices and data attribution,
installs as `share/licenses/hacker-elite/ICU-LICENSE.txt`. The data installs under
`share/hacker-elite/icu`. The application does not yet link this formatter, so its
separate macOS bundle does not acquire an ICU runtime/data requirement.

## Ownership and supported contract

[IcuData](../../src/i18n/icu_data.h) and [Message](../../src/i18n/message.h) expose
standard C++ types only.
Data is copied into 16-byte-aligned storage. Messages retain its owner; ICU
cleanup runs before the final buffer is destroyed. Only one independent runtime
may be active. Owner/message copies share it. Each compiled message serializes
formatting because ICU may cache internal state. Results own UTF-8 bytes and
no input file is consulted after compilation.

[CONTENT_PACKS.md](../content/catalogs.md#m4c1-formatter-boundary) defines the supported
syntax, argument types, limits and the remaining catalog integration. The wrapper
uses ICU's parsed parts to check every referenced argument and branch. It rejects
undeclared/unused names, positional arguments, incompatible types and unsupported
formats before returning a compiled value. A call requires exact names/types.
String arguments are literal, not recursively parsed patterns. Explicit locales
select ICU data; the host locale and `ICU_DATA` environment are not fallbacks.
Unknown languages fail; ICU's own regional data inheritance remains available.

## Verification boundary

[message_contract.cpp](../../tests/message_contract.cpp) checks signature/type
errors, invalid UTF-8/NUL, unsupported/malformed/unselected branches, numeric and
output limits, copied ownership, concurrent readers and cleanup/reinitialization.
[message_probe.py](../../tests/message_probe.py) uses the real CLI with named
reordering, combining/emoji/non-Latin strings, English/French/Russian/Arabic
plural categories, English ordinals, offsets/select nesting, French/German
numbers, quoting, literal argument values and corrupt/missing data. It sets an
absent `ICU_DATA` and C host locale so they cannot supply the selected resources.
Installed tests repeat these groups outside the checkout, with explicit data.

[historical slice log](../STATUS.md#historical-checks) records actual builds, sanitizers, offline/install
checks and platform limits. These checks establish formatting and ownership.
They do not establish translated catalog compatibility, native strings, UI
shaping/bidi/font fallback, Unicode editing/reveal or original-game parity.
