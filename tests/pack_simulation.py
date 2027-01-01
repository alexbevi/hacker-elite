# SPDX-License-Identifier: GPL-3.0-or-later
"""Drive ordinary session opens in separate processes with a pack-defined event."""

import json
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

binary, data, base = (Path(item).resolve() for item in sys.argv[1:])
delivery = Path(__file__).parent.resolve() / "fixtures/rule-packs/dispatch-test"


def run(home, mode, *packs, reject=False, base_pack=base, error_contains=None):
    def snapshot():
        return {path.name: path.read_bytes() for path in home.iterdir() if path.is_file()}

    before = snapshot()
    result = subprocess.run(
        [binary, data, home, mode, base_pack, *packs], capture_output=True, text=True, timeout=30
    )
    assert result.returncode == (1 if reject else 0), (mode, packs, result.stderr)
    if error_contains is not None:
        assert error_contains in result.stderr, (mode, packs, result.stderr)
    if reject and mode == "new":
        assert not list(home.glob("Agent.state*")), "Failed opening published a session slot"
    elif reject or mode in ("inspect", "open") or mode.startswith(("check-", "reject")):
        assert snapshot() == before, f"{mode} wrote the profile"


def latest_path(home):
    return max(
        home.glob("Agent.state?"),
        key=lambda path: json.loads(path.read_bytes()[8:-4])["state"]["generation"],
    )


def latest(home):
    return json.loads(latest_path(home).read_bytes()[8:-4])


def variant(folder, source, schema=2, owner="dispatch-test"):
    manifest = json.loads((delivery / "manifest.json").read_text())
    manifest["id"] = owner
    rule = manifest["behaviors"]["simulation"]
    rule["state_schema"] = schema
    path = folder / rule["script"]
    path.parent.mkdir(parents=True)
    path.write_text(source)
    (folder / "manifest.json").write_text(json.dumps(manifest))
    return folder


def write_record(path, saved, body):
    wire = saved[:8] + json.dumps(body).encode()
    path.write_bytes(wire + struct.pack("<I", zlib.crc32(wire)))


def malformed(home):
    path = latest_path(home)
    saved = path.read_bytes()
    for change in (
        lambda record, event: record.update(schema=0),
        lambda record, event: record.update(schema=3),
        lambda record, event: record["fields"].update(received=2**63),
        lambda record, event: record["fields"].update(received=-1),
        lambda record, event: record["fields"].update(status="x" * 1025),
        lambda record, event: record["fields"].update({str(i): i for i in range(65)}),
        lambda record, event: event.update(owner="absent"),
        lambda record, event: event.update(name="unhandled"),
        lambda record, event: event.update(payload="unexpected"),
    ):
        body = json.loads(saved[8:-4])
        queue = body["state"]["world_schedule"]
        event = next(row["pack"] for row in queue["events"] if row["kind"] == "pack")
        change(queue["records"]["dispatch-test"], event)
        write_record(path, saved, body)
        run(home, "save", delivery, reject=True)
    path.write_bytes(saved)


def restart(root):
    home = root / "legacy"
    home.mkdir()
    run(home, "new")
    path = latest_path(home)
    saved = path.read_bytes()
    original = json.loads(saved[8:-4])
    if original["version"] == 148:
        queue = original["state"]["world_schedule"]
        assert "records" not in queue
        for event in queue["events"]:
            if event["kind"] != "pack-stateless":
                continue
            pack = event.pop("pack")
            assert pack["owner"] == "hacker-elite"
            if pack["name"] == "plot-scene":
                event.update(kind="plot-scene", plot=json.loads(pack["payload"]))
                continue
            assert pack["payload"] == ""
            assert pack["name"] in (
                "loan-interest", "mission-generation", "offer-expiry", "security-reset", "npc-dispatch",
                "mission-due-check", "recent-hack-check", "membership-fee", "company-growth",
            )
            event["kind"] = pack["name"]
        original["version"] = 146
        write_record(path, saved, original)
    assert original["version"] < 147
    run(home, "open", delivery)
    run(home, "save", delivery)
    prepared = latest(home)
    assert prepared["version"] == 148
    queue = prepared["state"]["world_schedule"]
    pending = [row for row in queue["events"] if row["kind"] == "pack"]
    assert len(pending) == 1 and pending[0]["date"] == original["state"]["date"] + 60
    assert pending[0]["pack"] == dict(owner="dispatch-test", name="deliver", payload="parcel")
    assert queue["records"]["dispatch-test"] == dict(schema=2, fields=dict(received=0, status="waiting"))
    malformed(home)
    run(home, "inspect")
    run(home, "save", reject=True)
    writes_during_validation = variant(root / "mutable-validation", """
        return {
          migrate = function() end,
          validate = function() host.set_integer("received", 9); return true end,
          accepts = function() return true end,
          dispatch = function() end
        }
    """)
    run(home, "open", writes_during_validation, reject=True)
    broken = variant(root / "broken", """
        return {
          migrate = function() error("unexpected migration") end,
          validate = function() return true end,
          accepts = function() return true end,
          dispatch = function(name, payload, deadline)
            host.set_integer("received", 9)
            host.schedule(name, payload, deadline + 10)
            error("discard this candidate")
          end
        }
    """)
    run(home, "reject", broken)
    run(home, "equal", delivery)
    equal = latest(home)["state"]["world_schedule"]
    assert equal["records"] == queue["records"] and pending[0] in equal["events"]
    run(home, "advance", delivery)
    delivered = latest(home)["state"]["world_schedule"]
    assert all(row["kind"] != "pack" for row in delivered["events"])
    assert delivered["records"]["dispatch-test"]["fields"] == dict(received=1, status="delivered")
    for packs in [(delivery,), (), (delivery,)]:
        run(home, "later", *packs)
        assert latest(home)["state"]["world_schedule"]["records"] == delivered["records"]


def upgrade(root):
    home = root / "upgrade"
    home.mkdir()
    old = variant(root / "old", """
        return {
          migrate = function(previous, now)
            assert(previous == 0)
            host.set_integer("count", 0)
            host.schedule("deliver", "parcel", now + 60)
            return nil
          end,
          validate = function() return host.integer("count") == 0 end,
          accepts = function(name) return name == "deliver" end,
          dispatch = function() error("upgrade before delivery") end
        }
    """, schema=1)
    other = variant(root / "other", (delivery / "src/game/delivery.lua").read_text(), owner="second-test")
    run(home, "new", old, other)
    saved = latest(home)
    assert saved["profile"]["state_schemas"]["dispatch-test:simulation"] == 1
    run(home, "save", delivery, other)
    upgraded = latest(home)["state"]["world_schedule"]
    assert upgraded["events"] == saved["state"]["world_schedule"]["events"]
    assert upgraded["records"]["dispatch-test"] == upgraded["records"]["second-test"]
    run(home, "save", old, other, reject=True)
    run(home, "advance", delivery, other)
    records = latest(home)["state"]["world_schedule"]["records"]
    assert all(entry["fields"]["received"] == 1 for entry in records.values())
    current = latest_path(home)
    saved = current.read_bytes()
    damaged = latest(home)
    del damaged["state"]["world_schedule"]["records"]["second-test"]
    write_record(current, saved, damaged)
    run(home, "inspect", reject=True)
    current.write_bytes(saved)
    run(home, "save")
    assert latest(home)["state"]["world_schedule"]["records"] == records


