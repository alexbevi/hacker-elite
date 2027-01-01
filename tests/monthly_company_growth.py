# SPDX-License-Identifier: GPL-3.0-or-later
"""Calculate successive company growth events and verify saved continuation."""

from fractions import Fraction
import json
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from desktop_connection import fixtures
from financial_world import rounded
from gameplay_pack_fixture import gameplay_pack
from links import scroll_images


DAY = 86400
MONTH = 30 * DAY


def reference(custom, *, tied=False, storage=False):
    seed = 12345

    def draw():
        nonlocal seed
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
        return (seed * 0xdeadbf03) & 0x7fffffff

    def ext(value):
        return rounded(Fraction(value), 64)

    def variance(base, spread):
        accumulator = Fraction(0)
        for _ in range(12):
            last = ext(accumulator + Fraction(draw(), 2**31))
            accumulator = rounded(last, 24, -126)
        magnitude = ext(ext(Fraction(spread, 3)) * ext(last - 6))
        percent = max(-spread, min(spread, magnitude))
        return int(ext(base * ext(ext(percent + 100) / 100)))

    companies = [
        dict(name="Fixture Company", size=19, growth=30, prices=[0, 0, 0, *range(11, 20)], month=1),
        dict(name="Alpha", size=14, growth=11, prices=[0] * 12, month=0),
        dict(name="Zulu", size=19, growth=-350, prices=[0] * 12, month=0),
    ]
    recipients = [companies[2], companies[1]] if storage else companies
    deadline = ((2010 - 1970) * 12 + 2) * MONTH + 3962 + (21 if custom else 0)
    result = []
    for _ in range(2):
        month = ((deadline + 1) // MONTH) % 12
        for company in recipients:
            growth = company["growth"]
            scale = ext(ext(ext(ext(Fraction(180 if custom else 30, 90)) * growth) + 100) / 100)
            size = int(ext(scale * company["size"]))
            company["size"] = size + (1 if custom else 0)
            prices = company["prices"]
            prices[month] = max(1, variance(size, 30))
            for offset in range(1, 12):
                slot = (month - offset) % 12
                if prices[slot]:
                    break
                sample = draw()
                prices[slot] = size - 1 if size <= 0 else (sample * size) // 2**31
            company["growth"] = growth + 5 if custom else variance(growth, 20)
            company["month"] = month
        successor = deadline - (deadline % MONTH // DAY) * DAY + MONTH + (21 if custom else 0)
        result.append(dict(deadline=deadline, next=successor, seed=seed,
                           companies=[dict(c, prices=c["prices"][:]) for c in companies],
                           fine=(companies[0]["size"] // 10 + 1) * 1000))
        if not tied:
            deadline = successor
    return result


def growth_pack(root, model, script, *, legacy=False, selects_order=False, captured_indices=False):
    manifest = gameplay_pack(root)
    manifest["requires"].append("company-growth-v1")
    if selects_order:
        manifest["requires"].append("company-growth-order-v1")
    if captured_indices:
        manifest["requires"].append("company-growth-indices-v1")
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["behaviors"] = {
        "growth": dict(model["behaviors"]["world.company-growth"], script="scripts/flow.lua")
    }
    manifest["behaviors"]["growth"].pop("imports", None)
    exports = manifest["behaviors"]["growth"]["exports"]
    if legacy:
        advance = dict(exports["advance"])
        del advance["optional"]
        growth_exports = {"next_deadline": exports["next_deadline"], "advance": advance}
    else:
        manifest["requires"].append("optional-exports-v1")
        growth_exports = {name: operation for name, operation in exports.items() if name != "advance"}
    manifest["behaviors"]["growth"]["exports"] = growth_exports
    manifest["replacements"] = {"hacker-elite:world.company-growth": "growth"}
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text(script, encoding="utf-8")


def replace_traversal(pack, model, visits):
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    target = "world.company-growth-traversal"
    declaration = dict(model["behaviors"][target], script="scripts/traversal.lua")
    declaration.pop("imports", None)
    manifest["requires"].append("company-growth-traversal-v1")
    manifest["behaviors"]["traversal"] = declaration
    manifest["replacements"]["hacker-elite:" + target] = "traversal"
    write_json(manifest_path, manifest)
    (pack / declaration["script"]).write_text(
        f"return {{run = function(count) {visits}; return nil end}}\n", encoding="utf-8")


def handler_pack(root, model, event, body, *, requires=()):
    manifest = gameplay_pack(root)
    manifest["requires"].extend(requires)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    declaration = dict(model["behaviors"][event], script="scripts/flow.lua")
    declaration.pop("imports", None)
    declaration.pop("event_effect", None)
    manifest["behaviors"] = {"event": declaration}
    manifest["replacements"] = {f"hacker-elite:{event}": "event"}
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text(
        'return { accepts = function(payload) return payload == "" end,\n'
        f'dispatch = function(_, deadline) {body}; return nil end }}\n', encoding="utf-8")


if __name__ == "__main__":
    binary, icu, base = (Path(arg).resolve() for arg in sys.argv[1:])
    font = Path(__file__).resolve().parent / "fixtures/calendar-fallback.ttf"
    with tempfile.TemporaryDirectory(prefix="he monthly growth é ") as directory:
        root = Path(directory)
        fixtures(root, base)
        scroll_images(root)
        model = json.loads((base / "manifest.json").read_text())
        cadence = """function(d,initial)
    if initial then return d end
    return d - (d % 2592000 // 86400) * 86400 + 2592000 + 21
end"""
        custom = root / "growth-custom"
        growth_pack(custom, model, """return {
next_deadline = """ + cadence + """,
advance = function(growth) host.grow_company(180); return growth + 5 end}""", legacy=True)
        custom_manifest = json.loads((custom / "manifest.json").read_text())
        custom_manifest["requires"].extend([
            "pack-company-stock-effects-v1", "pack-event-cadence-v1", "company-stock-v1",
        ])
        custom_manifest["behaviors"]["stock"] = dict(model["behaviors"]["world.company-stock"],
                                                     script="scripts/stock.lua")
        custom_manifest["behaviors"]["event"] = dict(model["behaviors"]["events.company-growth"],
                                                     script="scripts/event.lua")
        custom_manifest["behaviors"]["event"].pop("imports", None)
        custom_manifest["behaviors"]["event"].pop("event_effect", None)
        custom_manifest["replacements"]["hacker-elite:events.company-growth"] = "event"
        write_json(custom / "manifest.json", custom_manifest)
        stock = (base / model["behaviors"]["world.company-stock"]["script"]).read_text(encoding="utf-8")
        assert stock.count("    return next_size\n") == 1
        select_month = "    if host.active_month then host.active_month(month) end"
        assert stock.count(select_month) == 1
        alternate_month = stock.replace(
            "local function grow(month, days, size, growth)\n",
            "local function grow(month, days, size, growth)\n"
            "    local active = (month + 1) % 12\n"
            "    local quoted = false\n",
        ).replace(
            "        host.quote(at, price)\n",
            "        host.quote(at, price)\n"
            "        if at == active then quoted = true end\n",
        ).replace(
            select_month,
            "    if not quoted then host.quote(active, host.price(active)) end\n"
            "    host.active_month(active)",
        )
        for name, source in (
            ("growth-alternate-month", alternate_month),
            ("growth-missing-active-month", stock.replace(select_month, "")),
            ("growth-unquoted-active-month", """return {grow = function(month, _, size)
    host.quote(month, 42)
    host.active_month((month + 1) % 12)
    return size
end}"""),
        ):
            pack = root / name
            manifest = gameplay_pack(pack)
            manifest["dependencies"] = {"hacker-elite": model["version"]}
            manifest["requires"].extend(["company-stock-v1", "company-stock-active-month-v1"])
            manifest["behaviors"] = {
                "stock": dict(model["behaviors"]["world.company-stock"], script="scripts/flow.lua"),
            }
            manifest["replacements"] = {"hacker-elite:world.company-stock": "stock"}
            write_json(pack / "manifest.json", manifest)
            (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")
        traversal = ("    local order = imports.name_tree.preorder(company_count, host.company_compare)\n"
                     "    for _, index in ipairs(order) do")
        assert stock.count(traversal) == 1
        storage_order = '    host.company_order("storage")\n    for index = 2, company_count do'
        growth_pack(root / "growth-storage", model, stock.replace(traversal, storage_order), selects_order=True)
        for name, indices in (("growth-index-selection", "3, 2"), ("growth-index-duplicate", "3, 2, 3")):
            growth_pack(root / name, model, stock.replace(traversal, f"    for _, index in ipairs({{{indices}}}) do"),
                        captured_indices=True)
        legacy_order = stock.replace(traversal, '    host.company_order("name-preorder")\n    for index = 1, company_count do')
        growth_pack(root / "growth-explicit-traversal", model, legacy_order, selects_order=True)
        implicit_order = stock.replace(traversal, "    for index = 1, company_count do")
        growth_pack(root / "growth-implicit-traversal", model, implicit_order)
        for name, visits in (
            ("growth-reverse-traversal", "for index = count, 1, -1 do host.visit(index) end"),
            ("growth-invalid-traversal", "host.visit(1); host.visit(1)"),
        ):
            pack = root / name
            growth_pack(pack, model, legacy_order, selects_order=True)
            replace_traversal(pack, model, visits)
        duplicate_order = legacy_order.replace(
            "    return nil\nend\n\nlocal function next_deadline",
            '    host.company_order("storage")\n    return nil\nend\n\nlocal function next_deadline',
        )
        assert duplicate_order != legacy_order
        growth_pack(root / "growth-duplicate-order", model, duplicate_order, selects_order=True)
        (custom / "scripts/stock.lua").write_text(stock.replace("    return next_size\n", "    return next_size + 1\n"),
                                                encoding="utf-8")
        (custom / "scripts/event.lua").write_text("""
return {
  accepts = function(payload) return payload == "" end,
  dispatch = function()
    local count = host.prepare_company_stock_effects("org.example.flow:growth", "org.example.flow:stock")
    for _ = 1, count do host.apply_company_stock_effect() end
    host.publish_company_growth_rng()
    host.reschedule(host.event_deadline("world.company-growth"))
    return nil
  end,
}
""", encoding="utf-8")
        for name, visits in (
            ("growth-advance-reverse", "for index = count, 1, -1 do host.visit(index) end"),
            ("growth-advance-duplicate", "host.visit(1); host.visit(1)"),
            ("growth-advance-incomplete", "host.visit(1)"),
        ):
            pack = root / name
            shutil.copytree(custom, pack)
            replace_traversal(pack, model, visits)

        registered = root / "growth-registered"
        shutil.copytree(custom, registered)
        registered_features = ("pack-company-stock-effects-v2", "pack-company-stock-effects-v3",
                               "pack-company-stock-effects-v4")
        custom_manifest["requires"].extend(registered_features)
        handler = custom_manifest["behaviors"]["event"]
        custom_manifest["behaviors"].update({
            "events.registered": dict(handler, event_effect="company-stock"),
            "events.unregistered": dict(handler),
        })
        write_json(registered / "manifest.json", custom_manifest)
        (registered / handler["script"]).write_text("""
local growth = "org.example.flow:growth"
return {
  accepts = function(payload) return payload == "" end,
  dispatch = function()
    host.update_company_stock(growth, "org.example.flow:stock")
    host.reschedule(host.event_deadline(growth))
    return nil
  end,
}
""", encoding="utf-8")
        growth_pack(root / "growth-error", model, """return {
next_deadline = """ + cadence + """,
seed_allowed = function(companies, histories) return companies > 0 and companies == histories end,
apply = function(count)
    for index = 1, count do
        local growth = host.growth_rate(index)
        host.grow_stock(index, 30)
        if growth < 0 then return nil end
        host.set_growth_rate(index, growth)
    end
end}""")
        growth_pack(root / "growth-seed-override", model, """return {
next_deadline = function() error("deadline should not be requested") end,
apply = function() error("growth should not run during opening") end,
seed_allowed = function(companies, histories) return companies ~= histories end}""")
        legacy_schedule = root / "growth-legacy-opening"
        manifest = gameplay_pack(legacy_schedule)
        manifest["requires"].extend(["world-schedule-facts-v1", "world-schedule-deadlines-v1"])
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["behaviors"] = {
            "schedule": dict(model["behaviors"]["world.schedule"], script="scripts/flow.lua"),
        }
        manifest["behaviors"]["schedule"].pop("imports", None)
        manifest["replacements"] = {"hacker-elite:world.schedule": "schedule"}
        write_json(legacy_schedule / "manifest.json", manifest)
        (legacy_schedule / "scripts/flow.lua").write_text("""
return {prepare = function()
  if host.missing("company-growth") and host.fact("growth-seed-allowed") then
    host.register("company-growth", host.deadline("company-growth", host.fact("new-world")))
  end
  return nil
end}
""", encoding="utf-8")
        named_schedule = root / "growth-named-opening"
        growth_pack(named_schedule, model, """return {
next_deadline = function() error("eligibility must not request a deadline") end,
apply = function() error("eligibility must not apply growth") end,
seed_allowed = function(companies, histories)
    assert(companies == 3 and histories == 3)
    return false
end}""")
        manifest = json.loads((named_schedule / "manifest.json").read_text(encoding="utf-8"))
        manifest["requires"].extend(["world-schedule-stateless-v9", "world-schedule-seed-selection-v1"])
        schedule = dict(model["behaviors"]["world.schedule"], script="scripts/schedule.lua")
        del schedule["imports"]
        manifest["behaviors"]["schedule"] = schedule
        manifest["replacements"] = {"hacker-elite:world.schedule": "schedule"}
        write_json(named_schedule / "manifest.json", manifest)
        (named_schedule / "scripts/schedule.lua").write_text("""
return {prepare = function()
  if host.missing("company-growth") then
    assert(not host.company_growth_seed_allowed("org.example.flow:growth"))
  end
  return nil
end}
""", encoding="utf-8")
        growth = "events.company-growth"
        fee = "events.membership-fee"
        legacy = "host.apply(); host.reschedule(host.next_deadline())"
        handler_pack(root / "growth-handler-legacy", model, growth, legacy)
        selected = root / "growth-legacy-selected"
        shutil.copytree(custom, selected)
        selected_manifest = json.loads((selected / "manifest.json").read_text())
        selected_manifest["requires"].remove("pack-company-stock-effects-v1")
        selected_manifest["requires"].remove("pack-event-cadence-v1")
        selected_manifest["requires"].append("company-growth-legacy-rules-v1")
        selector = "world.company-growth-legacy-rules"
        selected_manifest["behaviors"]["rules"] = dict(model["behaviors"][selector], script="scripts/rules.lua")
        selected_manifest["replacements"] = {
            f"hacker-elite:{growth}": "event",
            f"hacker-elite:{selector}": "rules",
        }
        write_json(selected / "manifest.json", selected_manifest)
        (selected / "scripts/event.lua").write_text(
            'return {accepts = function(payload) return payload == "" end, '
            f'dispatch = function() {legacy}; return nil end}}', encoding="utf-8")
        (selected / "scripts/rules.lua").write_text(
            'return {select = function() host.bind("org.example.flow:growth", "org.example.flow:stock"); return nil end}',
            encoding="utf-8")
        denied = root / "growth-routing-denied"
        handler_pack(denied, model, growth, legacy)
        manifest_path = denied / "manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        selector = "world.company-growth-compatibility"
        declaration = dict(model["behaviors"][selector], script="scripts/route.lua")
        manifest["behaviors"]["route"] = declaration
        manifest["replacements"]["hacker-elite:" + selector] = "route"
        write_json(manifest_path, manifest)
        (denied / declaration["script"]).write_text("return {bind = function() return nil end}\n", encoding="utf-8")
        handler_pack(root / "growth-handler-defer", model, growth,
                     "host.reschedule(host.company_growth_deadline(deadline) + 45)")
        handler_pack(root / "growth-handler-partial", model, growth,
                     "assert(host.prepare_company_growth() > 1); host.apply_company_growth(); "
                     "host.reschedule(host.company_growth_deadline(deadline))",
                     requires=("company-growth-v1", "company-growth-effects-v1"))
        named_features = ("pack-company-stock-effects-v1", "pack-event-cadence-v1")
        rules = '"world.company-growth", "world.company-stock"'
        prepare = f'local count = host.prepare_company_stock_effects({rules}); assert(count > 1); '
        recurrence = 'host.reschedule(host.event_deadline("world.company-growth"))'
        handler_pack(root / "growth-handler-combined", model, growth,
                     f"host.apply_company_stock_effects({rules}); " + recurrence, requires=named_features)
        handler_pack(root / "growth-handler-staged", model, growth,
                     prepare + "for _ = 1, count do host.apply_company_stock_effect() end; "
                     "host.publish_company_growth_rng(); " + recurrence, requires=named_features)
        handler_pack(root / "growth-handler-invalid-cadence", model, growth,
                     f"host.update_company_stock({rules}); host.reschedule(deadline)",
                     requires=(*named_features, *registered_features))
        handler_pack(root / "growth-handler-partial-named", model, growth,
                     prepare + "host.apply_company_stock_effect(); " + recurrence, requires=named_features)
        handler_pack(root / "growth-handler-premature-rng", model, growth,
                     prepare + "host.apply_company_stock_effect(); host.publish_company_growth_rng()",
                     requires=named_features)
        handler_pack(root / "growth-handler-no-rng", model, growth,
                     prepare + "for _ = 1, count do host.apply_company_stock_effect() end; " + recurrence,
                     requires=named_features)
        for name, flow_body, handler, features in (
            ("growth-flow-partial", "assert(host.prepare_company_growth() > 1); host.apply_company_stock_effect()",
             legacy, ()),
            ("growth-flow-failed", "for _ = 1, host.prepare_company_growth() do host.apply_company_stock_effect() end; "
                                   "host.publish_company_growth_rng(); while true do end",
             f"host.apply_company_stock_effects({rules}); " + recurrence, named_features),
        ):
            pack = root / name
            handler_pack(pack, model, growth, handler,
                         requires=(*features, "company-growth-v1", "legacy-company-growth-flow-v1"))
            manifest_path = pack / "manifest.json"
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            target = "world.company-growth-legacy-flow"
            declaration = dict(model["behaviors"][target], script="scripts/legacy-growth.lua")
            declaration.pop("imports", None)
            manifest["behaviors"]["legacy-growth"] = declaration
            manifest["replacements"]["hacker-elite:" + target] = "legacy-growth"
            (pack / declaration["script"]).write_text(
                f"return {{run = function() {flow_body}; return nil end}}", encoding="utf-8")
            write_json(manifest_path, manifest)
        scenarios = Path(__file__).parent / "lua/scenarios"
        for name in ("company_growth_settlement.lua", "registered_company_growth.lua"):
            shutil.copyfile(scenarios / name, root / name)
        handler_pack(root / "fee-handler-legacy", model, fee, legacy)
        handler_pack(root / "fee-handler-defer", model, fee,
                     "host.reschedule(host.membership_fee_deadline(deadline) + 45)")
        write_json(root / "growth.json", {
            "default": reference(False), "custom": reference(True), "storage": reference(False, storage=True),
            "tied": reference(False, tied=True)[1],
        })
        command = [str(binary), str(root), str(icu), str(base), str(font), "--company-growth"]
        for phase in ("live", "resume"):
            run = subprocess.run([*command, phase], capture_output=True, text=True, timeout=120)
            if run.returncode:
                raise RuntimeError(f"{phase}: {run.stderr}")
        for name in ("default", "custom", "storage"):
            records = [json.loads(path.read_bytes()[8:-4])
                       for path in (root / f"growth-{name}-profiles").glob("Agent.state[01]")]
            body = max(records, key=lambda record: record["state"]["generation"])
            events = body["state"]["world_schedule"]["events"]
            assert body["version"] == 148
            assert sum(event["kind"] == "pack-stateless" and
                       event.get("pack") == {"owner": "hacker-elite", "name": "company-growth", "payload": ""}
                       for event in events) == 1
            assert all(event["kind"] != "company-growth" for event in events)
        print("Monthly company growth, native draw order, signed size, rollback and saved fine UI passed")
