# SPDX-License-Identifier: GPL-3.0-or-later
"""Bank transfer form, selected outcomes and read-only saved continuation."""
import copy
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from financial_customer import fixtures as customer_fixtures
from view_fixture import view_pack


def fixtures(root, base):
    customer_fixtures(root, base)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/bank_payment.lua", root / "bank_payment.lua")
    model = json.loads((base / 'manifest.json').read_text())
    for name in ['allow', 'deny', 'missing', 'bad-success', 'bad-failure']:
        folder = root / ('transfer-' + name)
        pack = gameplay_pack(folder); pack['dependencies'] = {'hacker-elite': model['version']}
        if name.startswith('bad-'):
            key = 'desktop.bank.transfer.' + ('success' if name == 'bad-success' else 'failure') + '.subtitle'
            pack['requires'].append('translations-v1')
            pack['translations'] = [{'namespace': 'hacker-elite', 'locale': 'en', 'path': 'locales/base-en.json', 'replaces': [key]}]
            write_json(folder / 'locales/base-en.json', {'format_version': 1, 'locale': 'en', 'messages': {key: message('\U0010ffff')}})
        else:
            target = 'bank.transfer' if name == 'missing' else 'bank.transfer-access'
            pack['requires'].append('bank-transfer-v1' if name == 'missing' else 'bank-transfer-access-v1')
            rule = copy.deepcopy(model['behaviors'][target]); rule['script'] = 'scripts/flow.lua'
            pack['behaviors'] = {'rule': rule}; pack['replacements'] = {'hacker-elite:' + target: 'rule'}
            source = ('return {evaluate=function(amount, world, source, destination) '
                      'if amount==17 and world and not source and destination then return "unsupported" end '
                      'error("transfer-ui-private") end}') if name == 'missing' else (
                      'return {permits=function() return "' + ('allowed' if name == 'allow' else 'access-denied') + '" end}')
            (folder / 'scripts/flow.lua').write_text(source)
        write_json(folder / 'manifest.json', pack)

    for name, result in [('repayment-decline', 'return false'),
                         ('repayment-invalid', 'return true'),
                         ('repayment-error', 'error("transfer-ui-private")')]:
        folder = root / ('transfer-' + name)
        pack = gameplay_pack(folder)
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['requires'].append('bank-loan-repayment-v2')
        rule = copy.deepcopy(model['behaviors']['bank.loan-repayment'])
        del rule['imports']
        rule['script'] = 'scripts/flow.lua'
        pack['behaviors'] = {'rule': rule}
        pack['replacements'] = {'hacker-elite:bank.loan-repayment': 'rule'}
        (folder / 'scripts/flow.lua').write_text(f'return {{allows = function() {result} end, credit_change = function() return 0 end}}')
        write_json(folder / 'manifest.json', pack)

    for name, result in [('borrowing-limit', 'return 300'),
                         ('borrowing-error', 'error("transfer-ui-private")')]:
        folder = root / ('transfer-' + name)
        pack = gameplay_pack(folder)
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['requires'].append('bank-loan-borrowing-v2')
        rule = copy.deepcopy(model['behaviors']['bank.loan-borrowing'])
        del rule['imports']
        rule['script'] = 'scripts/flow.lua'
        pack['behaviors'] = {'rule': rule}
        pack['replacements'] = {'hacker-elite:bank.loan-borrowing': 'rule'}
        (folder / 'scripts/flow.lua').write_text(f'return {{available = function() {result} end, credit_change = function() return -2 end}}')
        write_json(folder / 'manifest.json', pack)

    for name, compose in [
        ("quote-choice", "return (ceiling // 250) * 250"),
        ("quote-invalid", "return ceiling + 1"),
    ]:
        folder = root / ("transfer-" + name)
        pack = gameplay_pack(folder)
        pack["dependencies"] = {"hacker-elite": model["version"]}
        rule = copy.deepcopy(model["behaviors"]["bank.loan-quote"])
        del rule["imports"]
        rule["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"quote": rule}
        pack["replacements"] = {"hacker-elite:bank.loan-quote": "quote"}
        (folder / rule["script"]).write_text(f"""
return {{
    compose = function(ceiling) {compose} end,
    allows = function(amount, principal, borrowing)
        if borrowing then return amount % 250 == 0 end
        return amount % 100 == 0 or amount == principal
    end,
}}
""", encoding="utf-8")
        write_json(folder / "manifest.json", pack)

    for name, outcome, amount, body in (
        ("feedback-modal", "transferred", 17, "Payment accepted."),
        ("feedback-bad-modal", "refused", 9999, "\U0010ffff"),
        ("feedback-reject", "refused", 9999, "Payment not accepted."),
    ):
        folder = view_pack(root, model["version"], f"transfer-{name}", "bank-payment-feedback")
        path = folder / "manifest.json"
        manifest = json.loads(path.read_text())
        key = "desktop.bank.transfer.access.body"
        manifest["requires"].append("translations-v1")
        manifest["translations"] = [
            {"namespace": "hacker-elite", "locale": "en", "path": "feedback.json", "replaces": [key]}
        ]
        write_json(path, manifest)
        write_json(folder / "feedback.json", {"format_version": 1, "locale": "en", "messages": {key: message(body)}})
        finish = 'error("Rejected bank feedback")' if name == "feedback-reject" else "return state"
        (folder / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(state, mode, outcome, amount, principal, candidate)
    assert(mode == "transfer" and outcome == "{outcome}" and amount == {amount} and candidate)
    host.command("feedback", "access")
    {finish}
end}}
""", encoding="utf-8")

    original = model["views"]["bank-transfer"]
    for name in ("quote-preview", "transfer-payment-actions"):
        alternate = view_pack(root, model["version"], name, "bank-transfer")
        path = alternate / "manifest.json"
        manifest = json.loads(path.read_text())
        view = manifest["views"]["window"]
        view["imports"] = original["imports"]
        manifest["view_modules"] = {key: model["view_modules"][key] for key in view["imports"]}
        for key, module in manifest["view_modules"].items():
            source = (base / module["script"]).read_text(encoding="utf-8")
            if name == "quote-preview" and key == "loan-payment":
                source = source.replace('id .. "summary"', 'id .. "reloaded-summary"')
                source = source.replace('id .. "amount"', 'id .. "reloaded-amount"')
            destination = alternate / module["script"]
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text(source, encoding="utf-8")
        source = (base / original["script"]).read_text(encoding="utf-8")
        if name == "transfer-payment-actions":
            entry = "  if mode ~= \"transfer\" and not running then return \"\" end"
            assert entry in source
            source = source.replace(entry, """
  if mode == "transfer" and phase == "edit" and action == "submit" then
    if value == "legacy" then
      host.command("submit", "17")
      return state
    elseif value == "foreign" then
      host.submit_transfer("50", bank, destination, 17)
      return state
    elseif value == "loan" then
      host.submit_loan(100)
      return state
    end
    host.submit_transfer(source, bank, destination, 17)
    if value == "double" then host.submit_transfer(source, bank, destination, 17)
    elseif value == "mixed" then host.command("submit", "17")
    elseif value == "ignored" then return ""
    elseif value == "fault" then error("test handler failed")
    end
    return state
  end
