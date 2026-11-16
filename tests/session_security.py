# SPDX-License-Identifier: GPL-3.0-or-later
"""Check session-owned tracing without retail resources or a presentation timer."""

import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def rule(root, base, target, feature, source):
    manifest = gameplay_pack(root)
    manifest["requires"].append(feature)
    manifest["dependencies"] = {"org.hackerelite.base": "0.170.0"}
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
        "world-authentication-v6",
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
        "world-authentication-v6",
        accounts,
    )
    security = (base / "scripts/world_security.lua").read_text()
    for name, source in {
        "description-error": security.replace(
            'if address == "128.185.0.4" then',
            'if address == "128.185.0.4" then error("description failure")',
        ),
        "caught-error": security.replace(
            'host.caught(recent + 1, current + 1, previous, action == 1 and "disconnect" or "none")',
            'host.caught(recent + 1, current + 1, previous,"disconnect"); error("caught failure")',
        ),
        "caught-invalid": security.replace(
            'host.caught(recent + 1, current + 1, previous, action == 1 and "disconnect" or "none")',
            'host.caught(-1,current,previous,"disconnect")',
        ),
    }.items():
        rule(root / name, base, "world.security", "world-security-v8", source)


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