def opening_orchestration(root):
    schedule_pack = root / "opening-orchestration"
    model = json.loads((base / "manifest.json").read_text())
    manifest = json.loads((delivery / "manifest.json").read_text())
    manifest["id"] = "opening-orchestration-test"
    manifest["requires"].append("world-schedule-stateless-v11")
    declaration = model["behaviors"]["world.schedule"]
    declaration.pop("imports")
    declaration["script"] = "schedule.lua"
    manifest["behaviors"] = {"schedule": declaration}
    manifest["replacements"] = {"hacker-elite:world.schedule": "schedule"}
    schedule_pack.mkdir()
    (schedule_pack / "manifest.json").write_text(json.dumps(manifest))
    source = schedule_pack / "schedule.lua"

    def schedule(steps):
        source.write_text("""
          return {prepare = function()
            if host.missing("loan-interest") then
              host.seed_event("loan-interest", "", host.interest_deadline())
            end
        """ + steps + "\nreturn nil\nend}")

    complete = """
      host.apply_recurring_events()
      host.admit_campaign_scenes()
      host.prepare_pack_simulations()
    """
    schedule(complete)
    home = root / "opening-orchestration-profile"
    home.mkdir()
    run(home, "new", schedule_pack, delivery)
    seeded = latest(home)["state"]["world_schedule"]
    inserted = sorted(seeded["events"], key=lambda row: row["sequence"])
    assert [row["pack"]["name"] for row in inserted] == ["loan-interest", "deliver"]
    run(home, "save", schedule_pack, delivery)
    assert latest(home)["state"]["world_schedule"] == seeded

    for steps, error in (
        ("host.apply_recurring_events()", "flow omitted required steps"),
        ("host.prepare_pack_simulations()", "step is unavailable"),
        (complete + "host.apply_recurring_events()", "step is unavailable"),
        (complete + 'host.seed_event("offer-expiry", "", host.date())', "World schedule is inactive"),
    ):
        schedule(steps)
        run(home, "open", schedule_pack, delivery, reject=True, error_contains=error)

    overdue = '''
      if host.missing("offer-expiry") then
        host.seed_event("offer-expiry", "", host.date() - 1)
      end
    '''
    schedule(overdue + complete)
    run(home, "open", schedule_pack, delivery, reject=True,
        error_contains="Opening event deadline precedes the session")
    admission = root / "opening-admission"
    admission.mkdir()
    admission_manifest = json.loads((delivery / "manifest.json").read_text())
    admission_manifest["id"] = "opening-admission-test"
    admission_manifest["requires"].append("opening-event-admission-v1")
    target = "world.opening-event-admission"
    admission_manifest["behaviors"] = {"admit": dict(model["behaviors"][target], script="admit.lua")}
    admission_manifest["replacements"] = {"hacker-elite:" + target: "admit"}
    (admission / "manifest.json").write_text(json.dumps(admission_manifest))
    (admission / "admit.lua").write_text('''
      return {run = function(owner, event, payload, deadline, opening_date)
        assert(owner == "hacker-elite" and event == "offer-expiry" and payload == "")
        assert(deadline == opening_date - 1)
        return nil
      end}
    ''')
    copied = shutil.copytree(home, root / "opening-admission-profile")
    run(copied, "save", schedule_pack, delivery, admission)
    after = latest(copied)["state"]
    admitted, = [event for event in after["world_schedule"]["events"] if event not in seeded["events"]]
    assert admitted["pack"] == dict(owner="hacker-elite", name="offer-expiry", payload="")
    assert admitted["date"] == after["date"] - 1
    assert [event for event in after["world_schedule"]["events"] if event != admitted] == seeded["events"]
    run(copied, "open", schedule_pack, delivery)

    schedule(complete)
    broken = variant(root / "opening-migration-failure", """
        return {
          migrate = function(previous, now)
            host.set_integer("received", 9)
            host.schedule("deliver", "parcel", now + 60)
            error("discard opening migration")
          end,
          validate = function() return true end,
          accepts = function() return true end,
          dispatch = function() end
        }
    """, owner="opening-migration-failure")
    failed_home = root / "failed-opening-migration"
    failed_home.mkdir()
    run(failed_home, "new", schedule_pack, broken, reject=True, error_contains="discard opening migration")
    run(home, "open", schedule_pack, delivery, broken, reject=True, error_contains="discard opening migration")
    run(home, "save", schedule_pack, delivery)
    assert latest(home)["state"]["world_schedule"] == seeded

    manifest["requires"].remove("world-schedule-stateless-v11")
    manifest["requires"].extend(["world-schedule-stateless-v9", "legacy-opening-completion-v1"])
    completion = model["behaviors"]["world.legacy-opening-completion"]
    completion.pop("imports")
    completion["script"] = "completion.lua"
    manifest["behaviors"]["completion"] = completion
    manifest["replacements"]["hacker-elite:world.legacy-opening-completion"] = "completion"
    (schedule_pack / "manifest.json").write_text(json.dumps(manifest))
    schedule("")
    completion_source = schedule_pack / "completion.lua"

    def legacy_completion(steps):
        completion_source.write_text("return {complete = function()\n" + steps + "\nreturn nil\nend}")

    legacy_completion(complete)
    run(home, "save", schedule_pack, delivery)
    assert latest(home)["state"]["world_schedule"] == seeded

    legacy_completion("host.apply_recurring_events()")
    run(home, "open", schedule_pack, delivery, reject=True, error_contains="flow omitted required steps")

    legacy_completion(complete + 'error("discard completed legacy opening")')
    failed_legacy_home = root / "failed-legacy-opening"
    failed_legacy_home.mkdir()
    run(failed_legacy_home, "new", schedule_pack, delivery, reject=True,
        error_contains="discard completed legacy opening")
    run(home, "open", schedule_pack, delivery, reject=True, error_contains="discard completed legacy opening")


def scheduler_policy(folder, operation, source, *, dispatch=False, rules=None,
                     feature="world-scheduler-flow-rules-v1", requires=()):
    manifest = json.loads((delivery / "manifest.json").read_text())
    manifest["id"] = f"scheduler-{operation}-test"
    manifest["requires"].extend(requires)
    if dispatch:
        manifest["requires"].append("world-scheduler-dispatch-v1")
    model = json.loads((base / "manifest.json").read_text())
    target = "world.dispatch-policy" if operation == "policy" else f"world.scheduler-{operation}"
    declaration = model["behaviors"][target]
    declaration["script"] = "src/game/scheduler.lua"
    manifest["behaviors"] = {operation: declaration}
    manifest["replacements"] = {f"hacker-elite:{target}": operation}
    path = folder / declaration["script"]
    path.parent.mkdir(parents=True)
    path.write_text(source)
    if rules:
        manifest["requires"].append(feature)
        for name, code in rules.items():
            declaration = model["behaviors"][f"world.scheduler-{name}"]
            declaration["script"] = f"src/game/{name}.lua"
            manifest["behaviors"][f"alternate.{name}"] = declaration
            (folder / declaration["script"]).write_text(code)
    (folder / "manifest.json").write_text(json.dumps(manifest))
    return folder