""" + entry)
        (alternate / view["script"]).write_text(source, encoding="utf-8")
        write_json(path, manifest)


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite transfer UI ') as directory:
        root = Path(directory); fixtures(root, base)
        environment = os.environ.copy()
        if '--retail' in sys.argv:
            environment['HE_TRANSFER_RETAIL'] = str(Path(sys.argv[sys.argv.index('--retail') + 1]).resolve(strict=True))
        if '--capture' in sys.argv:
            capture = Path(sys.argv[sys.argv.index('--capture') + 1]).resolve(); capture.mkdir(parents=True, exist_ok=True)
            environment['HE_TRANSFER_CAPTURE'] = str(capture)
        command = [str(binary), str(root), str(data), str(base), str(Path(__file__).parent / 'fixtures/calendar-fallback.ttf')]
        selected = sys.argv[sys.argv.index('--case') + 1] if '--case' in sys.argv else None
        if selected:
            environment["HE_PAYMENT_CASE"] = selected
        phases = [[], ['restore']] if selected in (None, "persist", "borrowing") else [[]]
        for suffix in phases:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns) for home in root.glob('*-profiles') for p in home.glob('*') if p.is_file()}
            result = subprocess.run([*command, *suffix], env=environment, capture_output=True, text=True, timeout=180)
            print(result.stdout, end='', flush=True)
            assert 'transfer-ui-private' not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            if suffix: assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns) for home in root.glob('*-profiles') for p in home.glob('*') if p.is_file()}
