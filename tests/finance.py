# SPDX-License-Identifier: GPL-3.0-or-later

"""Check Lua finance presentation, polling and failure publication."""
import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from view_fixture import reload_fixture, view_pack


def fixtures(root, base):
    connection_fixtures(root, base)
    tests = Path(__file__).parent.resolve()
    shutil.copyfile(tests / "lua/scenarios/finance.lua", root / "finance.lua")
    shutil.copytree(tests / "fixtures/view-packs/alternate-finance", root / "finance-alternate")
    reload_fixture(root, "alternate-finance")
    reload_pack = root / "alternate-finance"
    for name, result in (
        ("paused-poll", "elapsed >= delay"),
        ("invalid-poll", '"invalid"'),
    ):
        manifest = json.loads((reload_pack / "replacement.json").read_text())
        script = f"{name}.lua"
        manifest["views"]["poll"] = {"script": script, "replaces": "hacker-elite:finance-poll"}
        (reload_pack / script).write_text(
            f"return {{ready = function(speed, elapsed, delay) return {result} end}}", encoding="utf-8")
        write_json(reload_pack / f"{name}.json", manifest)
    animation = json.loads((reload_pack / "replacement.json").read_text())
    view = animation["views"]["alternate-finance"]
    original = reload_pack / view["script"]
    animated = original.with_name("animated.lua")
    animated.write_text(original.read_text(encoding="utf-8").replace(
        '    host.keyed_list(',
        '    host.text("animation_probe", "hacker-elite:desktop.finance.title", "local-text", '
        '740, 300, 180, 20, "", "")\n    host.reveal(1000)\n    host.keyed_list(',
        1,
    ), encoding="utf-8")
    view["script"] = animated.relative_to(reload_pack).as_posix()
    write_json(reload_pack / "animation-default.json", animation)
    for name, source in (
        ("animation-paused", "return {enabled = function(speed) return speed == 0 end}"),
        ("animation-invalid", 'return {enabled = function(speed) if speed == 4 then return "invalid" end return true end}'),
    ):
        script = f"{name}.lua"
        animation["views"]["animation"] = {"script": script, "replaces": "hacker-elite:finance-animation"}
        (reload_pack / script).write_text(source, encoding="utf-8")
        write_json(reload_pack / f"{name}.json", animation)
    failure = root / "alternate-finance/src/ui/panes/failed.lua"
    failure.write_text("""
return {
  open = function() return "finance-reload-error" end,
  compose = function(_, _, initial, count)
    if not initial then error("Rejected Finance balance refresh") end
    host.shape("partial_finance", "button", 740, 190, 130, 18, "", "")
    host.keyed_list(740, 225, 180, 25, 18, 256, "inspect")
    host.row_style("Background", 0x003344, 0x448899, 200, 0x11ff00)
    for index = 1, count do
      host.grid_row("partial_account " .. index)
    end
    host.refresh_after(0)
    return "form"
  end,
  handle = function() return "" end,
}
""")
    manifest = json.loads((base / "manifest.json").read_text())
    selected_form_fixture(root, base, manifest, failure)
    for name, decision in (
        ("refresh-deferred", 'return "finance-poll"'),
        ("refresh-rejected", 'host.prepare_finance(); error("Rejected scheduled Finance refresh")'),
    ):
        pack = view_pack(root, manifest["version"], "finance-" + name, "desktop-world-refresh")
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(notifications, finance, status, current_account, financial_state)
    if notifications then host.prepare_notifications() end
    if status then host.prepare_status() end
    if finance then
        assert(current_account, "Expected a current account change")
        {decision}
    end
    return "prepared"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    original = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))["messages"]
    cases = [
        ("translation", {"desktop.finance.title": "Compte e\u0301",
                         "desktop.finance.total": "Disponible {balance,number,::precision-integer group-off}"}),
        ("bad-title", {"desktop.finance.title": "\U0010ffff"}),
        ("bad-close-tip", {"desktop.finance.close.tooltip": "\U0010ffff"}),
        ("bad-account-tip", {"desktop.finance.account.tooltip": "\U0010ffff"}),
        ("bad-heading", {"desktop.finance.heading.bank": "\U0010ffff"}),
        ("bad-loading", {"desktop.finance.loading": "\U0010ffff"}),
        ("bad-total", {"desktop.finance.total": "\U0010ffff {balance}"}),
        ("bad-number", {"desktop.finance.account.number": "\U0010ffff {number}"}),
        ("bad-bank", {"desktop.finance.account.bank": "\U0010ffff {bank}"}),
        ("bad-balance", {"desktop.finance.account.balance": "\U0010ffff {balance}"}),
        ("bad-positive", {"desktop.finance.delta.positive": "\U0010ffff {change}"}),
        ("bad-negative", {"desktop.finance.delta.negative": "\U0010ffff {change}"}),
    ]
    for name, entries in cases:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / ("finance-" + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)
    (root / "data").mkdir(exist_ok=True)
    for filename, prefix in [("companya", "Company"), ("companyb", "Suffix"),
                             ("fornames", "First"), ("surnames", "Last"),
                             ("agentaliases", "Alias")]:
        (root / "data" / (filename + ".txt")).write_text(
            "\n".join(prefix + str(i) for i in range(160)) + "\n", encoding="utf-8")
    (root / "data/wordlist.txt").write_text("alpha\nbravo\ncharlie\n", encoding="utf-8")

    def replacement(name, target, feature, source):
        folder = root / ("finance-" + name)
        pack = gameplay_pack(folder)
        pack["id"] = "org.example.finance-" + name
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        pack["requires"].append(feature)
        declaration = copy.deepcopy(manifest["behaviors"][target])
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"rule": declaration}
        pack["replacements"] = {"hacker-elite:" + target: "rule"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")

    replacement("world", "missions.generate", "mission-generation-v17",
                'return {initialize=function() return nil end,generate=function() return nil end,'
                'next_deadline=function(date) return date+3600 end,'
                'file_completed=function() return "declined" end,'
                'money_transferred=function() return "declined" end,'
                'computer_hacked=function() return "declined" end}')
    original = behavior_script(base, "world.player-financial").read_text(encoding="utf-8")
    replacement("total", "world.player-financial", "player-financial-v1",
                'local rule=(function() ' + original + ' end)(); '
                'rule.balance=function() return 7777 end; return rule')
    original = behavior_script(base, "world.security").read_text(encoding="utf-8")
    replacement("rebind", "world.security", "world-security-v10",
                'local rule=(function() ' + original + ' end)(); '
                'local first; local describe=rule.describe; rule.describe=function(address,bank,...) '
                'if first and first~=bank then error("rebind refused") end; '
                'first=bank; return describe(address,bank,...) end; return rule')
    original = behavior_script(base, "world.authentication").read_text(encoding="utf-8")
    for name, operation, body in [
        ("permission-error", "permits", 'error("trusted permission refused")'),
        ("permission-denied", "permits", "return false"),
        ("connection-denied", "connection", 'return "private"'),
    ]:
        replacement(name, "world.authentication", "world-authentication-v10",
                    'local rule=(function() ' + original + ' end)(); rule.' + operation +
                    '=function(...) ' + body + ' end; return rule')
    for name, feature in [("feature", "desktop-finance-v1"), ("target", None)]:
        directory = root / ("finance-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            pack["requires"] += [feature, "messageformat-v1"]
        pack["behaviors"] = {"old.finance": {
            "script": "scripts/finance.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": arguments, "result": "nil"}
                        for name, arguments in {"start": [], "advance": ["integer"], "activate": ["string"]}.items()},
        }}
        pack["replacements"] = {"hacker-elite:desktop.finance": "old.finance"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/finance.lua").write_text(
            "return {start=function() end,advance=function(now) end,activate=function(action) end}", encoding="utf-8")