def batch_order(root):
    home = root / "batch-order"
    home.mkdir()
    pack = variant(root / "batch-record", """
        return {
          migrate = function(previous, now)
            assert(previous == 0)
            host.set_text("order", "")
            host.schedule("record", "a", now + 1)
            host.schedule("record", "b", now + 1)
            host.schedule("record", "c", now + 2)
            host.schedule("record", "d", now + 120)
            return nil
          end,
          validate = function() return host.has("order") end,
          accepts = function(name, payload) return name == "record" and #payload == 1 end,
          dispatch = function(name, payload, deadline, now)
            assert(deadline < now)
            if payload == "c" then host.schedule("record", "e", deadline + 118) end
            host.set_text("order", host.text("order") .. payload)
            return nil
          end
        }
    """)
    reverse_order = """
        return {order = function(count)
          local rows = {}
          for index = 1, count do
            rows[index] = {index = index, deadline = host.event_deadline(index)}
          end
          table.sort(rows, function(left, right)
            if left.deadline ~= right.deadline then return left.deadline > right.deadline end
            return left.index > right.index
          end)
          for _, row in ipairs(rows) do host.append_event(row.index) end
          return nil
        end}
    """
    reverse = scheduler_policy(root / "reverse-order", "order", reverse_order)
    direct = scheduler_policy(root / "reverse-dispatch", "order",
                              reverse_order.replace("append_event", "dispatch_event"), dispatch=True)
    selected = scheduler_policy(root / "selected-order", "flow", """
        return {run = function()
          host.dispatch_ordered_batch("scheduler-flow-test:alternate.order")
          return nil
        end}
    """, dispatch=True, rules={"order": reverse_order.replace("append_event", "dispatch_event")})
    run(home, "new", pack)
    for name, policy, order in (
        ("bundled", (), "abc"), ("reverse", (reverse,), "cba"), ("direct", (direct,), "cba"),
        ("selected", (selected,), "cba"),
    ):
        profile = root / (name + "-order-profile")
        shutil.copytree(home, profile)
        run(profile, "later", pack, *policy)
        queue = latest(profile)["state"]["world_schedule"]
        assert queue["records"]["dispatch-test"]["fields"]["order"] == order
        pending = [event["pack"]["payload"] for event in queue["events"]
                   if event.get("pack", {}).get("owner") == "dispatch-test"]
        assert pending == ["d", "e"], "A deadline at equality was included in the due batch"

    rules = {
        "flow": """
            return {run = function()
              host.dispatch_batch()
              assert(not host.follow_up_requested())
              return nil
            end}
        """,
        "order": reverse_order.replace("append_event", "dispatch_event"),
        "pass": """
            return {second_pass = function(before, after)
              assert(after ~= before)
              return false
            end}
        """,
    }
    selector = """
        return {select = function()
          host.bind("scheduler-policy-test:alternate.flow",
                    "scheduler-policy-test:alternate.order",
                    "scheduler-policy-test:alternate.pass")
          return nil
        end}
    """
    selected = scheduler_policy(root / "selected-dispatch", "policy", selector,
                                dispatch=True, rules=rules, feature="world-dispatch-policy-v1")
    profile = root / "selected-dispatch-profile"
    shutil.copytree(home, profile)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/world_dispatch_policy.lua",
                    profile / "world_dispatch_policy.lua")
    run(profile, "later", pack, selected)
    run(profile, "check-dispatch-policy", pack, selected)

    broken = scheduler_policy(root / "broken-dispatch", "policy", selector.replace("alternate.pass", "alternate.order"),
                              dispatch=True, rules=rules, feature="world-dispatch-policy-v1")
    run(home, "reject-flow", pack, broken)

    first_on_tie = scheduler_policy(root / "first-on-tie", "insertion", """
        return {position = function(date, count)
          for index = 1, count do
            if host.queued_date(index) >= date then return index end
          end
          return count + 1
        end}
    """)
    bad_position = scheduler_policy(root / "bad-position", "insertion", """
        return {position = function(date, count) return count + 2 end}
    """)
    bad_dates = scheduler_policy(root / "bad-dates", "insertion", """
        return {position = function(date, count) return 1 end}
    """)
    for policy in (bad_position, bad_dates):
        run(home, "reject-insertion", pack, policy)

    def owned_rows(profile):
        return [event for event in latest(profile)["state"]["world_schedule"]["events"]
                if event.get("pack", {}).get("owner") == "dispatch-test"]

    profile = root / "custom-insertion-profile"
    profile.mkdir()
    run(profile, "new", pack, first_on_tie)
    opening = owned_rows(profile)
    assert [event["pack"]["payload"] for event in opening] == list("bacd")
    run(profile, "later", pack, first_on_tie)
    successor = owned_rows(profile)
    assert [event["pack"]["payload"] for event in successor] == ["e", "d"]
    assert successor[0]["sequence"] > successor[1]["sequence"]
    run(profile, "save", pack)
    assert owned_rows(profile) == successor, "Restoring with the bundled rule reordered saved events"
    run(profile, "later", pack)
    fields = latest(profile)["state"]["world_schedule"]["records"]["dispatch-test"]["fields"]
    assert fields["order"] == "baced"

    path = latest_path(home)
    saved = path.read_bytes()
    body = latest(home)
    first = next(event for event in body["state"]["world_schedule"]["events"]
                 if event.get("pack", {}).get("owner") == "dispatch-test")
    assert first["pack"]["payload"] == "a"
    first["date"] += 1
    write_record(path, saved, body)
    run(home, "later", pack)
    queue = latest(home)["state"]["world_schedule"]
    assert queue["records"]["dispatch-test"]["fields"]["order"] == "abc", "The nudged head was sorted again"


def follow_up(root):
    home = root / "follow-up"
    home.mkdir()
    pack = variant(root / "chain", """
        local function dispatch(name, payload, deadline, now)
          assert(deadline < now)
          if name == "begin" then
            assert(not host.has("started"))
            host.set_integer("started", deadline)
            host.schedule("finish", payload, deadline + 30)
          elseif name == "finish" then
            assert(deadline == host.integer("started") + 30)
            assert(not host.has("receipt"))
            host.set_text("receipt", payload)
            host.schedule("archive", payload, deadline + 30)
          else
            assert(deadline == host.integer("started") + 60)
            assert(host.text("receipt") == payload)
            host.set_text("archived", payload)
          end
          return nil
        end

        return {
          migrate = function(previous, now)
            assert(previous == 0)
            host.schedule("begin", "ticket", now + 1)
            return nil
          end,
          validate = function() return not host.has("receipt") or host.has("started") end,
          accepts = function(name, payload)
            return (name == "begin" or name == "finish" or name == "archive") and payload == "ticket"
          end,
          dispatch = dispatch
        }
    """)
    run(home, "new", pack)
    reject = scheduler_policy(root / "broken-pass", "pass", 'return {second_pass=function() error("reject pass") end}')
    run(home, "reject", pack, reject)
    single = scheduler_policy(root / "single-pass", "pass", "return {second_pass=function() return false end}")

    for name, invalid in (
        ("duplicate", "host.append_event(index); host.append_event(index)"),
        ("missing", "return nil"),
        ("foreign", "host.append_event(count + 1)"),
        ("foreign-key", "host.event_key(count + 1)"),
        ("foreign-deadline", "host.event_deadline(0)"),
    ):
        source = f"""
            return {{order = function(count)
              for index = 1, count do
                if host.event_key(index) == "dispatch-test:finish" then {invalid} end
                host.append_event(index)
              end
              return nil
            end}}
        """
        legacy = scheduler_policy(root / (name + "-order"), "order", source)
        direct = scheduler_policy(root / (name + "-dispatch"), "order",
                                  source.replace("append_event", "dispatch_event"), dispatch=True)
        for policy in (legacy, direct):
            run(home, "reject-order", pack, policy)

    for name, body in (
        ("no-batch", ""),
        ("early-pass", "host.follow_up_requested(); host.dispatch_batch()"),
        ("repeated-pass", "host.dispatch_batch(); host.follow_up_requested(); host.follow_up_requested()"),
        ("third-batch", "host.dispatch_batch(); host.dispatch_batch(); host.dispatch_batch()"),
    ):
        invalid_flow = scheduler_policy(root / (name + "-flow"), "flow", f"return {{run = function() {body}\nreturn nil end}}")
        run(home, "reject-flow", pack, invalid_flow)

    initializer = scheduler_policy(root / "initializer-flow", "flow", """
        host.dispatch_batch()
        return {run = function() return nil end}
    """)
    run(home, "reject-flow", pack, initializer)

    defer = scheduler_policy(root / "defer-flow", "flow", """
        return {run = function()
          host.dispatch_batch()
          return nil
        end}
    """)
    force = scheduler_policy(root / "force-flow", "flow", """
        return {run = function()
          host.dispatch_batch()
          host.dispatch_batch()
          return nil
        end}
    """)
    selected = scheduler_policy(root / "selected-pass", "flow", """
        return {run = function()
          local order = "world.scheduler-order"
          host.dispatch_ordered_batch(order)
          if host.should_dispatch_follow_up("scheduler-flow-test:alternate.pass") then
            host.dispatch_ordered_batch(order)
          end
          return nil
        end}
    """, rules={"pass": "return {second_pass=function(before, after) assert(after ~= before); return false end}"})
    repeat = scheduler_policy(root / "repeat-flow", "flow", """
        return {run = function()
          local order = "world.scheduler-order"
          for pass = 1, 3 do
            assert(host.dispatch_ordered_batch(order))
            local follow_up = host.should_dispatch_follow_up("scheduler-flow-test:alternate.pass")
            assert(follow_up == (pass < 3))
          end
          assert(not host.dispatch_ordered_batch(order))
          return nil
        end}
    """, requires=("world-scheduler-repeat-v1",),
        rules={"pass": "return {second_pass=function(before, after) return before ~= after end}"})
    repeat_profile = root / "repeat-flow-profile"
    shutil.copytree(home, repeat_profile)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/world_follow_up.lua",
                    repeat_profile / "world_dispatch_policy.lua")
    run(repeat_profile, "later", pack, repeat)
    run(repeat_profile, "check-dispatch-policy", pack, repeat)
    for name, body in (
        ("foreign-order", 'host.dispatch_ordered_batch("dispatch-test:order")'),
        ("invalid-pass", 'host.dispatch_ordered_batch("world.scheduler-order"); '
                         'host.should_dispatch_follow_up("world.scheduler-order")'),
    ):
        invalid = scheduler_policy(root / (name + "-selection"), "flow",
                                   f"return {{run=function() {body}; return nil end}}",
                                   rules={"pass": "return {second_pass=function() return false end}"})
        run(home, "reject-flow", pack, invalid)
    for name, policy, next_event in [
        ("default-pass", (), "archive"),
        ("selected-pass", (selected,), "finish"),
        ("single-pass", (single,), "finish"),
        ("defer-flow", (defer,), "finish"),
        ("force-flow", (single, force), "archive"),
    ]:
        profile = root / (name + "-profile")
        shutil.copytree(home, profile)
        run(profile, "later", pack, *policy)
        state = latest(profile)["state"]
        queue = state["world_schedule"]
        fields = queue["records"]["dispatch-test"]["fields"]
        events = [event for event in queue["events"] if event.get("pack", {}).get("owner") == "dispatch-test"]
        assert len(events) == 1 and events[0]["pack"]["name"] == next_event
        assert events[0]["date"] < state["date"]
        assert fields.get("receipt") == ("ticket" if next_event == "archive" else None)
        assert "archived" not in fields

        run(profile, "later", pack)
        queue = latest(profile)["state"]["world_schedule"]
        assert queue["records"]["dispatch-test"]["fields"]["archived"] == "ticket"
        assert all(event.get("pack", {}).get("owner") != "dispatch-test" for event in queue["events"])


