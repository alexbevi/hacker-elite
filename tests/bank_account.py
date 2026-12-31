# SPDX-License-Identifier: GPL-3.0-or-later

"""Selected loan terms, account presentation and callback lifetime."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from bank import fixtures as bank_fixtures
from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import behavior_script, gameplay_pack
from view_fixture import view_pack


def fixtures(root, base):
    bank_fixtures(root, base)
    poll = view_pack(root, "0.1.0", "account-poll-policy", "bank-account-poll")
    (poll / "layout.lua").write_text("""
return {ready = function(speed, elapsed, delay)
  assert(delay == 6)
  if speed ~= 0 then return elapsed >= delay end
  if elapsed >= 4 then return "invalid" end
  return elapsed >= 2
end}
""", encoding="utf-8")
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["bank.loan-terms"]
    source = behavior_script(base, "bank.loan-terms").read_text()
    variants = {
        "signed": "return {annual_rate=function(loan) return loan == -7 and 23 or 29 end}",
        "first-error": 'return {annual_rate=function() error("private-loan-error") end}',
        "later-error": 'return {annual_rate=function(loan) if loan==7001 then error("private-loan-error") end; return 20 end}',
        "negative": "return {annual_rate=function() return -1 end}",
        "large": "return {annual_rate=function() return 2147483648 end}",
        "fraction": "return {annual_rate=function() return 17.0 end}",
        "wrong": "return {annual_rate=function() return nil end}",
        "host": "return {annual_rate=function() return host.loan() end}",
        "budget": "return {annual_rate=function() while true do end end}",
        "module": 'error("private-loan-error")',
        "feature": source,
        "requires": source,
        "schema": source,
        "signature": source,
    }
    shutil.copytree(Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.loan-terms",
                    root / "account-custom")
    for name, script in variants.items():
        folder = root / ("account-" + name)
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.account"
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if name != "feature":
            manifest["requires"].append("bank-loan-terms-v1")
        if name == "requires":
            manifest["requires"].remove("behaviors-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["annual_rate"]["arguments"] = ["boolean"]
        manifest["behaviors"] = {"terms": behavior}
        manifest["replacements"] = {"hacker-elite:bank.loan-terms": "terms"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script, encoding="utf-8")
    original = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, entries in [
        ("translation", {"subtitle": "Custom account", "apr": "{rate,number,::precision-integer group-off}%"}),
        ("bad-title", {"title": "\U0010ffff {bank}"}),
        ("bad-tip", {"owner.tooltip": "\U0010ffff"}),
        ("bad-apr", {"apr": "\U0010ffff {rate}"}),
    ]:
        messages = {"desktop.bank.account." + key: copy.deepcopy(original["desktop.bank.account." + key])
                    for key in entries}
        for key, value in entries.items():
            messages["desktop.bank.account." + key] = replace_text(messages["desktop.bank.account." + key], value)
        folder = root / ("account-" + name)
        manifest, _ = translation_fixture(folder, "org.example.account", "hacker-elite", "en",
                                           messages, list(messages))
        manifest["requires"].append("messageformat-v1")
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(folder / "manifest.json", manifest)
    for name in ["feature", "target"]:
        folder = root / ("account-retired-" + name)
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if name == "feature":
            manifest["requires"].append("desktop-bank-account-v1")
        else:
            manifest["replacements"] = {"hacker-elite:desktop.bank-account": "sample.flow"}
        write_json(folder / "manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = (str(Path(x).resolve()) for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite account ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [contract, directory, data, base,
             str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "bank-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--app" in sys.argv:
            app = str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve())
            root = Path(directory)
            preferences = root / "account-preferences"
            preferences.mkdir()
            profiles = root / "active"
            before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
            command = [app, "--smoke-test", "--login", "macos", directory, data, base,
                       "--profiles", str(profiles), "--preferences", str(preferences), ]
            for name, expected in [(None, None), ("feature", "desktop-bank-account-v1"),
                                   ("target", "desktop.bank-account")]:
                result = subprocess.run(returning_agent_command(command + (["--pack", str(root / ("account-retired-" + name))] if name else [])),
                                        cwd=root, capture_output=True, encoding="utf-8", timeout=40)
                assert result.returncode == (1 if name else 0), result.stderr
                if expected:
                    assert expected in result.stderr, result.stderr
                assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
                assert_returning_agent_preferences(preferences)
            print("App startup and retired account API rejection without writes passed")
