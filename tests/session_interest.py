# SPDX-License-Identifier: GPL-3.0-or-later
"""Check shared-world loan publication with synthetic sessions and selected rules."""

import copy
import json
import shutil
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
    settlement = "bank.loan-interest-settlement"
    for name, source in {
        "settlement-reverse": """
for index = 1, count do host.apply_loan(index) end
for index = count, 1, -1 do host.deliver_receipt(index) end
""",
        "settlement-duplicate": "host.apply_loan(1); host.deliver_receipt(1); host.deliver_receipt(1)",
        "settlement-early": "host.apply_loan(1); host.deliver_receipt(2)",
        "settlement-incomplete": "for index = 1, count do host.apply_loan(index) end",
    }.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].append("loan-interest-settlement-v1")
        pack["behaviors"] = {"settlement": dict(manifest["behaviors"][settlement], script="scripts/settlement.lua")}
        pack["replacements"] = {f"hacker-elite:{settlement}": "settlement"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/settlement.lua").write_text(
            f"return {{run = function(count) {source}; return nil end}}", encoding="utf-8")
    sender_target = "bank.loan-interest-sender"
    for name, source in (("sender-selected", "initializer"), ("sender-rejected", "selected")):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].append("loan-interest-sender-rule-v1")
        pack["behaviors"] = {"sender": dict(manifest["behaviors"][sender_target], script="scripts/sender.lua")}
        pack["replacements"] = {f"hacker-elite:{sender_target}": "sender"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/sender.lua").write_text(
            f'return {{source = function(has_saved) assert(has_saved); return "{source}" end}}',
            encoding="utf-8",
        )
    principal_target = "bank.loan-interest-principal"
    for name, expression in (
        ("principal-selected", "return principal - amount"),
        ("principal-rejected", "return principal == 3000 and principal + amount or 2147483648"),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].append("loan-interest-principal-rule-v1")
        pack["behaviors"] = {"principal": dict(manifest["behaviors"][principal_target], script="scripts/principal.lua")}
        pack["replacements"] = {f"hacker-elite:{principal_target}": "principal"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/principal.lua").write_text(
            f'return {{apply = function(principal, amount) {expression} end}}\n', encoding="utf-8",
        )

    notice_target = "bank.legacy-interest-notice"
    for name, extra in (
        ("legacy-notice-selected", ""),
        ("legacy-notice-rejected", 'if loan > 3005 then host.notice_integer("loan", loan) end'),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].append("legacy-interest-notice-v1")
        pack["behaviors"] = {"notice": dict(manifest["behaviors"][notice_target], script="scripts/notice.lua")}
        pack["replacements"] = {f"hacker-elite:{notice_target}": "notice"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/notice.lua").write_text(f"""
return {{compose_legacy_notice = function(subject, body, address, account, interest, loan)
    host.notice(subject, body)
    host.notice_text("address", "Branch " .. address)
    host.notice_bank("bank")
    host.notice_integer("account", account)
    host.notice_integer("interest", interest)
    host.notice_integer("loan", loan)
    {extra}
    return nil
end}}
""", encoding="utf-8")

    def registration_packs(target, features, scripts, *, named=False):
        for name, body in scripts.items():
            directory = root / name
            pack = gameplay_pack(directory)
            pack["id"] = f"org.example.{name}"
            pack["requires"].extend(features)
            pack["dependencies"] = {"hacker-elite": manifest["version"]}
            declaration = copy.deepcopy(manifest["behaviors"][target])
            declaration["script"] = "scripts/flow.lua"
            declaration.pop("imports", None)
            pack["behaviors"] = {"registration": declaration}
            if named:
                selector = "world.schedule-selector"
                pack["requires"].append("opening-schedule-selection-v1")
                pack["behaviors"]["selector"] = dict(manifest["behaviors"][selector], script="scripts/select.lua")
                pack["replacements"] = {f"hacker-elite:{selector}": "selector"}
                (directory / "scripts/select.lua").write_text(
                    f'return {{select = function() host.bind("{pack["id"]}:registration"); return nil end}}',
                    encoding="utf-8"
                )
            else:
                pack["replacements"] = {f"hacker-elite:{target}": "registration"}
            write_json(directory / "manifest.json", pack)
            (directory / "scripts/flow.lua").write_text(
                "return {prepare=function() " + (body + "; " if body else "") + "return nil end}"
            )

    register = 'host.register("loan-interest")'
    registration_packs("world.schedule", (), {
        "interest-first": 'for _, kind in ipairs({"loan-interest", "offer-expiry"}) do '
        'if host.available(kind) then host.register(kind) end end',
        "duplicate-event": f"{register}; {register}",
        "unknown-event": f'{register}; host.register("unrecognized")',
        "missing-interest": 'host.register("offer-expiry")',
        "always-register": register,
        "failed-registration": f'{register}; error("failed after registration")',
    })
    registration_packs("world.schedule", ("world-schedule-facts-v1",), {
        "facts-interest-first": 'assert(not host.fact("company-world")); '
        'for _, kind in ipairs({"loan-interest", "offer-expiry"}) do '
        'if host.missing(kind) then host.register(kind) end end',
        "missing-company-input": f'{register}; assert(host.missing("mission-generation")); '
        'host.register("mission-generation")',
    })
    prepared_interest = 'host.deadline("loan-interest", host.fact("new-world"))'
    registration_packs("world.schedule", ("world-schedule-facts-v1", "world-schedule-deadlines-v1"), {
        "chosen-opening-date": 'if host.missing("loan-interest") then '
        f'host.register("loan-interest", {prepared_interest}) end; '
        'if host.missing("offer-expiry") then host.register("offer-expiry", host.date() + 90) end; '
        'if host.fact("fine-phase-unknown") then host.register("mission-due-check", 0) end',
        "retimed-opening-interest": f'host.register("loan-interest", {prepared_interest} + 1)',
        "overflowed-opening-date": f'host.register("loan-interest", {prepared_interest}); '
        'host.register("offer-expiry", 4294967296)',
    })

    registration_packs("world.schedule", ("world-schedule-facts-v1", "world-schedule-deadlines-v1",
                                          "world-schedule-stateless-v1"), {
        "stateless-v1-expiry": 'local initial = host.fact("new-world"); '
        'for _, kind in ipairs({"loan-interest", "offer-expiry"}) do '
        'if host.missing(kind) then host.register(kind, host.deadline(kind, initial)) end end',
        "stateless-interest-bypass": 'host.seed_event("loan-interest", "", host.date() + 200)',
        "stateless-unknown-membership": f'host.register("loan-interest", {prepared_interest}); '
        'host.seed_event("membership-fee", "", host.date() + 60)',
        "stateless-unknown-growth": f'host.register("loan-interest", {prepared_interest}); '
        'host.seed_event("company-growth", "", host.date())',
    })

    registration_packs("world.schedule", ("world-schedule-facts-v1", "world-schedule-deadlines-v1",
                                          "world-schedule-stateless-v1", "world-schedule-stateless-v2",
                                          "world-schedule-stateless-v3"), {
        "stateless-unknown-company": f'host.register("loan-interest", {prepared_interest}); '
        'host.seed_event("mission-generation", "", host.date())',
    })

    registration_packs("world.schedule", ("world-schedule-facts-v1", "world-schedule-deadlines-v1",
                                          "world-schedule-stateless-v1", "world-schedule-stateless-v2"), {
        "mixed-opening": 'if host.missing("offer-expiry") then '
        'host.seed_event("offer-expiry", "", host.date()) end; '
        f'if host.missing("loan-interest") then host.register("loan-interest", {prepared_interest}) end',
    })
    stateless_v8 = tuple(f"world-schedule-stateless-v{version}" for version in range(1, 9))
    registration_packs("world.schedule", ("world-schedule-facts-v1", "world-schedule-deadlines-v1", *stateless_v8), {
        "named-opening": 'assert(host.register == nil and host.deadline == nil); '
        'if host.missing("loan-interest") then host.seed_event("loan-interest", "", host.interest_deadline()) end; '
        'if host.missing("offer-expiry") then '
        'host.seed_event("offer-expiry", "", host.event_deadline("missions.expire", host.fact("new-world"))) end',
        "stateless-retimed-interest": 'host.seed_event("loan-interest", "", host.interest_deadline() + 1)',
        "stateless-omitted-interest": '',
    })

    registration_packs("world.schedule", ("world-schedule-stateless-v9",), {
        "registered-unknown-company": 'assert(not host.fact("company-world")); '
        'host.seed_event("loan-interest", "", host.interest_deadline()); '
        'host.seed_event("mission-generation", "", host.date()); '
        'assert(not host.missing("mission-generation"))',
        "registered-reset-fine": 'assert(not host.fact("fine-phase-unknown")); '
        'host.seed_event("mission-due-check", "", 0)',
    })

    registration_packs("world.schedule", ("world-schedule-stateless-v9",), {
        "selected-registration": 'if host.missing("loan-interest") then '
        'host.seed_event("loan-interest", "", host.interest_deadline()) end; '
        'if host.missing("offer-expiry") then '
        'host.seed_event("offer-expiry", "", host.date() + (host.fact("new-world") and 90 or 120)) end; '
        'if host.fact("fine-phase-unknown") then host.seed_event("mission-due-check", "", 0) end',
        "late-registration-failure": 'host.seed_event("security-reset", "", host.date()); '
        'error("reject after seeding")',
        "late-application-failure": 'host.seed_event("security-reset", "", host.date())',
    }, named=True)
    directory = root / "late-application-failure"
    path = directory / "manifest.json"
    pack = json.loads(path.read_text())
    target = "world.opening-queue-application"
    pack["requires"].append("opening-queue-application-v1")
    pack["behaviors"]["application"] = dict(manifest["behaviors"][target], script="scripts/application.lua")
    pack["replacements"][f"hacker-elite:{target}"] = "application"
    write_json(path, pack)
    (directory / "scripts/application.lua").write_text("""
return {run = function(count, needs_deadlines)
    assert(count == 1 and not needs_deadlines)
    host.apply_request(1)
    host.apply_request(1)
    return nil
end}
""", encoding="utf-8")
    registration_packs("world.schedule", ("world-schedule-stateless-v9",), {
        "opening-application-tied": 'if host.missing("loan-interest") then '
        'host.seed_event("loan-interest", "", host.interest_deadline()) end; '
        'if host.missing("offer-expiry") then host.seed_event("offer-expiry", "", host.date()) end',
    }, named=True)
    for name, body in {
        "opening-application-reverse": "for index = count, 1, -1 do host.apply_request(index) end",
        "opening-application-v1": "for index = count, 1, -1 do host.apply_request(index) end",
        "opening-application-duplicate": "host.apply_request(2); host.apply_request(2)",
        "opening-application-omitted": "host.apply_request(2)",
    }.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["requires"].append("opening-queue-application-v1")
        if name != "opening-application-v1":
            pack["requires"].append("opening-queue-application-v2")
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["behaviors"] = {"application": dict(manifest["behaviors"][target], script="scripts/application.lua")}
        pack["replacements"] = {f"hacker-elite:{target}": "application"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/application.lua").write_text(
            f"return {{run = function(count, needs_deadlines) "
            f"assert(count == 2 and not needs_deadlines); {body}; return nil end}}", encoding="utf-8")
    seed_interest = 'host.seed_event("loan-interest", "", host.interest_deadline()); '
    registration_packs("world.schedule", ("world-schedule-stateless-v10",), {
        "phase-without-deadline": seed_interest + 'host.initialize_mission_due_phase(true, 0)',
        "disabled-with-deadline": seed_interest + 'host.initialize_mission_due_phase(false, host.date())',
        "phase-through-event": seed_interest + 'host.seed_event("mission-due-check", "", 0)',
        "phase-repeated": seed_interest + 'host.initialize_mission_due_phase(false, 0); '
        'host.initialize_mission_due_phase(false, 0)',
        "explicit-reset-fine": 'assert(host.mission_due_phase() == "disabled"); '
        'host.initialize_mission_due_phase(true, host.date())',
    })
    registration_packs("world.schedule", ("world-schedule-facts-v1", "world-schedule-deadlines-v1",
                                          "world-schedule-stateless-v1", "world-schedule-stateless-v2"), {
        "opening-capability-selection": 'assert(host.interest_deadline and not host.event_initial_date); '
        'if host.missing("loan-interest") then host.register("loan-interest", host.interest_deadline()) end; '
        'if host.missing("offer-expiry") then '
        'host.seed_event("offer-expiry", "", host.date() + (host.fact("new-world") and 90 or 120)) end; '
        'if host.fact("fine-phase-unknown") then host.register("mission-due-check", 0) end',
        "opening-capability-legacy-only": 'assert(host.deadline and not host.seed_event); '
        f'if host.missing("loan-interest") then host.register("loan-interest", {prepared_interest}) end; '
        'if host.missing("offer-expiry") then '
        'host.register("offer-expiry", host.date() + (host.fact("new-world") and 90 or 120)) end; '
        'if host.fact("fine-phase-unknown") then host.register("mission-due-check", 0) end',
        "opening-capability-conflict": '',
        "opening-capability-duplicate": '',
    })
    registration_packs("world.schedule", ("world-schedule-facts-v1", "world-schedule-deadlines-v1",
                                          "world-schedule-stateless-v1"), {
        "compatibility-registration": 'local initial = host.fact("new-world"); '
        'if host.missing("loan-interest") then host.register("loan-interest", host.deadline("loan-interest", initial)) end; '
        'if host.missing("offer-expiry") then '
        'host.seed_event("offer-expiry", "", host.date() + (initial and 90 or 120)) end; '
        'if host.fact("fine-phase-unknown") then host.register("mission-due-check", 0) end',
        "compatibility-registration-failure": 'host.register("security-reset", host.date() + 45); '
        'host.seed_event("offer-expiry", "", host.date() - 1)',
    })
    for name, capabilities in {
        "opening-capability-selection": ("facts", "dated-registration", "stateless-events", "prepared-interest"),
        "opening-capability-legacy-only": ("facts", "dated-registration"),
        "opening-capability-conflict": ("named-registration",),
        "opening-capability-duplicate": ("facts", "facts"),
    }.items():
        directory = root / name
        path = directory / "manifest.json"
        pack = json.loads(path.read_text())
        target = "world.opening-capabilities"
        pack["requires"].append("opening-host-capabilities-v1")
        pack["behaviors"]["capabilities"] = dict(manifest["behaviors"][target], script="scripts/capabilities.lua")
        pack["replacements"][f"hacker-elite:{target}"] = "capabilities"
        write_json(path, pack)
        operations = "; ".join(f'host.enable("{capability}")' for capability in capabilities)
        (directory / "scripts/capabilities.lua").write_text(
            f"return {{run = function() {operations}; return nil end}}", encoding="utf-8"
        )
    for name in ("compatibility-registration", "compatibility-registration-failure"):
        directory = root / name
        pack = json.loads((directory / "manifest.json").read_text())
        selector = "world.opening-compatibility"
        pack["behaviors"]["compatibility"] = dict(manifest["behaviors"][selector], script="scripts/compatibility.lua")
        pack["behaviors"]["compatibility"].pop("imports")
        pack["replacements"][f"hacker-elite:{selector}"] = "compatibility"
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/compatibility.lua").write_text(
            'return {select = function() assert(host.has_feature("world-schedule-stateless-v1")); '
            'assert(not host.has_feature("world-schedule-stateless-v2")); '
            'host.allow_named("company-growth"); host.allow_named("membership-fee"); '
            'host.allow_named("offer-expiry"); return nil end}', encoding="utf-8"
        )
    registration_packs("world.schedule", (), {
        "legacy-deadline-selection": 'assert(not host.available("security-reset")); '
        'for _, event in ipairs({"loan-interest", "offer-expiry", "mission-due-check"}) do '
        'if host.available(event) then host.register(event) end end',
        "legacy-deadline-rejected": 'if host.available("loan-interest") then host.register("loan-interest") '
        'else host.register("security-reset") end',
        "legacy-eligibility-selection": 'assert(not host.available("security-reset")); '
        'for _, event in ipairs({"loan-interest", "offer-expiry", "mission-due-check"}) do '
        'if host.available(event) then host.register(event) end end',
        "legacy-eligibility-rejected": 'if host.available("loan-interest") then host.register("loan-interest") end',
        "legacy-eligibility-duplicate": register,
        "legacy-inventory-duplicate": register,
        "legacy-inventory-unknown": register,
        "legacy-requests-out-of-order": f'{register}; host.register("offer-expiry")',
        "legacy-requests-omitted": register,
    })
    for name, events in {
        "legacy-deadline-selection": ("loan-interest", "offer-expiry", "mission-due-check"),
        "legacy-inventory-duplicate": ("loan-interest", "loan-interest"),
        "legacy-inventory-unknown": ("loan-interest", "unrecognized"),
    }.items():
        directory = root / name
        path = directory / "manifest.json"
        pack = json.loads(path.read_text())
        target = "world.opening-event-inventory"
        pack["requires"].append("opening-event-inventory-v1")
        pack["behaviors"]["inventory"] = dict(manifest["behaviors"][target], script="scripts/inventory.lua")
        pack["behaviors"]["inventory"].pop("imports")
        pack["replacements"][f"hacker-elite:{target}"] = "inventory"
        write_json(path, pack)
        declarations = "; ".join(f'host.declare("{event}")' for event in events)
        (directory / "scripts/inventory.lua").write_text(
            f"return {{run = function() {declarations}; return nil end}}", encoding="utf-8"
        )
    for name, body in {
        "legacy-deadline-selection": 'if event == "loan-interest" then return host.interest_deadline() end; '
        'if event == "mission-due-check" then return 0 end; assert(event == "offer-expiry"); '
        'return host.date() + (initial and 90 or 120)',
        "legacy-deadline-rejected": 'if event == "loan-interest" then return host.interest_deadline() + 1 end; '
        'assert(event == "security-reset"); return host.date()',
        "legacy-eligibility-selection": 'if event == "loan-interest" then return host.interest_deadline() end; '
        'if event == "mission-due-check" then return 0 end; assert(event == "offer-expiry"); '
        'return host.date() + (initial and 90 or 120)',
    }.items():
        directory = root / name
        pack = json.loads((directory / "manifest.json").read_text())
        target = "world.legacy-opening-deadline"
        pack["behaviors"]["deadline"] = dict(manifest["behaviors"][target], script="scripts/deadline.lua")
        pack["behaviors"]["deadline"].pop("imports")
        pack["replacements"][f"hacker-elite:{target}"] = "deadline"
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/deadline.lua").write_text(
            f"return {{deadline = function(event, initial) {body} end}}", encoding="utf-8"
        )

    for name, script in {
        "legacy-deadline-selection": """
for index = count, 1, -1 do host.resolve_deadline(index) end
for index = 1, count do host.apply_request(index) end
""",
        "legacy-requests-out-of-order": "host.resolve_deadline(2); host.apply_request(2)",
        "legacy-requests-omitted": "host.resolve_deadline(1)",
    }.items():
        directory = root / name
        path = directory / "manifest.json"
        pack = json.loads(path.read_text())
        target = "world.legacy-opening-requests"
        pack["requires"].append("legacy-opening-requests-v1")
        pack["behaviors"]["requests"] = dict(manifest["behaviors"][target], script="scripts/requests.lua")
        pack["replacements"][f"hacker-elite:{target}"] = "requests"
        write_json(path, pack)
        (directory / "scripts/requests.lua").write_text(
            f"return {{run = function(count)\n{script}\nreturn nil end}}", encoding="utf-8"
        )

    for name, source in {
        "legacy-eligibility-selection": """
return {run = function()
    for _, event in ipairs({"loan-interest", "offer-expiry"}) do
        if not host.queued(event) then host.allow(event) end
    end
    if host.fact("fine-phase-unknown") then host.allow("mission-due-check") end
    return nil
end}
""",
        "legacy-eligibility-rejected": 'return {run = function() host.allow("loan-interest"); return nil end}',
        "legacy-eligibility-duplicate": 'return {run = function() '
                                        'host.allow("loan-interest"); host.allow("loan-interest"); return nil end}',
    }.items():
        directory = root / name
        pack = json.loads((directory / "manifest.json").read_text())
        target = "world.legacy-opening-eligibility"
        pack["requires"].append("legacy-opening-eligibility-v1")
        pack["behaviors"]["eligibility"] = dict(manifest["behaviors"][target], script="scripts/eligibility.lua")
        pack["replacements"][f"hacker-elite:{target}"] = "eligibility"
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/eligibility.lua").write_text(source, encoding="utf-8")

    for name in ("opening_schedule_registration.lua", "opening_application_order.lua"):
        shutil.copyfile(Path(__file__).parent / "lua/scenarios" / name, root / name)

    directory = root / "disabled-fine-phase"
    pack = gameplay_pack(directory)
    pack["requires"].append("fine-expiry-v2")
    pack["dependencies"] = {"hacker-elite": manifest["version"]}
    declaration = copy.deepcopy(manifest["behaviors"]["missions.fine-expiry"])
    declaration["script"] = "scripts/flow.lua"
    pack["behaviors"] = {"fine": declaration}
    pack["replacements"] = {"hacker-elite:missions.fine-expiry": "fine"}
    write_json(directory / "manifest.json", pack)
    (directory / "scripts/flow.lua").write_text(
        "return {initialize=function(_, initial) assert(not initial); return 0 end, "
        "check=function() end, next_deadline=function() error('no fine check is due') end}",
        encoding="utf-8",
    )

    registration_packs("world.event-handlers", ("world-event-handlers-v1",), {
        "retired-registry": 'error("obsolete event registry should not execute")',
    })

    staged = ("bank-loan-interest-v3", "bank-loan-interest-staged-v1")
    legacy = "host.apply(); host.reschedule(host.next_deadline())"
    immediate = "host.reschedule(host.charge_loan_interest())"
    stage_and_settle = "local next = host.prepare_loan_interest(); host.settle_loan_interest(); host.reschedule(next)"
    for name, (body, features) in {
        "interest-handler-legacy": (legacy, ()),
        "interest-handler-staged": (stage_and_settle, staged),
        "interest-compat-original": (legacy, ("bank-loan-interest-v3",)),
        "interest-compat-immediate": (immediate, ("bank-loan-interest-v3",)),
        "interest-compat-staged": (stage_and_settle, staged),
        "interest-compat-second-error": (stage_and_settle, staged),
        "interest-handler-staged-original": (legacy, staged),
        "interest-handler-defer": ("host.reschedule(deadline + 2592000 + 45)", ()),
        "interest-handler-drop": ("host.charge_loan_interest()", ()),
    }.items():
        directory = root / name
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].extend(features)
        handler = "events.loan-interest"
        pack["behaviors"] = {"event": dict(manifest["behaviors"][handler], script="scripts/flow.lua")}
        pack["replacements"] = {f"hacker-elite:{handler}": "event"}
        if name.startswith("interest-compat-"):
            selector = "bank.loan-interest-compatibility"
            pack["requires"].append("loan-interest-rule-selector-v1")
            pack["behaviors"]["selector"] = dict(manifest["behaviors"][selector], script="scripts/select.lua")
            pack["behaviors"]["alternate-interest"] = dict(
                manifest["behaviors"]["bank.loan-interest"], script="scripts/alternate.lua"
            )
            pack["replacements"][f"hacker-elite:{selector}"] = "selector"
            (directory / "scripts/select.lua").write_text(
                f'return {{select=function() host.bind("{pack["id"]}:alternate-interest"); return nil end}}',
                encoding="utf-8",
            )
            schedule = "host.schedule(deadline + 60)"
            if name == "interest-compat-second-error":
                schedule = "if calls == 2 then host.schedule(deadline) else host.schedule(deadline + 60) end"
            (directory / "scripts/alternate.lua").write_text(
                "local calls = 0; return {initialize=function(now) return now end,"
                "evaluate=function(deadline) calls = calls + 1;"
                'host.charge(0,5,"hacker-elite:loan-interest.subject","hacker-elite:loan-interest.body");'
                f"{schedule}; return nil end}}",
                encoding="utf-8",
            )
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/flow.lua").write_text(
            'return {accepts=function(payload) return payload=="" end,'
            f'dispatch=function(_, deadline) {body}; return nil end}}', encoding="utf-8")

    activity = "host.computer_activity()"
    events = "host.dispatch_due_events()"
    for mode in ("opening", "disconnected"):
        target = f"world.{mode}-sweep"
        for name, body in {
            "events-first": f"{events}; {activity}; host.deliver_recipient_mail()",
            "failed": f'{activity}; {events}; error("failed after dispatch")',
            "duplicate": f"{activity}; {events}; {events}",
            "omitted": activity,
        }.items():
            directory = root / f"{mode}-{name}"
            pack = gameplay_pack(directory)
            pack["dependencies"] = {"hacker-elite": manifest["version"]}
            pack["behaviors"] = {"sweep": dict(manifest["behaviors"][target], script="scripts/flow.lua")}
            pack["replacements"] = {f"hacker-elite:{target}": "sweep"}
            write_json(directory / "manifest.json", pack)
            (directory / "scripts/flow.lua").write_text(
                f"return {{sweep=function() {body}; return nil end}}", encoding="utf-8")

    for name, (export, body) in {
        "admit-idle-sweep": ("admit", "return true"),
        "skip-idle-sweep": ("admit", "return false"),
        "omit-idle-dispatch": ("admit", "return true"),
        "admit-idle-default": ("admit_facts",
            "assert(not activity and not due and not snapshot and not candidate and schedule); return true"),
        "decline-recipient-mail": ("admit_tick",
            "assert(not activity and not due and not snapshot and not candidate and schedule); "
            "assert(state_available and queued and rules_active); return false"),
        "decline-snapshot": ("admit_facts",
            "assert(not activity and not mail and not due and snapshot and candidate and schedule); return false"),
        "decline-unknown-schedule": ("admit_facts",
            "assert(not activity and not mail and not due and not snapshot and not candidate and not schedule); return false"),
    }.items():
        directory = root / name
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        declaration = copy.deepcopy(manifest["behaviors"]["world.disconnected-admission"])
        declaration["script"] = "scripts/admission.lua"
        selected = declaration["exports"][export]
        del selected["optional"]
        declaration["exports"] = {export: selected}
        pack["behaviors"] = {"admission": declaration}
        pack["replacements"] = {"hacker-elite:world.disconnected-admission": "admission"}
        if name != "admit-idle-default":
            pack["behaviors"]["sweep"] = dict(manifest["behaviors"]["world.disconnected-sweep"], script="scripts/flow.lua")
            pack["replacements"]["hacker-elite:world.disconnected-sweep"] = "sweep"
            if name == "omit-idle-dispatch":
                sweep = f"""
                    {activity}
                    assert(not host.full_snapshot_requested() and not host.world_candidate_present())
                    assert(host.world_schedule_available())
                    if not host.has_due_events() then {events} end
                """
            else:
                sweep = 'error("unexpected sweep")'
            (directory / "scripts/flow.lua").write_text(
                f"return {{sweep=function() {sweep}; return nil end}}", encoding="utf-8")
        write_json(directory / "manifest.json", pack)
        args = {
            "admit": "",
            "admit_facts": "activity, mail, due, snapshot, candidate, schedule",
            "admit_tick": "activity, due, snapshot, candidate, schedule, state_available, queued, rules_active",
        }[export]
        (directory / "scripts/admission.lua").write_text(
            f"return {{{export}=function({args}) {body} end}}", encoding="utf-8")

    first = f"{events}; {activity}; host.deliver_recipient_mail()"

    def named_sweeps(mode, prefix):
        selector = f"world.{mode}-sweep-selector"
        sweep = f"world.{mode}-sweep"
        for name, target, body in (
            (prefix, f"{prefix}:effects", first),
            (f"{prefix}-failure", f"{prefix}-failure:effects", f'{first}; error("selected sweep failed")'),
            (f"{prefix}-foreign", "unrelated:effects", first),
            (f"{prefix}-invalid", f"{prefix}-invalid:selection", first),
        ):
            directory = root / name
            pack = gameplay_pack(directory)
            pack["id"] = name
            pack["dependencies"] = {"hacker-elite": manifest["version"]}
            pack["requires"].append(f"{mode}-sweep-selection-v1")
            pack["behaviors"] = {
                "selection": dict(manifest["behaviors"][selector], script="scripts/selector.lua"),
                "effects": dict(manifest["behaviors"][sweep], script="scripts/sweep.lua"),
            }
            pack["replacements"] = {f"hacker-elite:{selector}": "selection"}
            write_json(directory / "manifest.json", pack)
            (directory / "scripts/selector.lua").write_text(
                f'return {{select=function() host.bind("{target}"); return nil end}}', encoding="utf-8"
            )
            (directory / "scripts/sweep.lua").write_text(
                f"return {{sweep=function() {body}; return nil end}}", encoding="utf-8"
            )

    named_sweeps("opening", "opening-selected")
    named_sweeps("disconnected", "selected-sweep")
    for name, decision in (
        ("opening-interest-deferred", "return false"),
        ("opening-interest-failure", 'error("Opening interest account policy failed")'),
    ):
        directory = root / name
        pack = gameplay_pack(directory)
        pack["id"] = name
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].append("opening-interest-accounts-v1")
        target = "bank.opening-interest-accounts"
        pack["behaviors"] = {"accounts": dict(manifest["behaviors"][target], script="scripts/accounts.lua")}
        pack["replacements"] = {f"hacker-elite:{target}": "accounts"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/accounts.lua").write_text(
            f"return {{admit=function(warm_up, registered) assert(not warm_up and registered); {decision} end}}",
            encoding="utf-8")
    selector = "world.disconnected-sweep-selector"
    sweep = "world.disconnected-sweep"
    worker = root / "worker-selected-sweep"
    shutil.copytree(base, worker)
    worker_manifest = copy.deepcopy(manifest)
    alternate = "world.worker-sweep-fixture"
    worker_manifest["behaviors"][alternate] = dict(
        manifest["behaviors"][sweep], script="src/game/world/fixture_sweep.lua"
    )
    update = "world.dispatch-update"
    update_selector = "world.dispatch-update-selector"
    alternate_update = "world.worker-update-fixture"
    speed = "world.worker-speed-fixture"
    worker_manifest["behaviors"][alternate_update] = dict(
        manifest["behaviors"][update], script="src/game/world/fixture_update.lua"
    )
    worker_manifest["behaviors"][speed] = dict(
        manifest["behaviors"]["world.post-dispatch-speed"], script="src/game/world/fixture_speed.lua"
    )
    write_json(worker / "manifest.json", worker_manifest)
    (worker / worker_manifest["behaviors"][alternate]["script"]).write_text(
        f"return {{sweep=function() {first}; return nil end}}", encoding="utf-8"
    )
    (worker / manifest["behaviors"][selector]["script"]).write_text(
        f'return {{select=function() host.bind("{alternate}"); return nil end}}', encoding="utf-8"
    )

    dispatch = 'host.dispatch_due("world.dispatch-policy")'
    (worker / manifest["behaviors"][update_selector]["script"]).write_text(
        f'return {{select=function() host.bind("{alternate_update}"); return nil end}}', encoding="utf-8"
    )
    (worker / worker_manifest["behaviors"][alternate_update]["script"]).write_text(
        f'return {{run=function() if host.dispatch_due_before("world.dispatch-policy", host.dispatch_date()) '
        f'then host.apply_speed("{speed}") end; return nil end}}',
        encoding="utf-8"
    )
    (worker / worker_manifest["behaviors"][speed]["script"]).write_text(
        "return {select_speed=function(_, terminal) return terminal and 0 or 2 end}", encoding="utf-8"
    )

    for name, source in {
        "opening-update-failure": f'return {{run=function() {dispatch}; error("reject after dispatch") end}}',
        "opening-update-initializer": f'{dispatch}; return {{run=function() return nil end}}',
    }.items():
        failure = root / name
        pack = gameplay_pack(failure)
        pack["id"] = name
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].extend(("world-dispatch-update-v1", "dispatch-update-selection-v1"))
        pack["behaviors"] = {
            "selection": dict(manifest["behaviors"][update_selector], script="scripts/select.lua"),
            "update": dict(manifest["behaviors"][update], script="scripts/update.lua"),
        }
        pack["replacements"] = {f"hacker-elite:{update_selector}": "selection"}
        write_json(failure / "manifest.json", pack)
        (failure / "scripts/select.lua").write_text(
            f'return {{select=function() host.bind("{name}:update"); return nil end}}',
            encoding="utf-8"
        )
        (failure / "scripts/update.lua").write_text(source, encoding="utf-8")

    for name, body in {
        "cutoff-partial": 'host.dispatch_due_before("world.dispatch-policy", host.dispatch_date() - 1)',
        "cutoff-future": 'host.dispatch_due_before("world.dispatch-policy", host.dispatch_date() + 1)',
        "cutoff-rejected": 'host.dispatch_due_before("world.dispatch-policy", host.dispatch_date() - 1); error("reject staged prefix")',
    }.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        pack["requires"].extend(("world-dispatch-update-v1", "world-dispatch-cutoff-v1"))
        pack["behaviors"] = {"update": dict(manifest["behaviors"][update], script="scripts/update.lua")}
        pack["replacements"] = {f"hacker-elite:{update}": "update"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/update.lua").write_text(f"return {{run = function() {body}; return nil end}}", encoding="utf-8")

    for name in ("dispatch_cutoff.lua", "live_world_sweep.lua", "loan_interest_sender.lua", "opening_world_sweep.lua",
                 "paired_interest.lua", "scheduled_interest_settlement.lua"):
        shutil.copyfile(Path(__file__).parent / "lua/scenarios" / name, root / name)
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
            + [mode for mode in ("--benchmark", "--settlement") if mode in sys.argv],
            check=True,
            timeout=210,
        )
