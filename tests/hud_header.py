# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from session_startup import fixtures as startup_fixtures
from tiff_probe import tiff


def fixtures(root, base):
    startup_fixtures(root, base)
    for stem, size in [("close", 13), *[(f"hud/speed{i}", 15) for i in range(4)]]:
        for suffix, color in [
            ("", (220, 0, 0)),
            ("_h", (0, 0, 220)),
            ("_c", (0, 220, 0)),
        ]:
            target = root / f"graphics/{stem}{suffix}.tif"
            target.parent.mkdir(exist_ok=True, parents=True)
            target.write_bytes(tiff(size, size, 3, bytes(color) * size * size))
    defaults = "resume=function() host.set_speed(1); return nil end, logoff=function() host.request_logoff(); return nil end"
    sources = {
        "silent": "return {select=function() return nil end," + defaults + "}",
        "speed4": "return {select=function() host.set_speed(4); return nil end,"
        + defaults
        + "}",
        "negative": "return {select=function() host.set_speed(-1); return nil end,"
        + defaults
        + "}",
        "large": "return {select=function() host.set_speed(5); return nil end,"
        + defaults
        + "}",
        "after": 'return {select=function() host.set_speed(2); error("discard") end,'
        + defaults
        + "}",
        "duplicate": "return {select=function() host.set_speed(2); host.set_speed(3); return nil end,"
        + defaults
        + "}",
        "wrong": "return {select=function() host.set_speed(2); return true end,"
        + defaults
        + "}",
        "budget": "return {select=function() while true do end end," + defaults + "}",
        "scope": "return {select=function() host.request_logoff(); return nil end,"
        + defaults
        + "}",
        "module": "host.set_speed(2); return {select=function() return nil end,"
        + defaults
        + "}",
        "feature": "return {select=function() return nil end," + defaults + "}",
        "custom": 'local n=0; return {select=function() host.pause("org.example.hud:title","org.example.hud:body"); return nil end,resume=function() host.set_speed(2); return nil end,logoff=function() n=n+1; if n==1 then host.show_message("org.example.hud:title","org.example.hud:body") else host.request_logoff() end; return nil end}',
    }
    for name, source in sources.items():
        pack = root / ("hud-" + name)
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.hud"
        if name != "feature":
            manifest["requires"].append("desktop-header-v1")
        manifest["dependencies"] = {"org.hackerelite.base": "0.65.0"}
        manifest["behaviors"] = {
            "header": {
                "script": "scripts/flow.lua",
                "state_schema": None,
                "exports": {
                    name: {
                        "function": name,
                        "arguments": ["integer"] if name == "select" else [],
                        "result": "nil",
                    }
                    for name in ["select", "resume", "logoff"]
                },
            }
        }
        manifest["replacements"] = {"org.hackerelite.base:desktop.header": "header"}
        write_json(pack / "manifest.json", manifest)
        write_json(
            pack / "locales/en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {"title": message("Pause"), "body": message("En attente")},
            },
        )
        (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite HUD ") as temp:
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
        assert "hud-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
