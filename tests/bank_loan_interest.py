# SPDX-License-Identifier: GPL-3.0-or-later
"""Check loan-interest candidates and replacement failures without retail assets."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"][
        "bank.loan-interest"
    ]
    original = behavior_script(base, "bank.loan-interest").read_text()
    charge = 'host.charge(0,5,"hacker-elite:loan-interest.subject","hacker-elite:loan-interest.body");'
    schedule = "host.schedule(deadline+2592000);"
    staged = "assert(host.charge_account(0,5)==3005);"
    notice = 'host.notice("hacker-elite:loan-interest.subject","hacker-elite:loan-interest.body");'
    notice_arguments = ('host.notice_text("address",host.address(0));host.notice_bank("bank");'
                        'host.notice_integer("account",host.number(0));host.notice_integer("interest",5);'
                        'host.notice_integer("loan",3005);')
    explicit = {
        "notice-v1": staged + notice + notice_arguments + schedule,
        "missing-notice": staged + schedule,
        "notice-without-charge": notice + schedule,
        "missing-notice-fields": staged + notice + schedule,
        "duplicate-notice": staged + notice + notice + schedule,
        "duplicate-notice-argument": staged + notice
        + 'host.notice_bank("bank");host.notice_text("bank","wrong");' + schedule,
    }
    invalid_principal = {
        "overflow-principal": "host.set_loan_after_interest(0,5,2147483648);" + notice + notice_arguments + schedule,
    }
    sender = {
        f"sender-{source}": staged + notice.replace(");", f',"{source}");') + notice_arguments + schedule
        for source in ("saved", "initializer", "invalid")
    }
    bodies = {
        "missing": charge,
        "negative-index": charge.replace("(0,", "(-1,") + schedule,
        "missing-index": charge.replace("(0,", "(1,") + schedule,
        "query-index": "host.loan(1);" + schedule,
        "reverse": 'for i=host.account_count()-1,0,-1 do '
        'assert(host.address(i)=="1.2.3.4" and host.number(i)==12345+i);'
        'host.charge(i,i+1,"hacker-elite:loan-interest.subject",'
        '"hacker-elite:loan-interest.body") end;' + schedule,
        "duplicate": schedule + schedule,
        "repeat-charge": charge + charge + schedule,
        "backward": "host.schedule(deadline);",
        "overflow-date": "host.schedule(4294967296);",
        "negative": charge.replace("(0,5,", "(0,-1,") + schedule,
        "overflow-charge": charge.replace("(0,5,", "(0,2147483648,") + schedule,
        "unowned": charge.replace(
            "hacker-elite:loan-interest.subject", "unowned:subject"
        )
        + schedule,
        "wrong-arguments": charge.replace("loan-interest.body", "loan-interest.subject")
        + schedule,
        "error": charge + schedule + 'error("after candidate");',
        "budget": charge + schedule + "while true do end;",
        "return-type": schedule + "return true",
        "empty": schedule,
        "stale-math": "if saved then host.ext_truncate(saved) end; saved=host.ext_integer(1);"
        + schedule,
    }
    sources = {
        name: "local saved; return {initialize=function(now) return now end,evaluate=function(deadline) "
        + body
        + ("" if name == "return-type" else "return nil;")
        + " end}"
        for name, body in (bodies | explicit | invalid_principal | sender).items()
    }
    sources.update(
        {
            name: original
            for name in ("schema", "feature", "signature", "requires-behavior", "old-feature")
        }
    )
    sources["module-host"] = "host.annual_rate(0);" + original
    for name, body in {
        "seed-error": 'error("selected seed failed")',
        "seed-zero": "return 0",
        "seed-past": "return now-1",
        "seed-overflow": "return 4294967296",
        "seed-type": "return true",
        "seed-host": "host.schedule(now+1); return now+1",
        "seed-budget": "while true do end; return now",
        "seed-custom": "return now+60",
    }.items():
        sources[name] = (
            "return {initialize=function(now) "
            + body
            + " end,evaluate=function() return nil end}"
        )
    sources["seed-module-error"] = (
        'error("known schedule must not activate");' + original
    )
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if name != "feature":
            manifest["requires"].append("bank-loan-interest-v3")
        if name in explicit or name in invalid_principal or name in sender:
            manifest["requires"].append("bank-loan-interest-notice-v1")
        if name in invalid_principal:
            manifest["requires"].append("bank-loan-interest-result-v1")
        if name in sender:
            manifest["requires"].append("bank-loan-interest-sender-v1")
        if name == "old-feature":
            manifest["requires"][-1] = "bank-loan-interest-v2"
        if name == "requires-behavior":
            manifest["requires"].remove("behaviors-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["evaluate"]["arguments"] = ["integer", "integer"]
        manifest["behaviors"] = {"interest": behavior}
        manifest["replacements"] = {
            "hacker-elite:bank.loan-interest": "interest"
        }
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)
    terms = json.loads((base / "manifest.json").read_text())["behaviors"][
        "bank.loan-terms"
    ]
    for name, body in {
        "terms-error": 'error("selected terms failed")',
        "terms-overflow": "return 2147483647",
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        manifest["requires"].append("bank-loan-terms-v1")
        behavior = copy.deepcopy(terms)
        behavior["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"terms": behavior}
        manifest["replacements"] = {"hacker-elite:bank.loan-terms": "terms"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(
            "return {annual_rate=function() " + body + " end}"
        )
    translated = copy.deepcopy(
        json.loads((base / "locales/en.json").read_text())["messages"][
            "loan-interest.body"
        ]
    )
    translated["text"] = "Localized: " + translated["text"]
    folder = root / "translation"
    manifest, _ = translation_fixture(
        folder,
        "org.example.translation",
        "hacker-elite",
        "en",
        {"loan-interest.body": translated},
        ["loan-interest.body"],
    )
    manifest["requires"].append("messageformat-v1")
    manifest["dependencies"]["hacker-elite"] = "0.1.0"
    write_json(folder / "manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    examples = (
        Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve()
        if "--rule-packs" in sys.argv
        else repository / "tests/fixtures/rule-packs"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite loan interest ") as directory:
        fixtures(Path(directory), base)
        for name in ("loan_interest_arithmetic.lua", "loan_interest_settlement.lua"):
            shutil.copyfile(repository / "tests/lua/scenarios" / name, Path(directory) / name)
        result = subprocess.run(
            [
                str(binary),
                directory,
                str(data),
                str(base),
                str(repository / "tests/fixtures/loan-interest.json"),
                str(examples),
            ],
            cwd=directory,
            capture_output=True,
            encoding="utf-8",
            timeout=90,
            check=False,
        )
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
