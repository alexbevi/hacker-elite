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
    for name in ["email", "mission"]:
        for suffix, color in [
            ("", (220, 0, 0)),
            ("_h", (0, 0, 220)),
            ("_c", (0, 220, 0)),
        ]:
            (root / f"graphics/hud/{name}{suffix}.tif").write_bytes(
                tiff(24, 24, 3, bytes(color) * 24 * 24)
            )
    duration = (
        'duration=function(kind,phase) return phase=="arrival" and 1000 or 300 end,'
    )
    variants = {
        "silent": duration + "activate=function() return nil end",
        "close": duration
        + "activate=function(kind,index,id,selected) assert(kind=='message' and index==0 and id==1 and not selected); host.close(); return nil end",
        "custom": duration
        + 'activate=function() n=n+1; if n%2==1 then host.show_message("org.example.notifications:title","org.example.notifications:body") else host.open() end; return nil end',
        "duplicate": duration
        + "activate=function() host.open(); host.close(); return nil end",
        "wrong": duration + "activate=function() host.open(); return true end",
        "after": duration + 'activate=function() host.open(); error("discard") end',
        "budget": duration + "activate=function() while true do end end",
        "foreign": duration
        + 'activate=function() host.show_message("org.other:title","org.other:body"); return nil end',
        "zero": "duration=function() return 0 end, activate=function() host.open(); return nil end",
        "negative": "duration=function() return -1 end, activate=function() return nil end",
        "large": "duration=function() return 2147483648 end, activate=function() return nil end",
        "fraction": "duration=function() return 1.5 end, activate=function() return nil end",
        "scope": "duration=function() host.open(); return 1 end, activate=function() return nil end",
        "module": duration + "activate=function() return nil end",
        "feature": duration + "activate=function() return nil end",
        "signature": duration + "activate=function() return nil end",
        "reflow": 'duration=function(kind,phase) if phase=="reflow" then host.open() end; return 1000 end, activate=function() host.open(); return nil end',
    }
    for name, source in variants.items():
        target = root / ("notifications-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.notifications"
        if name != "feature":
            manifest["requires"] += ["desktop-notifications-v1", "desktop-notifications-sounds-v1"]
        manifest["dependencies"] = {"org.hackerelite.base": "0.62.0"}
        manifest["behaviors"] = {
            "notifications": {
                "script": "scripts/flow.lua",
                "state_schema": None,
                "exports": {
                    "arrive": {"function": "arrive", "arguments": ["string", "integer", "integer"], "result": "nil"},
                    "duration": {
                        "function": "duration",
                        "arguments": ["string", "string"],
                        "result": "integer",
                    },
                    "activate": {
                        "function": "activate",
                        "arguments": ["string", "integer", "integer", "boolean"],
                        "result": "boolean" if name == "signature" else "nil",
                    },
                },
            }
        }
        manifest["replacements"] = {
            "org.hackerelite.base:desktop.notifications": "notifications"
        }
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
        prefix = "host.open();" if name == "module" else ""
        (target / "scripts/flow.lua").write_text(
            prefix + "local n=0; return {arrive=function() return nil end," + source + "}", encoding="utf-8"
        )


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite notifications ") as temp:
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
