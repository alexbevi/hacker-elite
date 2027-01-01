# SPDX-License-Identifier: GPL-3.0-or-later
"""Check monthly membership charges, fresh-process continuation and Desktop mail."""

import copy
import json
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures
from gameplay_pack_fixture import gameplay_pack
from links import scroll_images


def replacement(root, model, source, *, notice=False, chooses_order=False, writes_balance=False,
                captured_indices=False):
    manifest = gameplay_pack(root)
    manifest["requires"].append("membership-fee-v1")
    if chooses_order:
        manifest["requires"].append("actor-account-order-v1")
    if captured_indices:
        manifest["requires"].append("actor-account-indices-v1")
    if writes_balance:
        manifest["requires"].append("actor-account-balance-v1")
    if notice:
        manifest["requires"].extend(["membership-fee-notice-v1", "messageformat-v1"])
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    behavior = copy.deepcopy(model["behaviors"]["world.membership-fee"])
    behavior["script"] = "scripts/flow.lua"
    behavior.pop("imports", None)
    manifest["behaviors"] = {"fee": behavior}
    manifest["replacements"] = {"hacker-elite:world.membership-fee": "fee"}
    write_json(root / "manifest.json", manifest)
    (root / behavior["script"]).write_text(source, encoding="utf-8")


def legacy_charge(amount):
    return f'host.charge(actor, {amount}, text .. "receipt", text .. "sender", text .. "subject", text .. "body")'


def send_notice(amount, body, argument):
    return (f'host.send_notice(actor, "Uplink Corporation", text .. "sender", text .. "subject", '
            f'"{body}", "{argument}", {amount})')


def fee_rule(effects, finish="return nil", cadence=19, *, setup=""):
    return f"""
local month = 30 * 86400
local text = "hacker-elite:membership-fee."
return {{
  next_deadline = function(date, initial)
    if initial then return date - date % month + month + 3661 end
    return date + month + {cadence}
  end,
  collect = function(count)
    {setup}
    for actor = 1, count do
      if host.rank(actor) > 0 then
        {effects}
      end
    end
    {finish}
  end,
}}
"""


DIRECT_SETTLEMENT = [
    "pack-actor-account-effects-v1", "pack-actor-account-effects-v2", "pack-actor-account-effects-v3",
    "pack-event-cadence-v1",
]


