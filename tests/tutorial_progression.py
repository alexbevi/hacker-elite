# SPDX-License-Identifier: GPL-3.0-or-later
"""Default lesson branches and selected-provider transaction/lifetime contracts."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack
from tutorial_observation_fixture import observation_pack


def fixtures(root, base):
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["tutorial.progression"]
    source = (base / "scripts/tutorial.lua").read_text()
    start = 'host.lesson("org.example.flow:lesson", "org.hackerelite.base:tutorial.desktop.welcome.prompt", true); host.hint("tutorial-body")'
    variants = {
        "file-zero": "host.file_title(0); return 1",
        "file-fraction": "host.file_version(1.0); return 1",
        "task-high": "host.task_title(9223372036854775807); return 1",
        "phase-missing": "host.task_phase(1); return 1",
        "route-negative": "host.route_host(-1); return 1",
        "query-budget": "for i=1,5000 do host.remote_host() end; return 1",
        "error": 'host.suspend(); error("tutorial fault")',
        "negative": "host.suspend(); return -1",
        "fraction": "host.suspend(); return 1.0",
        "wrong": "host.suspend(); return true",
        "duplicate": "host.suspend(); host.suspend(); return 1",
        "missing-text": 'host.lesson("org.example.flow:lesson", "org.example.flow:missing", true); return 1',
        "foreign-text": 'host.lesson("org.example.flow:lesson", "org.example.stranger:missing", true); return 1',
        "invalid-id": 'host.lesson("bad id", "org.hackerelite.base:tutorial.desktop.welcome.prompt", true); return 1',
        "oversized-id": 'host.lesson(string.rep("x",258), "org.hackerelite.base:tutorial.desktop.welcome.prompt", true); return 1',
        "formatted-text": 'host.lesson("org.example.flow:lesson", "org.example.flow:formatted", true); return 1',
        "host": "host.open_pane(); return 1",
        "unknown-hint": start + '; host.hint("hud_hardware"); return 1',
        "orphan-hint": 'host.hint("hardware"); return 1',
        "duplicate-hint": start + '; host.hint("tutorial-body"); return 1',
        "hint-failure": start + '; host.hint("finance"); error("hint failure")',
        "hint-limit": start + '; for _, target in ipairs({"hardware", "memory", "status", "finance", "compose", "software", "date", "location"}) do host.hint(target) end; return 1',
        "budget": "host.suspend(); while true do end",
    }
    for name, body in variants.items():
        variants[name] = 'return {advance=function(state,event) if event=="start" then ' + start + '; return 0 end; ' + body + ' end}'
    variants.update({
        "no-start": "return {advance=function() return 0 end}",
        "module": 'error("tutorial module")',
        "module-host": start + '; return {advance=function() return 0 end}',
        "module-query": 'host.remote_host(); return {advance=function() return 0 end}',
        "feature": source, "signature": source, "schema": source, "requires": source,
        "retired-v1": source, "retired-v2": source, "retired-v3": source, "retired-v4": source, "retired-v5": source,
        "sender-input": 'return {advance=function(state,event,pane,map,sender) host.lesson("org.example.flow:sender",sender,true); return state end}',
    })
    for name, script in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.124.0"}
        if name != "feature":
            manifest["requires"].append("tutorial-progression-v6")
        if name.startswith("retired-"):
            manifest["requires"][-1] = "tutorial-progression-" + name.removeprefix("retired-")
        if name == "requires":
            manifest["requires"].remove("behaviors-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "signature":
            behavior["exports"]["advance"]["arguments"] = ["integer"]
        if name == "schema":
            behavior["state_schema"] = 1
        manifest["behaviors"] = {"tutorial": behavior}
        manifest["replacements"] = {"org.hackerelite.base:tutorial.progression": "tutorial"}
        if name == "formatted-text":
            manifest["requires"].append("messageformat-v1")
            write_json(folder / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {
                "formatted": {"format": "icu-mf1", "text": "{value}", "arguments": {"value": "string"}, "context": "Requires an argument"}}})
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script, encoding="utf-8")

    entries = {"session.mail.welcome.from": message("Localized sender"),
               "session.mail.welcome.subject": message("Localized welcome"),
               "session.owner.uplink": message("Localized employer"),
               "tutorial.desktop.welcome.prompt": message("A\u0301 translated lesson")}
    folder = root / "translation"
    manifest, _ = translation_fixture(folder, "org.example.translation", "org.hackerelite.base", "en", entries, list(entries))
    manifest["dependencies"]["org.hackerelite.base"] = "0.124.0"
    write_json(folder / "manifest.json", manifest)
    observation_pack(root / "observations", base)


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve() if "--rule-pack" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.tutorial"
    with tempfile.TemporaryDirectory(prefix="hacker élite tutorial ") as directory:
        fixtures(Path(directory), base)
        result = subprocess.run([str(contract), str(data), str(base), directory, str(example)],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=100, check=False)
        assert "tutorial-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
