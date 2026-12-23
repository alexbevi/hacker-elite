# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected authentication, stale grants, connection publication and restore."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["world.authentication"]
    variants = {
        "denied": "host.deny(); return nil",
        "partial": "host.grant(name,5); error(code)",
        "duplicate": "host.grant(name,5); host.deny(); return nil",
        "missing": "return nil",
        "bad-name": 'host.grant(string.char(255),5); return nil',
        "bad-level": "host.grant(name,-1); return nil",
        "wrong-result": "host.grant(name,5); return true",
        "budget": "while true do end",
        "permission-error": "host.grant(name,5); return nil",
        "permission-host": "host.grant(name,5); return nil",
        "feature": "host.grant(name,5); return nil",
        "signature": "host.grant(name,5); return nil",
        "schema": "host.grant(name,5); return nil",
        "requires": "host.grant(name,5); return nil",
        "retired-v3": "return nil",
        "retired-v4": "return nil",
        "retired-v5": "return nil",
        "retired-v6": "return nil",
        "retired-v7": "return nil",
        "retired-v8": "return nil",
        "retired-v9": "return nil",
        "module-error": "return nil",
        "canonical-custom": "return nil",
        "canonical-index": "return nil",
        "canonical-error": "return nil",
        "canonical-host-phase": "return nil",
        "connection-custom": "return nil",
        "connection-invalid": "return nil",
        "connection-error": "return nil",
        "connection-host": "return nil",
    }
    for name, body in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.1.0"}
        if name != "feature":
            manifest["requires"].append("world-authentication-" + name.removeprefix("retired-") if name.startswith("retired-") else "world-authentication-v10")
        if name == "requires":
            manifest["requires"].remove("behaviors-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "signature":
            behavior["exports"]["authenticate"]["arguments"] = ["string"]
        if name == "schema":
            behavior["state_schema"] = 1
        manifest["behaviors"] = {"authentication": behavior}
        manifest["replacements"] = {"org.hackerelite.base:world.authentication": "authentication"}
        permission = 'error("permission failure")' if name == "permission-error" else 'host.deny(); return true' if name == "permission-host" else "return true"
        source = 'return {password=function(c) host.deny();return nil end,cypher=function(u) host.deny();return nil end,connection=function() return "allowed" end, authenticate=function(address,name,code,registered_name,registered_code) ' + body + '; end, permits=function() ' + permission + ' end, credential=function() host.deny(); return nil end}'
        if name == "module-error":
            source = 'error("authentication module failed")'
        if name.startswith("connection-"):
            source = behavior_script(base, "world.authentication").read_text()
            body = {'connection-custom': 'if source_address == "10.20.30.40" and company == source_company then return "offline" end',
                    'connection-invalid': 'return "invented"', 'connection-error': 'error("private data")',
                    'connection-host': 'host.account_code(0)'}[name]
            source = source.replace('if not running then return "offline" end', 'do ' + body + ' end\n        if not running then return "offline" end')
        if name.startswith("canonical-"):
            source = behavior_script(base, "world.authentication").read_text()
            if name == "canonical-custom":
                source = source.replace("host.account_security(i)", "9").replace("host.login_difficulty()", "host.login_difficulty() + 5")
            elif name == "canonical-index":
                source = source.replace("host.account_name(i)", "host.account_name(256)")
            elif name == "canonical-error":
                marker = "local code = host.account_code(i)"
                assert marker in source
                source = source.replace(marker, "local code = error(host.account_code(i))")
            else:
                source = source.replace("local threshold\n", "host.account_code(0)\n        local threshold\n")
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve() if "--rule-pack" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.authentication"
    with tempfile.TemporaryDirectory(prefix="hacker élite authentication ") as directory:
        fixtures(Path(directory), base)
        result = subprocess.run([str(contract), str(data), str(base), directory, str(example)],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=120, check=False)
        assert "authentication-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
