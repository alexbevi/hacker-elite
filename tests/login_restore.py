# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop import behavior_pack
from login_loading import custom
from onboarding_profile import record
from session_startup import fixtures as startup_fixtures


def fixtures(root, base):
    startup_fixtures(root, base)
    (root / "active/Agent.usr").write_bytes(record())
    variants = {
        "silent": "return {report=function() return nil end}",
        "custom": 'local n=0; return {report=function(status,stage) assert(status=="ready"); n=n+1; if n==1 then host.show_message("org.example.loading:title","org.example.loading:first") else host.request_restore() end; return nil end}',
        "force": "return {report=function() host.request_restore(); return nil end}",
        "v1-force": "return {report=function() host.request_restore(); return nil end}",
        "after-restore": 'return {report=function() host.request_restore(); error("discard") end}',
        "wrong-result": "return {report=function() host.request_restore(); return true end}",
        "duplicate": "return {report=function() host.request_restore(); host.request_restore(); return nil end}",
        "mixed": 'return {report=function() host.request_restore(); host.show_message("org.example.loading:title","org.example.loading:first"); return nil end}',
        "module": "host.request_restore(); return {report=function() return nil end}",
    }
    for name, source in variants.items():
        target = root / ("restore-" + name)
        custom(target, source)
        path = target / "manifest.json"
        manifest = json.loads(path.read_text())
        if name != "v1-force":
            manifest["requires"].append("login-restore-v1")
        write_json(path, manifest)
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
    # A coherent active selection can require state the engine cannot yet import.
    target = root / "restore-state"
    custom(target, variants["force"])
    path = target / "manifest.json"
    manifest = json.loads(path.read_text())
    manifest["requires"].append("login-restore-v1")
    manifest["behaviors"]["feedback"]["state_schema"] = 7
    write_json(path, manifest)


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