def selected_form_fixture(root, base, model, failure):
    folder = root / "finance-selected"
    shutil.copytree(root / "finance-alternate", folder)
    manifest = json.loads((folder / "manifest.json").read_text())
    manifest["id"] = "finance-selected"
    manifest["requires"].append("desktop-forms-v1")
    finance = model["views"]["finance-pane"]
    manifest["view_modules"] = {name: model["view_modules"][name] for name in finance["imports"]}
    for module in manifest["view_modules"].values():
        destination = folder / module["script"]
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / module["script"], destination)
    manifest["views"] = {
        "pane-form": {"script": "src/app/pane_form.lua", "replaces": "hacker-elite:desktop-pane-form"},
        "finance": finance,
    }
    policy = folder / manifest["views"]["pane-form"]["script"]
    policy.parent.mkdir(parents=True, exist_ok=True)
    policy.write_text("""
return {
    open = function() return "" end,
    compose = function() return "" end,
    handle = function(pane, reason)
        assert(pane == "hacker-elite:finance-pane" and reason == "show")
        return "finance-selected:finance"
    end,
}
""")
    view_path = folder / finance["script"]
    source = (base / finance["script"]).read_text()
    view_path.write_text(source.replace("finance_title", "selected_finance_title"))
    write_json(folder / "manifest.json", manifest)
    candidate = copy.deepcopy(manifest)
    candidate["views"]["finance"]["desktop_snapshot"] = "gateway-files"
    write_json(folder / "wrong-source.json", candidate)
    for name, script in (
        ("reloaded", source.replace("finance_title", "reloaded_finance_title")),
        ("invalid", failure.read_text()),
    ):
        candidate = copy.deepcopy(manifest)
        path = Path(finance["script"]).with_name(name + ".lua")
        (folder / path).write_text(script)
        candidate["views"]["finance"]["script"] = path.as_posix()
        write_json(folder / (name + ".json"), candidate)
    for name, body in (
        ("reordered", """
    assert(count == 3 and host.account_number(1) == host.account_number(count))
    assert(host.bank(1) ~= host.bank(count))
    host.row(count)
    for i = 1, count - 1 do host.row(i) end
"""),
        ("bad-order", "host.row(1); host.row(1)"),
    ):
        candidate = json.loads((folder / "reloaded.json").read_text())
        script = f"{name}.lua"
        candidate["views"]["account-order"] = {"script": script, "replaces": "hacker-elite:finance-account-order"}
        (folder / script).write_text(f"return {{order = function(count) {body}; return nil end}}", encoding="utf-8")
        write_json(folder / f"{name}.json", candidate)


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "finance-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-finance-v1"), ("target", "desktop.finance")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("finance-retired-" + name))]),
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired finance API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite finance ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False)
        assert "finance-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
