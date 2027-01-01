# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the standalone session wire format independently of its C++ encoder."""

import copy
import json
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

import session_creation as fixture
from gameplay_pack_fixture import behavior_script
from catalog_fixture import write_json

PROBE, PACK, DATA, BASE = fixture.PROBE, fixture.PACK, fixture.DATA, fixture.BASE
MAGIC = b"HESESS01"


def record(body, raw=None):
    payload = MAGIC + (
        raw if raw is not None else json.dumps(body, ensure_ascii=False).encode("utf-8")
    )
    return payload + struct.pack("<I", zlib.crc32(payload))


def text(value):
    return {
        "behavior": value["behavior"],
        "key": value["key"],
        "arguments": {
            k: {"type": "string", "value": v} for k, v in value["arguments"].items()
        },
    }


def starting_body(output, profile):
    state = copy.deepcopy(output)
    for key in [
        "agent",
        "gateway_index",
        "defcon",
        "gameplay_sha256",
        "initial_random_state",
        "loan_interest_next",
        "player_convictions",
        "social_security",
        "initialized_world",
        "criminal",
    ]:
        state.pop(key)
    state["generation"] = 1
    state["codes"] = [
        {
            "address": state["account"]["bank"],
            "value": f"NAME:'{state['account']['number']}', CODE:'{fixture.SECRET}'",
        },
        {"address": "128.185.0.8", "value": f"NAME:'Agent', CODE:'{fixture.SECRET}'"},
    ]
    state.pop("credential_addresses")
    for host in state["hosts"]:
        for key in ["name", "owner"]:
            host[key] = text(host[key])
    for message in state["messages"]:
        for key in ["from", "subject", "body"]:
            message[key] = text(message[key])
        message.pop("credential_addresses")
        message["codes"] = [copy.deepcopy(state["codes"][1])]
    for mission in state["missions"]:
        mission.pop("contact_terms")
        for key in ["employer", "description", "details"]:
            mission[key] = text(mission[key])
    return {"version": 6, "encoding": "UTF-8", "profile": profile, "state": state}


def version7(body):
    body = copy.deepcopy(body)
    body["version"] = 7
    state = body["state"]
    state["world_next_update"] = 0
    state["mail"] = None
    state["draft"]["claims"] = []
    for host in state["hosts"]:
        host["targetable"] = None
    for message in state["messages"]:
        message["sender"] = ""
    for mission in state["missions"]:
        mission["payment_status"] = 0

    def references(value):
        if isinstance(value, dict):
            if set(value) == {"behavior", "key", "arguments"}:
                value["references"] = {}
            for child in value.values():
                references(child)
        elif isinstance(value, list):
            for child in value:
                references(child)

    references(state)
    return body


def account_change_body(body):
    body = version7(body)
    body["version"] = 29
    state = body["state"]
    state.update(population=None, company_world=None, mission_board=None, world_schedule=None,
                 loan_interest_next=state["date"]+1, player_convictions=None, social_security=None,
                 initialized_world=None, criminal=None, high_security_hacks=None, financial=None)
    state.pop("npc_world", None)
    for mission in state["missions"]:
        mission.update(type=7, data="", display_file="", contact_terms=None, account_change={
            "source": {"bank": mission["target"], "number": -(2**31)},
            "destination": {"bank": state["account"]["bank"], "number": 2**31-1},
            "amount": -(2**31), "source_balance": -(2**31), "destination_balance": 2**31-1})
    return body


def all_file_theft_body(body):
    body = account_change_body(body)
    body["version"] = 49
    state = body["state"]
    for mission in state["missions"]:
        del mission["account_change"]
        mission.update(type=1, data="ALL", display_file="ALL", all_file_theft={
            "delivery": state["account"]["bank"], "file_count": -(2**31), "total_size": 2**31-1,
            "category": "Unknown category é"})
        mission["details"]["arguments"]["target_file"] = {"type":"string","value":"ALL"}
    offered = copy.deepcopy(state["missions"][0])
    offered["id"] = max(m["id"] for m in state["missions"])+1
    offered["all_file_theft"].update(file_count=2**31-1, total_size=-(2**31), category="")
    state["mission_board"] = {"next_mission_id": offered["id"]+1, "offers": [
        {"mission": offered, "date": state["date"], "public_details": copy.deepcopy(offered["description"]),
         "minimum_rating": 0, "accept_rating": 0}]}
    return body


def fine_body(body):
    body = account_change_body(body)
    body["version"] = 47
    state = body["state"]
    for mission in state["missions"]:
        mission.pop("account_change")
        mission.update(type=20, fine={
            "destination": {"bank": mission["target"], "number": -(2**31)},
            "payer": "Captured old payer é", "amount": -(2**31), "due_date": 1,
            "offence": copy.deepcopy(mission["description"])})
    offered = copy.deepcopy(state["missions"][0])
    offered["id"] = max(mission["id"] for mission in state["missions"]) + 1
    offered["fine"].update(payer="Unknown historical payer", amount=0, due_date=2**32-1)
    offered["fine"]["destination"]["number"] = 2**31-1
    state["mission_board"] = {"next_mission_id": offered["id"]+1, "offers": [
        {"mission": offered, "date": state["date"], "public_details": copy.deepcopy(offered["description"]),
         "minimum_rating": 0, "accept_rating": 0}]}
    return body


def password_challenge_body(body):
    body = account_change_body(body)
    body["version"] = 30
    state = body["state"]
    address = "458.615.48.651"
    next(host for host in state["hosts"] if host["address"] == address)["targetable"] = False
    state["initialized_world"] = {"roles": {"internic": address}}
    state["company_world"] = {"companies": [{"name":"Government", "mailbox":"", "public_host":"",
        "type":0, "size":0, "growth":0, "alignment":0, "mailbox_targetable":False}], "computers":[{
        "address":address, "name":"InterNIC", "company":"Government", "running":True, "externally_open":True,
        "login_difficulty":0, "cypher_difficulty":None, "high_security":None, "logs":None,
        "security":{"type":0, "speed":15, "action":3, "systems":[]},
        "records":{"next_id":1, "entries":[]}}]}
    return body


def world_capacity_body(body, count):
    body = password_challenge_body(body)
    body["version"] = 53
    state = body["state"]
    state["initialized_world"]["roles"]["gateway"] = "127.0.0.1"
    for host in state["hosts"]:host["targetable"] = False
    prototype = copy.deepcopy(state["hosts"][0])
    while len(state["hosts"]) < count:
        host = copy.deepcopy(prototype)
        host["address"] = f"capacity-{len(state['hosts'])}"
        state["hosts"].append(host)
    computers = state["company_world"]["computers"]
    prototype = copy.deepcopy(computers[0])
    known = {computer["address"] for computer in computers}
    for host in state["hosts"]:
        if host["address"] not in known:
            computer = copy.deepcopy(prototype)
            computer.update(address=host["address"], name="Capacity " + host["address"])
            computers.append(computer)
    return body


def trace_receiver_body(body):
    body = password_challenge_body(body)
    body["version"] = 31
    state = body["state"]
    address = state["company_world"]["computers"][0]["address"]
    for mission in state["missions"]:
        mission.pop("account_change")
        mission.update(type=6, target=address, links=[address], trace_hacker="PLAYER",
                       trace_receiver="Captured Élodie")
    offer = copy.deepcopy(state["missions"][0])
    offer["id"] = max(m["id"] for m in state["missions"]) + 1
    offer["trace_receiver"] = "é" * 31 + "x"
    state["mission_board"] = {"next_mission_id": offer["id"] + 1, "offers": [{
        "mission": offer, "date": state["date"], "public_details": offer["description"],
        "minimum_rating": 0, "accept_rating": 0}]}
    return body


def actor_body(body):
    body = password_challenge_body(body)
    body["version"] = 32
    state = body["state"]
    address = state["company_world"]["computers"][0]["address"]
    state["company_world"]["companies"][0]["mailbox"] = "internal@Government.net"
    state["population"] = {"next_person_id": 2, "academic_host": None, "people": [{
        "id": 1, "name": "Shared owner é", "local_host": address, "remote_host": "127.0.0.1",
        "phone": address, "age": 30, "photo": 0, "voice": 0, "targetable": False, "agent": None}]}
    state["actor_world"] = {"order": [{"kind": "mailbox", "company": "Government"},
        {"kind": "player"}, {"kind": "person", "person": 1}],
        "mailboxes": [{"company": "Government", "local_host": "128.185.0.8", "status": -(2**31)}]}
    return body


def administrator_body(body):
    body = actor_body(body)
    body["version"] = 33
    companies = body["state"]["company_world"]["companies"]
    companies[0]["administrator"] = "Unresolved administrator é"
    for name, admin in [("Other company", ""), ("Unlisted company", "Unlisted"), ("Unknown company", None)]:
        value = dict(companies[0], name=name, mailbox="", public_host="")
        value.pop("administrator")
        if admin is not None:
            value["administrator"] = admin
        companies.append(value)
    return body


def seizure_body(body):
    body = administrator_body(body)
    body["version"] = 36
    state = body["state"]
    reason = copy.deepcopy(state["missions"][0]["description"])
    state["gateway"].update(instance_id=0, proximity=-(2**31))
    payload = dict(name="Unresolved captured person é", gateway_id=2**31-1, reason=reason)
    wrapped = {**copy.deepcopy(payload), "wrapped_date": state["date"]+20}
    state["loan_interest_next"] = None
    state["world_schedule"] = {"next_sequence": 5, "events": [
        dict(kind="gateway-seizure-warning", date=state["date"]+10, sequence=3, seizure=copy.deepcopy(wrapped)),
        dict(kind="gateway-seizure", date=state["date"]+20, sequence=2, seizure=payload),
        dict(kind="gateway-seizure-warning", date=state["date"]+20, sequence=4, seizure=copy.deepcopy(wrapped)),
        dict(kind="loan-interest", date=state["date"]+100, sequence=1)]}
    state["obituary"] = dict(handle="Captured previous handle é", date=state["date"]-1, reason=copy.deepcopy(reason),
        money=25000001, uplink=-(2**31), neuromancer=2**31-1, special_missions=-(2**31), lives_ruined=-3,
        systems_destroyed=0, high_security_hacks=19, score=2**31-1, demo=False, warez=True)
    return body


def progress_body(body):
    body = seizure_body(body)
    body["version"] = 37
    body["state"]["progress"] = dict(lives_ruined=-(2**31), systems_destroyed=2**31-1, special_missions=-65536)
    return body


def gateway_value_body(body):
    body = progress_body(body)
    body["version"] = 38
    body["state"]["gateway"]["definition_value"] = -(2**31)
    return body


def legal_news_body(body):
    body = account_change_body(body)
    body["version"] = 46
    state = body["state"]
    reason = copy.deepcopy(state["missions"][0]["description"])
    state["loan_interest_next"] = None
    state["world_schedule"] = {"next_sequence": 7, "events": [
        dict(kind="arrest-warning", date=state["date"]+4, sequence=2,
             legal=dict(name="Saved person é", reason=copy.deepcopy(reason), address="missing-host", wrapped_date=state["date"]+9)),
        dict(kind="shot-by-feds-warning", date=state["date"]+4, sequence=4,
             legal=dict(name="PLAYER", reason=copy.deepcopy(reason), wrapped_date=state["date"]+5)),
        dict(kind="shot-by-feds", date=state["date"]+5, sequence=5,
             legal=dict(name="PLAYER", reason=copy.deepcopy(reason))),
        dict(kind="arrest", date=state["date"]+9, sequence=3,
             legal=dict(name="Different captured person", reason=copy.deepcopy(reason), address=None)),
        dict(kind="arrest", date=state["date"]+10, sequence=6,
             legal=dict(name="No warning", reason=copy.deepcopy(reason), address="")),
        dict(kind="loan-interest", date=state["date"]+100, sequence=1)]}
    state["news"] = [
        dict(date=state["date"]+1, type=2, data1="Saved person é", data2=" ",
             headline="Literal é", details=copy.deepcopy(reason)),
        dict(date=1, type=-(2**31), data1="", data2="missing-host", headline=copy.deepcopy(reason), details=""),
        dict(date=state["date"]-1, type=2**31-1, data1="x"*127, data2="", headline="", details=None)]
    return body