def opening_pack(folder, owner, seed, *, one_shot=False):
    manifest = json.loads((delivery / "manifest.json").read_text())
    manifest.update(id=owner, title="Stateless opening fixture")
    manifest["requires"].append("pack-opening-events-v1")
    manifest["behaviors"] = {
        "opening-events": {
            "script": "seed.lua",
            "state_schema": None,
            "exports": {"seed": {"function": "seed", "arguments": ["integer"], "result": "nil"}},
        },
        "events.pulse": {
            "script": "pulse.lua",
            "state_schema": None,
            "exports": {
                "accepts": {"function": "accepts", "arguments": ["string"], "result": "boolean"},
                "dispatch": {"function": "dispatch", "arguments": ["string", "integer", "integer"], "result": "nil"},
            },
        },
    }
    if one_shot:
        manifest["behaviors"]["events.pulse"]["one_shot"] = True
    folder.mkdir()
    (folder / "manifest.json").write_text(json.dumps(manifest))
    (folder / "seed.lua").write_text("return {seed=function(now) " + seed + "; return nil end}")
    (folder / "pulse.lua").write_text("""
        return {
          accepts = function(payload) return payload == "once" or payload == "repeat" end,
          dispatch = function(payload, deadline, now)
            assert(now > deadline)
            if payload == "repeat" then host.reschedule(deadline + 180) end
            return nil
          end
        }
    """)
    return folder


