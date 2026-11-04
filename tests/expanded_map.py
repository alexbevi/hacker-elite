# SPDX-License-Identifier: GPL-3.0-or-later
import copy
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
    for name, colour in [
        ("worldmaplarge", (20, 40, 60)),
        ("worldmaplarge_defcon", (70, 90, 110)),
    ]:
        (root / f"graphics/{name}.tif").write_bytes(tiff(8, 8, 3, bytes(colour) * 64))
    exports = {
        "present": {
            "function": "present",
            "arguments": ["integer", "boolean", "boolean", "boolean", "boolean"],
            "result": "string",
        },
        "advance": {
            "function": "advance",
            "arguments": ["integer"],
            "result": "boolean",
        },
        "activate": {
            "function": "activate",
            "arguments": ["string", "string", "boolean", "integer", "number"],
            "result": "nil",
        },
    }
    present = 'present=function(display,saved,routed,localhost,referenced) if localhost or routed or (saved and display>0) then return "white" end return "hidden" end,'
    advance = "advance=function(elapsed) return elapsed>200 end,"
    variants = {
        "silent": present
        + "advance=function() return false end,activate=function() return nil end",
        "redirect": present
        + advance
        + 'activate=function() host.request("close",""); return nil end',
        "status": present
        + advance
        + 'activate=function() n=n+1; if n==1 then host.status("org.example.expanded:status",50) else host.request("close","") end return nil end',
        "visible": 'present=function() return "green" end,'
        + advance
        + "activate=function() return nil end",
        "hidden": 'present=function() return "hidden" end,'
        + advance
        + "activate=function() return nil end",
        "after": present
        + advance
        + 'activate=function() host.set_zoom(4.0); error("discard") end',
        "duplicate": present
        + advance
        + 'activate=function() host.set_zoom(4.0); host.request("close",""); return nil end',
        "budget": present + advance + "activate=function() while true do end end",
        "wrong": present
        + advance
        + 'activate=function() host.request("close",""); return true end',
        "foreign": present
        + advance
        + 'activate=function() host.status("org.other:status",50); return nil end',
        "connected": present
        + advance
        + 'activate=function() host.request("load",""); return nil end',
        "advance-scope": present
        + 'advance=function() host.request("close",""); return true end,activate=function() return nil end',
        "present-scope": 'present=function() host.set_zoom(4.0); return "white" end,'
        + advance
        + "activate=function() return nil end",
        "style": 'present=function() return "blue" end,'
        + advance
        + "activate=function() return nil end",
        "module": present + advance + "activate=function() return nil end",
        "feature": present + advance + "activate=function() return nil end",
        "signature": present + advance + "activate=function() return nil end",
        "schema": present + advance + "activate=function() return nil end",
    }
    for variant, source in variants.items():
        pack = root / ("expanded-" + variant)
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.expanded"
        manifest["dependencies"] = {"org.hackerelite.base": "0.36.0"}
        if variant != "feature":
            manifest["requires"].append("desktop-expanded-map-v1")
        declaration = {
            "script": "scripts/map.lua",
            "state_schema": 1 if variant == "schema" else None,
            "exports": copy.deepcopy(exports),
        }
        if variant == "signature":
            declaration["exports"]["advance"]["result"] = "integer"
        manifest["behaviors"] = {"map": declaration}
        manifest["replacements"] = {"org.hackerelite.base:desktop.expanded-map": "map"}
        write_json(pack / "manifest.json", manifest)
        write_json(
            pack / "locales/en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {"status": message("Café")},
            },
        )
        prefix = 'host.request("close","");' if variant == "module" else ""
        (pack / "scripts/map.lua").write_text(
            prefix + "local n=0; return {" + source + "}\n", encoding="utf-8"
        )


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite expanded map ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        font = Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"
        result = subprocess.run(
            [contract, str(root), data, base, str(font)],
            cwd=root,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=280,
        )
        assert "map-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
