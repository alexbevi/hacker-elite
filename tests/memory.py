# SPDX-License-Identifier: GPL-3.0-or-later

"""Check pack-owned memory inspection, scrolling and local-pane replacement with authored data."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import write_gateway_catalog
from gateway_layout_fixture import layout_images
from links import scroll_images
from tiff_probe import tiff
from view_fixture import reload_fixture


def fixtures(root, base):
    tests = Path(__file__).parent.resolve()
    shutil.copyfile(tests / "lua/scenarios/memory.lua", root / "memory.lua")
    shutil.copytree(tests / "fixtures/view-packs/alternate-memory", root / "memory-alternate")
    reload_fixture(root, "alternate-memory")
    manifest_path = root / "alternate-memory/replacement.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["views"]["alternate-memory"]["script"] = "src/ui/panes/reload.lua"
    alternate = root / "alternate-memory"
    for name, manifest_name, viewport in (
        ("replacement", "replacement", "host.viewport(offset, 0)"),
        ("invalid-viewport", "replacement", "host.viewport(offset, -1)"),
        ("jump-viewport", "original", "host.viewport(15, host.group(15))"),
    ):
        source = manifest if manifest_name == "replacement" else json.loads((alternate / "original.json").read_text())
        candidate = dict(source, views=dict(source["views"]))
        script = f"src/ui/panes/{name}.lua"
        candidate["views"]["viewport"] = {"script": script, "replaces": "hacker-elite:memory-viewport"}
        (alternate / script).write_text(f"""
return {{restore = function(offset)
  {viewport}
  return nil
end}}
""", encoding="utf-8")
        write_json(alternate / f"{name}.json", candidate)
    (root / "alternate-memory/src/ui/panes/reload.lua").write_text("""
return {
  open = function() return "reload" end,
  compose = function(_, _, initial, count, _, _, requested)
    if initial then
      host.text("reload_memory", "hacker-elite:desktop.memory.title", "button", 740, 190, 160, 18, "back", "")
      host.list("replacement_", 740, 220, 180, 20, 16, 2, "inspect")
      host.strip_style("blue", 0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 255)
    end
    local offset = math.max(0, math.min(requested, count - 2))
    host.range(count, offset)
    for slot = offset, offset + 1 do
      local group = host.group(slot)
      host.strip(group > 0 and "blue" or "", group, host.group(slot - 1) ~= group,
                 host.group(slot + 1) ~= group)
    end
    return "list"
  end,
  handle = function(state, action, _, row, offset)
    if action == "inspect" and row == 2 then
      host.command("target", tostring(offset))
      return state
    end
    if action ~= "back" then return "" end
    host.command("close", "")
    return state
  end,
}
""")
    connection_fixtures(root, base)
    (root / "graphics/software/del.tif").write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    write_gateway_catalog(root)
    layout_images(root)
    scroll_images(root)
    base_messages = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, entries in [
        ("translation", {"desktop.memory.title": "Mémoire e\u0301",
                         "desktop.memory.capacity": "Capacité {memory,number,::precision-integer group-off}"}),
        ("no-label", {"desktop.memory.file": "{title,select,other {}}",
                      "desktop.memory.version": "{version,plural,other {}}"}),
        ("bad-title", {"desktop.memory.title": "\U0010ffff"}),
        ("bad-tooltip", {"desktop.memory.scroll.track": "\U0010ffff"}),
        ("bad-capacity", {"desktop.memory.capacity": "\U0010ffff {memory}"}),
        ("bad-slot", {"desktop.memory.slot": "\U0010ffff {slot}"}),
    ]:
        messages = {key: copy.deepcopy(base_messages[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / ("memory-" + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-memory-v1"), ("target", None)]:
        directory = root / ("memory-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            pack["requires"].append(feature)
        pack["behaviors"] = {"old.memory": {
            "script": "scripts/memory.lua", "state_schema": None,
            "exports": {
                "start": {"function": "start", "arguments": [], "result": "nil"},
                "refresh": {"function": "refresh", "arguments": [], "result": "nil"},
                "activate": {"function": "activate", "arguments": ["string", "integer"], "result": "nil"},
            },
        }}
        pack["replacements"] = {"hacker-elite:desktop.memory": "old.memory"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/memory.lua").write_text(
            "return {start=function() end, refresh=function() end, activate=function() end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "memory-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-memory-v1"), ("target", "desktop.memory")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("memory-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired memory API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite memory ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "memory-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
