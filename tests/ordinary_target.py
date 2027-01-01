# SPDX-License-Identifier: GPL-3.0-or-later
"""Check generated company access, Links, Records and file work through Desktop."""
import copy
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import links_scenario, record_scenario, entry_fixture, reload_fixture, view_pack


def variants(root, base):
    repository = Path(__file__).resolve().parent.parent
    model = json.loads((base / "manifest.json").read_text())
    folder = view_pack(root, model["version"], "classify-overlap", "remote-computer-kind")
    (folder / "layout.lua").write_text('''
local function empty() return "" end
local function handle(role, ...)
  local available = {}
  for i = 1, select("#", ...) do available[select(i, ...)] = true end
  if available.company then
    assert(available.files, "Expected overlapping screen adapters")
    return "company"
  end
  return (...) or ""
end
return {open = empty, compose = empty, handle = handle}
''', encoding="utf-8")
    # This company-only file/UI fixture does not exercise person creation.
    folder = root / "ordinary-administrators"
    manifest = gameplay_pack(folder)
    manifest["id"] = "org.example.ordinary-administrators"
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("company-administrators-v2")
    declaration = copy.deepcopy(model["behaviors"]["world.company-administrators"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"administrators": declaration}
    manifest["replacements"] = {"hacker-elite:world.company-administrators": "administrators"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text("""return {initialize=function()
for i=0,host.company_count()-1 do
 if not host.administrator_known(i) then
  if not host.managing_director_known(i) then host.capture_managing_director(i,'Unlisted') end
  host.capture_administrator(i,'Unlisted')
 end
end
return nil end}""")
    example = repository / "tests/fixtures/rule-packs/org.example.companies"
    for name in ("companies", "companies-private", "companies-offline"):
        folder = root / name
        (folder / "scripts").mkdir(parents=True)
        manifest = json.loads((example / "manifest.json").read_text())
        shutil.copytree(example / "locales", folder / "locales")
        source = (example / "scripts/companies.lua").read_text()
        source = source.replace("Scripted Research", "Example {Labs}")
        source = source.replace("10 + i * 10, 10", "100 + i * 100, 50")
        source = source.replace("10 + i * 10, 20, false, 0", "100 + i * 100, 150, true, 1")
        source = source.replace('host.account(internal, "admin", "fixture-password", 1)',
            'host.account(internal, "admin", "fixture-password", 1)\n'
            '        host.account(internal, "reader", "read-code", 10)\n'
            '        host.account(internal, "limited", "limited-code", 11)')
        if name != "companies-private":
            source = source.replace("12, true, false)", "12, false, true)" if name == "companies-offline" else "12, true, true)")
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/companies.lua").write_text(source)
    folder = root / "custom-denial"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    manifest["requires"].append("world-authentication-v10")
    declaration = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["world.authentication"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"authentication": declaration}
    manifest["replacements"] = {"hacker-elite:world.authentication": "authentication"}
    source = behavior_script(base, "world.authentication").read_text().replace("        local threshold\n",
        '        if operation == "files.list" then return false end\n        local threshold\n')
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text(source)
    auth_manifest = manifest
    folder = root / "admin-toggle-custom"
    toggle = gameplay_pack(folder)
    toggle["dependencies"] = {"hacker-elite": model["version"]}
    toggle["requires"].append("security-device-toggle-v1")
    declaration = copy.deepcopy(model["behaviors"]["security.device-toggle"])
    declaration["script"] = "scripts/flow.lua"
    toggle["behaviors"] = {"toggle": declaration}
    toggle["replacements"] = {"hacker-elite:security.device-toggle": "toggle"}
    write_json(folder / "manifest.json", toggle)
    (folder / "scripts/flow.lua").write_text('return {decide=function() return "denied" end}')
    folder = root / "admin-toggle-observations"
    gameplay_pack(folder)
    declaration = copy.deepcopy(model["behaviors"]["security.device-toggle-observations"])
    declaration.pop("imports")
    declaration["script"] = "scripts/flow.lua"
    toggle["behaviors"] = {"observations": declaration}
    toggle["replacements"] = {"hacker-elite:security.device-toggle-observations": "observations"}
    write_json(folder / "manifest.json", toggle)
    (folder / "scripts/flow.lua").write_text('''
return {observe = function(slot)
  assert(host.system_count() == 1 and slot == 0)
  assert(host.system_type(slot) == 4 and not host.system_bypassed(slot))
  host.observed(false, host.system_enabled(slot))
  return nil
end}
''')
    folder = root / "host-pages-custom"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("bank-record-access-v1")
    declaration = copy.deepcopy(model["behaviors"]["records.company-access"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"company-records": declaration}
    manifest["replacements"] = {"hacker-elite:records.company-access": "company-records"}
    links = copy.deepcopy(model["behaviors"]["world.company-link-eligibility"])
    links["script"] = "scripts/links.lua"
    manifest["behaviors"]["company-links"] = links
    manifest["replacements"]["hacker-elite:world.company-link-eligibility"] = "company-links"
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text('return {permits=function() return "access-denied" end}')
    (folder / "scripts/links.lua").write_text(
        'return {matches = function(company, name) return company == "Example {Labs}" and name == "Lua Systems Public" end}'
    )
    for name, operation in (("admin-denied", "host.admin"), ("admin-logs-denied", "logs.read")):
        folder = root / name
        selected = copy.deepcopy(auth_manifest)
        selected["dependencies"]["hacker-elite"] = json.loads((base / "manifest.json").read_text())["version"]
        gameplay_pack(folder)
        write_json(folder / "manifest.json", selected)
        source = behavior_script(base, "world.authentication").read_text().replace("        local threshold\n",
            f'        if operation == "{operation}" then return false end\n        local threshold\n')
        (folder / "scripts/flow.lua").write_text(source)
    for name, key in (("bad-menu", "remote.company.menu.subtitle"), ("bad-files", "remote.company.files.subtitle"),
                      ("admin-bad-menu", "remote.company.admin.subtitle"), ("admin-bad-logs", "remote.logs.header.action")):
        manifest, _ = translation_fixture(root / name, namespace="hacker-elite", locale="en",
            messages={key: message("\U0010ffff")}, replaces=[key])
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(root / name / "manifest.json", manifest)
    manifest, _ = translation_fixture(root / "reader", namespace="hacker-elite", locale="en",
        messages={"remote.files.name.test-data": message("Test-only display alias")}, replaces=["remote.files.name.test-data"])
    manifest["dependencies"]["hacker-elite"] = "0.1.0"
    write_json(root / "reader/manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite ordinary target ") as directory:
        root = Path(directory)
        links_scenario(root)
        record_scenario(root)
        fixtures(root, base)
        variants(root, base)
        (root / "data").mkdir(exist_ok=True)
        (root / "data/wordlist.txt").write_text("alpha\nbeta\ngamma\n")
        for name, width, height in (("userid", 220, 120), ("proceed", 80, 15), ("proceed_h", 80, 15), ("proceed_c", 80, 15)):
            (root / f"graphics/{name}.tif").write_bytes(tiff(width, height, 3, bytes([30, 60, 90]) * width * height))
        (root / "graphics/software/log.tif").write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
        environment = os.environ.copy()
        if "--capture" in sys.argv:
            capture = Path(sys.argv[sys.argv.index("--capture") + 1]).resolve()
            capture.mkdir(parents=True, exist_ok=True)
            environment["HE_ORDINARY_TARGET_CAPTURE"] = str(capture)
        tests = Path(__file__).resolve().parent
        shutil.copyfile(tests / "lua/scenarios/device_toggle.lua", root / "device_toggle.lua")
        shutil.copyfile(tests / "lua/scenarios/remote_classification.lua", root / "remote_classification.lua")
        command = [binary, root, data, base, tests / "fixtures/calendar-fallback.ttf"]
        if "--menus" in sys.argv:
            entry_fixture(root, "signin")
            reload_fixture(root, "shortcuts", routing=True)
            shortcuts = root / "shortcuts"
            shutil.copyfile(tests / "fixtures/view-packs/shop/src/app/main.lua", shortcuts / "src/app/shop.lua")
            missing = json.loads((shortcuts / "routing.json").read_text())
            missing["views"]["routes"]["script"] = "src/app/shop.lua"
            write_json(shortcuts / "missing.json", missing)
            command.extend([tests / "fixtures/view-packs", tests / "lua/scenarios/company_menu.lua"])
        if "--case" in sys.argv:
            command.extend(["--case", sys.argv[sys.argv.index("--case") + 1]])
        result = subprocess.run(command,
            cwd=root, env=environment, capture_output=True, text=True, timeout=240, check=False)
        print(result.stdout, end="")
        assert all(secret not in result.stdout + result.stderr for secret in
                   ("scenario-private-key", "fixture-password", "ordinary-ui-agent-code", "read-code", "limited-code", "Must not edit"))
        if result.returncode:
            raise RuntimeError(result.stderr)
