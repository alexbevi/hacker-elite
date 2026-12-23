# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the selected catalogue and atomic purchase against native facts."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    original = behavior_script(base, "software.market").read_text()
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
        "overdraft": original.replace('if price <= balance then', 'if true then'),
        "suppress-fine": original.replace('if price <= balance then', 'if true then'),
        "balance-error": original.replace('if price <= balance then', 'if true then'),
        "assignment-error": original.replace('if price <= balance then', 'if true then'),
        "no-memory": original.replace('if can_place or product.upgrade ~= "" then', 'if true then'),
    }
    # Replacements must remain syntactically valid Lua after an unconditional
    # return or error; substitute the entire purchase function for those cases.
    start = original.index("  purchase = function(")
    for name, body in {"error": 'error("purchase failed")', "wrong-result": "return true",
                       "budget": "while true do end", "purchase-host": 'host.charge_description("invalid"); return "purchased"'}.items():
        variants[name] = original[:start] + "  purchase = function() " + body + " end,\n}\n"
    quote_bodies = {
        "missing-price": 'return "purchased"',
        "negative-price": 'host.price(-1); return "purchased"',
        "duplicate-price": 'host.price(5); host.price(5); return "purchased"',
        "large-price": 'host.price(2147483648); return "purchased"',
        "invalid-outcome": 'host.price(5); return "invalid"',
    }
    start = original.index("  quote = function(")
    for name, body in quote_bodies.items():
        variants[name] = original[:start] + f"  quote = function() {body} end,\n}}\n"
    for name, source in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.1.0"}
        if name != "feature":
            manifest["requires"].append("software-market-v1")
        behavior = copy.deepcopy(declaration)
        if name in quote_bodies:
            manifest["requires"].append("software-market-quotes-v2")
            del behavior["exports"]["purchase"]
            del behavior["exports"]["quote"]["optional"]
        else:
            del behavior["exports"]["quote"]
            del behavior["exports"]["purchase"]["optional"]
        behavior["script"] = "scripts/flow.lua"
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["purchase"]["result"] = "boolean"
        manifest["behaviors"] = {"market": behavior}
        manifest["replacements"] = {"org.hackerelite.base:software.market": "market"}
        if name in {"suppress-fine", "balance-error", "assignment-error"}:
            assignment = name == "assignment-error"
            target = "missions.fine-assignment" if assignment else "player.balance-change"
            manifest["requires"].append("fine-assignment-v1" if assignment else "player-balance-change-v1")
            child = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"][target])
            child["script"] = "scripts/balance.lua"
            manifest["behaviors"]["balance"] = child
            manifest["replacements"]["org.hackerelite.base:" + target] = "balance"
            body = 'return nil' if name == "suppress-fine" else 'error("late balance failure")'
            if name == "balance-error":
                body = 'host.fine(500, host.date()+604800, "org.hackerelite.base:bank.overdraft.offence"); ' + body
            (folder / "scripts/balance.lua").write_text('return {' + ('assign' if assignment else 'changed')
                + '=function() ' + body + ' end}')
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    example = Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve() if "--rule-pack" in sys.argv else repository / "tests/fixtures/rule-packs/org.example.software-market"
    with tempfile.TemporaryDirectory(prefix="hacker élite purchases ") as directory:
        fixtures(Path(directory), base)
        result = subprocess.run([str(binary), directory, str(data), str(base),
                                 str(repository / "tests/fixtures/software-catalogue.json"), str(example)],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=150, check=False)
        assert "market-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
