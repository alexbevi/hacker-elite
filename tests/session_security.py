# SPDX-License-Identifier: GPL-3.0-or-later
"""Check session-owned tracing without retail resources or a presentation timer."""

import copy
import json
import re
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def rule(root, base, target, feature, source, identifier="org.example.flow"):
    manifest = gameplay_pack(root)
    manifest["id"] = identifier
    manifest["requires"].append(feature)
    manifest["dependencies"] = {"org.hackerelite.base": "0.1.0"}
    declaration = copy.deepcopy(
        json.loads((base / "manifest.json").read_text())["behaviors"][target]
    )
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"rule": declaration}
    manifest["replacements"] = {"org.hackerelite.base:" + target: "rule"}
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text(source)


def fixtures(root, base):
    auth = (base / "scripts/world_authentication.lua").read_text()
    marker = (
        "authenticate = function(address, name, code, registered_name, registered_code)"
    )
    failure = auth.replace(
        marker,
        marker
        + '\n        if name=="explode" then host.grant(name,1); error(code) end',
    )
    rule(
        root / "auth-error",
        base,
        "world.authentication",
        "world-authentication-v10",
        failure,
    )
    accounts = auth.replace(
        marker,
        marker
        + """
        if address=="128.185.0.4" then
            if name=="guest" and code=="valid" then host.grant(name,7)
            elseif name=="root" and code=="valid" then host.grant(name,1)
            elseif name=="rosebud" and code=="rosebud" then host.grant(name,9)
            else host.deny() end
            return nil
        end""",
    )
    rule(
        root / "accounts",
        base,
        "world.authentication",
        "world-authentication-v10",
        accounts,
    )
    security = (base / "scripts/world_security.lua").read_text()
    start = security.index("local function variance(base)")
    end = security.index("local function running_system", start)
    practice = security[:start] + "local function variance(base) return 90 end\n\n" + security[end:]
    practice = practice.replace("false, 0, now\n", "false, 0, now + 90\n")
    rule(root / "logged-security", base, "world.security", "world-security-v10", practice,
         "org.example.loggedsecurity")
    path=root/'logged-security/manifest.json';model=json.loads(path.read_text())
    model['requires'].append('caught-immediate-v2')
    declaration=copy.deepcopy(json.loads((base/'manifest.json').read_text())['behaviors']['world.caught-immediate'])
    declaration['script']='scripts/immediate.lua';model['behaviors']['immediate']=declaration
    model['replacements']['org.hackerelite.base:world.caught-immediate']='immediate';write_json(path,model)
    (root/'logged-security/scripts/immediate.lua').write_text(security.replace('+ 1 + 0x80000000','+ 2 + 0x80000000'))

    rule(root / "refused-connection", base, "world.authentication", "world-authentication-v10",
         auth.replace('if not running then return "offline" end', 'if true then return "offline" end'),
         "org.example.refused")
    rule(root / "trace-on-connect", base, "world.security", "world-security-v10",
         security.replace("monitor, index, flagged, scan_due = 0, 0, -1, 0",
                          "monitor, index, flagged, scan_due = 0, 0, -1, 0\n        begin_trace()"),
         "org.example.connecttrace")
    rule(root/'description-error',base,'world.security','world-security-v10',security.replace(
        'local function describe(address, bank)','local function describe(address, bank) if address=="128.185.0.4" then error("description failure") end'))
    for name,body in [('caught-error','host.counters(recent,current,previous);error("caught failure")'),
                      ('caught-invalid','host.counters(2147483648,current,previous)')]:
        source=security.replace('local function caught_immediate(action, size, recent, current, previous)',
            'local function caught_immediate(action, size, recent, current, previous)\n'+body)
        assert source!=security
        rule(root/name,base,'world.caught-immediate','caught-immediate-v2',source)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent
        / "tests/fixtures/rule-packs/org.example.security"
    )
    with tempfile.TemporaryDirectory(
        prefix="hacker élite security owner "
    ) as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run(
            [str(binary), str(data), str(base), str(root), str(example)],
            cwd=root,
            capture_output=True,
            text=True,
            timeout=150,
            check=False,
        )
        assert "security-owner-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)

        baseline = None
        for name, flags in [("off", []), ("v1", ["-v", "--debug=tracing"]),
                            ("v2", ["-vv", "--debug=tracing"]),
                            ("v3", ["-vvv", "--debug=tracing"]),
                            ("connections", ["-vvv", "--debug=connections"])]:
            folder = root / name
            folder.mkdir()
            fixtures(folder, base)
            traced = subprocess.run(
                [str(binary), *flags, str(data), str(base), str(folder), str(example), "--trace-logging"],
                cwd=folder, capture_output=True, text=True, timeout=30, check=False)
            assert traced.returncode == 0, traced.stderr
            assert "security-owner-private-key" not in traced.stdout + traced.stderr
            if baseline is None:
                baseline = traced.stdout
            assert traced.stdout == baseline, f"Logging changed accepted world/RNG/security under {name}"
            segments, key = {}, None
            for line in traced.stderr.splitlines():
                marker = re.fullmatch(r"TRACE_CHECK (default|custom|refused) (\S+)", line)
                if marker:
                    key = marker.groups()
                    segments[key] = []
                elif line.startswith("[tracing]"):
                    assert key, line
                    segments[key].append(line)
            assert not segments["refused", "connect"], traced.stderr
            if name in ("off", "connections"):
                assert not any(segments.values()), traced.stderr
                continue
            for provider in ("default", "custom"):
                def records(phase):
                    return segments[provider, phase]
                assert len(records("start")) == 1 and "started" in records("start")[0]
                assert "trigger=password-target" in records("start")[0]
                for phase in ("repeat", "prepared", "boundary", "terminal-prepared", "stop-repeat"):
                    assert not any("Active trace" in line for line in records(phase)), (phase, records(phase))
                assert len(records("stale")) == 1 and "publication rejected" in records("stale")[0]
                assert "reason=stale-consumed-or-inactive" in records("stale")[0]
                caught = [line for line in records("caught") if "caught" in line]
                assert len(caught) == 1 and "progress=3/3" in caught[0] and "outcome=disconnect" in caught[0]
                assert "target=128.185.0.4" in caught[0]
                assert not any("stopped" in line for line in records("caught")), records("caught")
                for phase, reason in [("stop", "end-trace"), ("replace", "connection-replaced"),
                                      ("disconnect", "disconnect"), ("restore", "restore"),
                                      ("reset", "session-reset")]:
                    stopped = [line for line in records(phase) if "stopped" in line]
                    assert len(stopped) == 1 and f"reason={reason}" in stopped[0], (phase, records(phase))
                hops = [line for phase in ("hop", "second-hop", "caught") for line in records(phase)
                        if "advanced" in line]
                if name == "v1":
                    assert not hops
                else:
                    assert len(hops) == 3, hops
                    for line, reached, progress in zip(hops, ("458.615.48.651", "128.185.0.8", "127.0.0.1"),
                                                       ("1/3", "2/3", "3/3")):
                        assert f"reached={reached}" in line and f"progress={progress}" in line, line
                        assert "game-date=" in line and "deadline=" in line and "nominal-remaining=" in line
                assert all(int(re.search(r"\[v(\d)\]", line)[1]) <= int(name[1:])
                           for lines in segments.values() for line in lines)
        print("Tracing levels, publication/retirement and logging-off/on default/custom state/RNG checks passed")
