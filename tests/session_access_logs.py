# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected native log vectors, checked session publication and saved continuation."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    manifest = json.loads((base / "manifest.json").read_text())
    source = behavior_script(base, "world.access-logs").read_text()
    marker = source[source.rfind("return {"):].strip()
    assert source.count(marker) == 1
    for name, script in {
        "custom": source.replace('host.route_address(hop - 1), 2, 0', 'host.route_address(hop - 1), 42, 0'),
        "connect-error": source.replace(marker, marker.replace('connect = connect',
            'connect = function() connect(); error("access-log-private-body") end')),
        "login-error": source.replace(marker, marker.replace('login = login',
            'login = function(name, level) login(name, level); error("access-log-private-body") end')),
        "actor-custom": source.replace('append(c, source, 3, suspicious)', 'append(c, source, 43, suspicious)'),
        "actor-error": source.replace(marker, marker.replace('disconnect = disconnect',
            'disconnect = function(tracing, traced) disconnect(tracing, traced); error("access-log-private-body") end')),
        "scope-error": source.replace(marker, marker.replace('connect = connect',
            'connect = function() host.mark_suspicious(host.route_computer(0), 0, 1); return true end')),
        "record-scope-error": source.replace('records = records', 'records = function() host.password_text(); return true end'),
        "record-number-error": source.replace('record_commit = record_commit', 'record_commit = function(n) host.record_commit_text(n + 1); return true end'),
    }.items():
        path = root / name
        pack = gameplay_pack(path)
        pack["requires"].append("access-logs-v5")
        pack["dependencies"] = {"org.hackerelite.base": manifest["version"]}
        declaration = copy.deepcopy(manifest["behaviors"]["world.access-logs"])
        declaration["exports"].pop("console")
        declaration["exports"].pop("file_row")
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"logs": declaration}
        pack["replacements"] = {"org.hackerelite.base:world.access-logs": "logs"}
        write_json(path / "manifest.json", pack)
        (path / "scripts/flow.lua").write_text(script)
    manifest = gameplay_pack(root / "retired-v4")
    manifest["requires"].append("access-logs-v4")
    manifest["dependencies"] = {"org.hackerelite.base": json.loads((base / "manifest.json").read_text())["version"]}
    write_json(root / "retired-v4/manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="hacker élite access logs ") as folder:
        root = Path(folder)
        fixtures(root,base)
        outputs = []
        for name, flags in [("off", []), ("on", ["--logging"])]:
            home = root / name
            result = subprocess.run([str(binary),str(data),str(base),str(home),*flags],
                capture_output=True,text=True,timeout=90)
            assert result.returncode == 0, result.stderr
            assert not any(private in result.stderr for private in
                ["access-log-private-body", "entered-private-sentinel", "ordinary-private-key", "User [reader]",
                 "access-log-owner-key", "read-code"])
            outputs.append(result.stdout)
            if flags:
                assert "Access logs committed event=connect" in result.stderr
                assert "appended=3 marked=0 scope=handled" in result.stderr
                assert "event=disconnect" in result.stderr and "appended=1 marked=1" in result.stderr
                assert "provider=org.example.flow:logs" in result.stderr
            else:
                assert not result.stderr, result.stderr
            saved = {p: (p.read_bytes(),p.stat().st_mtime_ns) for p in home.rglob('*') if p.is_file()}
            check = subprocess.run([str(binary),str(data),str(base),str(home),"--inspect"],
                capture_output=True,text=True,timeout=30)
            assert check.returncode == 0, check.stderr
            assert saved == {p: (p.read_bytes(),p.stat().st_mtime_ns) for p in home.rglob('*') if p.is_file()}
        assert outputs[0] == outputs[1], "Tracing diagnostics changed saved evidence or RNG"
    print("Connection/login/disconnect logs, native suspicion bounds, replacement, rollback and restart passed")
