# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the selected catalogue and atomic purchase against native facts."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    original = (base / "scripts/software_market.lua").read_text()
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["software.market"]
    variants = {
        "bad-size": original.replace("size = 2", "size = -1", 1),
        "bad-upgrade": original.replace('upgrade = ""', 'upgrade = "unsupported"', 1),
        "duplicate": original.replace('id = "decypher"', 'id = "decrypter"'),
        "missing-text": original.replace('key .. ".name"', '"unowned:missing"'),
        "module-host": 'host.charge_description("invalid"); ' + original,
        "schema": original,
        "signature": original,
        "feature": original,
        "empty": 'return {catalogue=function() return nil end,purchase=function() return "denied" end}',
        "error": original.replace('local product = assert(offers[id])', 'error("purchase failed")'),
        "wrong-result": original.replace('local product = assert(offers[id])', 'return true'),
        "budget": original.replace('local product = assert(offers[id])', 'while true do end'),
        "purchase-host": original.replace('local product = assert(offers[id])', 'host.charge_description("invalid")'),
        "overdraft": original.replace('if selected.cost <= balance then', 'if true then'),
        "no-memory": original.replace('if can_place or product.upgrade ~= "" then', 'if true then'),
    }
    # Replacements must remain syntactically valid Lua after an unconditional
    # return or error; substitute the entire purchase function for those cases.
    start = original.index("  purchase = function(")
    for name, body in {"error": 'error("purchase failed")', "wrong-result": "return true",
                       "budget": "while true do end", "purchase-host": 'host.charge_description("invalid"); return "purchased"'}.items():
        variants[name] = original[:start] + "  purchase = function() " + body + " end,\n}\n"
    for name, source in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.192.0"}
        if name != "feature":
            manifest["requires"].append("software-market-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["purchase"]["result"] = "boolean"
        manifest["behaviors"] = {"market": behavior}
        manifest["replacements"] = {"org.hackerelite.base:software.market": "market"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    example = Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve() if "--rule-pack" in sys.argv else repository / "tests/fixtures/rule-packs/org.example.software-market"
    with tempfile.TemporaryDirectory(prefix="hacker élite purchases ") as directory:
        fixtures(Path(directory), base)
        result = subprocess.run([str(binary), directory, str(data), str(base),
                                 str(repository / "docs/evidence/software-catalogue.json"), str(example)],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=150, check=False)
        assert "market-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