def custom(root, state_schema=None, mission_fixture=False):
    manifest = fixture.pack(root, custom_values=True)
    manifest["requires"].append("messageformat-v1")
    manifest["behaviors"]["initialize"]["state_schema"] = state_schema
    if mission_fixture:
        manifest["requires"].append("mission-contributions-v1")
        manifest["missions"] = {"relay": "initialize"}
    write_json(root / "manifest.json", manifest)
    for locale in ["en", "fr"]:
        path = root / f"locales/{locale}.json"
        catalog = json.loads(path.read_text(encoding="utf-8"))
        catalog["messages"]["typed"] = {
            "format": "icu-mf1",
            "text": "{count,number,::precision-integer group-off} / {ratio,number} / {label}",
            "arguments": {"count": "integer", "ratio": "number", "label": "string"},
        }
        catalog["messages"]["record.details"] = {
            "format": "icu-mf1", "text": "Record change. Reply to {contact}.",
            "arguments": {"contact": "string"},
        }
        write_json(path, catalog)


def current_account_body(body):
    body = account_change_body(body)
    body['version'] = 50
    state = body['state']
    catalog = dict(date=state['date'], source='unknown', owner='Agent', type=1, suspicious=0,
                   description=copy.deepcopy(state['missions'][0]['description']))
    raw = dict(date=2**32-1, source='23-byte-source-address!', owner='Captured owner é', type=7,
               suspicious=-(2**31), data=['', None, 'Captured payer'])
    visible = copy.deepcopy(raw); visible['data'] = ['visible counterpart', '500', None]
    state['account']['logs'] = [catalog, dict(visible=visible, original=raw),
        dict(visible=None, original=copy.deepcopy(raw)), dict(visible=None, original=None)]
    return body


