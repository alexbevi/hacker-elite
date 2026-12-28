# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected board data and persistence without a window or retail data."""

from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile


from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def mission_pack(folder, name, target="128.185.0.4"):
    manifest = gameplay_pack(folder)
    namespace = f"org.example.{name}"
    manifest["id"] = namespace
    manifest["requires"].extend(("mission-contributions-v1", "messageformat-v1"))
    manifest["missions"] = {"relay": "sample.flow"}
    manifest["behaviors"]["sample.flow"]["exports"] = {
        "offer": {"function": "offer", "arguments": ["integer"], "result": "nil"},
    }
    write_json(folder / "manifest.json", manifest)
    write_json(folder / "locales/en.json", {
        "format_version": 1, "locale": "en", "messages": {
            "employer": "Survey Office",
            "title": f"Recover the {name} survey",
            "public": "An archival file is needed.",
            "briefing": {"format": "icu-mf1", "text": "Send {target_file} to {contact}.",
                         "arguments": {"target_file": "string", "contact": "string"}},
        },
    })
    (folder / "scripts/flow.lua").write_text(f"""
return {{ offer = function(date)
    assert(date > 0)
    local prefix = "{namespace}:"
    host.file_offer("{target}", "{name}.dat", "internal@Uplink.net", prefix .. "employer",
        prefix .. "title", prefix .. "public", prefix .. "briefing", 1, 2, 71)
    return nil
end }}
""", encoding="utf-8")


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent
        / "tests/fixtures/rule-packs/org.example.mission-board"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite mission board ") as directory:
        root = Path(directory)
        mission_pack(root / "survey-a", "survey-a")
        mission_pack(root / "survey-b", "survey-b")
        mission_pack(root / "invalid-survey", "zzz-invalid", "absent-host")
        base_manifest = json.loads((base / "manifest.json").read_text())
        selector = "missions.contribution-selection"
        choices = {
            "selector-curated": """
return {select = function(count, date, slots)
    assert(count == 3 and date > 0 and slots > 0)
    local by_id = {}
    for index = 1, count do by_id[host.definition_id(index)] = index end
    assert(by_id["org.example.zzz-invalid:relay"])
    host.select_definition(by_id["org.example.survey-b:relay"])
    host.select_definition(by_id["org.example.survey-a:relay"])
    return nil
end}
""",
            "selector-duplicate": "return {select=function() host.select_definition(1); host.select_definition(1) end}",
            "selector-unknown": "return {select=function(count) host.select_definition(count + 1) end}",
            "selector-failed": 'return {select=function() host.select_definition(1); error("Selection failed") end}',
            "selector-restore": 'error("Restore evaluated the contribution selector")',
        }
        for name, script in choices.items():
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest["id"] = "org.example.survey-selection"
            manifest["dependencies"] = {"hacker-elite": base_manifest["version"]}
            manifest["requires"].append("board-contribution-selection-v1")
            manifest["behaviors"] = {"select": dict(base_manifest["behaviors"][selector], script="scripts/flow.lua")}
            manifest["replacements"] = {"hacker-elite:" + selector: "select"}
            write_json(folder / "manifest.json", manifest)
            (folder / "scripts/flow.lua").write_text(script, encoding="utf-8")

        source = (example / "scripts/board.lua").read_text()
        changes = {
            "deletion": source.replace("2, 3, 1, 1, 25", "2, 3, 2, 1, 25"),
            "no-declaration": source.replace("host.bank()", ""),
            "duplicate": source.replace("host.bank()", "host.bank(); host.bank()"),
            "bad-host-phase": "host.bank()\n" + source,
            "bad-date": source.replace("date - offset", "0"),
            "bad-host": source.replace('"128.185.0.4"', '"absent-host"'),
            "bad-argument": source.replace(
                '"public-details", "payment", 25', '"public-details", "rank", 25'
            ),
            "bad-field": source.replace(
                '"public-details", "label"', '"assigned-details", "label"'
            ),
            "bad-reference": source.replace('own .. "rank"', 'own .. "absent"'),
            "full": source.replace(
                "for _, offset in ipairs({0, 4}) do", "for offset=0,256 do"
            ),
            "capacity": source.replace(
                "for _, offset in ipairs({0, 4}) do", "for offset=0,255 do"
            ),
            "init-error": source.replace(
                "host.bank()", 'error("board initializer failed")'
            ),
            "bad-visible": source.replace("return rank + 1 >= minimum", 'return "yes"'),
            "visible-host": source.replace(
                "return rank + 1 >= minimum", "host.bank(); return true"
            ),
            "bad-signature": source,
            "no-feature": source,
            "old-feature": source,
            "retired-v3": source,
            "admit-error": source.replace('return "accepted"', 'error("admission failed")'),
            "admit-unknown": source.replace('return "accepted"', 'return "maybe"'),
            "admit-denied-pay": source.replace('return "accepted"',
                'host.pay(1, "hacker-elite:mail.payment.description"); return "denied"'),
            "admit-double-pay": source.replace('return "accepted"',
                'host.pay(1, "hacker-elite:mail.payment.description"); '
                'host.pay(2, "hacker-elite:mail.payment.description"); return "accepted"'),
        }
        for name, script in changes.items():
            folder = root / name
            shutil.copytree(example, folder)
            (folder / "scripts/board.lua").write_text(script)
            manifest = json.loads((folder / "manifest.json").read_text())
            if name == "bad-signature":
                manifest["behaviors"]["board"]["exports"]["visible"]["arguments"] = [
                    "integer"
                ]
            if name == "no-feature":
                manifest["requires"].remove("mission-board-v6")
            if name == "old-feature":
                manifest["requires"] = ['mission-board-v1' if x == 'mission-board-v6' else x
                                        for x in manifest["requires"]]
            if name == "retired-v3":
                manifest["requires"] = ['mission-board-v3' if x == 'mission-board-v6' else x
                                        for x in manifest["requires"]]
            (folder / "manifest.json").write_text(json.dumps(manifest))
        result = subprocess.run(
            [str(binary), directory, str(data), str(base), str(example)],
            cwd=root,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        assert "board-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        for marker in ["outcome=accepted", "outcome=insufficient-rating", "outcome=contact-required",
                       "outcome=denied", "provider=org.example.mission-board", "Mission admission published",
                       "Mission admission publication rejected", "Mission admission evaluation failed"]:
            assert marker in result.stderr, marker
