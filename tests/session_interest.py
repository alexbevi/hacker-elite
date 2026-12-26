# SPDX-License-Identifier: GPL-3.0-or-later
"""Check shared-world loan publication with synthetic sessions and selected rules."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from bank_loan_interest import fixtures as interest_fixtures
from catalog_fixture import write_json
from computer_name import fixtures as name_fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    interest_fixtures(root, base)
    (root / "names").mkdir()
    name_fixtures(root / "names", base)
    manifest = json.loads((base / "manifest.json").read_text())
    def registration_packs(target, feature, scripts):
        for name, body in scripts.items():
            directory = root / name
            pack = gameplay_pack(directory)
            pack["id"] = f"org.example.{name}"
            if feature:
                pack["requires"].append(feature)
            pack["dependencies"] = {"hacker-elite": manifest["version"]}
            declaration = copy.deepcopy(manifest["behaviors"][target])
            declaration["script"] = "scripts/flow.lua"
            pack["behaviors"] = {"registration": declaration}
            pack["replacements"] = {f"hacker-elite:{target}": "registration"}
            write_json(directory / "manifest.json", pack)
            (directory / "scripts/flow.lua").write_text(
                "return {prepare=function() " + (body + "; " if body else "") + "return nil end}"
            )

    register = 'host.register("loan-interest")'
    registration_packs("world.schedule", None, {
        "interest-first": 'for _, kind in ipairs({"loan-interest", "offer-expiry"}) do '
        'if host.available(kind) then host.register(kind) end end',
        "duplicate-event": f"{register}; {register}",
        "unknown-event": f'{register}; host.register("unrecognized")',
        "missing-interest": 'host.register("offer-expiry")',
        "always-register": register,
        "failed-registration": f'{register}; error("failed after registration")',
    })

    handlers = [
        ("loan-interest", "bank.loan-interest"),
        ("offer-expiry", "missions.expire"),
        ("membership-fee", "world.membership-fee"),
        ("mission-due-check", "missions.fine-expiry"),
        ("company-growth", "world.company-growth"),
        ("recent-hack-check", "world.recent-hacks"),
        ("security-reset", "world.security-reset"),
        ("mission-generation", "missions.generate"),
        ("npc-dispatch", "missions.npc-dispatch"),
        ("npc-attempt", "missions.npc-attempt"),
        ("plot-scene", "world.plot-scene"),
        ("hardware-warning", "hardware.market"),
        ("hardware-install", "hardware.market"),
        ("gateway-exchange", "gateway.exchange"),
        ("bank-robbery", "bank.robbery-outcome"),
        ("gateway-seizure-warning", "world.gateway-seizure"),
        ("gateway-seizure", "world.gateway-seizure"),
        ("arrest-warning", "world.person-legal"),
        ("arrest", "world.person-legal"),
        ("shot-by-feds-warning", "world.person-legal"),
        ("shot-by-feds", "world.person-legal"),
        ("mission-deadline", "missions.deadline"),
    ]
    bindings = [f'host.register_handler("{kind}", "hacker-elite:{target}")' for kind, target in handlers]
    registration_packs("world.event-handlers", "world-event-handlers-v1", {
        "registered-interest": "; ".join(bindings),
        "missing-handler": "; ".join(bindings[:-1]),
        "duplicate-handler": "; ".join([bindings[0], bindings[0]]),
        "wrong-handler": 'host.register_handler("offer-expiry", "hacker-elite:bank.loan-interest")',
        "failed-handler": '; '.join([*bindings, 'error("failed after binding")']),
    })

    security = behavior_script(base, "world.security").read_text()
    for name, logic in {
        "idle-gate": "if calls % 2 == 0 then return now + calls end; return next_update",
        "idle-error": 'if calls == 2 then error("idle failed") end; return next_update',
    }.items():
        directory = root / name
        pack = gameplay_pack(directory)
        pack["requires"].append("world-security-v10")
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        declaration = copy.deepcopy(manifest["behaviors"]["world.security"])
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"security": declaration}
        pack["replacements"] = {"hacker-elite:world.security": "security"}
        write_json(directory / "manifest.json", pack)
        marker = "local function idle(now, next_update)\n"
        assert security.count(marker) == 1
        start = security.index(marker)
        end = security.index("\nend", start) + len("\nend")
        (directory / "scripts/flow.lua").write_text(
            "local calls=0\n" + security[:start] + marker + "calls=calls+1; " + logic
            + "\nend" + security[end:]
        )
    for name, body in {
        "second-error": 'calls=calls+1; host.charge(0,5,"hacker-elite:loan-interest.subject",'
        '"hacker-elite:loan-interest.body"); host.schedule(deadline+60); '
        'if calls==2 then error("second interest event failed") end',
        "cadence": 'host.charge(0,5,"hacker-elite:loan-interest.subject",'
        '"hacker-elite:loan-interest.body"); host.schedule(deadline+60)',
    }.items():
        directory = root / name
        pack = gameplay_pack(directory)
        pack["requires"].append("bank-loan-interest-v3")
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        declaration = copy.deepcopy(manifest["behaviors"]["bank.loan-interest"])
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"interest": declaration}
        pack["replacements"] = {"hacker-elite:bank.loan-interest": "interest"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/flow.lua").write_text(
            "local calls=0; return {initialize=function(now) return now end,"
            "evaluate=function(deadline) " + body + "; return nil end}"
        )
    directory = root / "terms-shared"
    pack = gameplay_pack(directory)
    pack["requires"].append("bank-loan-terms-v1")
    pack["dependencies"] = {"hacker-elite": manifest["version"]}
    declaration = copy.deepcopy(manifest["behaviors"]["bank.loan-terms"])
    declaration["script"] = "scripts/flow.lua"
    pack["behaviors"] = {"terms": declaration}
    pack["replacements"] = {"hacker-elite:bank.loan-terms": "terms"}
    write_json(directory / "manifest.json", pack)
    (directory / "scripts/flow.lua").write_text(
        "local calls=0; return {annual_rate=function() calls=calls+1; "
        'if calls>1 then error("shared terms retired") end; return 20 end}'
    )


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    examples = (
        Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve()
        if "--rule-packs" in sys.argv
        else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs"
    )
    with tempfile.TemporaryDirectory(
        prefix="hacker élite world interest "
    ) as directory:
        root = Path(directory)
        fixtures(root, base)
        subprocess.run(
            [str(binary), str(data), str(base), str(root), str(examples)]
            + (["--benchmark"] if "--benchmark" in sys.argv else []),
            check=True,
            timeout=120,
        )
