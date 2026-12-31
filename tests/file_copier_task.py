# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the selected copier rule and separately selected task window."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from fractions import Fraction
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from extended_float import rounded
from gameplay_pack_fixture import behavior_script, gameplay_pack
from view_fixture import view_pack


def widths():
    cases = []
    for required in [0, 1, 2, 3, 5, 7, 40, 45, 46, 270, 65535, 2147483647]:
        for completed in sorted(
            {0, 1, 21, required // 3, required // 2, required - 1, required}
        ):
            if not 0 <= completed <= max(1, required):
                continue
            width = (
                int(rounded(rounded(Fraction(completed, required), 64) * 120, 64))
                if required
                else -2147483648
            )
            cases.append({"required": required, "completed": completed, "width": width})
    assert (
        next(c["width"] for c in cases if c["required"] == 3 and c["completed"] == 1)
        == 40
    )
    assert (
        next(c["width"] for c in cases if c["required"] == 40 and c["completed"] == 21)
        == 62
    )
    return cases


def layout_packs(root, base):
    model = json.loads((base / "manifest.json").read_text())
    source = '''local function empty() return "" end
local function compose()
    host.control("title", 245, 420, 20, 15, "select")
    host.control("border", 275, 420, 90, 18, "")
    host.control("progress", 275, 422, 90, 14, "select")
    host.control("close", 380, 421, 13, 13, "close")
    host.sprite("icon", "software/cpy.tif")
    host.sprite("close", "close.tif")
    host.sprite("close-hover", "close_h.tif")
    host.sprite("close-pressed", "close_c.tif")
    return "window"
end
return {open = empty, compose = compose, handle = empty}
'''
    for name, script in (
        ("layout", source),
        ("bad-layout", source.replace("close_c.tif", "missing-copier-close.tif")),
    ):
        folder = root / ("copier-" + name)
        folder.mkdir()
        (folder / "layout.lua").write_text(script, encoding="utf-8")
        write_json(folder / "manifest.json", {
            "format_version": 1,
            "requires": ["catalogs-v1", "views-v1"],
            "id": "copier-" + name,
            "version": "1.0.0",
            "title": "File Copier layout fixture",
            "default_locale": None,
            "catalogs": {},
            "dependencies": {"hacker-elite": model["version"]},
            "script_api": 1,
            "lua": "5.5",
            "provenance": {
                "author": "Hacker Elite contributors",
                "license": "GPL-3.0-or-later",
                "source": "Derived from the bundled File Copier view for testing",
            },
            "views": {"copier": {
                "script": "layout.lua",
                "replaces": "hacker-elite:file-copier-window",
            }},
        })

    legacy = root / "copier-legacy-work"
    shutil.copytree(root / "copier-layout", legacy)
    manifest = json.loads((legacy / "manifest.json").read_text())
    manifest["id"] = "copier-legacy-work"
    manifest["views"]["work"] = {
        "script": "work.lua", "replaces": "hacker-elite:file-tool-legacy-work-caption",
    }
    manifest["views"]["progress"] = {
        "script": "progress.lua", "replaces": "hacker-elite:file-tool-legacy-work-progress",
    }
    manifest["default_locale"] = "en"
    manifest["catalogs"] = {"en": "en.json"}
    manifest["views"]["fallback"] = {
        "script": "fallback.lua", "replaces": "hacker-elite:file-tool-fallback-caption",
    }
    write_json(legacy / "manifest.json", manifest)
    shutil.copyfile(legacy / "manifest.json", legacy / "original.json")
    write_json(legacy / "en.json", {
        "format_version": 1, "locale": "en", "messages": {
            "source": message("Legacy source"),
            "ready": message("Ready to store"),
            "next-source": message("Choose another source"),
        },
    })
    fallback = """local function empty() return "" end
local function handle(capability, recipe, immediate)
    assert(capability == "file-copier")
    if recipe == "status.downloading" then
        assert(immediate)
        host.caption_delay(0)
        return "hacker-elite:file-copier.ui.status.downloading"
    end
    assert(recipe == "status.source")
    host.caption_delay(immediate and 25 or 0)
    return immediate and "copier-legacy-work:ready" or "copier-legacy-work:source"
end
return {open = empty, handle = handle, compose = empty}
"""
    (legacy / "fallback.lua").write_text(fallback, encoding="utf-8")
    (legacy / "fallback-after-reload.lua").write_text(
        fallback.replace("immediate and 25 or 0", "0")
                .replace('immediate and "copier-legacy-work:ready" or "copier-legacy-work:source"',
                         '"copier-legacy-work:next-source"'),
        encoding="utf-8",
    )
    manifest["views"]["fallback"]["script"] = "fallback-after-reload.lua"
    manifest["views"]["progress"]["script"] = "progress-after-reload.lua"
    manifest["views"]["eligibility"] = {
        "script": "eligibility.lua", "replaces": "hacker-elite:file-tool-progress-eligibility",
    }
    (legacy / "eligibility.lua").write_text("""return {eligible = function(capability, phase, slot)
  assert(capability == "file-copier" and phase == "source" and slot == -1)
  return true
end}
""", encoding="utf-8")
    write_json(legacy / "new-caption.json", manifest)

    invalid = root / "copier-bad-fallback"
    shutil.copytree(root / "copier-layout", invalid)
    invalid_manifest = json.loads((invalid / "manifest.json").read_text())
    invalid_manifest["id"] = "copier-bad-fallback"
    invalid_manifest["views"]["fallback"] = {
        "script": "fallback.lua", "replaces": "hacker-elite:file-tool-fallback-caption",
    }
    write_json(invalid / "manifest.json", invalid_manifest)
    (invalid / "fallback.lua").write_text(
        fallback.replace('return immediate and "copier-legacy-work:ready" or "copier-legacy-work:source"',
                         'return "unlisted:source"'),
        encoding="utf-8",
    )
    progress_policy = '''local function handle(capability, version, previous, phase, action,
                      slot, previous_cursor, cursor, extent, previous_completed, required, completed, event)
    assert(capability == "file-copier")
    if action == "clear-source" then return "reset" end
    if phase == "downloading" and event == "work" and completed > previous_completed then
        return "update"
    end
    return "retain"
end
return {handle = handle}
'''
    (legacy / "progress.lua").write_text(progress_policy, encoding="utf-8")
    (legacy / "progress-after-reload.lua").write_text(
        progress_policy.replace('then return "reset" end', 'then return "update" end'),
        encoding="utf-8",
    )
    (legacy / "work.lua").write_text('''local function handle(capability, version, previous, phase, action,
                      slot, previous_cursor, cursor, extent, previous_completed, required, completed, event)
    assert(capability == "file-copier")
    if previous ~= phase and phase == "downloading" then
        host.caption_immediately()
        return "status.downloading"
    end
    if previous ~= phase and phase == "destination" then
        assert(event == "work" and completed >= required)
        host.caption_immediately()
        return "status.source"
    end
    if action == "clear-source" then return "status.source" end
    return ""
end
return {handle = handle}
''', encoding="utf-8")

    live = root / "copier-live-layout"
    live.mkdir()
    manifest = json.loads((root / "copier-layout/manifest.json").read_text())
    manifest["id"] = "copier-live-layout"
    manifest["requires"].append("messageformat-v1")
    view = manifest["views"]["copier"]
    source = source.replace("275, 422, 90, 14", "295, 422, 90, 14")
    source = source.replace("380, 421, 13, 13", "265, 421, 16, 13")
    manifest["default_locale"] = "en"
    manifest["catalogs"] = {"en": "en.json"}
    write_json(live / "en.json", {
        "format_version": 1,
        "locale": "en",
        "messages": {
            "ready": message("Copy ready"),
            "initial": message("Choose a source"),
            "title-tip": message("Copy panel"),
            "progress-tip": {
                "format": "icu-mf1",
                "text": "Transfer progress v{version,number,::.0 rounding-mode-half-even group-off}",
                "arguments": {"version": "number"},
            },
        },
    })
    source = source.replace('    return "window"', """
    host.work_captions()
    host.work_progress_policy()
    host.caption("status.source", "hacker-elite:file-copier.ui.status.source", 50)
    host.caption("status.ready", "copier-live-layout:ready", 0)
    host.caption("status.initial", "copier-live-layout:initial", 0)
    host.border("normal", 1.0, 0.0, 0.0, 1.0, 0.0, 0.0)
    host.tooltip("title", "copier-live-layout:title-tip")
    return "window"
""".rstrip())
    source = source.replace("handle = empty", "handle = handle")
    source = source.replace("return {open", """local function handle(version, previous, phase, action, slot, previousCursor, cursor, extent,
                      previousCompleted, required, completed, event)
    if phase == "source" and previous ~= phase then
        host.reset_progress()
        return "status.source"
    end
    if phase == "destination" and previous == "downloading" then return "status.ready" end
    if event == "work" and phase == "downloading" then host.update_progress() end
    return ""
end
return {open""")
    manifest["views"]["initial"] = {
        "script": "initial.lua", "replaces": "hacker-elite:file-tool-initial-caption",
    }
    (live / "initial.lua").write_text("""
return {initial = function(capability, phase, recipe)
  assert(capability == "file-copier" and phase == "target" and recipe == "")
  return "status.initial"
end}
""", encoding="utf-8")
    for name, script in (
        ("replacement", source),
        ("invalid", source.replace("close_c.tif", "missing-copier-close.tif")),
    ):
        view["script"] = name + ".lua"
        (live / view["script"]).write_text(script, encoding="utf-8")
        write_json(live / (name + ".json"), manifest)
    manifest["views"]["palette"] = {
        "script": "palette.lua", "replaces": "hacker-elite:file-tool-palette",
    }
    palette = '''local function compose()
    host.border("normal", 0.0, 0.0, 1.0, 0.0, 0.0, 1.0)
    host.border("hover", 0.0, 1.0, 0.0, 0.0, 1.0, 0.0)
    host.border("pressed", 0.0, 0.0, 1.0, 0.0, 0.0, 1.0)
    host.border_outline(1.0, 0.0, 1.0)
    host.progress_fill(0, 0.0, 0.0, 1.0, 1.0, 0.0, 1.0, 0.0, 1.0)
    return "palette"
end
local function empty()
    return ""
end

return {open = empty, handle = empty, compose = compose}
'''
    (live / "palette.lua").write_text(palette, encoding="utf-8")
    (live / "bad-palette.lua").write_text(
        palette.replace("    host.border_outline(1.0, 0.0, 1.0)\n", ""), encoding="utf-8"
    )
    manifest["views"]["tooltips"] = {
        "script": "tooltips.lua", "replaces": "hacker-elite:file-tool-tooltips",
    }
    tooltips = '''local function compose(capability)
    assert(capability == "file-copier")
    host.tooltip("title", "hacker-elite:file-copier.ui.title")
    host.version_tooltip("progress", "copier-live-layout:progress-tip")
    return "tooltips"
end

local function empty()
    return ""
end

return {open = empty, handle = empty, compose = compose}
'''
    (live / "tooltips.lua").write_text(tooltips, encoding="utf-8")
    (live / "bad-tooltips.lua").write_text(
        tooltips.replace("copier-live-layout:progress-tip", "copier-live-layout:missing-tip"), encoding="utf-8"
    )
    manifest["views"]["resting-fill"] = {
        "script": "resting-fill.lua", "replaces": "hacker-elite:file-tool-resting-fill",
    }
    (live / "resting-fill.lua").write_text('''local function fill(capability)
    assert(capability == "file-copier")
    return 25
end

return {fill = fill}
''', encoding="utf-8")
    view["script"] = "replacement.lua"
    write_json(live / "replacement.json", manifest)
    requirements_manifest = copy.deepcopy(manifest)
    requirements_manifest["views"]["copier"]["script"] = "alternate-recipes.lua"
    (live / "alternate-recipes.lua").write_text(source.replace('"status.source"', '"status.reset"'), encoding="utf-8")
    write_json(live / "missing-source.json", requirements_manifest)
    requirements = """local function empty() return "" end
local function compose(capability, work_captions)
    assert(capability == "file-copier" and work_captions)
    host.require_caption("status.initial")
    host.require_caption("status.reset")
    host.require_caption("status.ready")
    return "caption-requirements"
end
return {open = empty, handle = empty, compose = compose}
"""
    requirements_manifest["views"]["caption-requirements"] = {
        "script": "caption-requirements.lua", "replaces": "hacker-elite:file-tool-caption-requirements",
    }
    (live / "caption-requirements.lua").write_text(requirements, encoding="utf-8")
    write_json(live / "alternate-requirements.json", requirements_manifest)
    requirements_manifest["views"]["caption-requirements"]["script"] = "bad-requirements.lua"
    (live / "bad-requirements.lua").write_text(
        requirements.replace('host.require_caption("status.ready")', 'host.require_caption("status.extra")'),
        encoding="utf-8",
    )
    write_json(live / "bad-requirements.json", requirements_manifest)
    requirements_manifest["views"]["caption-requirements"]["script"] = "caption-requirements.lua"
    requirements_manifest["views"]["eligibility"] = {
        "script": "bad-eligibility.lua", "replaces": "hacker-elite:file-tool-progress-eligibility",
    }
    (live / "bad-eligibility.lua").write_text("return {}", encoding="utf-8")
    write_json(live / "bad-eligibility.json", requirements_manifest)
    del requirements_manifest["views"]["eligibility"]
    requirements_manifest["views"]["layers"] = {
        "script": "layers.lua", "replaces": "hacker-elite:file-tool-layers",
    }
    layers = """local function order(capability)
    assert(capability == "file-copier")
    return "icon progress border caption buttons editor"
end

return {order = order}
"""
    (live / "layers.lua").write_text(layers, encoding="utf-8")
    write_json(live / "border-over-progress.json", requirements_manifest)
    requirements_manifest["views"]["layers"]["script"] = "bad-layers.lua"
    (live / "bad-layers.lua").write_text(layers.replace("buttons editor", "buttons border"), encoding="utf-8")
    write_json(live / "bad-layers.json", requirements_manifest)
    del requirements_manifest["views"]["layers"]
    requirements_manifest["views"]["copier"]["script"] = "border-close.lua"
    (live / "border-close.lua").write_text(
        source.replace('"status.source"', '"status.reset"').replace(
            'host.control("border", 275, 420, 90, 18, "")',
            'host.control("border", 275, 420, 90, 18, "close")',
        ),
        encoding="utf-8",
    )
    requirements_manifest["views"]["pointer-order"] = {
        "script": "pointer-order.lua", "replaces": "hacker-elite:file-tool-pointer-order",
    }
    pointer_order = """local function order(capability)
    assert(capability == "file-copier")
    return "title progress close border"
end

return {order = order}
"""
    (live / "pointer-order.lua").write_text(pointer_order, encoding="utf-8")
    write_json(live / "border-over-close.json", requirements_manifest)
    requirements_manifest["views"]["pointer-order"]["script"] = "bad-pointer-order.lua"
    (live / "bad-pointer-order.lua").write_text(
        pointer_order.replace("close border", "close"), encoding="utf-8"
    )
    write_json(live / "bad-pointer-order.json", requirements_manifest)
    del requirements_manifest["views"]["pointer-order"]
    border = '    host.control("border", 275, 420, 90, 18, "close")\n'
    close = next(line for line in source.splitlines(keepends=True) if 'host.control("close",' in line)
    authored = (live / "border-close.lua").read_text(encoding="utf-8")
    assert authored.count(border) == authored.count(close) == 1
    authored = authored.replace(border, "").replace(close, close + border + """    host.control_id("title", "filecopier_title")
    host.control_id("border", "filecopier_border")
    host.control_id("progress", "filecopier_progress")
    host.control_id("close", "fixture-copier-close")
""")
    for name, layout in (
        ("authored-controls", authored),
        ("duplicate-control-id", authored.replace('"fixture-copier-close"', '"filecopier_title"')),
        ("partial-control-ids", authored.replace('    host.control_id("close", "fixture-copier-close")\n', '')),
    ):
        script = name + ".lua"
        requirements_manifest["views"]["copier"]["script"] = script
        (live / script).write_text(layout, encoding="utf-8")
        write_json(live / (name + ".json"), requirements_manifest)
    manifest["views"]["resting-fill"]["script"] = "bad-resting-fill.lua"
    (live / "bad-resting-fill.lua").write_text(
        "return {fill = function() return 101 end}", encoding="utf-8"
    )
    write_json(live / "bad-resting-fill.json", manifest)
    del manifest["views"]["resting-fill"]
    manifest["views"]["travel"] = {
        "script": "bad-travel.lua", "replaces": "hacker-elite:file-tool-travel",
    }
    (live / "bad-travel.lua").write_text('''local function empty()
    return ""
end

return {open = empty, handle = empty, compose = function() return "travel" end}
''', encoding="utf-8")
    write_json(live / "bad-travel.json", manifest)
    del manifest["views"]["travel"]
    manifest["views"]["tooltips"]["script"] = "bad-tooltips.lua"
    write_json(live / "bad-tooltips.json", manifest)
    del manifest["views"]["tooltips"]
    manifest["views"]["palette"]["script"] = "bad-palette.lua"
    write_json(live / "bad-palette.json", manifest)
    del manifest["views"]["palette"]
    del view["replaces"]
    write_json(live / "manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    resources = None
    variant = "macos"
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        variant, directory = sys.argv[i + 1 : i + 3]
        resources = Path(directory).resolve(strict=True)
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else repository / "tests/fixtures/rule-packs/org.example.file-copier"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite copier task ") as directory:
        root = Path(directory)
        if resources is None:
            fixtures(root, base)
            resources = root
        write_json(root / "widths.json", widths())
        layout_packs(root, base)
        integer_width = view_pack(root, "0.1.0", "copier-integer-width", "file-tool-work-width")
        (integer_width / "layout.lua").write_text(
            'return {conversion = function(capability) assert(capability == "file-copier") return "integer" end}',
            encoding="utf-8",
        )
        shutil.copyfile(integer_width / "manifest.json", integer_width / "integer.json")
        invalid_width = json.loads((integer_width / "manifest.json").read_text())
        invalid_width["views"]["window"]["script"] = "invalid.lua"
        write_json(integer_width / "invalid.json", invalid_width)
        (integer_width / "invalid.lua").write_text(
            'return {conversion = function() return "unknown" end}', encoding="utf-8"
        )
        invalid_initial = view_pack(root, "0.1.0", "copier-bad-initial", "file-tool-initial-caption")
        (invalid_initial / "layout.lua").write_text(
            'return {initial = function() return "status.unknown" end}', encoding="utf-8"
        )
        for script in ("file_copier.lua", "file_copier_lifecycle.lua"):
            shutil.copyfile(repository / "tests/lua/scenarios" / script, root / script)
        manifest, _ = translation_fixture(
            root / "bad-caption",
            namespace="hacker-elite",
            locale="en",
            messages={"file-copier.ui.status.downloading": message("\U0010ffff")},
            replaces=["file-copier.ui.status.downloading"],
        )
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        write_json(root / "bad-caption/manifest.json", manifest)
        manifest, _ = translation_fixture(
            root / "source-translation",
            namespace="hacker-elite",
            locale="en",
            messages={"file-copier.ui.status.source": message("Sélection e\u0301")},
            replaces=["file-copier.ui.status.source"],
        )
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        write_json(root / "source-translation/manifest.json", manifest)
        for event in ["target", "tick", "instant"]:
            folder = root / ("instant" if event == "instant" else "bad-" + event)
            manifest = gameplay_pack(folder)
            manifest["dependencies"] = {"hacker-elite": "0.1.0"}
            manifest["requires"].append("file-copier-v1")
            declaration = copy.deepcopy(
                json.loads((base / "manifest.json").read_text())["behaviors"][
                    "tasks.file-copier"
                ]
            )
            declaration["script"] = "scripts/flow.lua"
            manifest["behaviors"] = {"copier": declaration}
            manifest["replacements"] = {
                "hacker-elite:tasks.file-copier": "copier"
            }
            write_json(folder / "manifest.json", manifest)
            source = behavior_script(base, "tasks.file-copier").read_text()
            if event == "instant":
                source = source.replace(
                    'completed, action = 0, "bind-source"',
                    'completed, action, phase = required, "bind-source", 2',
                )
                source = source.replace(
                    'if not host.source_available() then action = "retire"',
                    'if true then phase, required, completed, action = 0, 0, 0, "clear-source"',
                )
            else:
                source = source.replace(
                    'local action = "none"',
                    f'if event == "{event}" then error("copier-private-key") end\n    local action = "none"',
                )
            (folder / "scripts/flow.lua").write_text(source)
        model = json.loads((base / "manifest.json").read_text())
        target = "tasks.file-copier-reselect"
        for name, source in [
            ("no-reselection", """
                return {
                    pickup = function() error("legacy export was called") end,
                    select_pickup = function(phase, action, visible, eligible)
                        assert(type(phase) == "number" and type(action) == "string")
                        assert(visible and eligible)
                        return false
                    end
                }
            """),
            ("bad-reselection", 'return {pickup = function() error("copier-private-key") end}'),
            ("ineligible-reselection", """
                return {
                    pickup = function() return false end,
                    select_pickup = function(_, _, visible, eligible) return visible and not eligible end
                }
            """),
        ]:
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest["dependencies"] = {"hacker-elite": model["version"]}
            manifest["requires"].append("file-copier-v1")
            declaration = copy.deepcopy(model["behaviors"][target])
            if name == "bad-reselection":
                del declaration["exports"]["select_pickup"]
            else:
                manifest["requires"].append("file-copier-reselect-v2")
                del declaration["exports"]["select_pickup"]["optional"]
            declaration["script"] = "scripts/pickup.lua"
            manifest["behaviors"] = {"reselection": declaration}
            manifest["replacements"] = {f"hacker-elite:{target}": "reselection"}
            write_json(folder / "manifest.json", manifest)
            (folder / "scripts/pickup.lua").write_text(source)
        result = subprocess.run(
            [
                str(binary),
                str(root),
                str(data),
                str(base),
                str(resources),
                variant,
                str(example),
                str(repository / "tests/fixtures/calendar-fallback.ttf"),
            ],
            cwd=root,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=180,
            check=False,
        )
        assert "copier-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(
                f"File Copier task exited {result.returncode}: {result.stderr}"
            )
