# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the real market and failed publication with disposable profiles."""

from pathlib import Path
import copy
import json
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import gameplay_pack
from software_market_fixture import market_pack
from tiff_probe import tiff
from view_fixture import view_pack


def variants(root, base):
    values = {
        "translated": {
            "software.market.product.password-breaker.description.v1": message(
                "PASSWORD BREAKER V1.0\nDébloqueur e\u0301, texte localisé."
            ),
            "software.market.product.password-breaker.name": message(
                "Débloqueur e\u0301"
            ),
            "software.market.ui.purchase.label": message("Acheter " + "é" * 70),
        },
        "bad-entry": {"software.market.ui.header.name": message("\U0010ffff")},
        "bad-feedback": {
            "software.market.ui.feedback.purchased": message("\U0010ffff")
        },
        "bad-fine-row": {
            "missions.fine.description": {"format": "icu-mf1", "text": "\U0010ffff {amount}", "arguments": {"amount": "integer"}}
        },
    }
    for name, entries in values.items():
        manifest, _ = translation_fixture(
            root / name,
            namespace="hacker-elite",
            locale="en",
            messages=entries,
            replaces=list(entries),
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        if name == "bad-fine-row":
            manifest["requires"].append("messageformat-v1")
        write_json(root / name / "manifest.json", manifest)
    rejected = view_pack(root, "0.1.0", "toolbar-rejected-purchase", "hud-toolbar")
    (rejected / "layout.lua").write_text("""
local function compose(_, height, part)
    if part == "connection-analysis" then
        host.image("partial_upgrade", "hud/memory.tif", "hud/memory_h.tif", "hud/memory_c.tif",
            130, height - 42, 24, 24, 85, "memory", "")
        error("fixture rejected the toolbar upgrade layout")
    end
    assert(part == "base")
    host.image("hud_memory", "hud/memory.tif", "hud/memory_h.tif", "hud/memory_c.tif",
        90, height - 42, 24, 24, 85, "memory", "")
    host.toggle_when("hacker-elite:memory-pane")
    return "form"
end
return {open = function() return "toolbar" end, compose = compose, handle = function(state)
    host.command("navigate", "hacker-elite:memory-pane")
    return state
end}
""", encoding="utf-8")
    hidden = view_pack(root, "0.1.0", "toolbar-hidden-purchase", "hud-toolbar-upgrades")
    (hidden / "layout.lua").write_text('local function empty() return "" end\nreturn {open = empty, compose = empty, handle = function() return "selected" end}', encoding="utf-8")

    model = json.loads((base / "manifest.json").read_text())
    for name in ("rule-error", "overdraft", "bad-fine-row"):
        folder = root / name
        options = {}
        if name == "bad-fine-row":
            options["manifest"] = json.loads((folder / "manifest.json").read_text())
        if name == "rule-error":
            options["purchase"] = 'error("market test failure")'
        write_json(folder / "manifest.json", market_pack(folder, model, **options))

    folder = root / "bypass-custom"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("security-bypass-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    behavior = json.loads((base / "manifest.json").read_text())["behaviors"]["tasks.security-bypass"]
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"bypass": behavior}
    manifest["replacements"] = {"hacker-elite:tasks.security-bypass": "bypass"}
    write_json(folder / "manifest.json", manifest)
    (folder / behavior["script"]).write_text(
        "return {target=function(kind, device) if kind == device then return 1 end return 0 end}"
    )

    folder = root / "bypass-transition"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("security-bypass-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    transition = "tasks.security-bypass-transition"
    behavior = copy.deepcopy(model["behaviors"][transition])
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"transition": behavior}
    manifest["replacements"] = {"hacker-elite:" + transition: "transition"}
    write_json(folder / "manifest.json", manifest)
    (folder / behavior["script"]).write_text("""
return {toggle = function(kind, phase)
  if phase == "idle" or kind == 1 then return "" end
  assert(kind == 2)
  return "pause"
end}
""", encoding="utf-8")

    folder = root / "bypass-connection-custom"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("security-bypass-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    connection = "tasks.security-bypass-connection"
    behavior = copy.deepcopy(model["behaviors"][connection])
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"connection": behavior}
    manifest["replacements"] = {"hacker-elite:" + connection: "connection"}
    write_json(folder / "manifest.json", manifest)
    (folder / behavior["script"]).write_text("""
return {connection_changed = function(kind, phase, event)
  if event == "replaced" then
    assert(kind == 1 and phase == "active")
    return true
  end
  assert(event == "disconnected")
  if kind == 2 and phase == "paused" then error("fixture bypass connection rule failed") end
  return phase == "idle"
end}
""", encoding="utf-8")

    folder = root / "discount"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("software-market-price-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    behavior = json.loads((base / "manifest.json").read_text())["behaviors"]["software.market-price"]
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"price": behavior}
    manifest["replacements"] = {"hacker-elite:software.market-price": "price"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text("""
return {price = function(id, version, listed)
    if id == "password-breaker" and host.owns_upgrade("HUD_MapShowTrace") then return 700 end
    return listed
end}
""")


def analysis_reload_fixture(root, repository):
    pack = root / "analysis-reload"
    shutil.copytree(repository / "tests/fixtures/view-packs/alternate-analysis", pack)
    manifest = json.loads((pack / "manifest.json").read_text())
    view = next(iter(manifest["views"].values()))
    path = Path(view["script"])
    script = (pack / path).read_text()
    script = script.replace('host.node("first", "ignore")', 'host.node("first", "choose")')
    script = script.replace('"first", "device", 740, 260', '"first", "device", 772, 329')
    for name, edited in [
        ("replacement", script),
        ("invalid", script.replace("analyser/unknown.tif", "analyser/missing-reload-icon.tif")),
        ("revised", script.replace("compact_close", "reloaded_close")),
    ]:
        variant = path.with_name(name + ".lua")
        (pack / variant).write_text(edited, encoding="utf-8")
        view["script"] = variant.as_posix()
        write_json(pack / (name + ".json"), manifest)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    examples = (
        Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve()
        if "--rule-packs" in sys.argv
        else repository / "tests/fixtures/rule-packs"
    )
    retail = []
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        retail = [sys.argv[i + 1], str(Path(sys.argv[i + 2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite market page ") as directory:
        root = Path(directory)
        variants(root, base)
        model = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
        targeting = view_pack(root, model["version"], "bypass-target-policy", "connection-analysis-target")
        (targeting / "layout.lua").write_text("""
return {route = function(capability, endpoint, row, device_type)
  assert(endpoint == "128.185.0.8")
  if capability == "ip-lookup" then return "target" end
  assert(capability == "security-bypass")
  if row == 2 and device_type == 2 then return "" end
  if row == 3 and device_type == 4 then return "consume" end
  assert(row == 1 and device_type == 1)
  return "target"
end}
""", encoding="utf-8")
        router = "task-window-routing"
        routes = (base / model["views"][router]["script"]).read_text(encoding="utf-8")
        prefix = "local function handle(capability, phase, visible, following, running, device_kind)\n"
        custom = """  if capability == "security-bypass" and visible then
    if phase == "focus" then
      host.command("raise", "")
      return capability
    elseif phase == "close" then
      return capability
    end
  end
"""
        route_pack = view_pack(root, model["version"], "bypass-window-replacement", router)
        (route_pack / "layout.lua").write_text(routes.replace(prefix, prefix + custom), encoding="utf-8")
        placement = view_pack(root, model["version"], "bypass-window-placement-custom", "security-bypass-placement")
        (placement / "layout.lua").write_text("""
return {placement = function(phase, selected, speed, analysis_visible)
  if speed == 4 then return "invalid" end
  return "fixed"
end}
""", encoding="utf-8")
        panel_view = "security-bypass-window"
        panel = view_pack(root, model["version"], "bypass-panel", panel_view, {
            "pause": {"format": "icu-mf1", "text": "Hold {program}", "arguments": {"program": "string"}},
        })
        panel_manifest = json.loads((panel / "manifest.json").read_text(encoding="utf-8"))
        panel_manifest["requires"].append("messageformat-v1")
        write_json(panel / "manifest.json", panel_manifest)
        panel_source = (base / model["views"][panel_view]["script"]).read_text(encoding="utf-8")
        (panel / "layout.lua").write_text(
            panel_source.replace('x, y, 32, 32, "select"', 'x, y, 38, 32, "select"')
            .replace('host.tooltip(tip .. "pause")', 'host.tooltip("bypass-panel:pause")')
            .replace('"software/greenlight.tif"', '"software/pause.tif"')
            .replace("x + 19, y + 19, 12, 12)", "x + 22, y + 19, 12, 12)"),
            encoding="utf-8",
        )
        reload_panel = view_pack(root, model["version"], "bypass-window-reload", panel_view, {
            "pause": {"format": "icu-mf1", "text": "Hold {program}", "arguments": {"program": "string"}},
        })
        reload_manifest = json.loads((reload_panel / "manifest.json").read_text(encoding="utf-8"))
        reload_manifest["requires"].append("messageformat-v1")
        moved = (panel_source.replace('x, y, 32, 32, "select"', 'x, y, 38, 32, "select"')
                 .replace('"sbypass_pause"', '"sbypass_toggle"')
                 .replace('host.tooltip(tip .. "pause")', 'host.tooltip("bypass-window-reload:pause")'))
        for name, source in (
            ("moved", moved),
            ("bad", moved.replace('return "window"', 'error("fixture bypass layout rejection")')),
        ):
            reload_manifest["views"]["window"]["script"] = name + ".lua"
            write_json(reload_panel / (name + ".json"), reload_manifest)
            (reload_panel / (name + ".lua")).write_text(source, encoding="utf-8")
        bad_placement = json.loads((reload_panel / "moved.json").read_text(encoding="utf-8"))
        bad_placement["views"]["placement"] = {
            "script": "bad-placement.lua", "replaces": "hacker-elite:security-bypass-placement",
        }
        write_json(reload_panel / "bad-placement.json", bad_placement)
        (reload_panel / "bad-placement.lua").write_text(
            'return {placement = function() return "invalid" end}', encoding="utf-8"
        )
        motion_manifest = json.loads((reload_panel / "moved.json").read_text(encoding="utf-8"))
        for name, parameters in (("motion", "400, 12, -8"), ("bad-motion", "0, 12, -8")):
            motion_manifest["views"]["motion"] = {
                "script": name + ".lua", "replaces": "hacker-elite:security-bypass-motion",
            }
            write_json(reload_panel / (name + ".json"), motion_manifest)
            (reload_panel / (name + ".lua")).write_text(
                f'return {{motion = function(kind) assert(kind == 1); host.motion({parameters}); return nil end}}',
                encoding="utf-8",
            )
        shutil.copyfile(reload_panel / "moved.json", reload_panel / "manifest.json")
        shutil.copytree(reload_panel, root / "bypass-window-motion")
        shutil.copyfile(repository / "tests/lua/scenarios/connection_analysis.lua", root / "connection_analysis.lua")
        shutil.copytree(repository / "tests/fixtures/view-packs/alternate-analysis", root / "alternate-analysis")
        analysis_reload_fixture(root, repository)
        shop = root / "shop"
        shutil.copytree(repository / "tests/fixtures/view-packs/shop", shop)
        manifest = json.loads((shop / "manifest.json").read_text())
        shutil.copyfile(shop / "manifest.json", root / "routing.json")
        del manifest["views"]["routing"]
        write_json(root / "replacement.json", manifest)
        del manifest["views"]["offer"]["replaces"]
        write_json(shop / "manifest.json", manifest)
        if not retail:
            fixtures(root, base)
            analyser = root / "graphics/analyser"
            analyser.mkdir(exist_ok=True)
            for name, size, blue in [
                ("localhost", 40, 150), ("remotehost", 40, 180), ("unknown", 32, 110),
                ("secure", 32, 230), ("nonsecure", 32, 75),
            ]:
                pixels = bytearray(bytes((30, 60, blue)) * size * size)
                if size == 32:
                    # The fixture theme uses RGB (0.1, 0.2, 0.3) as its background key.
                    key = bytes((26, 51, 77))
                    for y in range(size):
                        for x in range(size):
                            if x < 2 or y < 2 or x >= size - 2 or y >= size - 2 or (x, y) == (6, 6):
                                offset = (y * size + x) * 3
                                pixels[offset:offset + 3] = key
                suffixes = ("",) if name == "unknown" else ("", "_h", "_c")
                for suffix in suffixes:
                    (analyser / f"{name}{suffix}.tif").write_bytes(tiff(size, size, 3, bytes(pixels)))
            software = root / "graphics/software"
            software.mkdir(exist_ok=True)
            for name, size, color in [
                ("proxybypass", 32, (30, 60, 90)), ("proxy", 12, (30, 60, 90)),
                ("greenlight", 12, (55, 155, 70)), ("redlight", 12, (190, 55, 60)),
                ("pause", 12, (75, 105, 185)), ("pause_h", 12, (30, 60, 90)), ("pause_c", 12, (30, 60, 90)),
            ]:
                (software / f"{name}.tif").write_bytes(tiff(size, size, 3, bytes(color) * size * size))
            for suffix in ("", "_h", "_c"):
                (root / f"graphics/close{suffix}.tif").write_bytes(tiff(24, 24, 3, bytes([30, 60, 90]) * 24 * 24))
            for name, width, height in [
                ("userid", 220, 120),
                ("proceed", 80, 15),
                ("proceed_h", 80, 15),
                ("proceed_c", 80, 15),
            ]:
                (root / f"graphics/{name}.tif").write_bytes(
                    tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
                )
        result = subprocess.run(
            [
                str(binary),
                directory,
                str(data),
                str(base),
                str(repository / "tests/fixtures/calendar-fallback.ttf"),
                str(examples),
                *retail,
            ],
            cwd=directory,
            capture_output=True,
            encoding="utf-8",
            timeout=150,
            check=False,
        )
        assert "market-page-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if "--capture" in sys.argv and (root / "software-market.bmp").exists():
            shutil.copy2(
                root / "software-market.bmp", sys.argv[sys.argv.index("--capture") + 1]
            )
        if result.returncode:
            raise RuntimeError(result.stderr)
