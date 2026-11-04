# SPDX-License-Identifier: GPL-3.0-or-later

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from public_server_about import pack
from registration import fixtures as registration_fixtures

PRESENT = 'host.present("org.example.about:title","org.example.about:body",2); host.location(3,99,106,"org.example.about:ok","org.example.about:location-tooltip");'


def fixtures(root, base):
    registration_fixtures(root, base)
    shared = root / "gateway-shared"
    manifest = gameplay_pack(shared)
    manifest["requires"].append("gateway-locations-v1")
    manifest["dependencies"] = {"org.hackerelite.base": "0.34.0"}
    manifest["behaviors"] = {
        "coordinates": {
            "script": "scripts/flow.lua",
            "exports": {
                "coordinate": {
                    "function": "coordinate",
                    "arguments": ["integer", "boolean", "string"],
                    "result": "integer",
                }
            },
            "state_schema": None,
        }
    }
    manifest["replacements"] = {
        "org.hackerelite.base:world.gateway-locations": "coordinates"
    }
    write_json(shared / "manifest.json", manifest)
    (shared / "scripts/flow.lua").write_text(
        'return {coordinate=function(i,defcon,axis) return (defcon and 100 or 50)+i+(axis=="y" and 10 or 0) end}'
    )
    for name in ("catalog-base", "changed-base"):
        shutil.copytree(base, root / name)
    path = root / "catalog-base/locales/en.json"
    catalog = json.loads(path.read_text())
    catalog["messages"]["gateway.title"]["text"] = "Translated gateway title"
    write_json(path, catalog)
    path = root / "changed-base/scripts/gateway_selection.lua"
    path.write_text(path.read_text() + "\n-- Edited gameplay source.\n")
    variants = {
        "custom": "local count=0; return {start=function() "
        + PRESENT
        + '; return nil end,activate=function(index) count=count+1; if count==1 then host.show_message("org.example.about:title","org.example.about:reply") else host.request_gateway(index) end; return nil end}',
        "silent": "return {start=function() return nil end,activate=function(index) return nil end}",
        "failed-action": "return {start=function() "
        + PRESENT
        + '; return nil end,activate=function(index) host.request_gateway(index); error("discard") end}',
        "wrong-result": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function(index) host.request_gateway(index); return true end}",
        "invalid-request": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function(index) host.request_gateway(8); return nil end}",
        "duplicate-effect": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function(index) host.request_gateway(index); host.request_gateway(index); return nil end}",
        "re-present": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function(index) "
        + PRESENT
        + " return nil end}",
        "loop": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function(index) while true do end end}",
        "module": "host.defcon_map(); return {start=function() return nil end,activate=function(index) return nil end}",
        "missing-feature": "return {start=function() return nil end,activate=function(index) return nil end}",
    }
    for name, presentation in {
        "failed-start": PRESENT + ' error("discard");',
        "duplicate-location": PRESENT + PRESENT.split(";", 1)[1],
        "duplicate-page": PRESENT + PRESENT.split(";", 1)[0],
        "negative": PRESENT.replace("3,99,106", "3,-1,106"),
        "overflow": PRESENT.replace("3,99,106", "3,595,106"),
        "index": PRESENT.replace("3,99,106", "8,99,106"),
        "wrong-type": PRESENT.replace("3,99,106", '"3",99,106'),
        "layout": PRESENT.replace("org.example.about:body", "org.example.about:long"),
        "glyph": PRESENT.replace("org.example.about:ok", "org.example.about:glyph"),
        "foreign": PRESENT.replace("org.example.about:body", "org.other:body"),
        "no-map": PRESENT.split(";", 1)[1],
    }.items():
        variants[name] = (
            "return {start=function() "
            + presentation
            + " return nil end,activate=function(index) return nil end}"
        )
    for name, source in variants.items():
        target = root / ("gateway-" + name)
        pack(target, source)
        path = target / "manifest.json"
        manifest = json.loads(path.read_text())
        manifest["requires"] = ["catalogs-v1", "messageformat-v1", "behaviors-v1"] + (
            [] if name == "missing-feature" else ["gateway-selection-v1"]
        )
        manifest["behaviors"]["page"]["exports"]["activate"]["arguments"] = ["integer"]
        manifest["replacements"] = {
            "org.hackerelite.base:onboarding.gateway-selection": "page"
        }
        write_json(path, manifest)
        for locale in ("en", "fr"):
            path = target / f"locales/{locale}.json"
            catalog = json.loads(path.read_text())
            catalog["messages"]["location-tooltip"] = {
                "format": "icu-mf1",
                "text": "Choose {city}" if locale == "en" else "Choisir {city}",
                "arguments": {"city": "string"},
                "context": "Original custom location tooltip; keep the city argument.",
            }
            write_json(path, catalog)
    target = root / "explanation-failed-start"
    pack(
        target,
        'return {start=function() error("unavailable") end,activate=function() return nil end}',
    )
    path = target / "manifest.json"
    manifest = json.loads(path.read_text())
    manifest["requires"] = [
        "catalogs-v1",
        "messageformat-v1",
        "behaviors-v1",
        "gateway-explanation-v1",
    ]
    manifest["replacements"] = {
        "org.hackerelite.base:onboarding.gateway-explanation": "page"
    }
    write_json(path, manifest)
    target = root / "gateway-publication"
    shutil.copytree(root / "gateway-custom", target)
    path = target / "manifest.json"
    manifest = json.loads(path.read_text())
    manifest["behaviors"]["page"]["state_schema"] = 3
    write_json(path, manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite gateway ") as temporary:
        root = Path(temporary)
        fixtures(root, Path(base))
        subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
                *(
                    [
                        str(Path(sys.argv[5]).resolve()),
                        "macos" if sys.argv[4] == "--retail-macos" else "windows-linux",
                    ]
                    if len(sys.argv) == 6
                    and sys.argv[4] in ("--retail", "--retail-macos")
                    else []
                ),
            ],
            cwd=root,
            timeout=120,
            check=True,
        )