def opening_events(root):
    home = root / "stateless-opening"
    home.mkdir()
    first = opening_pack(root / "open-first", "open-first", 'host.schedule("pulse", "once", now + 60)', one_shot=True)
    second = opening_pack(root / "open-second", "open-second", 'host.schedule("pulse", "repeat", now + 60)')
    scenario = Path(__file__).parent / "lua/scenarios/opening_seeder_order.lua"
    reversed_home = root / "reversed-opening"
    reversed_home.mkdir()
    for profile in (home, reversed_home):
        shutil.copyfile(scenario, profile / scenario.name)

    policy = root / "opening-order"
    policy.mkdir()
    manifest = json.loads((delivery / "manifest.json").read_text())
    manifest["id"] = "opening-order"
    manifest["requires"].append("opening-seeder-order-v1")
    target = "session.opening-seeder-order"
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"][target]
    declaration["script"] = scenario.name
    manifest["behaviors"] = {"order": declaration}
    manifest["replacements"] = {f"hacker-elite:{target}": "order"}
    (policy / "manifest.json").write_text(json.dumps(manifest))
    shutil.copyfile(scenario, policy / scenario.name)
    run(reversed_home, "new", policy, first, second)

    for name, body, message in (
        ("omitted", "host.visit(1)", "Incomplete pack traversal"),
        ("duplicate", "host.visit(1); host.visit(1)", "Duplicate pack traversal index"),
    ):
        (policy / scenario.name).write_text(f"return {{run=function() {body}; return nil end}}")
        rejected = root / f"{name}-opening-seeder-order"
        rejected.mkdir()
        run(rejected, "new", policy, first, second, reject=True, error_contains=message)

    def pending():
        return [row for row in latest(home)["state"]["world_schedule"]["events"]
                if row.get("pack", {}).get("owner") in ("open-first", "open-second")]

    run(home, "new", second, first)
    run(home, "check-opening-seeder-order", second, first)
    one, repeated = pending()
    assert one["date"] == repeated["date"] == latest(home)["state"]["date"] + 60
    assert one["kind"] == repeated["kind"] == "pack-stateless"
    assert one["pack"] == dict(owner="open-first", name="pulse", payload="once")
    assert repeated["pack"] == dict(owner="open-second", name="pulse", payload="repeat")

    path = first / "manifest.json"
    original = path.read_text()
    manifest = json.loads(original)
    manifest["behaviors"]["events.pulse"]["requires_capture"] = True
    path.write_text(json.dumps(manifest))
    capture_home = root / "open-first-captured"
    capture_home.mkdir()
    run(capture_home, "new", first, reject=True,
        error_contains="Stateless event requires a prepared capture: open-first:events.pulse")

    for pack in (first, second):
        (pack / "seed.lua").write_text('error("Opening seed must never run on restore")')
    run(reversed_home, "check-reversed-opening-seeder-order", first, second)
    run(home, "inspect")
    run(home, "open", first, reject=True)
    run(home, "open", first, second)
    run(home, "equal", second, first)
    assert pending() == [one, repeated]
    run(home, "advance", first, second)
    successor, = pending()
    assert successor["pack"] == repeated["pack"]
    assert successor["date"] == repeated["date"] + 180
    assert successor["sequence"] > repeated["sequence"]
    path.write_text(original)
    run(home, "save", second)
    assert pending() == [successor]

    reject_home = root / "one-shot-profile"
    reject_home.mkdir()
    one_shot = opening_pack(root / "one-shot", "one-shot", 'host.schedule("pulse", "repeat", now + 60)', one_shot=True)
    run(reject_home, "new", one_shot)
    run(reject_home, "reject", one_shot)

    for name, statement in (
        ("invalid-payload", 'host.schedule("pulse", "invalid", now)'),
        ("missing-handler", 'host.schedule("missing", "once", now)'),
        ("past-deadline", 'host.schedule("pulse", "once", now - 1)'),
        ("foreign-event", 'host.schedule("open-first:pulse", "once", now)'),
        ("failed-seeder", 'error("discard authored opening")'),
    ):
        broken_home = root / f"{name}-home"
        broken_home.mkdir()
        broken = opening_pack(root / name, name, 'host.schedule("pulse", "once", now + 60); ' + statement)
        message = "discard authored opening" if name == "failed-seeder" else None
        run(broken_home, "new", broken, reject=True, error_contains=message)

    eager = opening_pack(root / "eager-seeder", "eager-seeder", "")
    script = eager / "seed.lua"
    script.write_text('host.schedule("pulse", "once", 4294967295)\n' + script.read_text())
    eager_home = root / "eager-seeder-profile"
    eager_home.mkdir()
    run(eager_home, "new", eager, reject=True)

    model = json.loads((base / "manifest.json").read_text())
    flow_pack = root / "authored-opening-flow"
    flow_pack.mkdir()
    manifest = json.loads((delivery / "manifest.json").read_text())
    manifest["id"] = "authored-opening-flow"
    manifest["requires"].append("opening-schedule-flow-v1")
    target = "session.opening-schedule"
    declaration = model["behaviors"][target]
    declaration["script"] = "flow.lua"
    manifest["behaviors"] = {"flow": declaration}
    manifest["replacements"] = {f"hacker-elite:{target}": "flow"}

    source = flow_pack / "flow.lua"
    flow_path = flow_pack / "manifest.json"
    flow_path.write_text(json.dumps(manifest))
    prepare = "host.prepare_interest_deadline(); host.prepare_notifications()"
    source.write_text("return {prepare=function() " + prepare + "; return nil end}")
    (first / "seed.lua").write_text('return {seed=function(now) host.schedule("pulse", "once", now + 60); return nil end}')
    legacy_home = root / "legacy-authored-opening"
    legacy_home.mkdir()
    run(legacy_home, "new", flow_pack, first)
    assert one in latest(legacy_home)["state"]["world_schedule"]["events"]

    seed = "host.seed_authored_opening_events()"
    manifest["requires"].append("legacy-authored-opening-v1")
    target = "session.legacy-authored-opening"
    declaration = model["behaviors"][target]
    declaration["script"] = "legacy.lua"
    manifest["behaviors"]["legacy"] = declaration
    manifest["replacements"][f"hacker-elite:{target}"] = "legacy"
    flow_path.write_text(json.dumps(manifest))
    legacy_source = flow_pack / "legacy.lua"
    for name, steps, error in (
        ("omitted", "", "flow omitted authored event seeding"),
        ("duplicate", f"{seed}; {seed}", "events already seeded"),
        ("aborted", f'{seed}; error("discard legacy authored events")', "discard legacy authored events"),
    ):
        legacy_source.write_text(f"return {{run=function() {steps}\nreturn nil end}}")
        home = root / f"{name}-legacy-authored-seeding"
        home.mkdir()
        run(home, "new", flow_pack, first, reject=True, error_contains=error)

    run(legacy_home, "open", flow_pack, first)
    assert one in latest(legacy_home)["state"]["world_schedule"]["events"]

    manifest["requires"].append("opening-authored-events-flow-v1")
    flow_path.write_text(json.dumps(manifest))
    for name, steps, error in (
        ("missing", prepare, "flow omitted required steps"),
        ("early", f"{seed}; {prepare}", "step is unavailable"),
        ("repeated", f"{prepare}; {seed}; {seed}", "step is unavailable"),
    ):
        source.write_text("return {prepare=function() " + steps + "; return nil end}")
        home = root / f"{name}-authored-seeding-step"
        home.mkdir()
        run(home, "new", flow_pack, first, reject=True, error_contains=error)


def queue_only_events(root):
    home = root / "queue-only-profile"
    home.mkdir()
    pack = opening_pack(root / "queue-only", "queue-only", 'host.schedule("pulse", "repeat", now + 60)')
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    source = json.loads((base / "manifest.json").read_text())
    target = "world.company-growth-compatibility"
    manifest["behaviors"]["reject-compatibility"] = dict(source["behaviors"][target], script="compatibility.lua")
    manifest["replacements"][f"hacker-elite:{target}"] = "reject-compatibility"
    (pack / "compatibility.lua").write_text('''
        return {bind = function(owner)
          assert(owner ~= "queue-only", "Unexpected legacy binding for queue-only event")
          return nil
        end}
    ''')
    manifest_path.write_text(json.dumps(manifest))
    run(home, "new", pack)

    (pack / "seed.lua").write_text('error("Queue-only event must come from the save")')
    (pack / "pulse.lua").write_text('''
        return {
          accepts = function(payload) return payload == "repeat" end,
          dispatch = function(payload, deadline, now)
            assert(payload == "repeat" and now == deadline + 1)
            assert(host.event_deadline == nil)
            host.reschedule(deadline + 240)
            return nil
          end
        }
    ''')
    manifest["requires"].append("pack-event-cadence-v1")
    manifest_path.write_text(json.dumps(manifest))
    run(home, "advance", pack, reject=True, error_contains="Scheduled world event evaluation failed")

    manifest["requires"].append("pack-event-queue-only-v1")
    manifest_path.write_text(json.dumps(manifest))
    scenario = Path(__file__).parent / "lua/scenarios/opening_seeder_order.lua"
    shutil.copyfile(scenario, home / scenario.name)
    run(home, "advance", pack)
    run(home, "check-queue-only-successor", pack)


