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
    for name in ["software", "hardware", "memory", "status", "finance", "newmail"]:
        size = 53 if name == "software" else 24
        for suffix, color in [
            ("", (220, 0, 0)),
            ("_h", (0, 0, 220)),
            ("_c", (0, 220, 0)),
        ]:
            (root / f"graphics/hud/{name}{suffix}.tif").write_bytes(
                tiff(size, size, 3, bytes(color) * size * size)
            )
    durations = "duration=function(i) return 200+i*100 end,"
    variants = {
        "silent": durations + "activate=function() return nil end",
        "redirect": durations
        + 'activate=function() host.navigate("memory"); return nil end',
        "custom": durations
        + 'activate=function() n=n+1; if n==1 then host.show_message("org.example.toolbar:title","org.example.toolbar:body") else host.navigate("status") end; return nil end',
        "duplicate": durations
        + 'activate=function() host.navigate("hardware"); host.navigate("none"); return nil end',
        "wrong": durations
        + 'activate=function() host.navigate("hardware"); return true end',
        "after": durations
        + 'activate=function() host.navigate("hardware"); error("discard") end',
        "unknown": durations
        + 'activate=function() host.navigate("other"); return nil end',
        "budget": durations + "activate=function() while true do end end",
        "zero": 'duration=function() return 0 end, activate=function() host.navigate("hardware"); return nil end',
        "negative": "duration=function() return -1 end, activate=function() return nil end",
        "large": "duration=function() return 2147483648 end, activate=function() return nil end",
        "fraction": "duration=function() return 1.5 end, activate=function() return nil end",
        "scope": 'duration=function() host.navigate("hardware"); return 10 end, activate=function() return nil end',
        "module": durations + "activate=function() return nil end",
        "feature": durations + "activate=function() return nil end",
        "signature": durations + "activate=function() return nil end",
    }
    for name, source in variants.items():
        target = root / ("toolbar-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.toolbar"
        if name != "feature":
            manifest["requires"].append("desktop-toolbar-v1")
        manifest["dependencies"] = {"org.hackerelite.base": "0.40.0"}
        manifest["behaviors"] = {
            "toolbar": {
                "script": "scripts/flow.lua",
                "state_schema": None,
                "exports": {
                    "duration": {
                        "function": "duration",
                        "arguments": ["integer"],
                        "result": "integer",
                    },
                    "activate": {
                        "function": "activate",
                        "arguments": ["string", "string"],
                        "result": "boolean" if name == "signature" else "nil",
                    },
                },
            }
        }
        manifest["replacements"] = {"org.hackerelite.base:desktop.toolbar": "toolbar"}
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
        prefix = 'host.navigate("none");' if name == "module" else ""
        (target / "scripts/flow.lua").write_text(
            prefix + "local n=0; return {" + source + "}", encoding="utf-8"
        )


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite toolbar ") as temp:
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