class SessionRecord(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite records ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.profiles = self.root / "profiles"
        self.profiles.mkdir()
        self.mask = self.root / "mask.tif"
        image, profiles, output = fixture.initial_fixture(create_world=True)
        self.mask.write_bytes(image)
        for name, data in profiles:
            (self.profiles / name).write_bytes(data)
        self.profile = json.loads((self.profiles / "Agent.tmp").read_bytes()[8:-4])
        self.output = json.loads(output)
        self.body = starting_body(self.output, self.profile)
        self.path = self.root / "private.state0"

    def restore(self, *, body=None, raw=None, packs=None, locale="en", error=None):
        self.path.write_bytes(
            record(self.body if body is None else body) if raw is None else raw
        )
        paths = [self.path, *self.profiles.iterdir()]
        before = {p: p.read_bytes() for p in paths}
        result = subprocess.run(
            [
                str(PROBE),
                "--restore",
                str(self.path),
                str(self.profiles),
                "Agent",
                str(DATA),
                *map(str, packs or [BASE]),
                "--locale",
                locale,
            ],
            encoding="utf-8",
            capture_output=True,
            check=False,
            timeout=25,
        )
        self.assertNotIn(fixture.SECRET, result.stdout + result.stderr)
        self.assertEqual({p: p.read_bytes() for p in paths}, before)
        self.assertEqual(set(self.profiles.iterdir()), set(paths[1:]))
        if error:
            self.assertEqual(result.returncode, 1, result.stdout)
            self.assertEqual(result.stdout, "")
            self.assertIn(error, result.stderr)
            return None
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        restored = json.loads(result.stdout)
        if (self.body if body is None else body)["version"] < 21 and raw is None:
            self.assertIsNone(restored["criminal"])
        return restored

    def test_daily_phase_wire_preserves_unknown_disabled_and_exact_cursor(self):
        body = account_change_body(self.body)
        body["version"] = 48
        state = body["state"]
        state["loan_interest_next"] = None
        state["world_schedule"] = {"next_sequence": 2, "events": [
            dict(kind="loan-interest", date=state["date"]+100, sequence=1)]}
        self.assertNotIn("mission_due", self.restore(body=body))
        old = copy.deepcopy(body); old["version"] = 47
        self.assertNotIn("mission_due", self.restore(body=old))
        state["world_schedule"]["mission_due_enabled"] = False
        self.assertEqual(self.restore(body=body)["mission_due"], dict(enabled=False, event=None))
        for date in [1, state["date"]-1, state["date"], state["date"]+100, 2**32-1]:
            enabled = copy.deepcopy(body)
            queue = enabled["state"]["world_schedule"]
            queue.update(mission_due_enabled=True, next_sequence=3)
            event = dict(kind="mission-due-check", date=date, sequence=2)
            queue["events"].append(event)
            queue["events"].sort(key=lambda item: (item["date"], item["sequence"]))
            loaded = self.restore(body=enabled)
            self.assertEqual(loaded["mission_due"], dict(enabled=True, event=dict(date=date, sequence=2)))
            self.assertEqual(loaded["random_state"], state["random_state"])
            self.assertEqual(loaded["date"], state["date"])
        for flag in [None, 0, 1, 1.0, "true", [], {}, True]:
            invalid = copy.deepcopy(body)
            invalid["state"]["world_schedule"]["mission_due_enabled"] = flag
            self.restore(body=invalid, error="invalid-fields")
        for version in [11, 19, 47]:
            invalid = copy.deepcopy(body); invalid["version"] = version
            self.restore(body=invalid, error="invalid-fields")
        for flag in [None, False]:
            invalid = copy.deepcopy(enabled)
            if flag is None: del invalid["state"]["world_schedule"]["mission_due_enabled"]
            else: invalid["state"]["world_schedule"]["mission_due_enabled"] = flag
            self.restore(body=invalid, error="invalid-fields")
        invalid = copy.deepcopy(enabled); invalid["version"] = 47
        del invalid["state"]["world_schedule"]["mission_due_enabled"]
        self.restore(body=invalid, error="invalid-fields")
        paired = copy.deepcopy(enabled)
        queue = paired["state"]["world_schedule"]
        queue["events"].append(dict(kind="mission-due-check", date=2**32-1, sequence=3))
        queue["next_sequence"] = 4
        first = dict(date=2**32-1, sequence=2)
        second = dict(date=2**32-1, sequence=3)
        self.assertEqual(self.restore(body=paired)["mission_due"], dict(enabled=True, event=first, events=[first, second]))
        for key in ["agent", "legal", "seizure", "extra"]:
            invalid = copy.deepcopy(enabled)
            invalid["state"]["world_schedule"]["events"][-1][key] = None
            self.restore(body=invalid, error="invalid-fields")

    def test_hardware_schedule_requires_a_valid_body_64_payload(self):
        body = account_change_body(self.body)
        body["version"] = 64
        state = body["state"]
        state["loan_interest_next"] = None
        hardware = dict(category="memory", amount=8, price=3000)
        warning = dict(kind="hardware-warning", date=state["date"] + 10, sequence=1, hardware=hardware.copy())
        install = dict(kind="hardware-install", date=state["date"] + 20, sequence=2, hardware=hardware.copy())
        interest = dict(kind="loan-interest", date=state["date"] + 100, sequence=3)
        state["world_schedule"] = dict(next_sequence=4, events=[warning, install, interest])
        loaded = self.restore(body=body)
        self.assertEqual(loaded["date"], state["date"])
        combined = world_capacity_body(self.body, 4)
        combined["version"] = 64
        router = combined["state"]["company_world"]["computers"][-1]
        router["security"]["type"] = 0x40
        router["layout"] = "lan-router"
        combined["state"]["loan_interest_next"] = None
        combined["state"]["world_schedule"] = copy.deepcopy(state["world_schedule"])
        self.restore(body=combined)

        old = copy.deepcopy(body)
        old["version"] = 63
        self.restore(body=old, error="invalid-fields")
        for key, value in [("category", "invalid"), ("amount", 0), ("amount", 65537), ("price", -1), ("price", 1.0)]:
            invalid = copy.deepcopy(body)
            invalid["state"]["world_schedule"]["events"][0]["hardware"][key] = value
            self.restore(body=invalid, error="invalid-fields")
        security = copy.deepcopy(body)
        for event in security["state"]["world_schedule"]["events"][:2]:
            event["hardware"].update(category="security", amount=1)
        security["version"] = 116
        self.restore(body=security, error="invalid-fields")
        security["version"] = 117
        self.restore(body=security)
        del warning["hardware"]
        self.restore(body=body, error="invalid-fields")

    def test_all_file_theft_wire_retains_unknown_and_raw_objectives(self):
        body = all_file_theft_body(self.body)
        loaded = self.restore(body=body)
        self.assertEqual(loaded["missions"][0]["all_file_theft"], body["state"]["missions"][0]["all_file_theft"])
        for key, value in [("delivery", ""), ("delivery", "missing"), ("delivery", "x"*64),
                           ("category", "é"*32), ("category", None), ("file_count", 1.0),
                           ("file_count", 2**31), ("total_size", -(2**31)-1), ("total_size", True)]:
            invalid = copy.deepcopy(body)
            invalid["state"]["missions"][0]["all_file_theft"][key] = value
            self.restore(body=invalid, error="invalid-fields")
        for key in ["delivery", "file_count", "total_size", "category"]:
            invalid = copy.deepcopy(body)
            del invalid["state"]["missions"][0]["all_file_theft"][key]
            self.restore(body=invalid, error="invalid-fields")
        for version in [48,47,13,1]:
            invalid = copy.deepcopy(body); invalid["version"] = version
            self.restore(body=invalid, error="invalid-fields")
        for kind in [2,3,4,6,7,20]:
            invalid = copy.deepcopy(body); invalid["state"]["missions"][0]["type"] = kind
            self.restore(body=invalid, error="invalid-fields")
        for mission in [*body["state"]["missions"], body["state"]["mission_board"]["offers"][0]["mission"]]:
            del mission["all_file_theft"]
        for version in [48,49]:
            body["version"] = version
            self.assertNotIn("all_file_theft", self.restore(body=body)["missions"][0])

    def test_all_deletion_category_retains_raw_or_unknown_history(self):
        body = all_file_theft_body(self.body)
        body["version"] = 55
        owners = [*body["state"]["missions"], body["state"]["mission_board"]["offers"][0]["mission"]]
        for mission in owners:
            del mission["all_file_theft"]
            mission.update(type=2, all_deletion_category="Unknown category é")
        owners[-1]["all_deletion_category"] = ""
        loaded = self.restore(body=body)
        self.assertEqual(loaded["missions"][0]["all_deletion_category"], "Unknown category é")
        for value in [None, 1, True, [], {}, "x"*64, "é"*32, "x\0y"]:
            invalid = copy.deepcopy(body)
            invalid["state"]["missions"][0]["all_deletion_category"] = value
            self.restore(body=invalid, error="invalid-fields")
        for version in [54,49,48]:
            invalid = copy.deepcopy(body); invalid["version"] = version
            self.restore(body=invalid, error="invalid-fields")
        for kind in [1,3,4,6,7,20]:
            invalid = copy.deepcopy(body); invalid["state"]["missions"][0]["type"] = kind
            self.restore(body=invalid, error="invalid-fields")
        invalid = copy.deepcopy(body); invalid["state"]["missions"][0]["data"] = "Named file"
        self.restore(body=invalid, error="invalid-fields")
        for mission in owners: del mission["all_deletion_category"]
        for version in [54,55]:
            body["version"] = version
            self.assertNotIn("all_deletion_category", self.restore(body=body)["missions"][0])

    def test_fine_wire_preserves_captured_facts_and_rejects_mixed_shapes(self):
        body = fine_body(self.body)
        loaded = self.restore(body=body)
        expected = body["state"]["missions"][0]["fine"]
        observed = loaded["missions"][0]["fine"]
        self.assertEqual({k:v for k,v in observed.items() if k != "offence"},
                         {k:v for k,v in expected.items() if k != "offence"})
        self.assertEqual(observed["offence"]["rendered"], loaded["missions"][0]["description"]["rendered"])
        for key, value in [("amount", 1.0), ("amount", 2**31), ("due_date", 0), ("due_date", -1),
                           ("due_date", 2**32), ("due_date", "1"), ("payer", ""), ("payer", "é"*32)]:
            invalid = copy.deepcopy(body)
            invalid["state"]["missions"][0]["fine"][key] = value
            self.restore(body=invalid, error="invalid-fields")
        for key in ["destination", "payer", "amount", "due_date", "offence"]:
            invalid = copy.deepcopy(body)
            del invalid["state"]["missions"][0]["fine"][key]
            self.restore(body=invalid, error="invalid-fields")
        for kind in [1, 2, 3, 4, 6, 7]:
            invalid = copy.deepcopy(body)
            invalid["state"]["missions"][0]["type"] = kind
            self.restore(body=invalid, error="invalid-fields")
        invalid = copy.deepcopy(body); invalid["version"] = 46
        self.restore(body=invalid, error="invalid-fields")

    def test_legal_news_wire_preserves_payloads_text_and_unknown_history(self):
        body = legal_news_body(self.body)
        loaded = self.restore(body=body)
        expected = copy.deepcopy(body["state"]["news"])
        expected[0]["details"] = loaded["missions"][0]["description"]
        expected[1]["headline"] = loaded["missions"][0]["description"]
        self.assertEqual(loaded["news"], expected)
        events = loaded["legal_events"]
        self.assertEqual([event["kind"] for event in events],
                         ["arrest-warning", "shot-by-feds-warning", "shot-by-feds", "arrest", "arrest"])
        self.assertEqual(events[0]["legal"]["address"], "missing-host")
        self.assertIsNone(events[3]["legal"]["address"])
        self.assertEqual(events[4]["legal"]["address"], "")
        self.assertNotIn("address", events[1]["legal"])
        self.assertEqual(loaded["random_state"], body["state"]["random_state"])
        for value in (None, []):
            changed = copy.deepcopy(body)
            changed["state"]["news"] = value
            result = self.restore(body=changed)
            if value is None: self.assertNotIn("news", result)
            else: self.assertEqual(result["news"], [])
        for key, value in (("details", []), ("headline", None), ("data1", "x"*128), ("type", 2**31)):
            invalid = copy.deepcopy(body)
            invalid["state"]["news"][0][key] = value
            self.restore(body=invalid, error="invalid-fields")
        invalid = copy.deepcopy(body)
        invalid["state"]["world_schedule"]["events"][1]["legal"]["address"] = None
        self.restore(body=invalid, error="invalid-fields")
        old = copy.deepcopy(body)
        old["version"] = 45
        self.restore(body=old, error="invalid-fields")
        old["state"].pop("news")
        self.restore(body=old, error="invalid-fields")
        old["state"]["world_schedule"]["events"] = old["state"]["world_schedule"]["events"][-1:]
        self.assertNotIn("news", self.restore(body=old))

    def test_gateway_definition_value_is_captured_without_resource_or_rule_lookup(self):
        body = gateway_value_body(self.body)
        for value in (-(2**31), -1, 0, 1, 2**31-1):
            body["state"]["gateway"]["definition_value"] = value
            self.assertEqual(self.restore(body=body)["gateway"]["definition_value"], value)
        for value in (False, 0.0, "0", [], {}, -(2**31)-1, 2**31):
            invalid = copy.deepcopy(body)
            invalid["state"]["gateway"]["definition_value"] = value
            self.restore(body=invalid, error="invalid-fields")
        for value in (None, 0):
            invalid = copy.deepcopy(body)
            invalid["version"] = 37
            invalid["state"]["gateway"]["definition_value"] = value
            self.restore(body=invalid, error="invalid-fields")
        body["state"]["gateway"]["definition_value"] = None
        self.assertNotIn("definition_value", self.restore(body=body)["gateway"])
        body["state"]["gateway"].pop("definition_value")
        body["version"] = 37
        self.assertNotIn("definition_value", self.restore(body=body)["gateway"])

    def test_inspection_reports_extended_objectives_with_the_legacy_projection(self):
        body = account_change_body(self.body)
        body["version"] = 128
        body["state"]["progress"] = dict(lives_ruined=11, systems_destroyed=22, completed_objectives=[31, 4096])
        self.assertEqual(self.restore(body=body)["progress"], dict(lives_ruined=11, systems_destroyed=22,
                         special_missions=-(2**31), completed_objectives=[31, 4096]))

    def test_current_progress_is_raw_and_independent_of_terminal_results(self):
        body = progress_body(self.body)
        loaded = self.restore(body=body)
        self.assertEqual(loaded["progress"], body["state"]["progress"])
        changed = copy.deepcopy(body)
        changed["state"]["progress"] = dict(lives_ruined=11, systems_destroyed=22, special_missions=33)
        self.assertEqual(self.restore(body=changed)["obituary"], loaded["obituary"])
        for key in ("lives_ruined", "systems_destroyed", "special_missions"):
            for value in (None, False, 0.0, "0", -(2**31)-1, 2**31):
                invalid = copy.deepcopy(body)
                invalid["state"]["progress"][key] = value
                self.restore(body=invalid, error="invalid-fields")
            invalid = copy.deepcopy(body)
            invalid["state"]["progress"].pop(key)
            self.restore(body=invalid, error="invalid-fields")
        invalid = copy.deepcopy(body)
        invalid["state"]["progress"]["extra"] = 0
        self.restore(body=invalid, error="invalid-fields")
        for value in (None, body["state"]["progress"]):
            invalid = copy.deepcopy(body)
            invalid["version"] = 36
            invalid["state"]["progress"] = value
            self.restore(body=invalid, error="invalid-fields")
        empty = copy.deepcopy(body)
        empty["state"]["progress"] = None
        self.assertNotIn("progress", self.restore(body=empty))
        empty["state"].pop("progress")
        empty["version"] = 36
        self.assertNotIn("progress", self.restore(body=empty))

    def test_seizure_payloads_proximity_and_terminal_snapshot(self):
        body = seizure_body(self.body)
        loaded = self.restore(body=body)
        expected = copy.deepcopy(body["state"]["obituary"])
        expected["reason"] = loaded["missions"][0]["description"]
        self.assertEqual(loaded["obituary"], expected)
        self.assertEqual(loaded["gateway"]["proximity"], -(2**31))
        changed = copy.deepcopy(body)
        changed["state"]["date"] += 10
        changed["state"]["account"]["balance"] = 7
        changed["state"]["ratings"]["uplink"] = 4
        self.assertEqual(self.restore(body=changed)["obituary"], expected)
        for key in ("money", "uplink", "neuromancer", "special_missions", "lives_ruined", "systems_destroyed", "high_security_hacks", "score"):
            for value in (False, 0.0, "0", None, -(2**31)-1, 2**31):
                invalid = copy.deepcopy(body)
                invalid["state"]["obituary"][key] = value
                self.restore(body=invalid, error="invalid-fields")
        for path, value in [("date", 0), ("date", -1), ("handle", ""), ("handle", "é"*64), ("demo", 1), ("warez", None)]:
            invalid = copy.deepcopy(body)
            invalid["state"]["obituary"][path] = value
            self.restore(body=invalid, error="invalid-fields")
        for version in (35, 34):
            invalid = copy.deepcopy(body)
            invalid["version"] = version
            invalid["state"].pop("obituary")
            invalid["state"]["gateway"].pop("proximity")
            self.restore(body=invalid, error="invalid-fields")
        for item in ({}, None):
            invalid = copy.deepcopy(body)
            invalid["state"]["world_schedule"]["events"][0]["seizure"] = item
            self.restore(body=invalid, error="invalid-fields")
        empty = administrator_body(self.body)
        empty["version"] = 36
        empty["state"].update(obituary=None)
        empty["state"]["gateway"]["proximity"] = None
        unknown = self.restore(body=empty)
        self.assertNotIn("obituary", unknown)
        self.assertNotIn("proximity", unknown["gateway"])
        for key in ("obituary", "proximity"):
            older = copy.deepcopy(empty)
            older["version"] = 35
            if key == "obituary": older["state"]["gateway"].pop("proximity")
            else: older["state"].pop("obituary")
            self.restore(body=older, error="invalid-fields")

    def test_person_name_pools_wire_and_older_body_boundaries(self):
        body = administrator_body(self.body)
        body["version"] = 35
        unknown = self.restore(body=body)
        pools = {"forenames": "Ada\nZoë", "surnames": "Smith\tJones", "aliases": "Alias Alias"}
        for value in (None, dict.fromkeys(pools, ""), pools,
                      {**pools, "surnames": "x" * 65534 + "é"}):
            known = copy.deepcopy(body)
            known["state"]["person_names"] = value
            self.assertEqual(self.restore(body=known), unknown)
        for value in (False, 0, "names", [], {}, {**pools, "extra": "value"}):
            invalid = copy.deepcopy(body)
            invalid["state"]["person_names"] = value
            self.restore(body=invalid, error="invalid-fields")
        for key in pools:
            invalid = copy.deepcopy(body)
            invalid["state"]["person_names"] = {k: v for k, v in pools.items() if k != key}
            self.restore(body=invalid, error="invalid-fields")
            for value in (None, False, 0, [], {}, "x" * 65535 + "é", "x\0y"):
                invalid["state"]["person_names"] = {**pools, key: value}
                self.restore(body=invalid, error="invalid-fields")
        invalid["state"]["person_names"] = {**pools, "forenames": "invalid-utf8-marker"}
        self.restore(raw=record(invalid, json.dumps(invalid).encode().replace(b"invalid-utf8-marker", b"\xff")),
                     error="invalid-fields")
        for older in (copy.deepcopy(self.body), version7(self.body), administrator_body(self.body),
                      {**body, "version": 34}):
            self.restore(body=older)
            for value in (None, pools):
                older["state"]["person_names"] = value
                self.restore(body=older, error="invalid-fields")

    def test_legacy_gateway_key_requires_canonical_bytes_and_version(self):
        legacy_name = b"Gateway \xe9  "
        body = account_change_body(self.body)
        body["state"]["missions"] = []
        body["version"] = 145
        gateway = body["state"]["gateway"]
        gateway["definition"] = list(legacy_name)
        restored = self.restore(body=body)["gateway"]
        self.assertEqual(restored["definition"], "Gateway é  ")
        self.assertEqual(restored["definition_bytes"], list(legacy_name))
        body["version"] = 144
        self.restore(body=body, error="invalid-fields")
        body["version"] = 145
        for invalid in ([], [233] * 128, [0, 233], [-1], [256], [233.0], [True], [65], [195, 169]):
            with self.subTest(invalid=invalid):
                gateway["definition"] = invalid
                self.restore(body=body, error="invalid-fields")

    def test_gateway_instance_id_wire_and_older_body_boundaries(self):
        body = administrator_body(self.body)
        body["version"] = 34
        unknown = self.restore(body=body)
        self.assertNotIn("instance_id", unknown["gateway"])
        for value in (None, -(2**31), -1, 0, 1, 2**31-1):
            with self.subTest(value=value):
                known = copy.deepcopy(body)
                known["state"]["gateway"]["instance_id"] = value
                expected = copy.deepcopy(unknown)
                if value is not None:
                    expected["gateway"]["instance_id"] = value
                self.assertEqual(self.restore(body=known), expected)
        for value in (False, True, 0.0, "0", [], {}, -(2**31)-1, 2**31):
            with self.subTest(malformed=value):
                invalid = copy.deepcopy(body)
                invalid["state"]["gateway"]["instance_id"] = value
                self.restore(body=invalid, error="invalid-fields")
        for older in (copy.deepcopy(self.body), version7(self.body), administrator_body(self.body)):
            self.assertNotIn("instance_id", self.restore(body=older)["gateway"])
            for value in (None, 0):
                older["state"]["gateway"]["instance_id"] = value
                self.restore(body=older, error="invalid-fields")

    def test_company_administrator_wire_and_body_32_boundary(self):
        body = administrator_body(self.body)
        original = self.restore(body=body)
        company = body["state"]["company_world"]["companies"][0]
        for name in [None, "", "Unlisted", "Unresolved administrator é", "x" * 125 + "é"]:
            company["administrator"] = name
            self.assertEqual(self.restore(body=body), original)
        for value in [False, 0, 1.0, [], {}, "x" * 128, "x" * 126 + "é", "bad\x00name"]:
            company["administrator"] = value
            self.restore(body=body, error="invalid-fields")
        for entry in body["state"]["company_world"]["companies"]:
            entry.pop("administrator", None)
        body["version"] = 32
        self.assertEqual(self.restore(body=body), original)
        for value in [None, "Unlisted"]:
            company["administrator"] = value
            self.restore(body=body, error="invalid-fields")

    def test_canonical_actor_wire_and_older_body_boundaries(self):
        body = actor_body(self.body)
        original = self.restore(body=body)
        for key, value in (("local_host", None), ("status", None)):
            changed = copy.deepcopy(body)
            changed["state"]["actor_world"]["mailboxes"][0][key] = value
            self.assertEqual(self.restore(body=changed), original)
        for path, value in (("/version", 31), ("/state/actor_world", []),
            ("/state/actor_world/order", []), ("/state/actor_world/order/0/company", "missing"),
            ("/state/actor_world/order/1/person", 1), ("/state/actor_world/order/2/person", 1.0),
            ("/state/actor_world/order/2/person", 0), ("/state/actor_world/order/2/person", 2),
            ("/state/actor_world/mailboxes/0/local_host", "missing"),
            ("/state/actor_world/mailboxes/0/status", True), ("/state/actor_world/mailboxes/0/status", 2**31)):
            invalid = copy.deepcopy(body)
            target = invalid
            keys = path.strip("/").split("/")
            for key in keys[:-1]:
                target = target[int(key)] if isinstance(target, list) else target[key]
            target[keys[-1]] = value
            self.restore(body=invalid, error="invalid-fields")
        older = copy.deepcopy(body)
        older["version"] = 31
        older["state"].pop("actor_world")
        self.assertEqual(self.restore(body=older), original)

    def test_captured_trace_receivers_and_older_body_boundaries(self):
        body = trace_receiver_body(self.body)
        for owner in ("player", "offer"):
            for value in (None, False, 1, [], {}, "", "x" * 64, "é" * 32, "x\0y"):
                with self.subTest(owner=owner, value=value):
                    invalid = copy.deepcopy(body)
                    state = invalid["state"]
                    mission = state["missions"][0] if owner == "player" else state["mission_board"]["offers"][0]["mission"]
                    mission["trace_receiver"] = value
                    self.restore(body=invalid, error="invalid-fields")
        for version in range(27, 31):
            older = copy.deepcopy(body)
            older["version"] = version
            self.restore(body=older, error="invalid-fields")
            older["state"]["missions"][0].pop("trace_receiver")
            older["state"]["mission_board"]["offers"][0]["mission"].pop("trace_receiver")
            self.assertEqual(self.restore(body=older), self.restore(body=body))

    def test_known_empty_trace_receivers_and_body_59_boundary(self):
        body = trace_receiver_body(self.body)
        body["version"] = 59
        original = self.restore(body=body)
        for owner in ("player", "offer"):
            known = copy.deepcopy(body)
            mission = (known["state"]["missions"][0] if owner == "player" else
                       known["state"]["mission_board"]["offers"][0]["mission"])
            mission["trace_receiver"] = ""
            self.assertEqual(self.restore(body=known), original)
            for version in (31, 58):
                with self.subTest(owner=owner, version=version):
                    older = copy.deepcopy(known)
                    older["version"] = version
                    self.restore(body=older, error="invalid-fields")
            mission.pop("trace_receiver")
            self.assertEqual(self.restore(body=known), original)

    def test_world_host_capacity_and_body_52_boundary(self):
        largest = world_capacity_body(self.body, 512)
        self.restore(body=largest)
        older = copy.deepcopy(largest)
        older["version"] = 52
        self.restore(body=older, error="invalid-fields")
        for version in [52, 53]:
            boundary = world_capacity_body(self.body, 256)
            boundary["version"] = version
            self.restore(body=boundary)
        self.restore(body=world_capacity_body(self.body, 513), error="invalid-fields")

    def test_file_server_layout_and_body_51_boundary(self):
        body = password_challenge_body(self.body)
        body["version"] = 52
        target = body["state"]["company_world"]["computers"][0]
        unknown = self.restore(body=body)
        target["layout"] = "file-server"
        self.assertEqual(self.restore(body=body), unknown)
        for value in [None, False, 0, 1, [], {}, "", "File Server", "file-server\0", "unknown"]:
            target["layout"] = value
            self.restore(body=body, error="invalid-fields")
        target["layout"] = "file-server"
        body["version"] = 51
        self.restore(body=body, error="invalid-fields")
        del target["layout"]
        self.assertEqual(self.restore(body=body), unknown)

    def test_lan_router_layout_requires_body_63_and_exact_type(self):
        body = world_capacity_body(self.body, 4)
        body["version"] = 63
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        self.restore(body=body)
        target["security"]["type"] = 0x44
        self.restore(body=body, error="invalid-fields")
        target["security"]["type"] = 0x40
        body["version"] = 62
        self.restore(body=body, error="invalid-fields")
        del target["layout"]
        self.restore(body=body)

    def test_access_terminal_layout_requires_body_78_and_untargetable_type_zero(self):
        body = world_capacity_body(self.body, 6)
        body["version"] = 78
        state = body["state"]
        first, last = state["company_world"]["computers"][-2:]
        for terminal in (first, last):
            terminal.update(layout="access-terminal", name="Fixture Access Terminal")
            terminal["security"]["type"] = 0
        self.restore(body=body)
        body["version"] = 77
        self.restore(body=body, error="invalid-fields")
        body["version"] = 78
        last["security"]["type"] = 1
        self.restore(body=body, error="invalid-fields")
        last["security"]["type"] = 0
        next(host for host in state["hosts"] if host["address"] == last["address"])["targetable"] = True
        self.restore(body=body, error="invalid-fields")

    def test_company_stock_wire_and_body_82_boundary(self):
        body = world_capacity_body(self.body, 4)
        body["version"] = 83
        original = self.restore(body=body)
        company = body["state"]["company_world"]["companies"][0]
        prices = [-(2**31), 2**31 - 1, -1, 0, *range(8)]
        company["stock"] = {"month": 11, "prices": prices}
        self.assertEqual(self.restore(body=body), original)
        body["version"] = 82
        self.restore(body=body, error="invalid-fields")
        body["version"] = 83
        for invalid in (None, {"month": 12, "prices": prices}, {"month": -1, "prices": prices},
                        {"month": True, "prices": prices}, {"month": 1, "prices": prices[:-1]},
                        {"month": 1, "prices": prices + [0]}, {"month": 1, "prices": [2**31, *prices[1:]]}):
            with self.subTest(invalid=invalid):
                company["stock"] = invalid
                self.restore(body=body, error="invalid-fields")

    def test_lan_log_server_requires_body_79_and_its_own_password(self):
        body = world_capacity_body(self.body, 4)
        body["version"] = 79
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        node = {"id": 5, "kind": "log-server", "x": 80, "y": 20, "visibility": 2,
                "log_server_password": {"password": "fixture-log-code", "difficulty": 300}}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}, node,
        ], "links": [{"from": 2, "to": 5, "visibility": 3}]}
        self.restore(body=body)
        body["version"] = 78
        self.restore(body=body, error="invalid-fields")
        body["version"] = 79
        node["log_server_password"]["difficulty"] = 200
        self.restore(body=body, error="invalid-fields")
        del node["log_server_password"]
        self.restore(body=body, error="invalid-fields")

    def test_lan_status_nodes_require_body_80_and_fax_note_scope(self):
        body = world_capacity_body(self.body, 4)
        body["version"] = 80
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        note = {"behavior": "hacker-elite:world.lan",
                "key": "hacker-elite:public-service.lan-router.fax-printer.body",
                "arguments": {}, "references": {}}
        fax = {"id": 5, "kind": "fax-printer", "x": 80, "y": 20, "visibility": 2, "fax_note": note}
        server = {"id": 6, "kind": "session-key-server", "x": 140, "y": 20, "visibility": 2}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}, fax, server,
        ], "links": [{"from": 2, "to": 5, "visibility": 3}, {"from": 5, "to": 6, "visibility": 3}]}
        self.restore(body=body)
        body["version"] = 79
        self.restore(body=body, error="invalid-fields")
        body["version"] = 80
        server["fax_note"] = fax.pop("fax_note")
        self.restore(body=body, error="invalid-fields")
        fax["fax_note"] = server.pop("fax_note")
        note["behavior"] = "hacker-elite:world.authentication"
        self.restore(body=body, error="invalid-fields")

    def test_lan_topology_requires_body_65_and_valid_captured_references(self):
        body = world_capacity_body(self.body, 4)
        body["version"] = 65
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        topology = {"nodes": [
            {"id": 2, "kind": "router", "x": -20, "y": 10, "visibility": 0},
            {"id": 9, "kind": "hub", "x": 80, "y": 10, "visibility": 2},
        ], "links": [{"from": 2, "to": 9, "visibility": 3}]}
        target["lan_topology"] = topology
        self.restore(body=body)
        for nodes, links in [
            (topology["nodes"][1:], []),
            (list(reversed(topology["nodes"])), topology["links"]),
            (topology["nodes"] + [topology["nodes"][-1]], topology["links"]),
            (topology["nodes"], [{"from": 2, "to": 8, "visibility": 3}]),
            (topology["nodes"], [{"from": 2, "to": 9, "visibility": 4}]),
            (topology["nodes"], topology["links"] + [{"from": 9, "to": 2, "visibility": 2}]),
        ]:
            target["lan_topology"] = {"nodes": nodes, "links": links}
            self.restore(body=body, error="invalid-fields")
        target["lan_topology"] = topology
        body["version"] = 64
        self.restore(body=body, error="invalid-fields")
        body["version"] = 65
        del target["layout"]
        self.restore(body=body, error="invalid-fields")

    def test_lan_link_anchors_require_body_85_and_normalized_binary32_offsets(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        anchors = {"from": [0.75, 0.0], "to": [0.0, 1.0]}
        link = {"from": 2, "to": 9, "visibility": 3, "anchors": anchors}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": -20, "y": 10, "visibility": 2},
            {"id": 9, "kind": "hub", "x": 80, "y": 10, "visibility": 2},
        ], "links": [link]}
        body["version"] = 85
        self.restore(body=body)
        body["version"] = 84
        self.restore(body=body, error="invalid-fields")
        body["version"] = 85
        for invalid in (None, {"from": [0, 1]}, dict(anchors, extra=0),
                        dict(anchors, **{"from": [1.25, 0]}), dict(anchors, to=[1, -0.25]),
                        dict(anchors, to=[0.1, 0]), dict(anchors, to=[0, 0, 0]), dict(anchors, to=[0, "1"])):
            with self.subTest(anchors=invalid):
                link["anchors"] = invalid
                self.restore(body=body, error="invalid-fields")

    def test_authored_lan_notes_require_body_86_and_a_terminal_or_fax(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        router = {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}
        fax = {"id": 9, "kind": "fax-printer", "x": 80, "y": 10, "visibility": 2,
               "authored_note": "Après minuit"}
        target["lan_topology"] = {"nodes": [router, fax], "links": []}
        body["version"] = 86
        self.restore(body=body)
        body["version"] = 85
        self.restore(body=body, error="invalid-fields")
        body["version"] = 86
        for invalid in (None, "", "é" * 2049):
            fax["authored_note"] = invalid
            self.restore(body=body, error="invalid-fields")
        del fax["authored_note"]
        router["authored_note"] = "Wrong node"
        self.restore(body=body, error="invalid-fields")

    def test_body_87_allows_authored_notes_on_additional_status_pages(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        router = {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2,
                  "authored_note": "East yard dispatch"}
        target["lan_topology"] = {"nodes": [router], "links": []}
        body["version"] = 87
        self.restore(body=body)
        body["version"] = 86
        self.restore(body=body, error="invalid-fields")
        body["version"] = 87
        note = router.pop("authored_note")
        target["lan_topology"]["nodes"].append(dict(router, id=3, kind="session-key-server", authored_note=note))
        self.restore(body=body, error="invalid-fields")

    def test_untunable_lan_receivers_require_body_88(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        router = {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}
        receiver = {"id": 3, "kind": "radio-receiver", "x": 40, "y": 60, "visibility": 2,
                    "authored_note": "Reports arrive on the wired feed."}
        topology = {"nodes": [router, receiver], "links": [{"from": 2, "to": 3, "visibility": 3}]}
        target["lan_topology"] = topology
        body["version"] = 88
        self.restore(body=body)
        body["version"] = 87
        self.restore(body=body, error="invalid-fields")
        body["version"] = 88
        receiver["receiver_frequency"] = 1810
        self.restore(body=body, error="invalid-fields")
        del receiver["receiver_frequency"]
        topology["nodes"].append({"id": 4, "kind": "terminal", "x": 0, "y": 20, "visibility": 2,
                                  "terminal_password": {"password": "fixture", "difficulty": 75}, "terminal_radio": 3})
        self.restore(body=body, error="invalid-fields")

    def test_stock_market_role_requires_body_89_and_a_type_zero_computer(self):
        body = world_capacity_body(self.body, 4)
        world = body["state"]["company_world"]
        target = world["computers"][-1]
        target["security"]["type"] = 0
        body["state"]["initialized_world"]["roles"]["stock-market"] = target["address"]
        body["version"] = 89
        self.restore(body=body)
        body["version"] = 88
        self.restore(body=body, error="invalid-fields")
        body["version"] = 89
        target["security"]["type"] = 2
        self.restore(body=body, error="invalid-fields")

    def test_blank_and_duplicate_stock_accounts_are_scoped_to_body_90(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0
        target["records"] = {"next_id": 4, "entries": [
            {"id": 1, "fields": {"Name": "guest", "Password": "one", "Security": "10"}},
            {"id": 2, "fields": {"Name": "guest", "Password": "", "Security": "3"}},
            {"id": 3, "fields": {"Name": "", "Password": "", "Security": "3"}},
        ]}
        roles = body["state"]["initialized_world"]["roles"]
        roles["stock-market"] = target["address"]
        body["version"] = 90
        self.restore(body=body)
        body["version"] = 89
        self.restore(body=body, error="invalid-fields")
        body["version"] = 90
        del roles["stock-market"]
        self.restore(body=body, error="invalid-fields")

    def test_stock_holdings_require_body_91_and_a_unique_company(self):
        body = world_capacity_body(self.body, 4)
        company = body["state"]["company_world"]["companies"][0]["name"]
        positions = [{"company": company, "shares": 0, "paid": 0}]
        body["state"]["stock_holdings"] = positions
        body["version"] = 91
        self.restore(body=body)
        body["version"] = 90
        self.restore(body=body, error="invalid-fields")
        body["version"] = 91
        positions.append(positions[0].copy())
        self.restore(body=body, error="invalid-fields")
        positions.pop()
        positions[0]["company"] = "Missing issuer"
        self.restore(body=body, error="invalid-fields")

    def test_fixed_notices_require_body_92_and_distinct_type_zero_computers(self):
        body = world_capacity_body(self.body, 7)
        roles = body["state"]["initialized_world"]["roles"]
        sites = body["state"]["company_world"]["computers"][-3:]
        for role, site in zip(("ocp-notice", "sjgames-notice", "uplink-credits"), sites, strict=True):
            site["security"]["type"] = 0
            roles[role] = site["address"]
        body["version"] = 92
        self.restore(body=body)
        body["version"] = 91
        self.restore(body=body, error="invalid-fields")
        body["version"] = 92
        roles["ocp-notice"] = roles["sjgames-notice"]
        self.restore(body=body, error="invalid-fields")
        roles["ocp-notice"] = sites[0]["address"]
        sites[0]["security"]["type"] = 2
        self.restore(body=body, error="invalid-fields")

    def test_introversion_role_requires_body_93_and_a_standalone_challenge(self):
        body = world_capacity_body(self.body, 4)
        studio = body["state"]["company_world"]["computers"][-1]
        body["state"]["initialized_world"]["roles"]["introversion"] = studio["address"]
        studio["password_challenge"] = {"password": "captured-studio", "difficulty": 30}
        body["version"] = 93
        self.restore(body=body)
        body["version"] = 92
        self.restore(body=body, error="invalid-fields")
        body["version"] = 93
        studio.pop("password_challenge")
        self.restore(body=body, error="invalid-fields")

    def test_protovision_role_requires_body_94_and_retains_signed_difficulty(self):
        body = world_capacity_body(self.body, 4)
        games = body["state"]["company_world"]["computers"][-1]
        body["state"]["initialized_world"]["roles"]["protovision"] = games["address"]
        games["password_challenge"] = {"password": "captured-game", "difficulty": -1}
        body["version"] = 94
        self.restore(body=body)
        body["version"] = 93
        self.restore(body=body, error="invalid-fields")
        body["version"] = 94
        games["security"]["type"] = 2
        self.restore(body=body, error="invalid-fields")

    def test_personal_mail_requires_body_106_and_unique_personal_computer_ids(self):
        body = world_capacity_body(self.body, 5)
        state = body["state"]
        computer = state["company_world"]["computers"][-1]
        computer.update(layout="plot-personal", password_challenge={"password": "fixture-key", "difficulty": 30})
        computer["security"]["type"] = 16
        host = next(host for host in state["hosts"] if host["address"] == computer["address"])
        host["files"] = copy.deepcopy(state["gateway"]["files"])
        message = state["messages"][0]
        queue = [dict(computer=computer["address"], id=1, recipient="dispatch@fixture.test",
                      subject=message["subject"], body=message["body"], cancelled=False)]
        body["version"] = 106
        state["personal_mail"] = queue
        self.restore(body=body)
        body["version"] = 105
        self.restore(body=body, error="invalid-fields")
        body["version"] = 106

        queue.append(dict(queue[0], cancelled=True))
        self.restore(body=body, error="invalid-fields")
        queue[1]["id"] = 2
        for change in ({"cancelled": 1}, {"id": 0}, {"computer": "127.0.0.1"}):
            original = queue[1]
            queue[1] = dict(original, **change)
            self.restore(body=body, error="invalid-fields")
            queue[1] = original
        self.restore(body=body)

        body["version"] = 107
        for row in queue:
            row["status"] = "cancelled" if row.pop("cancelled") else "sent"
        self.restore(body=body)
        body["version"] = 106
        self.restore(body=body, error="invalid-fields")
        body["version"] = 107
        queue[0]["status"] = "unknown"
        self.restore(body=body, error="invalid-fields")
        queue[0]["status"] = "sent"
        queue[0]["cancelled"] = False
        self.restore(body=body, error="invalid-fields")

    def test_campaign_faith_version_requires_body_108(self):
        body = account_change_body(self.body)
        body["version"] = 108
        state = body["state"]
        state["plot_revelation_version"] = 0.25
        state["plot_faith_version"] = 0
        self.restore(body=body)
        body["version"] = 107
        self.restore(body=body, error="invalid-fields")
        body["version"] = 108
        for version in (None, -1, "0", 0.2, 1e39):
            state["plot_faith_version"] = version
            self.restore(body=body, error="invalid-fields")
        state["plot_faith_version"] = 2.2500002384185791015625
        self.restore(body=body)
        del state["plot_revelation_version"]
        self.restore(body=body, error="invalid-fields")

    def test_campaign_recovery_gate_requires_body_113(self):
        body = account_change_body(self.body)
        body["version"] = 113
        state = body["state"]
        state["plot_revelation_version"] = 0.25
        for gate in (False, True):
            state["plot_recovery_gate"] = gate
            self.restore(body=body)
        body["version"] = 112
        self.restore(body=body, error="invalid-fields")
        body["version"] = 113
        for gate in (None, 0, "true"):
            state["plot_recovery_gate"] = gate
            self.restore(body=body, error="invalid-fields")
        state["plot_recovery_gate"] = True
        del state["plot_revelation_version"]
        self.restore(body=body, error="invalid-fields")

    def test_campaign_victory_requires_body_112(self):
        body = account_change_body(self.body)
        body["version"] = 112
        state = body["state"]
        state["plot_revelation_version"] = 0.25
        victory = {"description": copy.deepcopy(state["messages"][0]["subject"]), "code": "FIELD-7"}
        state["plot_victory"] = victory
        self.restore(body=body)
        victory["code"] = None
        self.restore(body=body)
        body["version"] = 111
        self.restore(body=body, error="invalid-fields")
        body["version"] = 112
        for invalid in ("", [], "x" * 128):
            victory["code"] = invalid
            self.restore(body=body, error="invalid-fields")
        victory["code"] = None
        del state["plot_revelation_version"]
        self.restore(body=body, error="invalid-fields")

    def test_campaign_phase_requires_body_111(self):
        body = account_change_body(self.body)
        body["version"] = 111
        state = body["state"]
        state["plot_revelation_version"] = 0.25
        for act, scene in ((0, 0), (7, 4)):
            state["plot_phase"] = {"act": act, "scene": scene}
            self.restore(body=body)
        body["version"] = 110
        self.restore(body=body, error="invalid-fields")
        body["version"] = 111
        for invalid in (None, {"act": 0, "scene": 1}, {"act": 1, "scene": 0},
                        {"act": -1, "scene": 2}, {"act": 1}):
            state["plot_phase"] = invalid
            self.restore(body=body, error="invalid-fields")
        state["plot_phase"] = {"act": 7, "scene": 4}
        del state["plot_revelation_version"]
        self.restore(body=body, error="invalid-fields")

    def test_campaign_faction_requires_body_110(self):
        body = account_change_body(self.body)
        body["version"] = 110
        state = body["state"]
        state["plot_revelation_version"] = 0.25
        for faction in (-1, 0, 1):
            state["plot_faction"] = faction
            self.restore(body=body)
        body["version"] = 109
        self.restore(body=body, error="invalid-fields")
        body["version"] = 110
        for faction in (-2, 2, None, "arc"):
            state["plot_faction"] = faction
            self.restore(body=body, error="invalid-fields")
        state["plot_faction"] = 1
        del state["plot_revelation_version"]
        self.restore(body=body, error="invalid-fields")

    def test_player_mail_attachments_require_body_109(self):
        body = account_change_body(self.body)
        body["version"] = 109
        message = body["state"]["messages"][0]
        self.assertEqual(message["to"], "PLAYER")
        attachment = dict(title="Survey Analyzer", type=2, size=2, encrypted=0,
                          compressed=0, version=1.25, software_type=24)
        message["attachment"] = attachment
        self.restore(body=body)
        body["version"] = 108
        self.restore(body=body, error="invalid-fields")
        body["version"] = 109
        for invalid in (None, dict(attachment, size=-1), dict(attachment, version=0.2)):
            message["attachment"] = invalid
            self.restore(body=body, error="invalid-fields")
        message["attachment"] = attachment
        message["to"] = "Research office"
        self.restore(body=body, error="invalid-fields")

    def test_lan_scan_parameters_require_body_66_and_bounded_thresholds(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        node = {"id": 2, "kind": "router", "x": -20, "y": 10, "visibility": 2,
                "scan": {"threshold": 1023, "difficulty": 1}}
        target["lan_topology"] = {"nodes": [node], "links": []}
        body["version"] = 66
        self.restore(body=body)
        for threshold in (-1, 1024, 1.0):
            node["scan"]["threshold"] = threshold
            self.restore(body=body, error="invalid-fields")
        node["scan"]["threshold"] = 1023
        body["version"] = 65
        self.restore(body=body, error="invalid-fields")
        del node["scan"]
        self.restore(body=body)

    def test_lan_probe_parameters_require_body_67_and_a_captured_link(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        link = {"from": 7, "to": 2, "visibility": 2, "probe": {"threshold": 1023, "difficulty": 4}}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2},
            {"id": 7, "kind": "hub", "x": 80, "y": 0, "visibility": 0},
        ], "links": [link]}
        body["version"] = 67
        self.restore(body=body)
        link["probe"]["threshold"] = 1024
        self.restore(body=body, error="invalid-fields")
        link["probe"]["threshold"] = 1023
        body["version"] = 66
        self.restore(body=body, error="invalid-fields")
        del link["probe"]
        self.restore(body=body)

    def test_lan_main_server_requires_body_68_and_scoped_challenges(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        target["password_challenge"] = {"password": "captured", "difficulty": 500}
        target["high_security"] = [{"kind": "password", "security": 10}, {"kind": "voice", "security": 10}]
        nodes = [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2},
            {"id": 7, "kind": "main-server", "x": 80, "y": 0, "visibility": 2},
        ]
        target["lan_topology"] = {"nodes": nodes, "links": [{"from": 2, "to": 7, "visibility": 3}]}
        body["version"] = 68
        self.restore(body=body)
        body["version"] = 67
        self.restore(body=body, error="invalid-fields")
        body["version"] = 68
        target["password_challenge"]["difficulty"] = 499
        self.restore(body=body, error="invalid-fields")
        target["password_challenge"]["difficulty"] = 500
        target["high_security"].reverse()
        self.restore(body=body, error="invalid-fields")
        target["high_security"].reverse()
        nodes.append(dict(nodes[-1], id=9))
        self.restore(body=body, error="invalid-fields")

    def test_lan_dial_up_requires_body_69_and_one_physical_owner(self):
        body = world_capacity_body(self.body, 4)
        state = body["state"]
        target = state["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        modem = {"id": 9, "kind": "modem", "x": 80, "y": 0, "visibility": 2,
                 "modem_password": {"password": "captured-modem", "difficulty": 200}}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2},
            modem,
        ], "links": [{"from": 2, "to": 9, "visibility": 3}]}
        alias = dict(state["hosts"][-1], address="01234-567890", listed=False, files=None, targetable=False,
                     lan_dial_up={"computer": target["address"], "node": 9})
        state["hosts"].append(alias)
        body["version"] = 69
        self.restore(body=body)
        body["version"] = 68
        self.restore(body=body, error="invalid-fields")
        body["version"] = 69
        for field, bad in (("listed", True), ("targetable", True),
                           ("lan_dial_up", {"computer": alias["address"], "node": 9}),
                           ("lan_dial_up", {"computer": target["address"], "node": 2})):
            original = alias[field]
            alias[field] = bad
            self.restore(body=body, error="invalid-fields")
            alias[field] = original
        state["hosts"].append(dict(alias, address="01234-567891"))
        self.restore(body=body, error="invalid-fields")
        state["hosts"].pop()
        modem["modem_password"]["difficulty"] = 201
        self.restore(body=body, error="invalid-fields")
        modem["modem_password"]["difficulty"] = 200
        state["hosts"].pop()
        self.restore(body=body, error="invalid-fields")

    def test_lan_terminal_requires_body_70_and_its_challenge(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        challenge = {"password": "captured-terminal", "difficulty": 75}
        terminal = {"id": 9, "kind": "terminal", "x": 80, "y": 0, "visibility": 2,
                    "terminal_password": challenge}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}, terminal,
        ], "links": [{"from": 2, "to": 9, "visibility": 3}]}
        body["version"] = 70
        self.restore(body=body)
        body["version"] = 69
        self.restore(body=body, error="invalid-fields")
        body["version"] = 70
        challenge["difficulty"] = 200
        self.restore(body=body, error="invalid-fields")
        challenge["difficulty"] = 75
        terminal["modem_password"] = terminal.pop("terminal_password")
        self.restore(body=body, error="invalid-fields")
        terminal.pop("modem_password")
        self.restore(body=body, error="invalid-fields")

    def test_lan_lock_metadata_and_slot_targets_require_body_71(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        auth = {"password": "captured-auth", "difficulty": 150, "cypher_difficulty": 180,
                "password_level": 10, "cypher_level": 10, "locks": [None, 5, None]}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2},
            {"id": 5, "kind": "lock", "x": 80, "y": 0, "visibility": 2,
             "lock_state": {"enabled": False, "auxiliary": True}},
            {"id": 9, "kind": "authentication", "x": 0, "y": 80, "visibility": 1, "authentication": auth},
        ], "links": [{"from": 2, "to": 5, "visibility": 3}]}
        body["version"] = 71
        self.restore(body=body)
        body["version"] = 70
        self.restore(body=body, error="invalid-fields")
        body["version"] = 71
        for slots in ([None, 2, None], [99, None, None], [5], [None, 5, None, None]):
            auth["locks"] = slots
            self.restore(body=body, error="invalid-fields")
        auth["locks"] = [None, 5, None]
        auth["cypher_difficulty"] = 179
        self.restore(body=body, error="invalid-fields")

    def test_lan_isolation_bridge_requires_body_72_and_ordered_lock_targets(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        bridge = {"id": 9, "kind": "isolation-bridge", "x": 0, "y": 80, "visibility": 1,
                  "isolation_locks": [5, None]}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2},
            {"id": 5, "kind": "lock", "x": 80, "y": 0, "visibility": 2,
             "lock_state": {"enabled": False, "auxiliary": False}},
            bridge,
        ], "links": [{"from": 2, "to": 5, "visibility": 3}]}
        body["version"] = 72
        self.restore(body=body)
        body["version"] = 71
        self.restore(body=body, error="invalid-fields")
        body["version"] = 72
        for slots in ([5], [5, None, None], [2, None], [99, None], [None, -1]):
            with self.subTest(slots=slots):
                bridge["isolation_locks"] = slots
                self.restore(body=body, error="invalid-fields")
        bridge.pop("isolation_locks")
        self.restore(body=body, error="invalid-fields")

    def test_lan_subnet_references_require_body_73(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        guarded = {"id": 9, "kind": "terminal", "x": 0, "y": 80, "visibility": 1,
                   "terminal_password": {"password": "fixture", "difficulty": 75},
                   "valid_subnets": [5]}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2},
            {"id": 5, "kind": "hub", "x": 80, "y": 0, "visibility": 2}, guarded,
        ], "links": [{"from": 2, "to": 5, "visibility": 3}]}
        body["version"] = 73
        self.restore(body=body)
        body["version"] = 72
        self.restore(body=body, error="invalid-fields")
        body["version"] = 73
        for slots in ([99], [-1], [None], {"subnet": 5}, [5] * 129):
            with self.subTest(slots=slots):
                guarded["valid_subnets"] = slots
                self.restore(body=body, error="invalid-fields")

    def test_lan_terminal_dial_up_note_requires_body_74_and_its_own_modem(self):
        body = world_capacity_body(self.body, 4)
        state = body["state"]
        target = state["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        terminal = {"id": 5, "kind": "terminal", "x": 80, "y": 80, "visibility": 2,
                    "terminal_password": {"password": "captured-terminal", "difficulty": 75}, "terminal_dial_up": 9}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}, terminal,
            {"id": 9, "kind": "modem", "x": 80, "y": 0, "visibility": 2,
             "modem_password": {"password": "captured-modem", "difficulty": 200}},
        ], "links": [{"from": 2, "to": 5, "visibility": 3}]}
        state["hosts"].append(dict(state["hosts"][-1], address="01234-567890", listed=False, files=None,
                                   targetable=False, lan_dial_up={"computer": target["address"], "node": 9}))
        body["version"] = 74
        self.restore(body=body)
        body["version"] = 73
        self.restore(body=body, error="invalid-fields")
        body["version"] = 74
        for invalid in (2, 5, 99, -1, None):
            with self.subTest(note=invalid):
                terminal["terminal_dial_up"] = invalid
                self.restore(body=body, error="invalid-fields")

    def test_lan_radio_receivers_and_ordered_terminal_notes(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        terminal = {"id": 5, "kind": "terminal", "x": 80, "y": 80, "visibility": 2,
                    "terminal_password": {"password": "fixture-terminal", "difficulty": 75}, "terminal_radio": 9}
        transmitter = {"id": 7, "kind": "radio-transmitter", "x": 160, "y": 0, "visibility": 2}
        receiver = {"id": 9, "kind": "radio-receiver", "x": 260, "y": 80, "visibility": 0,
                    "receiver_frequency": 1612}
        target["lan_topology"] = {"nodes": [
            {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}, terminal, transmitter, receiver,
        ], "links": [{"from": 2, "to": 5, "visibility": 3}, {"from": 5, "to": 7, "visibility": 3}]}
        body["version"] = 75
        self.restore(body=body)
        body["version"] = 74
        self.restore(body=body, error="invalid-fields")
        body["version"] = 75
        for invalid in (2, 7, 99, -1, None):
            with self.subTest(note=invalid):
                terminal["terminal_radio"] = invalid
                self.restore(body=body, error="invalid-fields")
        terminal["terminal_radio"] = 9
        for invalid in (1399, 1810, 161.2, None):
            with self.subTest(frequency=invalid):
                receiver["receiver_frequency"] = invalid
                self.restore(body=body, error="invalid-fields")
        del receiver["receiver_frequency"]
        self.restore(body=body, error="invalid-fields")
        receiver["receiver_frequency"] = 1612
        transmitter["receiver_frequency"] = 1612
        self.restore(body=body, error="invalid-fields")
        del transmitter["receiver_frequency"]
        target["lan_topology"]["nodes"].extend([dict(receiver, id=10, receiver_frequency=1650),
                                                 dict(receiver, id=11, receiver_frequency=1768)])
        del terminal["terminal_radio"]
        terminal["terminal_radios"] = [10, 9, 11]
        body["version"] = 77
        self.restore(body=body)
        body["version"] = 76
        self.restore(body=body, error="invalid-fields")
        body["version"] = 77
        for invalid in (None, [], [9], [9, 9], [9, 10, 11, 12], [7, 9], [9, None], [9, 99], [9, -1]):
            with self.subTest(notes=invalid):
                terminal["terminal_radios"] = invalid
                self.restore(body=body, error="invalid-fields")
        terminal["terminal_radios"] = [10, 9, 11]
        terminal["terminal_radio"] = 9
        self.restore(body=body, error="invalid-fields")

    def test_lan_main_server_guards_require_body_76_and_same_lan_locks(self):
        body = world_capacity_body(self.body, 4)
        target = body["state"]["company_world"]["computers"][-1]
        target["security"]["type"] = 0x40
        target["layout"] = "lan-router"
        target["password_challenge"] = {"password": "fixture-server", "difficulty": 500}
        target["high_security"] = [{"kind": "password", "security": 10}, {"kind": "voice", "security": 10}]
        router = {"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 2}
        server = {"id": 5, "kind": "main-server", "x": 80, "y": 0, "visibility": 2, "main_server_guards": [7, None, 9]}
        lock = {"id": 7, "kind": "lock", "x": 0, "y": 90, "visibility": 2,
                "lock_state": {"enabled": True, "auxiliary": False}}
        target["lan_topology"] = {"nodes": [router, server, lock, dict(lock, id=9)],
                                  "links": [{"from": 2, "to": 5, "visibility": 3}]}
        body["version"] = 76
        self.restore(body=body)
        body["version"] = 75
        self.restore(body=body, error="invalid-fields")
        body["version"] = 76
        for invalid in (None, [], [7, 9], [7, None, 9, None], [2, None, 9], [5, None, 9], [7, None, 99], [7, -1, 9]):
            with self.subTest(guards=invalid):
                server["main_server_guards"] = invalid
                self.restore(body=body, error="invalid-fields")
        router["main_server_guards"] = server["main_server_guards"] = [7, None, 9]
        self.restore(body=body, error="invalid-fields")

    def test_revelation_versions_and_body60_boundary(self):
        body = password_challenge_body(self.body)
        body["version"] = 60
        target = body["state"]["company_world"]["computers"][0]
        unknown = self.restore(body=body)
        for value in [0, 0.0, -0.0, 1.25, 2**-149, 1000]:
            with self.subTest(value=value):
                target["revelation_version"] = value
                self.assertEqual(self.restore(body=body), unknown)
        for value in [None, False, True, "0", [], {}, -1, 1001, 1.1, 1e300]:
            with self.subTest(invalid=value):
                target["revelation_version"] = value
                self.restore(body=body, error="invalid-fields")
        target["revelation_version"] = 0
        body["version"] = 59
        self.restore(body=body, error="invalid-fields")
        target.pop("revelation_version")
        self.assertEqual(self.restore(body=body), unknown)

    def test_password_challenge_fields_and_body_29_boundary(self):
        body = password_challenge_body(self.body)
        target = body["state"]["company_world"]["computers"][0]
        unknown = self.restore(body=body)
        for challenge in [None, {"password":"", "difficulty":-1},
                          {"password":"password-gate-private-marker", "difficulty":70},
                          {"password":"é"*31+"x", "difficulty":-(2**31)},
                          {"password":"x"*63, "difficulty":2**31-1}]:
            target["password_challenge"] = challenge
            restored = self.restore(body=body)
            self.assertEqual(restored, unknown)
            if challenge and challenge["password"]:
                self.assertNotIn(challenge["password"], json.dumps(restored, ensure_ascii=False))
        target["password_challenge"] = {"password":"private-gate-marker", "difficulty":70}
        for field, value in [("password",False),("password","x"*64),("password","a\0b"),
                             ("difficulty",1.5),("difficulty",True),("difficulty",2**31),
                             ("difficulty",-(2**31)-1),("extra",0)]:
            invalid = copy.deepcopy(body)
            invalid["state"]["company_world"]["computers"][0]["password_challenge"][field] = value
            self.restore(body=invalid,error="invalid-fields")
        for field in ("password","difficulty"):
            invalid = copy.deepcopy(body)
            invalid["state"]["company_world"]["computers"][0]["password_challenge"].pop(field)
            self.restore(body=invalid,error="invalid-fields")
        body["version"] = 29
        self.restore(body=body,error="invalid-fields")
        target.pop("password_challenge")
        self.assertEqual(self.restore(body=body), unknown)

    def test_account_change_objectives_and_body_28_boundary(self):
        body = account_change_body(self.body)
        expected = body["state"]["missions"][0]["account_change"]
        restored = self.restore(body=body)
        self.assertEqual(restored["missions"][0]["account_change"], expected)
        self.assertEqual(restored["date"], body["state"]["date"])
        self.assertEqual(restored["random_state"], body["state"]["random_state"])
        body["version"] = 28
        self.restore(body=body, error="invalid-fields")
        body["version"] = 29
        body["state"]["missions"][0]["account_change"]["amount"] = 1.0
        self.restore(body=body, error="invalid-fields")
        body["state"]["missions"][0]["account_change"]["amount"] = 0
        mission = body["state"]["missions"][0]
        mission["account_change"]["source"]["bank"] = next(
            host["address"] for host in body["state"]["hosts"] if host["address"] != mission["target"])
        self.restore(body=body, error="invalid-fields")

    def test_record_change_objectives_and_body_16_boundary(self):
        body = version7(self.body)
        body["version"] = 17
        state = body["state"]
        state.update(population=None, company_world=None, mission_board=None,
                     world_schedule=None, loan_interest_next=state["date"] + 1, player_convictions=None)
        objective = {"record": "Zoë; Smith", "field": "University",
                     "first_fragment": "Résumé\r\n", "second_fragment": ""}
        for mission in state["missions"]:
            mission.update(type=4, data="", display_file="", contact_terms=None,
                           record_change=copy.deepcopy(objective))
        restored = self.restore(body=body)
        self.assertEqual(restored["missions"][0]["record_change"], objective)
        self.assertEqual(restored["date"], state["date"])
        self.assertEqual(restored["random_state"], state["random_state"])
        body["version"] = 16
        self.restore(body=body, error="invalid-fields")

    def test_current_contact_facts_and_legacy_unknown_inspection(self):
        body = version7(self.body)
        body["version"] = 13
        state = body["state"]
        state.update(mission_board=None, company_world=None, world_schedule=None,
                     loan_interest_next=state["date"] + 1, player_convictions="Accès\nTamper\r\n")
        for mission in state["missions"]:
            mission["contact_terms"] = {"maximum_payment": -2147483648,
                "money_reason": copy.deepcopy(mission["description"]), "target_information": None,
                "security_information": copy.deepcopy(mission["employer"])}
        result = self.restore(body=body)
        self.assertEqual(result["player_convictions"], state["player_convictions"])
        terms = result["missions"][0]["contact_terms"]
        self.assertEqual(terms["maximum_payment"], -2147483648)
        self.assertEqual(terms["money_reason"], result["missions"][0]["description"])
        self.assertIsNone(terms["target_information"])
        self.assertEqual(terms["security_information"], result["missions"][0]["employer"])
        legacy = copy.deepcopy(body)
        legacy["version"] = 12
        self.restore(body=legacy, error="invalid-fields")
        legacy["state"].pop("player_convictions")
        for mission in legacy["state"]["missions"]:
            mission.pop("contact_terms")
        unknown = self.restore(body=legacy)
        self.assertIsNone(unknown["player_convictions"])
        self.assertIsNone(unknown["missions"][0]["contact_terms"])
        for key in ["date", "random_state", "account", "messages", "loan_interest_next"]:
            self.assertEqual(unknown[key], result[key])

    def test_independent_record_restores_values_and_localizes_later(self):
        expected = copy.deepcopy(self.output)
        expected.pop("initial_random_state")
        expected["player_convictions"] = None
        for mission in expected["missions"]:
            mission["contact_terms"] = None
        expected["generation"] = 1
        expected["loan_interest_next"] = None
        english = self.restore()
        self.assertEqual(english, expected)
        fallback = self.restore(locale="fr")
        self.assertEqual(
            fixture.without_rendering(english), fixture.without_rendering(fallback)
        )
        self.assertEqual(
            english["messages"][0]["subject"]["rendered"],
            fallback["messages"][0]["subject"]["rendered"],
        )

    def test_v9_required_schedule_and_legacy_unknown(self):
        body = version7(self.body)
        body["version"] = 8
        body["state"]["mission_board"] = None
        self.assertIsNone(self.restore(body=body)["loan_interest_next"])
        body["version"] = 9
        self.restore(body=body, error="invalid-fields")
        for value in [None, 0, -1, 4294967296, 1.5, True, "123"]:
            body["state"]["loan_interest_next"] = value
            self.restore(body=body, error="invalid-fields")
        for value in [1, body["state"]["date"] - 1, body["state"]["date"], 4294967295]:
            body["state"]["loan_interest_next"] = value
            self.assertEqual(self.restore(body=body)["loan_interest_next"], value)
        body["version"] = 8
        self.restore(body=body, error="invalid-fields")

    def test_v7_mail_references_and_wire_validation(self):
        body = version7(self.body)
        state = body["state"]
        state["world_next_update"] = state["date"] + 2
        state["hosts"][0]["targetable"] = False
        state["messages"][0]["sender"] = "internal@Uplink.net"
        state["messages"][0]["body"] = {
            "behavior": "hacker-elite:world.mail",
            "key": "hacker-elite:mail.completed.full",
            "arguments": {"payment": {"type": "integer", "value": 0}},
            "references": {"employer": copy.deepcopy(state["missions"][0]["employer"])},
        }
        draft = copy.deepcopy(state["draft"])
        draft["claims"] = [{"mission": 1, "description": "Captured\nRésumé 👩🏽‍💻"}]
        draft["attachment"] = copy.deepcopy(state["gateway"]["files"]["entries"][0]["data"])
        state["mail"] = {
            "uplink_score": -2147483648, "neuromancer_score": 2147483647,
            "next_queue_id": 8, "next_message_id": 3,
            "pending": [{"id": 7, "date": state["date"], "sender": "PLAYER",
                         "mailbox": "internal@Uplink.net", "draft": draft}],
        }
        english = self.restore(body=body)
        fallback = self.restore(body=body, locale="fr")
        self.assertIn("Funds transfered : 0c", english["messages"][0]["body"]["rendered"])
        self.assertEqual(english["messages"][0]["body"]["rendered"], fallback["messages"][0]["body"]["rendered"])
        invalid = [
            ("mail", "uplink_score", 2147483648),
            ("mail", "neuromancer_score", -2147483649),
            ("mail", "uplink_score", True),
            ("mail", "next_message_id", 1),
            ("mail", "next_queue_id", 7),
            ("mail", "next_queue_id", 1.0),
            (None, "world_next_update", -1),
            (None, "world_next_update", 2**32),
        ]
        for parent, key, value in invalid:
            with self.subTest(key=key, value=value):
                bad = copy.deepcopy(body)
                target = bad["state"][parent] if parent else bad["state"]
                target[key] = value
                self.restore(body=bad, error="invalid-fields")
        for field, value in [("id", 0), ("date", 0), ("sender", ""), ("mailbox", "PLAYER"), ("mailbox", "x" * 128)]:
            bad = copy.deepcopy(body)
            bad["state"]["mail"]["pending"][0][field] = value
            self.restore(body=bad, error="invalid-fields")
        bad = copy.deepcopy(body)
        bad["state"]["mail"]["pending"] *= 2
        self.restore(body=bad, error="invalid-fields")
        bad = copy.deepcopy(body)
        bad["state"]["draft"]["claims"] = draft["claims"] * 2
        self.restore(body=bad, error="invalid-fields")
        bad = copy.deepcopy(body)
        bad["state"]["messages"][0]["body"]["references"]["employer"]["references"]["nested"] = state["missions"][0]["employer"]
        self.restore(body=bad, error="invalid-fields")
        bad = copy.deepcopy(body)
        bad["state"]["messages"][0]["body"]["references"]["employer"]["key"] = "org.foreign.pack:missing"
        self.restore(body=bad, error="invalid-fields")
        for key in ("mail", "world_next_update"):
            bad = copy.deepcopy(body)
            bad["state"].pop(key)
            self.restore(body=bad, error="invalid-fields")

    def test_legacy_files_convert_without_reinitializing_world(self):
        expected = copy.deepcopy(self.output)
        for mission in expected["missions"]:
            mission["contact_terms"] = None
        body = copy.deepcopy(self.body)
        body["version"] = 1
        for host in body["state"]["hosts"]:
            host.pop("recent_hacks")
        body["state"]["account"].pop("logs")
        body["state"].pop("remote_files_initialized")
        for host in body["state"]["hosts"]:
            host.pop("files")
        bank = body["state"]["gateway"].pop("files")
        software = []
        for index, entry in enumerate(bank["entries"]):
            data = entry["data"]
            software.append({"title": data["title"], "size": data["size"],
                             "slot": bank["memory"].index(index), "version": data["version"]})
        body["state"]["gateway"]["software"] = list(reversed(software))
        for slot, title in [(-1, None), (0, None), (14, "File_Copier"), (18, "Tutorial")]:
            body["state"]["draft"]["attachment"] = slot
            restored = self.restore(body=body)
            self.assertEqual(restored["gateway"]["files"], self.output["gateway"]["files"])
            self.assertFalse(restored["remote_files_initialized"])
            self.assertTrue(all(host["files"] is None for host in restored["hosts"]))
            attachment = restored["draft"]["attachment"]
            self.assertEqual(attachment["title"] if attachment else None, title)
            for field in ["random_state", "date", "messages", "missions", "links", "account"]:
                self.assertEqual(restored[field], expected[field])
        for slot in [-2, 24, 2**32]:
            body["state"]["draft"]["attachment"] = slot
            self.restore(body=body, error="invalid-fields")
        body["state"]["draft"]["attachment"] = 18
        body["state"]["gateway"]["software"][0]["title"] = "Custom_Legacy_Tool"
        restored = self.restore(body=body)
        custom = restored["gateway"]["files"]["entries"][2]["data"]
        self.assertEqual((custom["type"], custom["software_type"], custom["encrypted"], custom["compressed"]),
                         (2, 0, 0, 0))
        self.assertEqual(restored["draft"]["attachment"], custom)
        body["state"]["gateway"]["software"][0]["slot"] = 14
        self.restore(body=body, error="invalid-fields")

    def test_recent_hack_counters_and_legacy_defaults(self):
        body = copy.deepcopy(self.body)
        counters = {"recent": 7, "current_period": 3, "previous_period": 9}
        body["state"]["hosts"][0]["recent_hacks"] = counters
        self.assertEqual(self.restore(body=body)["hosts"][0]["recent_hacks"], counters)
        signed = copy.deepcopy(body)
        signed_counters = {"recent": -2147483648, "current_period": -1, "previous_period": 2147483647}
        signed["state"]["hosts"][0]["recent_hacks"] = signed_counters
        self.assertEqual(self.restore(body=signed)["hosts"][0]["recent_hacks"], signed_counters)
        for field in counters:
            for value in (-2147483649, 2147483648, 1.5, "1", True):
                malformed = copy.deepcopy(body)
                malformed["state"]["hosts"][0]["recent_hacks"][field] = value
                self.restore(body=malformed, error="invalid-fields")
        missing = copy.deepcopy(body)
        missing["state"]["hosts"][0].pop("recent_hacks")
        self.restore(body=missing, error="invalid-fields")
        for version in (4, 5):
            legacy = copy.deepcopy(body)
            legacy["version"] = version
            for host in legacy["state"]["hosts"]:
                host.pop("recent_hacks")
            restored = self.restore(body=legacy)
            for host in restored["hosts"]:
                self.assertEqual(host["recent_hacks"], {"recent": 0, "current_period": 0, "previous_period": 0})

    def test_remote_bank_wire_ownership(self):
        body = copy.deepcopy(self.body)
        bank = next(host["files"] for host in body["state"]["hosts"] if host["files"])
        home = next(host for host in body["state"]["hosts"] if host["address"] == "127.0.0.1")
        home["files"] = bank
        self.restore(body=body, error="invalid-fields")
        body = copy.deepcopy(self.body)
        body["state"]["remote_files_initialized"] = 1
        self.restore(body=body, error="invalid-fields")

    def test_current_account_paired_wire_and_legacy_boundaries(self):
        body = current_account_body(self.body)
        restored = self.restore(body=body)
        self.assertEqual(restored['account']['logs'][1:], body['state']['account']['logs'][1:])
        self.assertEqual(restored['account']['logs'][0]['description']['rendered'], self.output['missions'][0]['description']['rendered'])
        for version in [6, 49]:
            legacy = copy.deepcopy(self.body) if version == 6 else account_change_body(self.body)
            legacy['version'] = version
            legacy['state']['account']['logs'] = [dict(date=legacy['state']['date'], source='unknown', owner='Agent',
                type=1, suspicious=0, description=copy.deepcopy(legacy['state']['missions'][0]['description']))]
            self.restore(body=legacy)
            legacy['state']['account']['logs'].append(body['state']['account']['logs'][1])
            self.restore(body=legacy, error='invalid-fields')
        raw = body['state']['account']['logs'][1]['original']
        for value in [dict(visible=raw, original=None), dict(original=raw), dict(visible=None),
                      dict(visible=raw, original=raw, extra=True), raw,
                      dict(visible={**raw, 'data': []}, original=raw),
                      dict(visible=None, original={**raw, 'date': 0}),
                      dict(visible=None, original={**raw, 'data': [None, 42, None]}),
                      dict(visible=None, original={**raw, 'data': ['x'*32769, None, None]}),
                      dict(visible=None, original={**raw, 'type': True})]:
            invalid = copy.deepcopy(body); invalid['state']['account']['logs'][1] = value
            self.restore(body=invalid, error='invalid-fields')
        full = copy.deepcopy(body); full['state']['account']['logs'] = [dict(visible=None, original=None)] * 256
        self.assertEqual(len(self.restore(body=full)['account']['logs']), 256)
        full['state']['account']['logs'].append(dict(visible=None, original=None))
        self.restore(body=full, error='invalid-fields')

    def test_older_account_records_gain_empty_logs_without_history(self):
        for version in (2, 3):
            body = copy.deepcopy(self.body)
            body["version"] = version
            for host in body["state"]["hosts"]:
                host.pop("recent_hacks")
            body["state"]["account"].pop("logs")
            if version == 2:
                body["state"].pop("remote_files_initialized")
                for host in body["state"]["hosts"]:
                    host.pop("files")
            restored = self.restore(body=body)
            self.assertEqual(restored["account"], self.output["account"])
            self.assertEqual(restored["gateway"], self.output["gateway"])
            self.assertEqual(restored["messages"], self.output["messages"])

    def test_frame_and_schema_rejections(self):
        good = record(self.body)
        damaged = bytearray(good)
        damaged[-1] ^= 1
        for raw, error in [
            (b"UPLKSESS" + good[8:], "unsupported-format"),
            (b"retail opaque", "unsupported-format"),
            (bytes(damaged), "checksum"),
            (good[:-1], "checksum"),
            (good + b"extra", "checksum"),
            (record(self.body, b'{"version":1,"version":1}'), "invalid-fields"),
            (record(self.body, b"[" * 34 + b"0" + b"]" * 34), "invalid-fields"),
            (record(self.body, b'{"bad":"\xff"}'), "invalid-fields"),
        ]:
            with self.subTest(error=error):
                self.restore(raw=raw, error=error)
        self.restore(raw=MAGIC + b"x" * (4 * 1024 * 1024), error="MiB limit")
        for key, value, error in [
            ("version", 65535, "version"),
            ("version", 1.0, "version"),
            ("encoding", "legacy", "invalid-fields"),
            ("unknown", 1, "invalid-fields"),
        ]:
            body = copy.deepcopy(self.body)
            body[key] = value
            self.restore(body=body, error=error)

        body = copy.deepcopy(self.body)
        body["profile"]["registration"]["password"] = "another code"
        self.restore(body=body, error="agent-mismatch")

    def test_catalog_and_gameplay_edits_preserve_saved_state(self):
        changed = self.root / "changed-base"
        shutil.copytree(BASE, changed)
        path = changed / "locales/en.json"
        catalog = json.loads(path.read_text(encoding="utf-8"))
        catalog["messages"]["session.mail.welcome.subject"] = (
            "Translated welcome"
        )
        write_json(path, catalog)
        manifest_path = changed / "manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        manifest["version"] = "0.20.1"
        write_json(manifest_path, manifest)
        english = self.restore()
        localized = self.restore(packs=[changed])
        self.assertEqual(
            fixture.without_rendering(english), fixture.without_rendering(localized)
        )
        self.assertEqual(
            localized["messages"][0]["subject"]["rendered"], "Translated welcome"
        )
        script = behavior_script(changed, "session.initialize")
        script.write_text(
            script.read_text(encoding="utf-8") + "\n-- changed gameplay bytes\n",
            encoding="utf-8",
        )
        self.assertEqual(self.restore(packs=[changed]), localized)

    def test_restore_does_not_execute_initializer_date_or_delivery(self):
        replacement = self.root / "never-execute"
        custom(replacement)
        for name in ["flow.lua", "locations.lua", "date.lua"]:
            (replacement / "scripts" / name).write_text(
                'error("restore must not execute Lua")', encoding="utf-8"
            )
        fixture.checkpoint(self.profiles, [BASE, replacement])
        body = copy.deepcopy(self.body)
        body["profile"] = json.loads((self.profiles / "Agent.tmp").read_bytes()[8:-4])
        self.assertEqual(
            self.restore(body=body, packs=[BASE, replacement]),
            self.restore(body=body, packs=[BASE]),
        )
        manifest = json.loads(
            (replacement / "manifest.json").read_text(encoding="utf-8")
        )
        manifest["behaviors"]["initialize"]["state_schema"] = 1
        write_json(replacement / "manifest.json", manifest)
        self.restore(
            body=body, packs=[BASE, replacement], error="unsupported-provider-state"
        )
        fixture.checkpoint(self.profiles, [BASE, replacement])
        for path in self.profiles.iterdir():
            saved = path.read_bytes()
            profile = json.loads(saved[8:-4])
            profile["state_schemas"] = {"org.example.session:initialize": 1}
            payload = saved[:8] + json.dumps(profile).encode("utf-8")
            path.write_bytes(payload + struct.pack("<I", zlib.crc32(payload)))
        body["profile"] = json.loads((self.profiles / "Agent.tmp").read_bytes()[8:-4])
        self.restore(
            body=body, packs=[BASE], error="unsupported-provider-state"
        )


if __name__ == "__main__":
    if "--contract" in sys.argv:
        binary = Path(sys.argv[sys.argv.index("--contract") + 1]).resolve()
        with tempfile.TemporaryDirectory(
            prefix="hacker élite record contract "
        ) as directory:
            root = Path(directory)
            custom(root / "custom", mission_fixture=True)
            custom(root / "stateful", state_schema=1)
            path = root / "private.state0"
            scope = [flag for flag in ("--all-file-theft", "--financial-records", "--revelation") if flag in sys.argv]
            assert len(scope) <= 1
            subprocess.run(
                [
                    str(binary),
                    str(DATA),
                    str(BASE),
                    str(root / "custom"),
                    str(root / "stateful"),
                    str(path),
                ] + scope,
                check=True,
                # Leave room for the expanded matrix on local Debug builds.
                timeout=120,
            )
            if scope: raise SystemExit(0)
            payload = path.read_bytes()
            log_path = path.with_name(path.name + ".logs")
            log_bytes = log_path.read_bytes()
            log_body = json.loads(log_bytes[8:-4])
            assert log_body["version"] == 62
            computers = log_body["state"]["company_world"]["computers"]
            logs = computers[0]["logs"]
            assert len(logs) == 4 and logs[0]["visible"]["type"] == -1 and logs[0]["original"]["type"] == 5
            assert logs[0]["original"]["data"] == ["5.6.7.8", None, ""]
            assert logs[1] == {"visible": None, "original": None}
            assert logs[2]["visible"] is None and logs[2]["original"] == logs[0]["original"]
            assert logs[3]["visible"] == logs[3]["original"] == logs[0]["original"]
            assert computers[1]["logs"] == [] and computers[2]["logs"] is None
            before_inspection = log_path.stat().st_mtime_ns
            subprocess.run([str(binary), str(DATA), str(BASE), str(root / "custom"), str(root / "stateful"),
                            str(path), "--inspect-logs"], check=True, timeout=30)
            assert log_path.read_bytes() == log_bytes and log_path.stat().st_mtime_ns == before_inspection
            assert payload[:8] == MAGIC
            assert struct.unpack("<I", payload[-4:])[0] == zlib.crc32(payload[:-4])
            body = json.loads(payload[8:-4])
            assert body["version"] == 62
            assert body["state"]["generation"] == 42
            state = body["state"]
            assert state["world_next_update"] == state["date"] + 2
            assert state["loan_interest_next"] == state["date"] - 1
            assert state["mail"]["uplink_score"] == 17
            assert state["mail"]["neuromancer_score"] == -32
            assert [m["id"] for m in state["mail"]["pending"]] == [5, 7]
            assert state["mail"]["pending"][0]["draft"]["claims"][0] == {"mission": 1, "description": "Captured claim\nRésumé 👩🏽‍💻"}
            assert state["mail"]["pending"][0]["draft"]["body"] != state["draft"]["body"]
            assert state["messages"][0]["sender"] == "internal@Uplink.net"
            assert state["messages"][1]["body"]["references"]["employer"] == state["missions"][0]["employer"]
            assert state["missions"][0]["payment_status"] == 1
            assert state["player_convictions"] == "None\n"
            terms = state["missions"][0]["contact_terms"]
            assert terms["maximum_payment"] == 110 and terms["target_information"] is None
            assert terms["money_reason"] == state["missions"][0]["description"]
            assert terms["security_information"] == state["missions"][0]["employer"]
            assert state["hosts"][0]["targetable"] is False
            assert state["hosts"][1]["targetable"] is True
            assert state["hosts"][2]["targetable"] is None
            assert body["profile"]["registration"]["password"] == fixture.SECRET
            arguments = body["state"]["messages"][0]["subject"]["arguments"]
            assert arguments == {
                "count": {"type": "integer", "value": -(2**53 - 1)},
                "ratio": {"type": "number", "value": -0.125},
                "label": {"type": "string", "value": "Résumé 👩🏽‍💻"},
            }
            assert (
                body["state"]["gateway"]["files"]["entries"][0]["data"]["version"]
                == struct.unpack("<f", struct.pack("<f", 1.1))[0]
            )
    else:
        unittest.main()