def qualified_schedule_events(root):
    owner = "qualified-schedule"
    foreign = opening_pack(root / "other-opening-owner", "other-opening-owner", "")
    pack = opening_pack(root / owner, owner, "")
    cadence = {
        "script": "cadence.lua",
        "state_schema": None,
        "exports": {
            "next_deadline": {"function": "next_deadline", "arguments": ["integer"] * 4 + ["boolean"],
                              "result": "integer"},
            "initialize": {"function": "initialize", "arguments": ["integer", "boolean"], "result": "integer"},
        },
    }
    cadence_source = """
        local function next_deadline(date, year, month, day, initial)
          local midnight = host.date(year, month, day, 0, 0, 0)
          assert(midnight <= date and date < midnight + 86400)
          return date + (initial and 95 or 180)
        end
        local function initialize(date, initial)
          return initial and date + 95 or 0
        end
        return {next_deadline = next_deadline, initialize = initialize}
    """
    for folder in (foreign, pack):
        path = folder / "manifest.json"
        provider = json.loads(path.read_text())
        provider["behaviors"]["cadence"] = cadence
        path.write_text(json.dumps(provider))
        (folder / "cadence.lua").write_text(cadence_source)

    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["requires"].remove("pack-opening-events-v1")
    manifest["requires"].extend(["world-schedule-stateless-v9", "pack-event-cadence-v1"])
    del manifest["behaviors"]["opening-events"]
    manifest["behaviors"]["schedule"] = {
        "script": "seed.lua",
        "state_schema": None,
        "exports": {"prepare": {"function": "prepare", "arguments": [], "result": "nil"}},
    }
    manifest["replacements"] = {"hacker-elite:world.schedule": "schedule"}
    manifest["behaviors"]["events.offer-expiry"] = manifest["behaviors"].pop("events.pulse")
    manifest["behaviors"]["events.mission-due-check"] = {
        **manifest["behaviors"]["events.offer-expiry"], "script": "fine-name.lua",
    }
    event_script = pack / "pulse.lua"
    original_handler = event_script.read_text()
    (pack / "fine-name.lua").write_text(original_handler)
    event_script.write_text(original_handler.replace(
        "host.reschedule(deadline + 180)", 'host.reschedule(host.event_deadline("cadence"))'))
    manifest_path.write_text(json.dumps(manifest))

    interest = """
        assert(host.available == nil and host.register == nil and host.deadline == nil)
        if host.missing("hacker-elite:loan-interest") then
          assert(host.missing("loan-interest"))
          host.seed_event("hacker-elite:loan-interest", "", host.interest_deadline())
          assert(not host.missing("loan-interest"))
        end
    """
    body = """
        assert(not host.missing("other-opening-owner:pulse"))
        assert(not host.missing("hacker-elite:plot-scene"))
        if not host.fact("new-world") then return nil end
        local initial = host.fact("new-world")
        local cadence = "qualified-schedule:cadence"
        local deadline = host.event_deadline(cadence, initial)
        assert(host.event_initial_date(cadence, initial) == deadline)
        assert(host.event_initial_date(cadence, false) == 0)
        host.seed_event("offer-expiry", "", deadline)
        assert(not host.missing("hacker-elite:offer-expiry"))
        assert(host.missing("qualified-schedule:offer-expiry"))
        host.seed_event("qualified-schedule:offer-expiry", "repeat", deadline)
        host.seed_event("qualified-schedule:mission-due-check", "once", deadline)
    """

    def provider(source):
        (pack / "seed.lua").write_text("return {prepare=function() " + interest + source + "\nreturn nil end}")

    provider(body)
    home = root / "qualified-profile"
    home.mkdir()
    run(home, "new", pack, foreign)
    queue = latest(home)["state"]["world_schedule"]
    new_events = [event for event in queue["events"] if event["pack"]["name"] != "loan-interest"]
    assert [event["pack"] for event in new_events] == [
        dict(owner="hacker-elite", name="offer-expiry", payload=""),
        dict(owner=owner, name="offer-expiry", payload="repeat"),
        dict(owner=owner, name="mission-due-check", payload="once"),
    ]
    deadline = latest(home)["state"]["date"] + 95
    assert [event["date"] for event in new_events] == [deadline] * 3
    assert [event["sequence"] for event in new_events] == [2, 3, 4]
    assert "mission_due_enabled" not in queue

    run(home, "open", reject=True)
    run(home, "equal", pack, foreign)
    assert latest(home)["state"]["world_schedule"] == queue
    run(home, "advance", pack, foreign)
    remaining = [event for event in latest(home)["state"]["world_schedule"]["events"]
                 if event["pack"]["owner"] == owner]
    successor, = remaining
    assert successor["pack"] == new_events[1]["pack"] and successor["date"] == deadline + 180
    assert successor["sequence"] > new_events[-1]["sequence"]

    for case, statement in (
        ("foreign", 'host.seed_event("other-opening-owner:pulse", "once", host.date())'),
        ("capture", 'host.seed_event("plot-scene", \'{"act":1,"scene":2}\', host.date())'),
        ("foreign-cadence", 'host.event_deadline("other-opening-owner:cadence", true)'),
        ("foreign-initial-date", 'host.event_initial_date("other-opening-owner:cadence", true)'),
        ("duplicate-alias", 'host.seed_event("loan-interest", "", host.interest_deadline())'),
        ("missing-handler", 'host.seed_event("qualified-schedule:missing", "once", host.date())'),
        ("invalid-payload", 'host.seed_event("qualified-schedule:offer-expiry", "invalid", host.date())'),
    ):
        provider(statement)
        rejected = root / f"qualified-{case}"
        rejected.mkdir()
        run(rejected, "new", pack, foreign, reject=True)


def replacement_cadence(root):
    owner = opening_pack(root / "cadence-origin", "cadence-origin", 'host.schedule("pulse", "repeat", now + 60)')
    replacement = opening_pack(root / "cadence-replacement", "cadence-replacement", "")
    foreign = opening_pack(root / "foreign-cadence", "foreign-cadence", "")
    for folder, interval in ((owner, 23), (replacement, 123), (foreign, 300)):
        path = folder / "manifest.json"
        manifest = json.loads(path.read_text())
        manifest["behaviors"]["cadence"] = {
            "script": "cadence.lua",
            "state_schema": None,
            "exports": {
                "next_deadline": {"function": "next_deadline", "arguments": ["integer", "boolean"],
                                  "result": "integer"},
            },
        }
        if folder == replacement:
            manifest["requires"].remove("pack-opening-events-v1")
            manifest["requires"].append("pack-event-cadence-v1")
            del manifest["behaviors"]["opening-events"]
            manifest["dependencies"]["cadence-origin"] = "1.0.0"
            manifest["replacements"] = {"cadence-origin:events.pulse": "events.pulse"}
        path.write_text(json.dumps(manifest))
        (folder / "cadence.lua").write_text(f"""
            return {{next_deadline = function(date, initial)
                assert(not initial)
                return date + {interval}
            end}}
        """)

    def handler(body):
        (replacement / "pulse.lua").write_text("""
            return {
              accepts = function(payload) return payload == "repeat" end,
              dispatch = function(_, deadline, now)
                assert(now > deadline)
                """ + body + """
                return nil
              end
            }
        """)

    def pending(home):
        return next(event for event in latest(home)["state"]["world_schedule"]["events"]
                    if event.get("pack", {}).get("owner") == "cadence-origin")

    home = root / "cadence-replacement-profile"
    home.mkdir()
    run(home, "new", owner)
    opening = pending(home)
    handler('host.reschedule(host.event_deadline("foreign-cadence:cadence"))')
    run(home, "reject", owner, replacement, foreign)
    assert pending(home) == opening

    cadence = replacement / "cadence.lua"
    valid_cadence = cadence.read_text()
    handler('host.event_deadline("cadence-replacement:cadence")')
    for invalid in ("date", "4294967296"):
        cadence.write_text(f"return {{next_deadline = function(date) return {invalid} end}}")
        run(home, "reject", owner, replacement)
        assert pending(home) == opening
    cadence.write_text(valid_cadence)

    handler("""
        assert(host.event_deadline("cadence") == deadline + 23)
        assert(host.event_deadline("cadence-origin:cadence") == deadline + 23)
        host.reschedule(host.event_deadline("cadence-replacement:cadence"))
    """)
    run(home, "equal", owner, replacement)
    assert pending(home) == opening
    run(home, "advance", owner, replacement)
    successor = pending(home)
    assert successor["pack"] == opening["pack"] and successor["date"] == opening["date"] + 123
    assert successor["sequence"] > opening["sequence"]

    run(home, "equal", owner)
    assert pending(home) == successor
    run(home, "advance", owner)
    restored = pending(home)
    assert restored["pack"] == successor["pack"] and restored["date"] == successor["date"] + 180


