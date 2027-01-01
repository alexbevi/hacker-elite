# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the selected disconnect transaction and gateway acknowledgement."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from view_fixture import notice_scenario, view_pack
from gameplay_pack_fixture import behavior_script
from map_handoff import fixtures as desktop_fixtures
from catalog_fixture import write_json
from navigation_fixture import translations


def fixtures(root, base):
    desktop_fixtures(root, base)
    notice_scenario(root)
    routed = view_pack(root, "0.1.0", "map-handoff-disconnect-routed", "disconnect-notice")
    (routed / "layout.lua").write_text('''local function empty() return "" end
    local function handle(source, lost)
      assert(source == "manual" and not lost, "Expected a manual disconnect without revoked logins")
      return "gateway.restore"
    end
    return {open = empty, compose = empty, handle = handle}
    ''', encoding="utf-8")
    for mode, choice in (("collapse", "collapse"), ("invalid", "unknown")):
        view = view_pack(root, "0.1.0", "map-handoff-disconnect-map-" + mode, "disconnect-map-handoff")
        (view / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(source)
    assert(source == "manual", "Expected manual disconnection")
    return "{choice}"
end}}
""", encoding="utf-8")
    for mode, choice in (("keep", "keep"), ("invalid", "unknown")):
        view = view_pack(root, "0.1.0", "map-handoff-notice-map-" + mode, "gateway-notice-map-handoff")
        (view / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(operation)
    assert(operation == "gateway.disconnected", "Expected the active disconnect notice")
    return "{choice}"
end}}
""", encoding="utf-8")
    (root / "data").mkdir(exist_ok=True)
    (root / "data/wordlist.txt").write_text("amber birch cedar dawn ember")
    translations(root, base, "map-handoff-disconnect-", [
        ("reload", {"desktop.gateway.login.subtitle": "Reloaded disconnect notice"}),
        ("custom", {"desktop.gateway.disconnected.body": "Café", "desktop.gateway.ok": "Done"}),
        ("bad-body", {"desktop.gateway.disconnected.body": "\U0010ffff"}),
        ("bad-tip", {"desktop.gateway.disconnected.tooltip": "\U0010ffff"}),
        ("lost-custom", {
            "desktop.gateway.disconnected.body": "X",
            "desktop.gateway.disconnected.lost-logins": "Revoked:\n{systems}",
            "desktop.gateway.disconnected.lost-system": "  * {system}\n",
        }),
        ("bad-lost", {"desktop.gateway.disconnected.lost-logins": "\U0010ffff{systems}"}),
        ("bad-system", {"desktop.gateway.disconnected.lost-system": "\U0010ffff{system}"}),
    ])
    development = root / "map-handoff-disconnect-reload"
    original = json.loads((development / "manifest.json").read_text())
    changed = copy.deepcopy(original)
    catalog = json.loads((development / "locales/en.json").read_text())
    subtitle = "desktop.gateway.login.subtitle"
    base_catalog = json.loads((base / "locales/en.json").read_text())
    catalog["messages"][subtitle] = base_catalog["messages"][subtitle]
    write_json(development / "locales/original.json", catalog)
    original["translations"][0]["path"] = "locales/original.json"
    write_json(development / "original.json", original)
    write_json(development / "manifest.json", original)
    changed["requires"].append("views-v1")
    changed.update(script_api=1, lua="5.5")
    shutil.copyfile(routed / "layout.lua", development / "notice.lua")
    for mode, map_policy in (("changed", "collapse"), ("invalid", "invalid")):
        script = f"{mode}.lua"
        shutil.copyfile(root / f"map-handoff-disconnect-map-{map_policy}/layout.lua", development / script)
        changed["views"] = {
            "notice": {"script": "notice.lua", "replaces": "hacker-elite:disconnect-notice"},
            "map": {"script": script, "replaces": "hacker-elite:disconnect-map-handoff"},
        }
        write_json(development / f"{mode}.json", changed)

    acknowledgement = copy.deepcopy(changed)
    acknowledgement["views"] = {
        "open": {"script": "acknowledge.lua", "replaces": "hacker-elite:gateway-open-destination"},
        "map": {"script": "keep.lua", "replaces": "hacker-elite:gateway-notice-map-handoff"},
    }
    (development / "acknowledge.lua").write_text("""
local function empty() return "" end
local function handle(source, requested, connected)
    assert(requested == "gateway.links" and not connected)
    if source == "gateway.disconnected" then
        host.command("form", "gateway.upgrade")
    elseif source == "gateway.upgrade" then
        host.command("saved-links", "")
    end
    return source
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    (development / "keep.lua").write_text("""
local function empty() return "" end
local function handle(source)
    assert(source == "gateway.upgrade")
    return "keep"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    translated = json.loads((development / "locales/en.json").read_text())
    translated["messages"]["desktop.gateway.upgrade.subtitle"] = "Reloaded Gateway dialog"
    translated["messages"]["links.subtitle"] = "Reloaded saved Links"
    write_json(development / "locales/acknowledgement.json", translated)
    contribution = acknowledgement["translations"][0]
    contribution["path"] = "locales/acknowledgement.json"
    contribution["replaces"].extend(["desktop.gateway.upgrade.subtitle", "links.subtitle"])
    write_json(development / "acknowledgement.json", acknowledgement)

    manifest = json.loads((base / "manifest.json").read_text())
    directory = root / "map-handoff-disconnect-lost-custom"
    pack = json.loads((directory / "manifest.json").read_text())
    pack["requires"].extend(["behaviors-v1", "security-reset-v3"])
    pack.update(script_api=1, lua="5.5")
    declaration = copy.deepcopy(manifest["behaviors"]["world.security-reset"])
    declaration["script"] = "scripts/reset.lua"
    pack["behaviors"] = {"reset": declaration}
    pack["replacements"] = {"hacker-elite:world.security-reset": "reset"}
    write_json(directory / "manifest.json", pack)
    (directory / "scripts").mkdir()
    source = behavior_script(base, "world.security-reset").read_text()
    start = source.index("local function disconnect(cursor)")
    end = source.index("return {sweep=", start)
    source = source[:start] + '''local function disconnect(cursor)
    for hop = host.route_count() - 1, 1, -1 do
        local i = host.route_computer(hop)
        host.password(i, host.account_index(i, "admin"), "changed")
        host.lost_login(i)
    end
    return nil
end
''' + source[end:]
    (directory / "scripts/reset.lua").write_text(source)


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite disconnect ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                "--disconnect",
            ],
            cwd=root,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=280,
        )
        assert "handoff-private-key" not in result.stdout + result.stderr
        assert "ordinary-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        print("Disconnect checks passed")
