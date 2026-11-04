# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack
from hud_header import fixtures as header_fixtures
from tiff_probe import tiff


def fixtures(root, base):
    header_fixtures(root, base)
    for kind, stem in enumerate(["close", "link", "add"]):
        for mode, suffix in enumerate(["", "_h", "_c"]):
            color = (30 + kind * 70, 40 + mode * 70, 50)
            (root / f"graphics/{stem}{suffix}.tif").write_bytes(
                tiff(13, 13, 3, bytes(color) * 13 * 13)
            )
    sources = {
        "silent": "activate=function() return nil end",
        "redirect": 'activate=function(action,address,display) assert(action=="connect" and #address>0 and display>=0); host.set_display(2); return nil end',
        "remove-protected": "activate=function() host.remove(); return nil end",
        "custom": 'activate=function() n=n+1; if n%2==1 then host.show_message("org.example.links:title","org.example.links:body") else host.request_connect() end; return nil end',
        "duplicate": "activate=function() host.remove(); host.set_display(1); return nil end",
        "wrong": "activate=function() host.remove(); return true end",
        "after": 'activate=function() host.remove(); error("discard") end',
        "negative": "activate=function() host.set_display(-1); return nil end",
        "large": "activate=function() host.set_display(3); return nil end",
        "budget": "activate=function() while true do end end",
        "foreign": 'activate=function() host.show_message("org.other:title","org.other:body"); return nil end',
        "module": "activate=function() return nil end",
        "feature": "activate=function() return nil end",
        "signature": "activate=function() return nil end",
        "schema": "activate=function() return nil end",
    }
    for name, source in sources.items():
        target = root / ("links-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.links"
        if name != "feature":
            manifest["requires"].append("desktop-links-v1")
        manifest["dependencies"] = {"org.hackerelite.base": "0.35.0"}
        manifest["behaviors"] = {
            "links": {
                "script": "scripts/flow.lua",
                "state_schema": 1 if name == "schema" else None,
                "exports": {
                    "activate": {
                        "function": "activate",
                        "arguments": ["string", "string", "integer"],
                        "result": "boolean" if name == "signature" else "nil",
                    }
                },
            }
        }
        manifest["replacements"] = {"org.hackerelite.base:desktop.links": "links"}
        write_json(target / "manifest.json", manifest)
        write_json(
            target / "locales/en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {
                    "title": message("Liens"),
                    "body": message("Choisissez encore"),
                },
            },
        )
        prefix = "host.remove();" if name == "module" else ""
        (target / "scripts/flow.lua").write_text(
            prefix + "local n=0; return {" + source + "}", encoding="utf-8"
        )
    target = root / "names"
    key = "session.host.test"
    manifest, _ = translation_fixture(
        target,
        namespace="org.hackerelite.base",
        locale="en",
        messages={key: message("A\u0301" * 100)},
        replaces=[key],
    )
    manifest["dependencies"]["org.hackerelite.base"] = "0.35.0"
    write_json(target / "manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite Links ") as temp:
        fixtures(Path(temp), Path(base))
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=130,
            check=False,
        )
        assert "links-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