def opening_reservations(root):
    owner = "opening-capacity"
    pack = opening_pack(root / owner, owner, "")
    reserved = scheduler_policy(root / "opening-reservation", "reservations", """
        return {reserve = function()
          host.reserve_event("opening-capacity", "pulse")
          return nil
        end}
    """)
    unreserved = scheduler_policy(root / "opening-no-reservations", "reservations",
                                  "return {reserve = function() return nil end}")

    broken = root / "invalid-handler"
    shutil.copytree(pack, broken)
    manifest_file = broken / "manifest.json"
    manifest = json.loads(manifest_file.read_text())
    manifest["behaviors"]["events.pulse"]["exports"]["dispatch"]["arguments"] = ["string", "integer"]
    manifest_file.write_text(json.dumps(manifest))

    unused_handler = root / "unused-invalid-handler-profile"
    unused_handler.mkdir()
    run(unused_handler, "new", broken)

    invalid_reservation = root / "invalid-reservation-handler-profile"
    invalid_reservation.mkdir()
    run(invalid_reservation, "new", broken, reserved, reject=True)

    (broken / "seed.lua").write_text(
        'return {seed = function(now) host.schedule("pulse", "once", now + 60) end}'
    )
    invalid_opening = root / "invalid-queued-handler-profile"
    invalid_opening.mkdir()
    run(invalid_opening, "new", broken, reject=True)

    baseline = root / "capacity-baseline"
    baseline.mkdir()
    run(baseline, "new", pack, reserved)
    initial = latest(baseline)["state"]["world_schedule"]["events"]
    pulse_count = 257 - len(initial)
    assert 0 < pulse_count <= 256

    (pack / "seed.lua").write_text(f"""
        return {{seed = function(now)
          for index = 1, {pulse_count} do
            host.schedule("pulse", "once", now + 60)
          end
          return nil
        end}}
    """)
    rejected = root / "capacity-rejected"
    rejected.mkdir()
    run(rejected, "new", pack, unreserved, reject=True)

    home = root / "capacity-profile"
    home.mkdir()
    run(home, "new", pack, reserved)
    queue = latest(home)["state"]["world_schedule"]
    assert len(queue["events"]) == 257
    pulses = [event for event in queue["events"] if event.get("pack", {}).get("owner") == owner]
    assert len(pulses) == pulse_count
    expected_sequences = range(queue["next_sequence"] - pulse_count, queue["next_sequence"])
    assert [event["sequence"] for event in pulses] == list(expected_sequences)
    assert {event["date"] for event in pulses} == {latest(home)["state"]["date"] + 60}

    run(home, "inspect", pack, unreserved)
    run(home, "open", pack, unreserved, reject=True)
    run(home, "save", pack, reserved)
    assert latest(home)["state"]["world_schedule"] == queue

    loan_reserved = scheduler_policy(root / "legacy-interest-reservation", "reservations", """
        return {reserve = function()
          host.reserve_event("hacker-elite", "loan-interest")
          return nil
        end}
    """)
    path = latest_path(home)
    legacy = latest(home)
    loan, = (event for event in legacy["state"]["world_schedule"]["events"]
             if event.get("pack", {}).get("name") == "loan-interest")
    loan["kind"] = "loan-interest"
    del loan["pack"]
    write_record(path, path.read_bytes(), legacy)

    run(home, "inspect", pack, unreserved)
    run(home, "open", pack, unreserved, reject=True)
    run(home, "save", pack, loan_reserved)
    restored = latest(home)["state"]
    assert restored["generation"] == legacy["state"]["generation"] + 1
    assert restored["world_schedule"] == queue


def interest_events(root):
    owner = "interest-event"
    home = root / owner
    home.mkdir()
    pack = opening_pack(root / "interest-provider", owner, 'host.schedule("pulse", "repeat", now + 60)')
    manifest_file = pack / "manifest.json"
    manifest = json.loads(manifest_file.read_text())
    manifest["requires"].append("bank-loan-interest-v3")
    manifest_file.write_text(json.dumps(manifest))

    effect = """
        local next_deadline = host.charge_loan_interest()
        assert(next_deadline == deadline + 2592000)
    """

    def replacement(name, extra="", *, authorized=True, staged=False, settle=True):
        folder = root / name
        folder.mkdir()
        variant = json.loads(manifest_file.read_text())
        variant.update(id=name, title="Interest handler fixture")
        variant["requires"].remove("pack-opening-events-v1")
        if not authorized:
            variant["requires"].remove("bank-loan-interest-v3")
        if staged:
            variant["requires"].append("bank-loan-interest-staged-v1")
        del variant["behaviors"]["opening-events"]
        variant["dependencies"][owner] = manifest["version"]
        variant["replacements"] = {f"{owner}:events.pulse": "events.pulse"}
        (folder / "manifest.json").write_text(json.dumps(variant))
        prepare = effect.replace("charge_loan_interest", "prepare_loan_interest") if staged else effect
        (folder / "pulse.lua").write_text(f"""
            return {{
              accepts = function(payload) return payload == "repeat" end,
              dispatch = function(_, deadline, now)
                assert(now > deadline)
                {prepare}
                {"host.settle_loan_interest()" if staged and settle else ""}
                {extra}
                host.reschedule(deadline + 180)
                return nil
              end
            }}
        """)
        return folder

    selected = replacement("selected-interest")
    staged = replacement("staged-interest", staged=True)
    unsettled = replacement("unsettled-interest", staged=True, settle=False)
    duplicate_stage = replacement("duplicate-interest-stage", "host.prepare_loan_interest()", staged=True, settle=False)
    duplicate_settle = replacement("duplicate-interest-settlement", "host.settle_loan_interest()", staged=True)
    failed_after_settle = replacement("failed-interest-settlement", 'error("after settlement")', staged=True)
    denied = replacement("undeclared-interest", authorized=False)
    duplicate = replacement("duplicate-interest", "host.charge_loan_interest()")

    def event(state, pack_owner, name):
        entry, = (entry for entry in state["world_schedule"]["events"]
                  if entry.get("pack", {}).get("owner") == pack_owner
                  and entry["pack"]["name"] == name)
        return entry

    run(home, "new", pack)
    initial = latest(home)["state"]
    monthly = event(initial, "hacker-elite", "loan-interest")
    custom = event(initial, owner, "pulse")
    assert initial["account"]["loan"] == 3000 and monthly["date"] > custom["date"] + 180

    run(home, "equal", pack, selected)
    before = latest(home)["state"]
    assert before["account"]["loan"] == 3000 and event(before, owner, "pulse") == custom
    for rejected in (denied, duplicate, unsettled, duplicate_stage, duplicate_settle, failed_after_settle):
        run(home, "reject", pack, rejected)

    for loan, provider in ((3050, selected), (3151, staged)):
        run(home, "advance", pack, provider)
        state = latest(home)["state"]
        successor = event(state, owner, "pulse")
        assert state["account"]["loan"] == loan and state["account"]["balance"] == before["account"]["balance"]
        assert successor["date"] == custom["date"] + 180 and successor["sequence"] > custom["sequence"]
        assert successor["pack"] == custom["pack"] and event(state, "hacker-elite", "loan-interest") == monthly
        assert len(state["messages"]) == len(before["messages"]) + 1
        last = state["messages"][-1]
        assert last["to"] == "PLAYER" and last["sender"] == "Uplink International Bank"
        assert last["date"] == custom["date"] + 1 and last["subject"]["key"] == "hacker-elite:loan-interest.subject"
        before, custom = state, successor

    fixture = delivery.parent / "org.example.loan-interest"
    chosen = root / "chosen-interest-rule"
    shutil.copytree(fixture, chosen)
    chosen_manifest = json.loads((chosen / "manifest.json").read_text())
    chosen_manifest["requires"] += ["bank-loan-interest-staged-v1", "pack-loan-interest-rule-v1"]
    chosen_manifest["dependencies"][owner] = manifest["version"]
    chosen_manifest["behaviors"]["pulse"] = dict(
        manifest["behaviors"]["events.pulse"], script="scripts/pulse.lua"
    )
    chosen_manifest["replacements"] = {f"{owner}:events.pulse": "pulse"}
    (chosen / "manifest.json").write_text(json.dumps(chosen_manifest))
    (chosen / "scripts/pulse.lua").write_text("""
        return {
          accepts = function(payload) return payload == "repeat" end,
          dispatch = function()
            local next_date = host.select_loan_interest("org.example.loan-interest:interest")
            host.settle_loan_interest()
            host.reschedule(next_date)
            return nil
          end
        }
    """)
    invalid = root / "invalid-interest-rule"
    shutil.copytree(chosen, invalid)
    (invalid / "scripts/interest.lua").write_text("""
        return {
          initialize = function(now) return now end,
          evaluate = function(deadline)
            host.charge(0, 5, "org.example.loan-interest:interest.subject", "org.example.loan-interest:interest.body")
            host.schedule(deadline)
            return nil
          end
        }
    """)
    run(home, "reject", pack, invalid)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/selected_loan_interest.lua",
                    home / "selected_loan_interest.lua")
    registered_home = root / "registered-interest-save"
    shutil.copytree(home, registered_home)
    run(home, "advance", pack, chosen)
    run(home, "check-interest-rule", pack, chosen)

    registered_handler = root / "registered-interest-handler"
    shutil.copytree(chosen, registered_handler)
    chosen_manifest["requires"].append("pack-loan-interest-rule-v2")
    (registered_handler / "manifest.json").write_text(json.dumps(chosen_manifest))
    run(registered_home, "reject", pack, registered_handler)

    registered_pack = root / "registered-interest-owner"
    shutil.copytree(pack, registered_pack)
    manifest["behaviors"]["events.pulse"]["event_effect"] = "loan-interest"
    (registered_pack / "manifest.json").write_text(json.dumps(manifest))
    late_failure = root / "failed-registered-interest-handler"
    shutil.copytree(registered_handler, late_failure)
    script = late_failure / "scripts/pulse.lua"
    script.write_text(script.read_text().replace("host.reschedule(next_date)", 'error("after settlement")'))
    run(registered_home, "reject", registered_pack, late_failure)

    deferred_home = root / "deferred-interest-save"
    shutil.copytree(registered_home, deferred_home)
    admission = root / "deferred-interest-admission"
    admission.mkdir()
    admission_target = "bank.loan-interest-account-admission"
    default = json.loads((base / "manifest.json").read_text())
    admission_manifest = json.loads((delivery / "manifest.json").read_text())
    admission_manifest.update(id="deferred-interest-admission", title="Interest account admission fixture")
    admission_manifest["requires"].append("loan-interest-admission-v1")
    admission_manifest["behaviors"] = {
        "admission": dict(default["behaviors"][admission_target], script="admission.lua"),
    }
    admission_manifest["replacements"] = {f"hacker-elite:{admission_target}": "admission"}
    (admission / "manifest.json").write_text(json.dumps(admission_manifest))
    script = admission / "admission.lua"
    script.write_text('return {admit=function() error("Interest account admission failed") end}')
    run(deferred_home, "reject", registered_pack, registered_handler, admission)
    script.write_text('''return {admit = function(live, warm_up, registered)
  assert(live and not warm_up and registered)
  return false
end}
''')
    run(deferred_home, "advance", registered_pack, registered_handler, admission)
    run(deferred_home, "check-interest-deferred", registered_pack, registered_handler, admission)

    run(registered_home, "advance", registered_pack, registered_handler)
    run(registered_home, "check-interest-rule", registered_pack, registered_handler)
    legacy_state = latest(home)["state"]
    registered_state = latest(registered_home)["state"]
    for field in ("account", "financial", "messages", "world_schedule"):
        assert registered_state[field] == legacy_state[field], field


