# SPDX-License-Identifier: GPL-3.0-or-later
"""Check prepared world publication using authored queues and installed rules."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack
from world_mail import fixtures


def sender_fixtures(root, base):
    company, _ = translation_fixture(root / "company-translation", namespace="hacker-elite", locale="en",
        messages={"world.company.name": {"text": "Société {company}", "format": "icu-mf1", "arguments": {"company": "string"}},
                  "session.mission.test.description": message("Different display description")},
        replaces=["world.company.name", "session.mission.test.description"])
    company["dependencies"] = {"hacker-elite": "0.1.0"}
    company["requires"].append("messageformat-v1")
    write_json(root / "company-translation/manifest.json", company)
    entries = {
        "remote.help.getting-started.tools.body": message("Le document a changé."),
        "session.host.internal": message("Autre nom du serveur"),
    }
    pack, _ = translation_fixture(
        root / "document-translation",
        namespace="hacker-elite",
        locale="en",
        messages=entries,
        replaces=list(entries),
    )
    pack["dependencies"]["hacker-elite"] = "0.1.0"
    write_json(root / "document-translation/manifest.json", pack)
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"][
        "session.initialize"
    ]
    for name, body in {
        "custom": 'return "practice@example"',
        "unknown": 'return ""',
        "error": 'error("sender query stopped")',
        "host": "return host.random(0, 1)",
        "oversize": 'return "' + "x" * 128 + '"',
        "embedded-nul": 'return "bad\\0sender"',
        "type": "return true",
        "late": 'if id == 1 then return "first@example" end; error("later sender stopped")',
    }.items():
        directory = root / ("sender-" + name)
        pack = gameplay_pack(directory)
        pack["id"] = "org.example.sender"
        pack["requires"].append("session-initialize-v6")
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        pack["behaviors"] = {"initialize": copy.deepcopy(declaration)}
        pack["behaviors"]["initialize"]["script"] = "scripts/sender.lua"
        pack["replacements"] = {"hacker-elite:session.initialize": "initialize"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/sender.lua").write_text(
            'local function forbidden() error("must not regenerate world or files") end\n'
            "return {initialize=forbidden, deliver=forbidden, initialize_files=forbidden,\n"
            'computer_name=function()return "" end,\n'
            "message_sender=function(id, from, subject) " + body + " end}\n"
        )
    directory = root / "document-route"
    manifest = json.loads((base / "manifest.json").read_text())
    pack = gameplay_pack(directory)
    pack["requires"].append("world-mail-v8")
    pack["dependencies"] = {"hacker-elite": manifest["version"]}
    behavior = copy.deepcopy(manifest["behaviors"]["world.mail"])
    behavior["script"] = "scripts/flow.lua"
    pack["behaviors"] = {"mail": behavior}
    pack["replacements"] = {"hacker-elite:world.mail": "mail"}
    write_json(directory / "manifest.json", pack)
    source = (base / manifest["behaviors"]["world.mail"]["script"]).read_text()
    (directory / "scripts/flow.lua").write_text(
        source.replace(
            "  route = function(recipient, agent)\n",
            '  route = function(recipient, agent)\n    if recipient == "PLAYER" then return "other-mailbox" end\n',
            1,
        )
    )


def document_fixtures(root, base):
    manifest = json.loads((base / "manifest.json").read_text())
    for name, rule in {
        "custom": """
            if id ~= "getting-started.introduction" then return "" end
            local prefix = "hacker-elite:remote.help.getting-started.introduction."
            return prefix .. (field == "subject" and "subtitle" or "body")
        """,
        "undeclared": 'return "org.undeclared:subject"',
        "missing": 'return "hacker-elite:missing.document"',
        "partial": 'return field == "subject" and "hacker-elite:remote.help.mail.label" or ""',
        "error": 'error("lookup failed")',
    }.items():
        directory = root / ("documents-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        declaration = copy.deepcopy(manifest["behaviors"]["services.help-documents"])
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"documents": declaration}
        pack["replacements"] = {"hacker-elite:services.help-documents": "documents"}
        write_json(directory / "manifest.json", pack)
        (directory / declaration["script"]).write_text("return {lookup=function(id, field) " + rule + " end}")


def contribution_fixtures(root):
    for name, condition in {
        "plain": "submitted == requested and not encrypted",
        "sealed": "submitted == requested and encrypted",
    }.items():
        directory = root / name
        pack = gameplay_pack(directory)
        pack["id"] = f"org.example.{name}"
        pack["requires"].append("mission-contributions-v1")
        pack["missions"] = {"survey": "sample.flow"}
        pack["behaviors"]["sample.flow"]["exports"] = {"evaluate": {
            "function": "evaluate",
            "arguments": ["string", "string", "boolean"],
            "result": "boolean",
        }}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/flow.lua").write_text(
            "return {evaluate = function(requested, submitted, encrypted) return "
            + condition + " end}", encoding="utf-8",
        )


def admission_fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    target = "world.mail-admission"
    for name, body in (
        ("selected-mail-admission", """
            if recipient == "PLAYER" then return "reject" end
            if recipient == "internal@Uplink.net" then return "bounce" end
            assert(recipient == "")
            return "queue"
        """),
        ("failed-mail-admission", 'error("mail-private-marker")'),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = "org.example." + name
        pack["dependencies"] = {"hacker-elite": model["version"]}
        declaration = dict(model["behaviors"][target], script="scripts/admission.lua")
        pack["behaviors"] = {"admission": declaration}
        pack["replacements"] = {"hacker-elite:" + target: "admission"}
        write_json(folder / "manifest.json", pack)
        (folder / declaration["script"]).write_text(
            f"return {{select = function(recipient) {body} end}}", encoding="utf-8"
        )
    scenario = Path(__file__).parent / "lua/scenarios/mail_admission.lua"
    shutil.copyfile(scenario, root / scenario.name)


def claim_capture_fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    key = "session.mission.test.description"
    translation, _ = translation_fixture(
        root / "claim-translation",
        namespace="hacker-elite",
        locale="fr",
        messages={key: message("Description de la mission")},
        replaces=[],
    )
    translation["dependencies"]["hacker-elite"] = model["version"]
    write_json(root / "claim-translation/manifest.json", translation)
    target = "world.mail-claim-capture"
    for name, body in (
        ("narrow-claim-capture", """
            local wanted = host.mission_id(count)
            for index = 1, count do
                if host.mission_id(index) == wanted then host.capture(index) end
            end
        """),
        ("duplicate-claim-capture", "host.capture(1); host.capture(1)"),
        ("invalid-claim-capture", "host.capture(1); host.capture(count + 1)"),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = "org.example." + name
        pack["dependencies"] = {"hacker-elite": model["version"]}
        declaration = dict(model["behaviors"][target], script="scripts/capture.lua")
        pack["behaviors"] = {"capture": declaration}
        pack["replacements"] = {"hacker-elite:" + target: "capture"}
        write_json(folder / "manifest.json", pack)
        (folder / declaration["script"]).write_text(
            f'return {{select = function(source, count) assert(source == "queue" and count == 2); {body}; return nil end}}',
            encoding="utf-8",
        )
    scenario = Path(__file__).parent / "lua/scenarios/mail_claim_capture.lua"
    shutil.copyfile(scenario, root / scenario.name)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.mail"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite world mail ") as directory:
        root = Path(directory)
        fixtures(root, base)
        sender_fixtures(root, base)
        document_fixtures(root, base)
        contribution_fixtures(root)
        admission_fixtures(root, base)
        claim_capture_fixtures(root, base)
        result = subprocess.run(
            [str(binary), str(data), str(base), str(root), str(example)],
            capture_output=True,
            text=True,
            timeout=300,
            check=False,
        )
        assert "mail-private-marker" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
