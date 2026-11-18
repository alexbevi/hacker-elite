# SPDX-License-Identifier: GPL-3.0-or-later
"""Check File Copier phases and x87 work counts without retail resources."""

import copy
import json
import subprocess
import sys
import tempfile
from fractions import Fraction
from pathlib import Path

from catalog_fixture import write_json
from extended_float import rounded
from gameplay_pack_fixture import gameplay_pack


def references():
    cases = []
    for size in [0, 1, 2, 3, 6, 7, 9, 24, 255, 1024, 65535, 65536]:
        for modem in [1, 3, 7, 15, 45, 46, 1024, 100000]:
            for limit in [1, 50, 2147483647]:
                # FSTP rounds size to binary32. FDIVR keeps its binary80 result;
                # the subsequent non-popping FST does not replace that live value.
                size32 = rounded(Fraction(size), 24, -126)
                ratio = rounded(size32 / min(modem, limit), 64)
                required = int(rounded(ratio * 45, 64))
                cases.append(
                    {"size": size, "modem": modem, "limit": limit, "required": required}
                )
    stored_ratio = rounded(Fraction(7, 3), 24, -126)
    assert int(rounded(stored_ratio * 45, 64)) == 104
    assert (
        next(
            c["required"]
            for c in cases
            if c["size"] == 7 and c["modem"] == 3 and c["limit"] == 2147483647
        )
        == 105
    )
    return cases


def fixtures(root, base):
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"][
        "tasks.file-copier"
    ]
    valid = 'host.publish(p,r,c,"none")'
    for name, body in {
        "missing": "",
        "duplicate": valid + ";" + valid,
        "phase": 'host.publish(4,r,c,"none")',
        "negative": 'host.publish(p,-1,c,"none")',
        "extent": 'host.publish(p,1,2,"none")',
        "unbound": 'host.publish(1,1,0,"none")',
        "retire-unbound": 'host.publish(1,1,0,"retire")',
        "bind": 'host.publish(0,1,0,"bind-source")',
        "store": 'host.publish(2,r,c,"store")',
        "attach": 'host.publish(2,r,c,"attach")',
        "clear": 'host.publish(1,1,0,"clear-source")',
        "action": 'host.publish(p,r,c,"invented")',
        "tick-math": "host.ext_integer(1);" + valid,
        "tick-target": "host.target_kind();" + valid,
        "target-work": "host.units();" + valid,
        "random": "host.random31();" + valid,
        "late-error": valid + ';error("copier-private-marker")',
        "result": valid + ";return true",
        "budget": "while true do end",
        "heap": 'local large=string.rep("x",9000000);error(large)',
        "signature": valid,
        "schema": valid,
        "feature": valid,
        "module-host": valid,
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != "feature":
            manifest["requires"].append("file-copier-v1")
        manifest["dependencies"] = {"org.hackerelite.base": "0.218.0"}
        selected = copy.deepcopy(declaration)
        selected["script"] = "scripts/flow.lua"
        if name == "signature":
            selected["exports"]["evaluate"]["arguments"] = ["integer"]
        if name == "schema":
            selected["state_schema"] = 1
        manifest["behaviors"] = {"copier": selected}
        manifest["replacements"] = {"org.hackerelite.base:tasks.file-copier": "copier"}
        write_json(folder / "manifest.json", manifest)
        prefix = "host.source_bound();" if name == "module-host" else ""
        (folder / "scripts/flow.lua").write_text(
            prefix + "return {evaluate=function(e,p,r,c) " + body + " end}"
        )


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent
        / "tests/fixtures/rule-packs/org.example.file-copier"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite file copier ") as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / "reference.json", references())
        result = subprocess.run(
            [str(binary), str(data), str(base), str(root), str(example)],
            cwd=root,
            capture_output=True,
            text=True,
            timeout=150,
            check=False,
        )
        assert "copier-private-marker" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