if __name__ == "__main__":
    binary, icu, base = (Path(arg).resolve() for arg in sys.argv[1:])
    font = Path(__file__).resolve().parent / "fixtures/calendar-fallback.ttf"
    with tempfile.TemporaryDirectory(prefix="he membership fee é ") as directory:
        root = Path(directory)
        fixtures(root, base)
        scroll_images(root)
        model = json.loads((base / "manifest.json").read_text())
        catalog = json.loads((base / "locales/en.json").read_text())["messages"]
        custom = root / "membership-custom"
        custom_debit = """
        if host.has_account(actor) then
          if host.is_player(actor) then
            host.debit(actor, 125, "org.example.flow:receipt")
          else
            host.set_person_balance(actor, host.person_balance(actor) - 130, "org.example.flow:receipt")
          end
        end"""
        custom_notice = send_notice(125, "org.example.flow:body", "amount")
        custom_rule = fee_rule(
            custom_debit + "\n        " + custom_notice,
            setup='host.actor_order("storage"); assert(host.rank(4) == 0 and host.rank(5) > 0)',
        )
        replacement(custom, model, custom_rule, notice=True, chooses_order=True, writes_balance=True)
        custom_manifest = json.loads((custom / "manifest.json").read_text())
        custom_manifest["requires"].extend(DIRECT_SETTLEMENT)
        custom_manifest["behaviors"]["event"] = dict(model["behaviors"]["events.membership-fee"],
                                                     script="scripts/event.lua")
        custom_manifest["behaviors"]["event"].pop("imports", None)
        custom_manifest["replacements"]["hacker-elite:events.membership-fee"] = "event"
        write_json(custom / "manifest.json", custom_manifest)
        (custom / "scripts/event.lua").write_text("""
return {
  accepts = function(payload) return payload == "" end,
  dispatch = function()
    host.settle_actor_accounts("org.example.flow:fee")
    host.reschedule(host.event_deadline("world.membership-fee"))
    return nil
  end,
}
""", encoding="utf-8")
        body = replace_text(catalog["membership-fee.body"], catalog["membership-fee.body"]["text"].replace("{fee,", "{amount,"))
        body["arguments"] = {"amount": "integer"}
        write_json(custom / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {
            "receipt": "Replacement membership receipt",
            "body": body,
        }})
        replacement(root / "membership-compat", model, fee_rule(legacy_charge(300), cadence=0))
        for name, rule in (
            ("membership-legacy-selected", "org.example.membership-legacy-selected:fee"),
            ("membership-legacy-foreign", "unrelated:fee"),
        ):
            folder = root / name
            replacement(folder, model, fee_rule(legacy_charge(125)))
            path = folder / "manifest.json"
            manifest = json.loads(path.read_text())
            manifest["id"] = f"org.example.{name}"
            manifest["requires"].append("membership-fee-rule-selector-v1")
            target = "world.membership-fee-compatibility"
            manifest["behaviors"]["selector"] = dict(model["behaviors"][target], script="scripts/select.lua")
            manifest["replacements"] = {f"hacker-elite:{target}": "selector"}
            write_json(path, manifest)
            (folder / "scripts/select.lua").write_text(
                f"return {{select = function() host.bind({json.dumps(rule)}); return nil end}}", encoding="utf-8")
        folder = root / "membership-legacy-charge"
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.membership-legacy-charge"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        target = "world.actor-account-legacy-charge"
        manifest["behaviors"] = {"charge": dict(model["behaviors"][target], script="scripts/flow.lua")}
        manifest["replacements"] = {f"hacker-elite:{target}": "charge"}
        write_json(folder / "manifest.json", manifest)
        shutil.copyfile(font.with_name("membership-legacy-charge.lua"), folder / "scripts/flow.lua")
        replacement(root / "membership-name-order", model,
                    fee_rule(legacy_charge(300), cadence=0, setup='host.actor_order("name-preorder")'),
                    chooses_order=True)
        for name, traversal, setup in (
            ("membership-traversal-storage", "for i = 1, count do host.visit(i) end",
             "assert(host.rank(4) == 0 and host.rank(5) > 0)"),
            ("membership-traversal-duplicate", "host.visit(1); host.visit(1)", ""),
            ("membership-traversal-short", "for i = 1, count - 1 do host.visit(i) end", ""),
        ):
            folder = root / name
            replacement(folder, model, fee_rule(legacy_charge(300), cadence=0, setup=setup))
            path = folder / "manifest.json"
            manifest = json.loads(path.read_text())
            target = "world.actor-account-traversal"
            rule = dict(model["behaviors"][target], script="scripts/traversal.lua")
            rule.pop("imports")
            manifest["requires"].append("actor-account-traversal-v1")
            manifest["behaviors"]["traversal"] = rule
            manifest["replacements"][f"hacker-elite:{target}"] = "traversal"
            write_json(path, manifest)
            (folder / rule["script"]).write_text(
                f"return {{run = function(count) {traversal}; return nil end}}", encoding="utf-8")
        debit_target = "world.actor-account-debit"
        for name, source in (
            ("membership-debit-custom", "return balance - fee - 25"),
            ("membership-debit-rejected", "if balance == -200 then return balance - fee end return 2147483648"),
        ):
            folder = root / name
            pack = gameplay_pack(folder)
            pack["id"] = f"org.example.{name}"
            pack["requires"].append("actor-account-debit-v1")
            pack["dependencies"] = {"hacker-elite": model["version"]}
            pack["behaviors"] = {"debit": dict(model["behaviors"][debit_target], script="scripts/debit.lua")}
            pack["replacements"] = {f"hacker-elite:{debit_target}": "debit"}
            write_json(folder / "manifest.json", pack)
            (folder / "scripts/debit.lua").write_text(f"return {{subtract = function(balance, fee) {source} end}}",
                                                      encoding="utf-8")
        registered = root / "membership-registered"
        shutil.copytree(root / "membership-compat", registered)
        registered_manifest = json.loads((registered / "manifest.json").read_text())
        registered_manifest["requires"].extend(DIRECT_SETTLEMENT)
        handler = dict(model["behaviors"]["events.membership-fee"], script="scripts/event.lua")
        handler.pop("imports", None)
        handler.pop("event_effect", None)
        registered_manifest["behaviors"].update({
            "event": handler,
            "events.registered": dict(handler, event_effect="actor-account-settlement"),
            "events.unregistered": dict(handler),
        })
        registered_manifest["replacements"]["hacker-elite:events.membership-fee"] = "event"
        write_json(registered / "manifest.json", registered_manifest)
        (registered / handler["script"]).write_text("""
local rule = "org.example.flow:fee"
return {
  accepts = function(payload) return payload == "" end,
  dispatch = function()
    host.settle_actor_accounts(rule)
    host.reschedule(host.event_deadline(rule))
    return nil
  end,
}
""", encoding="utf-8")
        debit = 'if host.has_account(actor) then host.debit(actor, 300, text .. "receipt") end'
        notice = send_notice(300, "hacker-elite:membership-fee.body", "fee")
        duplicate = "\n        ".join([debit, notice, notice])
        replacement(root / "membership-split-error", model, fee_rule(duplicate, cadence=0), notice=True)
        balance_rejections = {
            "membership-balance-overflow": 'host.set_person_balance(2, 2147483648, text .. "receipt")',
            "membership-balance-player": 'host.set_person_balance(3, 0, text .. "receipt")',
            "membership-balance-duplicate": 'host.set_person_balance(2, 0, text .. "receipt")',
            "membership-balance-mixed": 'host.debit(2, 300, text .. "receipt")',
        }
        for name, invalid in balance_rejections.items():
            setup = 'host.actor_order("storage"); host.set_person_balance(2, -500, text .. "receipt")'
            replacement(root / name, model, fee_rule("", invalid + "; return nil", setup=setup),
                        chooses_order=True, writes_balance=True)
        for name, indices in (("membership-index-selection", "5"), ("membership-index-duplicate", "5, 5")):
            indexed = fee_rule(legacy_charge(300), cadence=0).replace(
                "for actor = 1, count do", f"for _, actor in ipairs({{{indices}}}) do")
            replacement(root / name, model, indexed, captured_indices=True)
        late_order = fee_rule(
            legacy_charge(300), 'host.actor_order("name-preorder")', cadence=0,
            setup='host.actor_order("storage")',
        )
        replacement(root / "membership-late-order", model, late_order, chooses_order=True)
        replacement(root / "membership-error", model,
                    fee_rule(legacy_charge(125), 'error("private membership fixture failure")'))
        combined = 'host.collect_actor_account_effects("world.membership-fee"); '
        settle = 'host.settle_actor_accounts("world.membership-fee"); '
        successor = 'host.reschedule(host.event_deadline("world.membership-fee"))'
        staged = 'assert(host.prepare_actor_account_effects("world.membership-fee") > 1); '
        legacy_checks = {
            "membership-flow-incomplete": "assert(host.prepare_actor_account_effects() > 1); "
                                          "host.apply_actor_account_effect()",
            "membership-flow-failed": "for _ = 1, host.prepare_actor_account_effects() do "
                                      "host.apply_actor_account_effect() end; while true do end",
        }
        for name, features, dispatch in (
            ("membership-direct-duplicate", DIRECT_SETTLEMENT, settle + settle + successor),
            ("membership-legacy-debit-event", [], "host.apply(); host.reschedule(host.next_deadline())"),
            ("membership-combined-event", ["pack-actor-account-effects-v1", "pack-event-cadence-v1"],
             combined + successor),
            ("membership-partial-event", ["membership-fee-v1", "membership-fee-effects-v1"],
             'assert(host.prepare_membership_fee() > 1); host.apply_membership_fee_effect(); '
             'host.reschedule(host.membership_fee_deadline(date))'),
            ("membership-partial-account-effects", ["pack-actor-account-effects-v1", "pack-event-cadence-v1"],
             staged + 'host.apply_actor_account_effect(); ' + successor),
            ("membership-mixed-account-effects", ["pack-actor-account-effects-v1", "pack-event-cadence-v1"],
             staged + 'host.apply_actor_account_effect(); ' + combined + successor),
            ("membership-flow-incomplete", ["legacy-actor-account-flow-v1"],
             "host.apply(); host.reschedule(host.next_deadline())"),
            ("membership-flow-failed", ["legacy-actor-account-flow-v1", "pack-actor-account-effects-v1",
                                        "pack-event-cadence-v1"], combined + successor),
        ):
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest["id"] = "org.example." + name
            manifest["requires"].extend(features)
            manifest["dependencies"] = {"hacker-elite": model["version"]}
            handler = dict(model["behaviors"]["events.membership-fee"], script="scripts/event.lua")
            handler.pop("imports", None)
            if name != "membership-direct-duplicate":
                handler.pop("event_effect", None)
            manifest["behaviors"] = {"event": handler}
            manifest["replacements"] = {"hacker-elite:events.membership-fee": "event"}
            if name in legacy_checks:
                target = "world.actor-account-legacy-flow"
                flow = dict(model["behaviors"][target], script="scripts/legacy-settlement.lua")
                flow.pop("imports", None)
                manifest["behaviors"]["legacy-settlement"] = flow
                manifest["replacements"][f"hacker-elite:{target}"] = "legacy-settlement"
                (folder / flow["script"]).write_text(
                    f"return {{run = function() {legacy_checks[name]}; return nil end}}", encoding="utf-8")
            write_json(folder / "manifest.json", manifest)
            (folder / handler["script"]).write_text(
                'return {accepts=function(payload) return payload == "" end, '
                f'dispatch=function(_, date) {dispatch}; return nil end}}', encoding="utf-8")
        for name, check, decision in (
            ("membership-seed-off", "ratings and accounts and inboxes", "false"),
            ("membership-seed-invalid", "not ratings and accounts and inboxes", "true"),
        ):
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest["dependencies"] = {"hacker-elite": model["version"]}
            target = "world.membership-fee-opening"
            manifest["behaviors"] = {"opening": dict(model["behaviors"][target], script="scripts/flow.lua")}
            manifest["replacements"] = {f"hacker-elite:{target}": "opening"}
            write_json(folder / "manifest.json", manifest)
            (folder / "scripts/flow.lua").write_text(f"""
return {{seed_allowed = function(ratings, accounts, inboxes)
  assert({check})
  return {decision}
end}}
""", encoding="utf-8")
        scenarios = Path(__file__).parent / "lua/scenarios"
        for name in ("membership_debit.lua", "membership_fee_settlement.lua", "registered_membership_fee.lua"):
            shutil.copyfile(scenarios / name, root / name)
        translations = {
            "membership-fee.subject": "Localized monthly membership fee",
            "membership-fee.receipt": "Localized membership receipt",
            "membership-fee.body": replace_text(catalog["membership-fee.body"],
                                                "Localized " + catalog["membership-fee.body"]["text"]),
        }
        manifest, _ = translation_fixture(root / "membership-translation", namespace="hacker-elite",
                                          locale="en", messages=translations, replaces=list(translations))
        manifest["requires"].append("messageformat-v1")
        manifest["dependencies"]["hacker-elite"] = model["version"]
        write_json(root / "membership-translation/manifest.json", manifest)
        command = [str(binary), str(root), str(icu), str(base), str(font), "--membership"]
        for mode in ("live", "resume"):
            run = subprocess.run([*command, mode], capture_output=True, text=True, timeout=100)
            assert "private membership fixture failure" not in run.stdout + run.stderr
            if run.returncode:
                raise RuntimeError(run.stderr)
        for name in ("fee-default", "fee-custom"):
            records = [json.loads(path.read_bytes()[8:-4]) for path in (root / name).glob("Agent.state[01]")]
            wire = max(records, key=lambda record: record["state"]["generation"])
            assert wire["version"] == 148
            queue = wire["state"]["world_schedule"]
            assert sum(e["kind"] == "pack-stateless" and
                       e.get("pack") == {"owner": "hacker-elite", "name": "membership-fee", "payload": ""}
                       for e in queue["events"]) == 1
            assert all(e["kind"] != "membership-fee" for e in queue["events"])
        print("Default and custom membership fees, exact account scope, two due boundaries, rollback and restored mail passed")
