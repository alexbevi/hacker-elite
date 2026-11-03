# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gateway_fixture import map_images
from public_server_about import fixtures as about_fixtures
from public_server_about import pack


def fixtures(root, base):
    about_fixtures(root)
    map_images(root)
    source = (base / "scripts/registration.lua").read_text()
    start = source.split("  submit = function")[0]
    variants = {
        "custom": start
        + 'submit=function(name,password,confirmation) host.show_message("org.example.about:title","org.example.about:reply"); return nil end}',
        "accept": start
        + 'submit=function(name,password,confirmation) host.accept("Custom", "secret"); return nil end}',
        "failed-action": start
        + 'submit=function(name,password,confirmation) host.accept("Discard", "secret"); error("discard") end}',
        "duplicate-effect": start
        + 'submit=function(name,password,confirmation) host.accept("Discard", "secret"); host.accept("Other", "secret"); return nil end}',
        "unsafe": start
        + 'submit=function(name,password,confirmation) host.accept("../escape", "secret"); return nil end}',
        "oversize": start
        + 'submit=function(name,password,confirmation) host.accept("Custom", string.rep("x",33)); return nil end}',
        "wrong-result": start
        + 'submit=function(name,password,confirmation) host.accept("Discard", "secret"); return true end}',
        "loop": start + "submit=function(a,b,c) while true do end end}",
        "silent": "return {start=function() return nil end,submit=function(a,b,c) return nil end}",
        "partial": 'return {start=function() host.field(0,"org.example.about:title","org.example.about:tip","org.example.about:tip", ""); return nil end,submit=function(a,b,c) return nil end}',
        "module": "host.already_registered(); return {start=function() return nil end,submit=function(a,b,c) return nil end}",
        "missing-feature": source,
        "failed-start": start.replace("    return nil", '    error("discard")')
        + "submit=function(a,b,c) return nil end}",
        "long": start.replace('prefix .. "title"', '"org.example.about:long"')
        + "submit=function(a,b,c) return nil end}",
        "re-present": start
        + 'submit=function(a,b,c) host.field(0,"org.example.about:title","org.example.about:tip","org.example.about:tip", ""); return nil end}',
    }
    for name, script in variants.items():
        target = root / ("registration-" + name)
        pack(target, script)
        path = target / "manifest.json"
        manifest = json.loads(path.read_text())
        manifest["requires"] = ["catalogs-v1", "behaviors-v1"] + (
            [] if name == "missing-feature" else ["registration-v1"]
        )
        manifest["behaviors"]["page"]["exports"] = {
            "start": {"function": "start", "arguments": [], "result": "nil"},
            "submit": {
                "function": "submit",
                "arguments": ["string"] * 3,
                "result": "nil",
            },
        }
        manifest["replacements"] = {
            "org.hackerelite.base:onboarding.registration": "page"
        }
        write_json(path, manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite registration ") as temporary:
        root = Path(temporary)
        fixtures(root, Path(base))
        subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
            ],
            cwd=root,
            timeout=90,
            check=True,
        )
