# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop import behavior_pack
from gameplay_pack_fixture import gameplay_pack
from onboarding_profile import record
from session_startup import fixtures as startup_fixtures


def fixtures(root, base):
    startup_fixtures(root, base)
    (root / "active/Agent.usr").write_bytes(record())
    for name, schema in [("changed", None), ("state", 7)]:
        target = root / ("restore-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.restore-clock"
        manifest["dependencies"] = {"org.hackerelite.base": "0.79.0"}
        manifest["requires"].append("session-clock-v1")
        manifest["behaviors"] = {"clock": {"script": "scripts/flow.lua", "state_schema": schema,
            "exports": {"advance": {"function": "advance", "arguments": ["integer", "integer"], "result": "integer"}}}}
        manifest["replacements"] = {"org.hackerelite.base:session.clock": "clock"}
        (target / "scripts/flow.lua").write_text("-- Identity/state fixture\n" + (base / "scripts/session_clock.lua").read_text(), encoding="utf-8")
        write_json(target / "manifest.json", manifest)
    for name, tail in {
        "custom": "return nil",
        "failed": 'error("discard restored page")',
    }.items():
        behavior_pack(
            root / ("restore-desktop-" + name),
            "org.hackerelite.base:desktop.navigation",
            "desktop-navigation-v1",
            {"start": ["string"], "request": ["string", "string"]},
            'return {start=function(kind) assert(kind=="login"); '
            'host.show_gateway(kind,"org.example.desktop:blank","org.example.desktop:blank",'
            '"org.example.desktop:ready","org.example.desktop:ok","org.example.desktop:tip","",""); '
            + tail
            + ' end,request=function() host.show_links("",""); return nil end}',
        )


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite login restore ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=180,
            check=False,
        )
        assert "restore-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
