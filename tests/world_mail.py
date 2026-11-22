# SPDX-License-Identifier: GPL-3.0-or-later
"""Check deferred mail candidates using synthetic state and selected content."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    manifest = json.loads((base / "manifest.json").read_text())
    declaration = manifest["behaviors"]["world.mail"]
    deletion = manifest["behaviors"]["missions.file-delete"]
    for name, code in {
        "custom": 'if not known then return "unsupported" end; return present and "completed" or "rejected"',
        "unknown": 'return "invented"', "type": 'return true',
        "error": 'error("mail-private-marker")', "budget": 'while true do end',
        "host": 'host.write_save(); return "completed"',
        "query": 'host.contains(string.char(255), "a"); return "completed"',
        "module": 'return "completed"', "feature": 'return "completed"',
        "signature": 'return "completed"', "schema": 'return "completed"',
    }.items():
        folder = root / ("deletion-" + name)
        selected = gameplay_pack(folder)
        selected["dependencies"] = {"org.hackerelite.base": manifest["version"]}
        if name != "feature": selected["requires"].append("file-delete-mission-v2")
        contract = copy.deepcopy(deletion)
        contract["script"] = "scripts/flow.lua"
        if name == "signature": contract["exports"]["evaluate"]["arguments"] = ["string"]
        if name == "schema": contract["state_schema"] = 1
        selected["behaviors"] = {"deletion": contract}
        selected["replacements"] = {"org.hackerelite.base:missions.file-delete": "deletion"}
        write_json(folder / "manifest.json", selected)
        prefix_code = 'host.contains("a","a");' if name == "module" else ""
        (folder / "scripts/flow.lua").write_text(prefix_code +
            'return {evaluate=function(recipient, body, contact, description, filename, known, present) ' + code + ' end}')
    source = (base / declaration["script"]).read_text()
    prefix = "org.hackerelite.base:mail."
    failures = {
        "error": 'host.pay(500,"'
        + prefix
        + 'payment.description");host.complete(0);error("mail-private-marker")',
        "missing-argument": 'host.reply("sender","'
        + prefix
        + 'sender","'
        + prefix
        + 'completed.subject","'
        + prefix
        + 'completed.full");return "processed"',
        "foreign-key": 'host.reply("sender","org.foreign.catalog:from","'
        + prefix
        + 'completed.subject","'
        + prefix
        + 'skilled.body");return "processed"',
        "bad-rank": "host.ratings(2,0,-1,5,10)",
        "bad-completion": "host.complete(999)",
        "argument-order": 'host.integer("body","payment",0)',
        "budget": "while true do end",
        "signature": "",
        "feature": "",
        "schema": "",
        "module": "",
        "route-host": "",
        "route-value": "",
        "mailboxes-custom": "",
        "mailboxes-denied": "",
        "mailboxes-index": "",
        "mailboxes-error": "",
        "mailboxes-phase": "",
        "person-denied": "",
        "retired-v2": "",
        "retired-v3": "",
        "retired-v4": "",
        "retired-v6": "",
        "deletion-reward": "",
        **{name: "" for name in ("abandon-custom", "abandon-error", "abandon-unsupported", "abandon-index",
                                "abandon-duplicate", "abandon-complete", "abandon-omit", "abandon-budget")},
    }
    for name, body in failures.items():
        folder = root / name
        selected = gameplay_pack(folder)
        selected["dependencies"] = {"org.hackerelite.base": manifest["version"]}
        if name == "person-denied":
            selected["requires"].append("world-mail-v18")
        elif name != "feature":
            selected["requires"].append(name.replace("retired", "world-mail") if name.startswith("retired-") else "world-mail-v8")
        contract = copy.deepcopy(declaration)
        contract["script"] = "scripts/flow.lua"
        if name == "signature":
            contract["exports"]["initialize"]["arguments"] = ["integer"]
        if name == "schema":
            contract["state_schema"] = 1
        selected["behaviors"] = {"mail": contract}
        selected["replacements"] = {"org.hackerelite.base:world.mail": "mail"}
        write_json(folder / "manifest.json", selected)
        code = source
        if name == "deletion-reward":
            code = code.replace("kind == 2 and 5", "kind == 2 and 17")
        if name.startswith("abandon-"):
            if name == "abandon-custom":
                code = code.replace('-2 * host.mission(0, "difficulty")', '-host.mission(0, "difficulty")')
                code = code.replace('  host.reply(employer, prefix .. "failed.from"',
                                    '  host.pay(17, prefix .. "payment.description")\n  host.reply(employer, prefix .. "failed.from"')
            elif name == "abandon-unsupported":
                code = code.replace('local function abandon()\n', 'local function abandon()\n  do return "unsupported" end\n')
            else:
                command = {"abandon-error": 'host.failure(0); error("mail-private-marker")',
                           "abandon-index": 'host.failure(1)', "abandon-duplicate": 'host.failure(0);host.failure(0)',
                           "abandon-complete": 'host.complete(0)', "abandon-omit": 'local ignored = 0',
                           "abandon-budget": 'while true do end'}[name]
                code = code.replace('host.failure(0)', command)
        if name == "person-denied":
            code = code.replace("    if host.person_recipient_known and host.person_recipient_known() then return recipient end",
                                '    if host.person_recipient_known() then return "" end')
        if name.startswith("mailboxes-"):
            marker = "  route = function(recipient, agent)\n"
            if name == "mailboxes-custom":
                code = code.replace(marker, marker + '    if recipient == "selected-alias" then return host.mailbox_name(1) end\n')
            elif name == "mailboxes-denied":
                code = code.replace(marker, marker + '    if host.mailbox_count() > 0 then return "" end\n')
            elif name == "mailboxes-index":
                code = code.replace(marker, marker + "    host.mailbox_name(-1)\n")
            elif name == "mailboxes-error":
                code = code.replace(marker, marker + '    error("mail-private-marker")\n')
            else:
                code = code.replace("  initialize = function(u, n, c)\n", "  initialize = function(u, n, c)\n    host.mailbox_count()\n")
        if body:
            code = code.replace(
                "  process = function(event)\n",
                "  process = function(event)\n    do " + body + " end\n",
                1,
            )
        if name == "route-host":
            code = code.replace(
                "  route = function(recipient, agent)\n",
                "  route = function(recipient, agent)\n    host.complete(0)\n",
                1,
            )
        if name == "route-value":
            code = code.replace(
                "  route = function(recipient, agent)\n",
                '  route = function(recipient, agent)\n    do return string.rep("x",128) end\n',
                1,
            )
        if name == "module":
            code = "host.agent();" + code
        (folder / "scripts/flow.lua").write_text(code)
    for name, command in {
        "custom": 'host.ratings(77,-9,6,4,11);return "processed"',
        "unsupported": 'return "unsupported"',
        "error": 'host.ratings(77,-9,6,4,11);error("mail-private-marker")',
        "budget": 'while true do end',
        "heap": 'local t={};while true do t[#t+1]=string.rep("x",1000000) end',
        "calls": 'for i=1,40000 do host.rating_delta("uplink") end;return "processed"',
        "pay": 'host.pay(0,"org.hackerelite.base:mail.payment.description");return "processed"',
        "key": 'host.rating_delta("invented");return "processed"',
        "rank": 'host.ratings(0,0,-1,5,5);return "processed"',
        "phase": 'return "processed"',
        "module": 'return "processed"',
        "v8": 'error("mail-private-marker")',
    }.items():
        folder=root/("escape-"+name)
        selected=gameplay_pack(folder)
        selected["dependencies"]={"org.hackerelite.base":manifest["version"]}
        selected["requires"].append("world-mail-v8" if name=="v8" else "world-mail-v9")
        contract=copy.deepcopy(declaration);contract["script"]="scripts/flow.lua"
        selected["behaviors"]={"mail":contract}
        selected["replacements"]={"org.hackerelite.base:world.mail":"mail"}
        write_json(folder/"manifest.json",selected)
        code=source.replace('  process = function(event)\n','  process = function(event)\n    do '+command+' end\n',1)
        if name=="phase": code=code.replace('  route = function(recipient, agent)\n','  route = function(recipient, agent)\n    host.rating_delta("uplink")\n')
        if name=="module": code='host.rating_delta("uplink");'+code
        (folder/"scripts/flow.lua").write_text(code)
    selected, _ = translation_fixture(
        root / "translation",
        namespace="org.hackerelite.base",
        locale="en",
        messages={
            "session.owner.uplink": message("Entreprise é"),
            "desktop.status.rating.uplink.beginner": message("Débutant"),
        },
        replaces=["session.owner.uplink", "desktop.status.rating.uplink.beginner"],
    )
    selected["dependencies"] = {"org.hackerelite.base": manifest["version"]}
    write_json(root / "translation/manifest.json", selected)
    folder = root / "file-rejected"
    selected = gameplay_pack(folder)
    selected["requires"].append("file-mission-v1")
    selected["dependencies"] = {"org.hackerelite.base": manifest["version"]}
    contract = copy.deepcopy(manifest["behaviors"]["missions.file-copy"])
    contract["script"] = "scripts/flow.lua"
    selected["behaviors"] = {"file": contract}
    selected["replacements"] = {"org.hackerelite.base:missions.file-copy": "file"}
    write_json(folder / "manifest.json", selected)
    (folder / "scripts/flow.lua").write_text(
        'return {evaluate=function(...) return "rejected" end}'
    )


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.mail"
    )
    with tempfile.TemporaryDirectory(
        prefix="hacker élite mail candidates "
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
        assert "mail-private-marker" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
