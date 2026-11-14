# Native login string inventory

M4d1 adds the first text-only `org.hackerelite.base` catalog. The [machine-readable
inventory](login-strings.json) records 23 message IDs, original literals, addresses,
references and exclusions. English wording comes from the GPL ScummVM Uplink
source and was checked against the native executable. `en-xa` is authored layout
test text. M4d2 adds three raster-derived panel labels and connects the catalog
to the [static preview](catalog-login-preview.md). No login action, timer, profile
operation or Lua provider migrated.

## Verified reference

Read-only Ghidra checks on 2026-11-02 used project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, image base `0x08048000`.
Program Information's imported SHA-256 and the current executable bytes both
matched `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis was complete with 6,710 functions. Function bundles reported saved
revision `1792877132011:770c9b27:3`, without unsaved changes. PID 9614 had this
Uplink database open. Manager `doctor` still reports a basename/path mismatch;
the responding MCP project and exact program path were verified independently.
No repair, annotation, naming/type transfer or Ghidra mutation was needed.

Source input is ScummVM Uplink at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
The inventory pins `interfaces/login.cpp` and `message_box.cpp` hashes. Login
still matches the initial snapshot. The message-box file adds a source-specific
save-error helper and makes showYesNo return success; its shared Close/Yes/No
wording is unchanged. The full diff was reviewed and recorded in the
[dated source revision](../source-revisions/2026-11-02-login-strings.json).
No implementation or new save/reload text was adopted here. The source checkout
remained unchanged during this work. These observations cover this Linux retail
build, not demos or Windows/macOS executable behavior.

| Native function | Text contract checked |
| --- | --- |
| `LoginInterface::Create` `0x080eb6f0` | Registers sidebar captions/tooltips, credential tooltips, Proceed, initial help, roster heading and version. The network +0x38 == 1 branch adds unsupported dumb-client controls. |
| `LoginInterface::CreateExistingGames` `0x080eb560` | Roster captions come from agent data; the shared tooltip is `Log in as this Agent`. `username %d` is the control identifier. |
| `LoginInterface::RetireAgentClick` `0x080eb300` | Both dialogs use title Retire. Confirmation/rejection formats contain one `%s` for the Name field, copied with a 255-byte/NUL bound before the membership check. |
| `create_msgbox` `0x08052570` | Shared Close caption and Close-the-message-box tooltip. Title/body arrive from the caller. |
| `create_yesnomsgbox` `0x08052280` | Shared Yes/No captions and tooltips, plus the title's dismissal tooltip. |
| `LoginInterface::UserNameClick` `0x080ea9a0` | Copies the row caption into Name animation and literal `PASSWORD` into the masked Code animation. Neither is catalog-owned prose. |
| `EclRegisterCaptionChange` `0x08178780` | Default overload forwards `strlen(target) * 50` as duration. The 122-byte initial help therefore requests 6,100 ms in this build. |

Decompiler control flow established the callers/roles; disassembly confirmed
literal-pointer arguments and string references. ReadMemory checked 28 NUL-
terminated literals, including Exit, Yes and No, which defined-string search
omitted. Disassembly supplied their pointers without relying on string definitions
or compiler-pooling assumptions. The optional ELF check
below independently validates 25 message/datum mappings, including the shared
Retire literal under two semantic IDs, reference version and empty sentinel.

## Catalog mapping

All IDs below are qualified by `org.hackerelite.base:`. The JSON inventory lists
each literal address and bounded native references.

| IDs | Use |
| --- | --- |
| `login.new-user.label`, `login.new-user.tooltip` | Shared New User icon/label tooltip and the sidebar caption. |
| `login.retire.label`, `login.retire.icon-tooltip`, `login.retire.label-tooltip` | Preserve the native plural agents for the icon and singular an agent for the label. |
| `login.options.label`, `login.options.tooltip`, `login.exit.label`, `login.exit.tooltip` | Sidebar labels and shared icon/label tooltips. |
| `login.username.tooltip`, `login.password.tooltip` | Credential-field descriptions; input values remain separate. |
| `login.proceed.label`, `login.proceed.tooltip` | Native caption/tooltip; the retail bitmap also contains Proceed. |
| `login.help.body` | One whole message preserving the native two English LF breaks. |
| `login.roster.title`, `login.roster.agent-tooltip` | Roster heading and row tooltip, separate from actual agent names. |
| `login.retire.title`, `login.retire.confirm`, `login.retire.impossible` | Separate dialog title and named-argument bodies. |
| `ui.messagebox.close`, `ui.messagebox.close-tooltip`, `ui.messagebox.yes`, `ui.messagebox.no` | Shared dialog responses/dismissal tooltip. |

The two prompts map `%s` to typed `{agent}`. ICU doubled apostrophes preserve
the native quotes: `''{agent}''`. A caller value containing an apostrophe, braces
or `%s` remains literal data. Retire's sidebar label and dialog title keep separate
semantic IDs despite sharing one native literal. The pack uses the existing
`catalogs-v1`/`messageformat-v1` schema, default `en` and authored `en-xa` entries.
Version `0.1.0` identifies the pack release, not the native footer or host API.

The recovered initial-help trigger maps to the planned behavior
`org.hackerelite.base:login.help`, owning `login.help.body`. M5 must register the
default provider through the same API as replacements and dispatch at the
verified trigger. Host reveal operations/entry points remain to be frozen then;
no Lua file or second C++ rule was added here. M6 integrates labels/tooltips and
safe caption reveal. Retirement/profile policy remains for M7; the catalog does
not implement membership checks, deletion or confirmation lifetime. There is no
new persistent state/schema or gameplay fingerprint in this slice.

## Raster text and presentation

The footer `1.55` is reference build/variant data. Empty captions are initial
state. Agent names, `PASSWORD`, control IDs, resource paths and protocol/save
values remain independent of translation. Assertion/console diagnostics and
successor screens need their own inventories. Source-only save/reload messages
added by MessageBox::showSaveError are also excluded until the save/session
slices establish their policy and ownership. The unsupported dumb-client branch
has COMMS/STATUS captions and two tooltips, explicitly excluded from this scope.

Current Windows/Linux retail resources were extracted read-only and inspected:

| Member | Raw TIFF SHA-256 | Embedded text |
| --- | --- | --- |
| `graphics/userid.tif` | `c685d2ea8dab1e69ba0c49a29a16051650e380342eb4869b7edfadc5f0595015` | User authorisation required; Name; Code. |
| `graphics/proceed.tif` | `ef40fcd2e06601fa315fb2f8530cbef4a379aece3f5eaed968e266d509f07032` | Proceed, also supplied as a native caption. |
| `graphics/mainmenu/uplinklogo.tif` | `2d0108e173ed64589eb01eb292d834fea472d51664a2dd4ea4ad787cddce3f89` | Uplink wordmark, retained as brand art. |

The panel is 220x120 and the current reader decoded RGBA CRC-32 `8cf5e968`.
No retail image or capture is tracked. M4d2 draws catalog captions in themed
regions instead of these two English images; reference English retains the art.
Its compositor splits explicit hard lines and checks expanded text against the
allocated regions. The M4d2 evidence records those preview checks;
interactive controls, timing and other screens remain separate work.

## Checks and reproduction

`base-catalog-contract` loads every recorded entry through CatalogSet, comparing
English with the recovered text, named-argument outputs with native `%s`
substitution, absent-locale fallback and authored pseudo selection. `base_catalog.py`
checks the real probe after relocating the pack to a Unicode/spaces path. It can
also validate the exact original ELF identity and file-backed literal bytes:

```sh
ctest --preset dev -R '^base-catalog'
python3 tests/base_catalog.py out/dev/bin/hacker-elite-catalog-probe out/dev/share/hacker-elite/icu/icudt79l.dat packs/org.hackerelite.base docs/evidence/login-strings.json --native-binary /path/to/uplink.bin.x86
```

Normal tests need no retail executable, Ghidra or ScummVM. Installation carries
the pack, native inventory and license/notices; installed CI repeats probe checks.
[historical slice log](../STATUS.md#historical-checks) records actual local presets and platform limits.
These checks establish text/format/provenance, not UI pixels, actions, caption
cadence or native-frame parity. Preserve the native text's recorded origin and
the project's publication boundary; the catalog adaptation does not grant new
rights over retail material.