def captured_event_admission(root):
    authored = root / "captured-event-pack"
    shutil.copytree(base, authored)
    manifest_file = authored / "manifest.json"
    manifest = json.loads(manifest_file.read_text())
    manifest["requires"].append("pack-opening-events-v1")
    manifest["behaviors"]["opening-events"] = {
        "script": "src/captured_event_test.lua",
        "state_schema": None,
        "exports": {"seed": {"function": "seed", "arguments": ["integer"], "result": "nil"}},
    }
    manifest_file.write_text(json.dumps(manifest))
    script = authored / "src/captured_event_test.lua"
    script.write_text("return {seed=function() return nil end}\n")
    valid = root / "captured-event-admitted-opening"
    valid.mkdir()
    run(valid, "new", base_pack=authored)

    gateway = {"cpus": 1, "definition": "Gateway", "memory": 8, "security": 0, "value": 1000}
    hardware = {"category": "memory", "amount": 1, "price": 100}
    transfer = {"source_bank": "source", "source_account": "1", "destination_bank": "target",
                "destination_account": "2", "amount": 1, "attempt_date": 1}
    for event, payload in (
        ("gateway-exchange", gateway),
        ("hardware-warning", hardware),
        ("hardware-install", hardware),
        ("bank-robbery", transfer),
        ("plot-scene", {"act": 1, "scene": 2}),
        ("arrest", "v1"),
        ("arrest-warning", "v1"),
        ("shot-by-feds", "v1"),
        ("shot-by-feds-warning", "v1"),
        ("gateway-seizure", "v1"),
        ("gateway-seizure-warning", "v1"),
    ):
        wire = json.dumps(payload if isinstance(payload, str) else json.dumps(payload))
        script.write_text(
            f"return {{seed=function(now) host.schedule('{event}', {wire}, now + 86400); return nil end}}\n"
        )
        rejected = root / f"{event}-rejected-opening"
        rejected.mkdir()
        run(rejected, "new", reject=True, base_pack=authored,
            error_contains=f"Stateless event requires a prepared capture: hacker-elite:events.{event}")

    replacement = root / "capture-provider"
    replacement.mkdir()
    provider = json.loads((delivery / "manifest.json").read_text())
    provider["id"] = "capture-provider"
    plot = dict(manifest["behaviors"]["events.plot-scene"], script="plot.lua")
    del plot["requires_capture"]
    del plot["event_effect"]
    provider["behaviors"] = {"plot": plot}
    provider["replacements"] = {"hacker-elite:events.plot-scene": "plot"}
    (replacement / "manifest.json").write_text(json.dumps(provider))
    (replacement / "plot.lua").write_text(
        'return {accepts=function() return true end, dispatch=function() return nil end}'
    )
    script.write_text('return {seed=function(now) host.schedule("plot-scene", \'{"act":1,"scene":2}\', now + 60) end}')
    rejected = root / "capture-provider-rejected"
    rejected.mkdir()
    run(rejected, "new", replacement, reject=True, base_pack=authored,
        error_contains="Stateless event requires a prepared capture: hacker-elite:events.plot-scene")

    # Exercise a registered event while every legacy selector would reject dispatch.
    handler = "events.registered-interest"
    manifest["behaviors"][handler] = dict(manifest["behaviors"]["events.loan-interest"])
    manifest["requires"].append("pack-event-queue-only-v1")
    manifest_file.write_text(json.dumps(manifest))
    script.write_text('return {seed=function(now) host.schedule("registered-interest", "", now + 60); return nil end}')
    for suffix in ("offer-expiry", "offer-generation", "recurring"):
        selector = manifest["behaviors"][f"world.{suffix}-compatibility"]["script"]
        (authored / selector).write_text('error("Unexpected legacy binding")')
    modern = root / "registered-effect-without-legacy"
    modern.mkdir()
    run(modern, "new", base_pack=authored)
    before = latest(modern)["state"]

    def interest_event(state):
        return next(event for event in state["world_schedule"]["events"]
                    if event.get("pack", {}).get("name") == "registered-interest")

    original_effect = manifest["behaviors"][handler]["event_effect"]
    manifest["behaviors"][handler]["event_effect"] = "unsupported-effect"
    manifest_file.write_text(json.dumps(manifest))
    run(modern, "later", reject=True, base_pack=authored,
        error_contains="Scheduled world event evaluation failed")
    manifest["behaviors"][handler]["event_effect"] = original_effect
    manifest_file.write_text(json.dumps(manifest))
    run(modern, "later", base_pack=authored)
    after = latest(modern)["state"]
    assert after["account"]["loan"] == 3050
    assert interest_event(after)["date"] == interest_event(before)["date"] + 2592000


with tempfile.TemporaryDirectory(prefix="pack simulation ") as directory:
    restart(Path(directory))
    upgrade(Path(directory))
    opening_orchestration(Path(directory))
    batch_order(Path(directory))
    follow_up(Path(directory))
    opening_events(Path(directory))
    queue_only_events(Path(directory))
    qualified_schedule_events(Path(directory))
    replacement_cadence(Path(directory))
    opening_reservations(Path(directory))
    interest_events(Path(directory))
    captured_event_admission(Path(directory))
