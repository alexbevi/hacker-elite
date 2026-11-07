# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from hud_header import fixtures as header_fixtures
from tiff_probe import tiff


def fixtures(root, base):
    header_fixtures(root, base)
    for name, color in [
        ("worldmapsmall", (20, 40, 60)),
        ("worldmapsmall_defcon", (70, 90, 110)),
    ]:
        (root / f"graphics/{name}.tif").write_bytes(
            tiff(188, 100, 3, bytes(color) * 188 * 100)
        )
    advance = "advance=function(elapsed) return elapsed>100 end,"
    variants = {
        "silent": "advance=function() return false end,activate=function() return nil end",
        "fast": "advance=function() return true end,activate=function() return nil end",
        "redirect": advance
        + 'activate=function(action,connected) assert(action=="expand" and connected); host.disconnect(); return nil end',
        "custom": advance
        + 'activate=function() n=n+1; if n%2==1 then host.show_message("org.example.map:title","org.example.map:body") else host.expand() end; return nil end',
        "duplicate": advance
        + "activate=function() host.expand(); host.disconnect(); return nil end",
        "wrong": advance + "activate=function() host.expand(); return true end",
        "after": advance + 'activate=function() host.expand(); error("discard") end',
        "budget": advance + "activate=function() while true do end end",
        "foreign": advance
        + 'activate=function() host.show_message("org.other:title","org.other:body"); return nil end',
        "inactive": advance + "activate=function() host.disconnect(); return nil end",
        "advance-result": "advance=function() return 1 end,activate=function() host.expand(); return nil end",
        "advance-scope": "advance=function() host.expand(); return true end,activate=function() host.expand(); return nil end",
        "advance-budget": "advance=function() while true do end end,activate=function() host.expand(); return nil end",
        "module": advance + "activate=function() return nil end",
        "feature": advance + "activate=function() return nil end",
        "signature": advance + "activate=function() return nil end",
    }
    for name, source in variants.items():
        target = root / ("map-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.map"
        if name != "feature":
            manifest["requires"].append("desktop-compact-map-v1")
        manifest["dependencies"] = {"org.hackerelite.base": "0.73.0"}
        manifest["behaviors"] = {
            "map": {
                "script": "scripts/flow.lua",
                "state_schema": None,
                "exports": {
                    "advance": {
                        "function": "advance",
                        "arguments": ["integer"],
                        "result": "boolean",
                    },
                    "activate": {
                        "function": "activate",
                        "arguments": ["string", "boolean"],
                        "result": "boolean" if name == "signature" else "nil",
                    },
                },
            }
        }
        manifest["replacements"] = {"org.hackerelite.base:desktop.compact-map": "map"}
        write_json(target / "manifest.json", manifest)
        write_json(
            target / "locales/en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {
                    "title": message("Encore"),
                    "body": message("Cliquez encore"),
                },
            },
        )
        prefix = "host.expand();" if name == "module" else ""
        (target / "scripts/flow.lua").write_text(
            prefix + "local n=0; return {" + source + "}", encoding="utf-8"
        )


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite compact map ") as temp:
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
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
