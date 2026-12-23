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
from software_market_fixture import market_pack


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    checkout = model["behaviors"]["software.checkout"]
    for name, body in {
        "skip-install": "host.debit(price)",
        "skip-debit": "host.place(slot)",
        "wrong-debit": "host.place(slot); host.debit(price - 1)",
        "double-debit": "host.place(slot); host.debit(price); host.debit(price)",
        "double-install": "host.place(slot); host.place(slot + 2); host.debit(price)",
        "wrong-kind": 'host.grant("HUD_LANView"); host.debit(price)',
        "wrong-upgrade": 'host.grant("HUD_LANView"); host.debit(price)',
        "invalid-slot": "host.place(65536); host.debit(price)",
        "late-error": 'host.place(slot); host.debit(price); error("after debit")',
        "late-grant-error": 'host.grant(upgrade); host.debit(price); error("after grant")',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["behaviors"] = {"checkout": dict(checkout, script="scripts/flow.lua")}
        manifest["replacements"] = {"hacker-elite:software.checkout": "checkout"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(
            "return {apply = function(id, version, upgrade, slot, price)\n"
            f"  {body}\n  return nil\nend}}\n"
        )

    variants = {
        "bad-size": dict(size=-1),
        "bad-upgrade": dict(upgrade="unsupported"),
        "duplicate": dict(duplicate=True),
        "missing-text": dict(name_key="unowned:missing"),
        "module-host": dict(preamble='host.charge_description("invalid")'),
        "empty": dict(empty=True),
        "error": dict(purchase='error("purchase failed")'),
        "wrong-result": dict(purchase="return true"),
        "budget": dict(purchase="while true do end"),
        "purchase-host": dict(purchase='host.charge_description("invalid"); return "purchased"'),
        "missing-price": dict(quote='return "purchased"'),
        "negative-price": dict(quote='host.price(-1); return "purchased"'),
        "duplicate-price": dict(quote='host.price(5); host.price(5); return "purchased"'),
        "large-price": dict(quote='host.price(2147483648); return "purchased"'),
        "invalid-outcome": dict(quote='host.price(5); return "invalid"'),
    }
    for name in ("schema", "signature", "feature", "overdraft", "suppress-fine",
                 "balance-error", "balance-budget-error", "assignment-error", "no-memory"):
        variants[name] = {}
    for name, options in variants.items():
        folder = root / name
        manifest = market_pack(folder, model, **options)
        behavior = manifest["behaviors"]["market"]
        if name == "feature":
            manifest["requires"].remove("software-market-v1")
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["purchase"]["result"] = "boolean"
        if name in {"suppress-fine", "balance-error", "balance-budget-error", "assignment-error"}:
            assignment = name == "assignment-error"
            target = "missions.fine-assignment" if assignment else "player.balance-change"
            manifest["requires"].append("fine-assignment-v1" if assignment else "player-balance-change-v1")
            child = copy.deepcopy(model["behaviors"][target])
            child["script"] = "scripts/balance.lua"
            manifest["behaviors"]["balance"] = child
            manifest["replacements"]["hacker-elite:" + target] = "balance"
            body = 'return nil' if name == "suppress-fine" else 'error("late balance failure")'
            if name == "balance-budget-error":
                body = "while true do end"
            if name == "balance-error":
                body = 'host.fine(500, host.date()+604800, "hacker-elite:bank.overdraft.offence"); ' + body
            (folder / "scripts/balance.lua").write_text('return {' + ('assign' if assignment else 'changed')
                + '=function() ' + body + ' end}')
        write_json(folder / "manifest.json", manifest)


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
