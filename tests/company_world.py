# SPDX-License-Identifier: GPL-3.0-or-later
"""Company generation, selected name sources and process-restart integrity."""
from pathlib import Path
import copy
import json
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from archive_probe import archive
from tiff_probe import tiff


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = Path(__file__).resolve().parent / "fixtures/rule-packs/org.example.companies"
    with tempfile.TemporaryDirectory(prefix="hacker élite companies ") as temporary:
        root = Path(temporary)
        mask = root / "placement-mask"
        mask.mkdir()
        for name in ("data", "graphics", "loading", "sounds", "music", "fonts"):
            (mask / f"{name}.dat").write_bytes(archive([]))
        mask_graphics = mask / "graphics"
        mask_graphics.mkdir()
        pixels = bytearray(358 * 3)
        pixels[308 * 3] = pixels[309 * 3] = 1
        (mask_graphics / "worldmaplarge_mask_new.tif").write_bytes(tiff(1, 358, 3, pixels))
        (mask / "graphics.dat").write_bytes(archive([
            ("graphics/worldmaplarge_mask_defcon.tif", tiff(1, 1, 3, bytes((9, 0, 0)))),
        ]))
        half_mask = (bytes(297 * 3) + bytes((255, 0, 0)) * 297) * 315
        (mask_graphics / "placement-fixture.tif").write_bytes(tiff(594, 315, 3, half_mask))
        model = json.loads((base / 'manifest.json').read_text())
        for name, key in (("selected-mask", "placement-fixture.tif"), ("missing-mask", "missing.tif")):
            directory = root / name
            overlay = gameplay_pack(directory)
            overlay["dependencies"] = {"hacker-elite": model["version"]}
            overlay["requires"].append("world-placement-mask-v1")
            declaration = copy.deepcopy(model["behaviors"]["world.placement-mask"])
            overlay["behaviors"] = {"mask": dict(declaration, script="scripts/mask.lua")}
            overlay["replacements"] = {"hacker-elite:world.placement-mask": "mask"}
            write_json(directory / "manifest.json", overlay)
            (directory / "scripts/mask.lua").write_text(f"""
local function select(defcon)
  assert(defcon)
  return "graphics/{key}"
end
return {{select = select}}
""", encoding="utf-8")
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/world_placement.lua", root / "world_placement.lua")
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/company_stock_initialization.lua",
                        root / "company_stock_initialization.lua")
        closed = gameplay_pack(root / 'closed-admin')
        closed['id'] = 'org.example.company-only-administrators'
        closed['dependencies'] = {'hacker-elite': model['version']}
        closed['requires'].append('company-administrators-v2')
        declaration = copy.deepcopy(model['behaviors']['world.company-administrators'])
        declaration['script'] = 'scripts/flow.lua'
        closed['behaviors'] = {'administrators': declaration}
        closed['replacements'] = {'hacker-elite:world.company-administrators': 'administrators'}
        closed['requires'].append('mission-generation-v15')
        generation = copy.deepcopy(model['behaviors']['missions.generate'])
        generation['script'] = 'scripts/generation.lua'
        closed['behaviors']['generation'] = generation
        closed['replacements']['hacker-elite:missions.generate'] = 'generation'
        source = behavior_script(base, 'missions.generate').read_text()
        initial = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
        assert source.count(initial) == 1
        (root / 'closed-admin/scripts/generation.lua').write_text(
            source.replace(initial, 'initialize=function() return nil end'))
        write_json(root / 'closed-admin/manifest.json', closed)
        (root / 'closed-admin/scripts/flow.lua').write_text('''return {initialize=function()
for i=0,host.company_count()-1 do
 if not host.administrator_known(i) then
  if not host.managing_director_known(i) then host.capture_managing_director(i,'Company-only director') end
  host.capture_administrator(i,'Company-only fixture')
 end
end
return nil end}''')
        shutil.copyfile(Path(__file__).resolve().parent / "fixtures/company-world-vectors.json", root / "vectors.json")
        shutil.copyfile(Path(__file__).resolve().parent / "fixtures/company-stock-vectors.json", root / "stock.json")
        original = (example / "scripts/companies.lua").read_text()
        default = behavior_script(base, "world.companies").read_text()
        # These fixtures remove individual calls from the ordinary initializer.
        before_plot, plot_and_opening = default.split("local function plot_officer()", 1)
        opening = "local function initialize()"
        _, after_plot = plot_and_opening.split(opening, 1)
        default = (before_plot + opening + after_plot).replace(", plot_companies=plot_companies", "")
        mainframe = 'host.create_mainframe(company)'
        lan = 'host.create_lan(company)'
        terminal = 'for _ = 1, size // 20 do access_terminal(company) end'
        stock = 'host.initialize_stock(company)'
        assert default.count(mainframe) == default.count(lan) == default.count(terminal) == 1
        assert default.count(stock) == 1
        first = default.replace("for _ = 1, 30 do", "for _ = 1, 1 do").replace(terminal, '')
        without_factories = default.replace(mainframe, '').replace(lan, '').replace(terminal, '').replace(stock, '')
        variants = {
            "numeric": without_factories.replace("for _ = 1, 30 do", "for _ = 1, 2 do"),
            "paths": default.replace("data/companya.txt", "data/custom-a.txt").replace("data/companyb.txt", "data/custom-b.txt"),
            "reload-pool": default.replace("for _ = 1, 30 do", "for _ = 1, 3 do"),
            "first-company": first,
            "first-plain-company": first.replace(mainframe, '').replace(lan, '').replace(stock, ''),
            "stock-no-feature": first,
            "stock-duplicate": first.replace(stock, stock + '; ' + stock),
            "mainframe-no-feature": first,
            "lan-rng-reference": default.replace(lan, 'host.random(17, 17)'),
            "lan-no-feature": default,
            "lan-duplicate": default.replace(lan, lan + '; ' + lan),
            "missing-world": original.replace("host.world()", ""),
            "double-world": original.replace("host.world()", "host.world(); host.world()"),
            "module-host": "host.world()\n" + original,
            "bad-owner": original.replace("host.company(name,", 'host.company("Missing",'),
            "missing-mailbox": original.replace('"mail@" .. name', '""'),
            "missing-public": original.replace('"mail@" .. name, public,', '"mail@" .. name, "",'),
            "bad-public": original.replace('local public, internal = "192.1.1." .. i, "192.2.1." .. i', 'local public, internal = "192.1.1." .. i, "192.1.1." .. i'),
            "bad-password": original.replace('"fixture-password"', '""'),
            "bad-text": original.replace('prefix .. "computer.public"', 'prefix .. "missing"'),
            "bad-system": original.replace("host.system(internal, 4, 1, true)", "host.system(internal, 4, -1, true)"),
            "bad-key": original.replace("host.world()", 'host.world(); host.resource("data/../companya.txt")'),
            "outside-key": original.replace("host.world()", 'host.world(); host.resource("graphics/names.txt")'),
            "big-resource": original.replace("host.world()", 'host.world(); host.resource("data/large.txt")'),
            "late-error": original.replace("return nil", 'error("failed after declarations")'),
            "budget": "return {initialize=function() while true do end end}",
            "bad-signature": original,
            "no-feature": original,
            "module-error": 'error("generation module failed")',
        }
        size_draw = 'local size = truncate(number(host.ext_store_float(normal(20.0, 20.0))))'
        assert default.count(size_draw) == 1
        for size in (19, 20, 39, 40):
            variants[f'terminal-{size}'] = first.replace(lan, terminal).replace(mainframe, '').replace(size_draw, f'local size = {size}')
        capture = 'host.revelation_version(internal, 1.25); '
        marker = 'host.system(internal, 4, 1, true)'
        variants['revelation'] = original.replace(marker, capture + marker)
        for name, call in {
            'revelation-negative': 'host.revelation_version(internal, -1.0)',
            'revelation-overflow': 'host.revelation_version(internal, 1001.0)',
            'revelation-inexact': 'host.revelation_version(internal, 1.1)',
            'revelation-duplicate': capture + 'host.revelation_version(internal, 0.0)',
            'revelation-foreign': 'host.revelation_version("127.0.0.1", 0.0)',
            'revelation-no-feature': 'host.revelation_version(internal, 0.0)',
        }.items():
            variants[name] = original.replace(marker, call + '; ' + marker)
        for name, script in variants.items():
            folder = root / name
            shutil.copytree(example, folder)
            (folder / "scripts/companies.lua").write_text(script)
            manifest = json.loads((folder / "manifest.json").read_text())
            if name != "revelation-no-feature": manifest["requires"].append("computer-revelation-v1")
            if lan in script and name != "lan-no-feature": manifest["requires"].append("company-lan-creation-v1")
            if mainframe in script and name != "mainframe-no-feature":
                manifest["requires"].append("company-mainframe-creation-v1")
            if terminal in script:
                manifest["requires"].append("company-access-terminal-v1")
            if stock in script and name != "stock-no-feature":
                manifest["requires"].append("company-stock-v1")
            if name == "bad-signature":
                manifest["behaviors"]["companies"]["exports"]["initialize"]["arguments"] = ["integer"]
            if name == "no-feature":
                manifest["requires"].remove("company-world-v1")
            (folder / "manifest.json").write_text(json.dumps(manifest))
        for name, source in {
            'stock-custom': 'return {grow=function(month,days,size,growth) assert(days == 0); host.quote(month,987); return size end}',
            'stock-selector': 'return {grow=function(month,days,size,growth) assert(days == 0); host.quote(month,987); return size end}',
            'stock-period': 'return {grow=function(month,days,size,growth) host.quote(month,900 + days); return size end}',
            'stock-invalid-period': 'return {grow=function(month,days,size,growth) error("invalid period reached stock rule") end}',
            'stock-error': 'return {grow=function(month,days,size,growth) host.quote(month,987); host.random31(); error("stock fixture failure") end}',
        }.items():
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['id'] = 'org.example.' + name
            manifest['requires'].append('company-stock-v1')
            manifest['dependencies'] = {'hacker-elite': model['version']}
            declaration = copy.deepcopy(model['behaviors']['world.company-stock'])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'stock': declaration}
            manifest['replacements'] = {'hacker-elite:world.company-stock': 'stock'}
            selectors = {
                'stock-selector': ('company-stock-initializer-v1', '"org.example.stock-selector:stock"'),
                'stock-period': ('company-stock-initializer-v2', '"org.example.stock-period:stock", 17'),
                'stock-invalid-period': ('company-stock-initializer-v2', '"org.example.stock-invalid-period:stock", -1'),
            }
            if name in selectors:
                target = 'world.company-stock-initializer'
                feature, arguments = selectors[name]
                manifest['requires'].append('company-stock-initializer-v1')
                if feature != 'company-stock-initializer-v1':
                    manifest['requires'].append(feature)
                manifest['behaviors']['selector'] = dict(model['behaviors'][target], script='scripts/select.lua')
                manifest['replacements'][f'hacker-elite:{target}'] = 'selector'
                (folder / 'scripts/select.lua').write_text(
                    f'return {{select = function() host.bind({arguments}); return nil end}}')
            write_json(folder / 'manifest.json', manifest)
            (folder / declaration['script']).write_text(source)
        custom_lan = '''
local address = "77.8.9.10"
for i = 1, host.location_count() do
    if host.location_address(i) == address then error("second LAN rejected") end
end
host.computer(address, "Fixture LAN", company, "hacker-elite:world.computer.lan",
    "hacker-elite:world.company.name", 10, 20, false, 1, true, 64, 5, 9, 0, true, true)
host.bank(address, 10)
host.lan(address)
host.lan_node(address, "router", 10, 20, 2, 42, 1, "")
host.lan_node(address, "modem", 60, 80, 0, 62, 2, "fixture-modem")
host.lan_dial_up(address, 1, "09876-543210", 20, 25)
return address
'''
        custom_mainframe = '''
local address = "77.8.9.20"
host.computer(address, "Fixture Mainframe", company, "hacker-elite:world.computer.mainframe",
    "hacker-elite:world.company.name", 10, 20, false, 1, true, 4, 5, 9, 0, true, false)
host.bank(address, 10)
host.challenges(address)
host.challenge(address, "voice", 7)
return address
'''
        for name, target, feature, entry, body in (
            ('lan-custom', 'world.lan', 'lan-factory-v1', 'lan_computer', custom_lan),
            ('lan-decline', 'world.lan', 'lan-factory-v1', 'lan_computer', 'host.random(17, 17); return ""'),
            ('mainframe-custom', 'world.central-mainframe', 'central-mainframe-v1', 'central_mainframe', custom_mainframe),
        ):
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['id'] = 'org.example.' + name
            manifest['requires'].append(feature)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'factory': declaration}
            manifest['replacements'] = {'hacker-elite:' + target: 'factory'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/flow.lua').write_text(f'return {{{entry}=function(company)\n' + body + '\nend}')
        command = [str(binary), str(data), str(base), str(example), str(root)]
        subprocess.run(command, check=True, timeout=120)
        before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "state").iterdir()}
        subprocess.run([*command, "--restart"], check=True, timeout=60)
        after = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "state").iterdir()}
        assert before == after, "Reopening generated facts rewrote saved records"
