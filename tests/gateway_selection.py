# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import json
import os
import shutil
import subprocess
import tempfile
from login_fixture import returning_agent_command
from view_fixture import entry_aliases, reload_fixture, view_imports, view_pack
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from registration import fixtures as registration_fixtures, translation

def coordinate_pack(root, source, schema=None):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.gateway-coordinates"
    manifest["requires"].append("gateway-locations-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    manifest["behaviors"] = {"coordinates": {
        "script": "scripts/flow.lua", "state_schema": schema,
        "exports": {"coordinate": {"function": "coordinate", "arguments": ["integer", "boolean", "string"], "result": "integer"}},
    }}
    manifest["replacements"] = {"hacker-elite:world.gateway-locations": "coordinates"}
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text(source, encoding="utf-8")


def fixtures(root, base):
    registration_fixtures(root, base)
    named = view_pack(root, "0.1.0", "gateway-map-route", "public-onboarding")
    entry_aliases(base, named, {"gateway.select": "fixture.map", "public-server.registration": "fixture.registration"})
    model = json.loads((base / "manifest.json").read_text())
    original = (base / model["views"]["public-onboarding"]["script"]).read_text(encoding="utf-8")
    (named / "layout.lua").write_text(original.replace("select-gateway:gateway.select", "select-gateway:fixture.map"),
                                      encoding="utf-8")
    membership = "public-server-membership"
    manifest = json.loads((named / "manifest.json").read_text())
    modules = view_imports(base, model, membership)
    for module, source in modules.items():
        path = f"{module}.lua"
        shutil.copyfile(source, named / path)
        manifest["view_modules"][module] = {"script": path}
    manifest["views"]["membership"] = {"script": "membership.lua", "imports": list(modules),
                                       "replaces": f"hacker-elite:{membership}"}
    write_json(named / "manifest.json", manifest)
    source = (base / model["views"][membership]["script"]).read_text(encoding="utf-8")
    (named / "membership.lua").write_text(source.replace("public-server.registration", "fixture.registration"),
                                         encoding="utf-8")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/gateway_map_route.lua", root / "gateway_map_route.lua")
    shared = 'return {coordinate=function(i,defcon,axis) return (defcon and 100 or 50)+i+(axis=="y" and 10 or 0) end}'
    coordinate_pack(root / "gateway-shared", shared)
    publication = 'return {coordinate=function(i,defcon,axis) return (defcon and 100 or 50)+i*20+(axis=="y" and 10 or 0) end}'
    coordinate_pack(root / "gateway-publication", publication, 3)
    for name, body in {
        "negative": 'return -1', "overflow": 'return 594',
        "late": 'if i==7 and axis=="y" then return 315 end; return 100',
        "wrong-type": 'return "100"', "failed-rule": 'error("discard")',
        "loop": 'while true do end',
    }.items():
        coordinate_pack(root / ("gateway-" + name), 'return {coordinate=function(i,defcon,axis) ' + body + ' end}')
    translation(root / "gateway-initial", {"gateway.help.initial": "A\u0301"}, "en")
    translation(root / "gateway-translation", {"gateway.title": "Choix local", "gateway.city.new-york": "Nouvelle York", "gateway.help": "Choisissez votre ville."})
    path = root / "gateway-translation/locales/fr.json"
    catalog = json.loads(path.read_text())
    catalog["messages"]["gateway.location-tooltip"] = {"format": "icu-mf1", "text": "Choisir {city}", "arguments": {"city": "string"}}
    write_json(path, catalog)
    path = root / "gateway-translation/manifest.json"
    manifest = json.loads(path.read_text())
    manifest["requires"].append("messageformat-v1")
    write_json(path, manifest)
    for name, entries in {
        "layout": {"gateway.help": "X" * 5000},
        "glyph": {"gateway.city.sydney": "\U0010ffff"},
        "tooltip-glyph": {"gateway.location-tooltip": "\U0010ffff {city}"},
    }.items():
        translation(root / ("gateway-" + name), entries)
        if name == "tooltip-glyph":
            path = root / "gateway-tooltip-glyph/locales/fr.json"
            catalog = json.loads(path.read_text())
            catalog["messages"]["gateway.location-tooltip"].update({"format": "icu-mf1", "arguments": {"city": "string"}})
            write_json(path, catalog)
            path = root / "gateway-tooltip-glyph/manifest.json"
            manifest = json.loads(path.read_text())
            manifest["requires"].append("messageformat-v1")
            write_json(path, manifest)
    shutil.copytree(base, root / "gateway-missing-base")
    for path in (root / "gateway-missing-base/locales").glob("*.json"):
        catalog = json.loads(path.read_text())
        catalog["messages"].pop("gateway.city.sydney", None)
        write_json(path, catalog)
    for variant in ("feature", "target"):
        target = root / ("gateway-retired-" + variant)
        manifest = gameplay_pack(target)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if variant == "feature":
            manifest["requires"].append("gateway-selection-v1")
        manifest["behaviors"] = {"old.map": {"script": "scripts/flow.lua", "state_schema": None, "exports": {
            "start": {"function": "start", "arguments": [], "result": "nil"},
            "activate": {"function": "activate", "arguments": ["integer"], "result": "nil"},
        }}}
        manifest["replacements"] = {"hacker-elite:onboarding.gateway-selection": "old.map"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/flow.lua").write_text('return {start=function() return nil end,activate=function(i) return nil end}')
    translation(root / "explanation-failed-start", {"gateway.explanation.body": "\U0010ffff"}, "en")


def app_checks(app, root, data, base, env, timeout=40):
    preferences = root / "gateway-app-preferences"
    preferences.mkdir()
    args = [str(Path(app).resolve()), "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(root / "active"), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf")]
    before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    result = subprocess.run(returning_agent_command(args), cwd=root, env=env, capture_output=True, encoding="utf-8", timeout=timeout, check=False)
    assert result.returncode == 0 and result.stderr == "", result.stderr
    for variant, expected in [("feature", "gateway-selection-v1"), ("target", "onboarding.gateway-selection")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / f"gateway-retired-{variant}")]),
                                cwd=root, env=env, capture_output=True, encoding="utf-8", timeout=timeout, check=False)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    print("Gateway app startup and retired API checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Check gateway selection and optional installed/retail inputs.")
    parser.add_argument("contract", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument("base", type=Path)
    parser.add_argument("--native", action="store_true")
    parser.add_argument("--app", type=Path)
    retail = parser.add_mutually_exclusive_group()
    retail.add_argument("--retail", type=Path)
    retail.add_argument("--retail-macos", type=Path)
    args = parser.parse_args()
    contract, data, base = [str(path.resolve()) for path in (args.contract, args.data, args.base)]
    retail_args = []
    if args.retail or args.retail_macos:
        retail_args = [str((args.retail or args.retail_macos).resolve()), "macos" if args.retail_macos else "windows-linux"]
    with tempfile.TemporaryDirectory(prefix="hacker élite gateway ") as temporary:
        root = Path(temporary)
        fixtures(root, Path(base))
        reload_fixture(root, "locator")
        env = os.environ.copy()
        if args.native:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run(
            [contract, str(root), data, base,
             str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"), *retail_args],
            cwd=root,
            env=env,
            timeout=120,
            check=True,
        )
        if args.app:
            app_checks(str(args.app), root, data, base, env)
