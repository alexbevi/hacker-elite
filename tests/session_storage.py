# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise session slot publication, compatibility, recovery and restart."""

import copy
import json
import os
import stat
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from gameplay_pack_fixture import gameplay_pack
from catalog_fixture import write_json

STORAGE = Path(sys.argv.pop(1)).resolve()
import session_record as records

fixture = records.fixture
PROBE, PACK, DATA, BASE = fixture.PROBE, fixture.PACK, fixture.DATA, fixture.BASE


def snapshot(root):
    result = {}
    for path in root.rglob("*"):
        key = path.relative_to(root).as_posix()
        if path.is_symlink():
            result[key] = ("link", os.readlink(path))
        elif path.is_file():
            result[key] = path.read_bytes()
        else:
            result[key] = "directory"
    return result


def current_wire_state(state):
    expected = copy.deepcopy(state)
    world = expected.get("company_world")
    if world is not None:
        for computer in world["computers"]:
            computer.setdefault("logs", None)
    population = expected.get("population")
    if population is not None:
        for person in population["people"]:
            person.setdefault("incoming_mail", None)
            person.setdefault("connection", None)
            person.setdefault("ratings", dict.fromkeys(("uplink", "neuromancer", "credit", "uplink_score", "neuromancer_score")))
            if person.get("agent") and "uplink_rating" in person["agent"]:
                person["ratings"]["uplink"] = person["agent"].pop("uplink_rating")
        if expected.get("financial"):
            for financial in expected["financial"]["people"]:
                if "credit_rating" in financial:
                    person = next(p for p in population["people"] if p["id"] == financial["person"])
                    person["ratings"]["credit"] = financial.pop("credit_rating")
    if expected.get("actor_world"):
        for mailbox in expected["actor_world"]["mailboxes"]:
            mailbox.setdefault("incoming_mail", None)
            mailbox.setdefault("connection", None)
            mailbox.setdefault("ratings", dict.fromkeys(("uplink", "neuromancer", "credit", "uplink_score", "neuromancer_score")))
    if expected.get("mail"):
        for queued in expected["mail"]["pending"]:
            queued.setdefault("after_incoming", None)
    missions = expected.get("missions", [])
    if expected.get("mission_board"):
        missions = [*missions, *[offer["mission"] for offer in expected["mission_board"]["offers"]]]
    for mission in missions:
        if "financial_query" in mission:
            mission["financial_query"].setdefault("receiver", None)
    return expected


class SessionStorage(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite storage ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.profiles = self.root / "profiles"
        self.profiles.mkdir()
        self.mask = self.root / "mask.tif"
        fixture.mask(self.mask)
        fixture.checkpoint(self.profiles, [BASE])
        output = json.loads(
            subprocess.check_output(
                [
                    str(PROBE),
                    "--create",
                    str(self.profiles),
                    "Agent",
                    str(self.mask),
                    "12345",
                    str(DATA),
                    str(BASE),
                ],
                encoding="utf-8",
            )
        )
        profile = json.loads((self.profiles / "Agent.tmp").read_bytes()[8:-4])
        self.body = records.starting_body(output, profile)

    def invoke(self, mode="--load", *arguments, packs=None, error=None, readonly=False):
        before = snapshot(self.profiles)
        result = subprocess.run(
            [
                str(STORAGE),
                mode,
                str(self.profiles),
                "Agent",
                *map(str, arguments),
                str(DATA),
                *map(str, packs or [BASE]),
            ],
            encoding="utf-8",
            capture_output=True,
            check=False,
            timeout=30,
        )
        self.assertNotIn(fixture.SECRET, result.stdout + result.stderr)
        if error or readonly:
            self.assertEqual(snapshot(self.profiles), before)
        if error:
            self.assertEqual(result.returncode, 1, result.stdout)
            self.assertEqual(result.stdout, "")
            self.assertIn(error, result.stderr)
            return None
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        for name in ["Agent.usr", "Agent.tmp"]:
            self.assertEqual((self.profiles / name).read_bytes(), before[name])
        return json.loads(result.stdout)

    def write(self, slot, generation=1, body=None):
        value = copy.deepcopy(body or self.body)
        value["state"]["generation"] = generation
        path = self.profiles / f"Agent.state{slot}"
        path.write_bytes(records.record(value))
        return path

    def test_first_save_alternation_restart_and_explicit_stale_retry(self):
        orphan = self.profiles / ".he-session-orphan"
        orphan.mkdir()
        (orphan / "record").write_bytes(b"pre-existing staging bytes")
        self.assertEqual(self.invoke(readonly=True), {"found": False})
        first = self.invoke("--create", self.mask, 12345)
        self.assertEqual((first["generation"], first["storage"]["slot"]), (1, 0))
        self.assertFalse(first["storage"]["recovered"])
        self.assertEqual(self.invoke(readonly=True), first)
        old = (self.profiles / "Agent.state0").read_bytes()
        second = self.invoke("--save-current", 1)
        self.assertEqual((second["generation"], second["storage"]["slot"]), (2, 1))
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), old)
        self.invoke("--save-current", 1, error="stale-generation")
        self.invoke("--create", self.mask, 999, error="stale-generation")
        third = self.invoke("--save-current", 2)
        self.assertEqual((third["generation"], third["storage"]["slot"]), (3, 0))
        for state in [second, third]:
            for key in [
                "random_state",
                "date",
                "messages",
                "missions",
                "hosts",
                "account",
            ]:
                self.assertEqual(first[key], state[key])
        self.assertEqual(
            (orphan / "record").read_bytes(), b"pre-existing staging bytes"
        )
        self.assertEqual(
            set(snapshot(self.profiles)),
            {
                "Agent.usr",
                "Agent.tmp",
                "Agent.state0",
                "Agent.state1",
                ".he-session-orphan",
                ".he-session-orphan/record",
            },
        )
        if os.name != "nt":
            for slot in [0, 1]:
                self.assertEqual(
                    stat.S_IMODE((self.profiles / f"Agent.state{slot}").stat().st_mode),
                    0o600,
                )

    def test_financial_unknown_empty_and_legacy_preservation(self):
        legacy = records.version7(self.body)
        legacy["version"] = 22
        state = legacy["state"]
        state.update(population=None, company_world=None, mission_board=None, world_schedule=None,
                     loan_interest_next=state["date"] + 1, player_convictions=None,
                     social_security=None, initialized_world=None, criminal=None, high_security_hacks=None)
        for mission in state["missions"]:
            mission["contact_terms"] = None
        for generation, fact in [(5, None), (8, {"banks": [], "people": []})]:
            body = copy.deepcopy(legacy)
            if fact is not None:
                body["version"] = 23
                body["state"]["financial"] = fact
            self.write(0, generation, body)
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}
            self.invoke(readonly=True)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}, before)
            self.invoke("--save-current", generation)
            wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected.update(generation=generation + 1, financial=fact)
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"], expected)
            self.invoke(readonly=True)

    def test_financial_accounts_logs_and_references_survive_fresh_process_saves(self):
        body = records.version7(self.body)
        body["version"] = 23
        state = body["state"]
        address = "128.185.0.4"
        target = next(host for host in state["hosts"] if host["address"] == address)
        target["targetable"] = True
        password = "financial-storage-private-password"
        world = {"companies": [{"name": "Saved Finance", "mailbox": "", "public_host": address,
                  "type": 3, "size": 1, "growth": 0, "alignment": 0, "mailbox_targetable": False}],
                 "computers": [{"address": address, "name": "Saved Finance Bank", "company": "Saved Finance",
                  "security": {"type": 8, "speed": 5, "action": 9, "systems": []},
                  "login_difficulty": 100, "cypher_difficulty": None, "high_security": None,
                  "running": True, "externally_open": True,
                  "records": {"next_id": 8, "entries": [
                      {"id": 7, "fields": {"Name": "3", "Password": password, "Security": "3", "Account Number": "3"}},
                      {"id": 2, "fields": {"Name": "50", "Password": password, "Security": "3", "Account Number": "50"}}]}}]}
        population = {"next_person_id": 8, "academic_host": None, "people": [
            {"id": 7, "name": "Saved owner é", "local_host": address, "remote_host": address,
             "phone": address, "age": 33, "photo": 1, "voice": 2, "targetable": True, "agent": None}]}
        log = {"date": state["date"] - 1, "source": address, "owner": "Raw actor é", "type": 6,
               "suspicious": 0, "data": ["77.8.9.12 700", "500", None]}
        visible = copy.deepcopy(log)
        visible["data"][1] = ""
        financial = {"banks": [{"host": address, "previous_number": 3, "accounts": [
            {"kind": "owned", "number": 50, "person": 7, "balance": -200, "loan": 3000,
             "logs": [{"visible": visible, "original": log}, {"visible": None, "original": log},
                      {"visible": None, "original": None}]},
            {"kind": "owned", "number": 3, "person": 7, "balance": 2147483647, "loan": -7, "logs": []}]}],
            "people": [{"person": 7, "credit_rating": -4, "current_account": 1,
                        "accounts": [{"bank": address, "number": 3}, {"bank": address, "number": 50}]}]}
        state.update(population=population, company_world=world, mission_board=None, world_schedule=None,
                     loan_interest_next=state["date"] + 1, player_convictions=None, social_security=None,
                     initialized_world=None, criminal=None, high_security_hacks=None, financial=financial)
        for mission in state["missions"]:
            mission["contact_terms"] = None
        original = self.write(0, 5, body).read_bytes()
        before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}
        loaded = self.invoke(readonly=True)
        self.assertNotIn(password, json.dumps(loaded))
        self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}, before)
        peer = self.profiles / "Agent.state1"
        peer.mkdir()
        self.invoke("--save-current", 5, error="not-regular")
        peer.rmdir()
        for slot, generation in [(1, 6), (0, 7)]:
            loaded = self.invoke("--save-current", generation - 1)
            self.assertEqual(loaded["random_state"], state["random_state"])
            self.assertEqual(loaded["date"], state["date"])
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected["generation"] = generation
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"], expected)
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}
            self.invoke(readonly=True)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}, before)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_criminal_preparation_unknown_and_known_absent_survive(self):
        for generation, fact in [(5, None), (8, {"host": None})]:
            body = records.version7(self.body)
            body["version"] = 21
            state = body["state"]
            state.update(population=None, company_world=None, mission_board=None,
                         world_schedule=None, loan_interest_next=state["date"] + 1,
                         player_convictions=None, social_security=None, initialized_world=None, criminal=fact)
            for mission in state["missions"]:
                mission["contact_terms"] = None
            original = self.write(0, generation, body).read_bytes()
            self.assertEqual(self.invoke(readonly=True)["criminal"], fact)
            saved = self.invoke("--save-current", generation)
            self.assertEqual(saved["criminal"], fact)
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected["financial"] = None
            expected["high_security_hacks"] = None
            if expected.get("company_world") is not None:
                for computer in expected["company_world"]["computers"]:
                    computer["high_security"] = None
            expected["generation"] = generation + 1
            self.assertEqual(wire["state"], expected)
            self.assertEqual(self.invoke(readonly=True)["criminal"], fact)

    def test_criminal_role_and_distinct_difficulties_survive_fresh_process_saves(self):
        body = records.version7(self.body)
        body["version"] = 21
        state = body["state"]
        target = next(host for host in state["hosts"] if host["address"] == "128.185.0.4")
        target["targetable"] = False
        password = "criminal-storage-private-password"
        world = {"companies": [{"name": "Lua Justice Owner", "mailbox": "", "public_host": "",
                  "type": 0, "size": 0, "growth": 0, "alignment": 0, "mailbox_targetable": False}],
                 "computers": [{"address": target["address"], "name": "Lua Justice Store", "company": "Lua Justice Owner",
                  "security": {"type": 0, "speed": 10, "action": 9,
                               "systems": [{"type": 1, "level": 1, "enabled": False}]},
                  "login_difficulty": 123, "cypher_difficulty": 456, "running": True, "externally_open": True,
                  "records": {"next_id": 10, "entries": [
                      {"id": 1, "fields": {"Name": "admin", "Password": password, "Security": "1"}},
                      {"id": 7, "fields": {"Name": "Agent", "Convictions": "Lua history é\r\n"}}]}}]}
        fact = {"host": target["address"]}
        state.update(population=None, company_world=world, mission_board=None,
                     world_schedule=None, loan_interest_next=state["date"] + 1,
                     player_convictions="Legacy history", social_security=None, initialized_world=None, criminal=fact)
        for mission in state["missions"]:
            mission["contact_terms"] = None
        original = self.write(0, 5, body).read_bytes()
        loaded = self.invoke(readonly=True)
        self.assertEqual(loaded["criminal"], fact)
        self.assertNotIn(password, json.dumps(loaded))
        self.assertNotIn("Lua history", json.dumps(loaded))
        peer = self.profiles / "Agent.state1"
        peer.mkdir()
        self.invoke("--save-current", 5, error="not-regular")
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        peer.rmdir()
        for slot, generation in [(1, 6), (0, 7)]:
            self.invoke("--save-current", generation - 1)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected["financial"] = None
            expected["high_security_hacks"] = None
            if expected.get("company_world") is not None:
                for computer in expected["company_world"]["computers"]:
                    computer["high_security"] = None
            expected["generation"] = generation
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"], expected)
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}
            restored = self.invoke(readonly=True)
            self.assertEqual(restored["criminal"], fact)
            self.assertNotIn(password, json.dumps(restored))
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}, before)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_high_security_facts_survive_fresh_process_publication(self):
        body = records.version7(self.body)
        body["version"] = 22
        state = body["state"]
        target = next(host for host in state["hosts"] if host["address"] == "128.185.0.4")
        target["targetable"] = False
        world = {"companies": [{"name": "Saved Challenges", "mailbox": "", "public_host": "",
                  "type": 0, "size": 0, "growth": 0, "alignment": 0, "mailbox_targetable": False}],
                 "computers": [{"address": target["address"], "name": "Saved Challenge Store", "company": "Saved Challenges",
                  "security": {"type": 0, "speed": 15, "action": 9, "systems": []},
                  "login_difficulty": 37, "cypher_difficulty": 180, "running": True, "externally_open": True,
                  "records": {"next_id": 8, "entries": [
                      {"id": 7, "fields": {"Name": "Agent", "Convictions": "Saved history é\r\n"}}]}}]}
        state.update(population=None, company_world=world, mission_board=None, world_schedule=None,
                     loan_interest_next=state["date"] + 1, player_convictions=None,
                     social_security=None, initialized_world=None, criminal={"host": target["address"]})
        for mission in state["missions"]:
            mission["contact_terms"] = None
        for generation, challenges, score in [(5, None, None), (9, [], 0),
                (13, [{"kind": "cypher", "security": 1}, {"kind": "password", "security": 4}], 2147483647)]:
            world["computers"][0]["high_security"] = challenges
            state["high_security_hacks"] = score
            original = self.write(0, generation, body).read_bytes()
            self.invoke(readonly=True)
            for slot, saved_generation in [(1, generation + 1), (0, generation + 2)]:
                self.invoke("--save-current", saved_generation - 1)
                wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
                expected = current_wire_state(state)
                expected["financial"] = None
                expected["generation"] = saved_generation
                self.assertEqual(wire["version"], 62)
                self.assertEqual(wire["state"], expected)
                before = snapshot(self.profiles)
                self.invoke(readonly=True)
                self.assertEqual(snapshot(self.profiles), before)
                if slot == 1:
                    self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

        wire["state"]["company_world"]["computers"][0]["high_security"] = [
            {"kind": "password", "security": 4}, {"kind": "voice", "security": 1}, {"kind": "cypher", "security": 3}]
        self.write(0, 21, wire)
        before = snapshot(self.profiles)
        self.invoke(readonly=True)
        self.assertEqual(snapshot(self.profiles), before)
        self.invoke("--save-current", 21)
        saved = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
        wire["state"]["generation"] = 22
        self.assertEqual(saved, wire)
        self.invoke(readonly=True)

    def test_initialized_preparation_unknown_and_known_empty_survive(self):
        for generation, fact in [(5, None), (8, {"roles": {}})]:
            body = records.version7(self.body)
            body["version"] = 20
            state = body["state"]
            state.update(population=None, company_world=None, mission_board=None,
                         world_schedule=None, loan_interest_next=state["date"] + 1,
                         player_convictions=None, social_security=None, initialized_world=fact)
            for mission in state["missions"]:
                mission["contact_terms"] = None
            original = self.write(0, generation, body).read_bytes()
            loaded = self.invoke(readonly=True)
            self.assertEqual(loaded["initialized_world"], fact)
            saved = self.invoke("--save-current", generation)
            self.assertEqual(saved["initialized_world"], fact)
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
            self.assertEqual(wire["state"]["initialized_world"], fact)
            self.assertIsNone(wire["state"]["company_world"])
            self.assertEqual(self.invoke(readonly=True)["initialized_world"], fact)

    def test_initialized_roles_preserve_canonical_owners_across_processes(self):
        body = records.version7(self.body)
        body["version"] = 20
        state = body["state"]
        roles = {"gateway": "127.0.0.1", "internic": "458.615.48.651",
                 "uplink-public": "234.773.0.666", "uplink-internal": "128.185.0.8",
                 "uplink-test": "128.185.0.4", "player-bank": state["account"]["bank"]}
        owner, password = "Lua Owner", "initialized-storage-private-password"
        world = {"companies": [{"name": owner, "mailbox": "", "public_host": roles["uplink-public"],
                  "type": 0, "size": 0, "growth": 0, "alignment": 0, "mailbox_targetable": False}],
                 "computers": []}
        for role, address in roles.items():
            next(host for host in state["hosts"] if host["address"] == address)["targetable"] = False
            fields = {"Name": "Agent", "Password": password, "Security": "5", "Account Number": str(state["account"]["number"])}
            if role == "player-bank":
                fields.update(Name=str(state["account"]["number"]), Security="3")
            world["computers"].append({"address": address, "name": "Lua " + role, "company": owner,
                "security": {"type": 8 if role == "player-bank" else 0, "speed": 5, "action": 9,
                    "systems": [] if role == "gateway" else [{"type": 1, "level": 5, "enabled": False}]},
                "login_difficulty": 300, "running": True, "externally_open": True,
                "records": {"next_id": 10, "entries": [{"id": 7, "fields": fields}]
                            if role in ["uplink-internal", "player-bank"] else []}})
        fact = {"roles": roles}
        state.update(population=None, company_world=world, mission_board=None,
                     world_schedule=None, loan_interest_next=state["date"] + 1,
                     player_convictions=None, social_security=None, initialized_world=fact)
        for mission in state["missions"]:
            mission["contact_terms"] = None
        original = self.write(0, 5, body).read_bytes()
        for computer in world["computers"]:
            computer["cypher_difficulty"] = None
            computer["high_security"] = None
        loaded = self.invoke(readonly=True)
        self.assertEqual(loaded["initialized_world"], fact)
        for slot, generation in [(1, 6), (0, 7)]:
            saved = self.invoke("--save-current", generation - 1)
            for key in ["initialized_world", "date", "random_state", "account", "missions", "messages", "gateway"]:
                self.assertEqual(saved[key], loaded[key])
            self.assertNotIn(password, json.dumps(saved))
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"]["initialized_world"], fact)
            self.assertEqual(wire["state"]["company_world"], current_wire_state(state)["company_world"])
            self.assertEqual(self.invoke(readonly=True)["initialized_world"], fact)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_social_preparation_unknown_and_known_absent_survive(self):
        for generation, fact in [(5, None), (8, {"host": None})]:
            body = records.version7(self.body)
            body["version"] = 18
            state = body["state"]
            state.update(population=None, company_world=None, mission_board=None,
                         world_schedule=None, loan_interest_next=state["date"] + 1,
                         player_convictions=None, social_security=fact)
            for mission in state["missions"]:
                mission["contact_terms"] = None
            original = self.write(0, generation, body).read_bytes()
            loaded = self.invoke(readonly=True)
            self.assertEqual(loaded["social_security"], fact)
            saved = self.invoke("--save-current", generation)
            self.assertEqual(saved["social_security"], fact)
            for key in ["date", "random_state", "account", "missions", "messages"]:
                self.assertEqual(saved[key], loaded[key])
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            self.assertEqual(self.invoke(readonly=True)["social_security"], fact)
            wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"]["social_security"], fact)

    def test_social_role_and_canonical_records_survive_fresh_process_saves(self):
        body = records.version7(self.body)
        body["version"] = 18
        state = body["state"]
        target = next(host for host in state["hosts"] if host["address"] == "128.185.0.4")
        target["targetable"] = False
        password = "social-storage-private-password"
        world = {"companies": [{"name": "Lua Civic Owner", "mailbox": "", "public_host": "",
                  "type": 0, "size": 0, "growth": 0, "alignment": 0, "mailbox_targetable": False}],
                 "computers": [{"address": target["address"], "name": "Lua Civic Store", "company": "Lua Civic Owner",
                  "security": {"type": 0, "speed": 15, "action": 5,
                               "systems": [{"type": 1, "level": 1, "enabled": False}]},
                  "login_difficulty": 120, "running": True, "externally_open": True,
                  "records": {"next_id": 10, "entries": [
                      {"id": 1, "fields": {"Name": "admin", "Password": password, "Security": "1", "Social Security": "-1"}},
                      {"id": 7, "fields": {"Name": "Zoë Human", "D.O.B": "custom date", "Social Security": "Lua number",
                                           "Marital Status": "", "Personal Status": "Lua status\r\n"}}]}}]}
        fact = {"host": target["address"]}
        state.update(population=None, company_world=world, mission_board=None,
                     world_schedule=None, loan_interest_next=state["date"] + 1,
                     player_convictions=None, social_security=fact)
        for mission in state["missions"]:
            mission["contact_terms"] = None
        original = self.write(0, 5, body).read_bytes()
        for computer in world["computers"]:
            computer["cypher_difficulty"] = None
            computer["high_security"] = None
        loaded = self.invoke(readonly=True)
        self.assertEqual(loaded["social_security"], fact)
        self.assertNotIn(password, json.dumps(loaded))
        for slot, generation in [(1, 6), (0, 7)]:
            saved = self.invoke("--save-current", generation - 1)
            for key in ["social_security", "date", "random_state", "account", "missions", "messages"]:
                self.assertEqual(saved[key], loaded[key])
            self.assertNotIn(password, json.dumps(saved))
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"]["generation"], generation)
            self.assertEqual(wire["state"]["social_security"], fact)
            self.assertEqual(wire["state"]["company_world"], current_wire_state(state)["company_world"])
            self.assertEqual(self.invoke(readonly=True)["social_security"], fact)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_population_survives_fresh_process_saves(self):
        body = records.version7(self.body)
        body["version"] = 16
        state = body["state"]
        addresses = [host["address"] for host in state["hosts"]]
        population = {"next_person_id": 8, "academic_host": None, "people": [
            {"id": 7, "name": "Zoë Human", "local_host": addresses[0],
             "remote_host": addresses[1], "phone": addresses[2], "age": 21,
             "photo": 2, "voice": 3, "targetable": True,
             "agent": {"handle": "Alias {name}", "uplink_rating": 7}}]}
        state.update(population=population, company_world=None, mission_board=None,
                     world_schedule=None, loan_interest_next=state["date"] + 1, player_convictions=None)
        for mission in state["missions"]:
            mission["contact_terms"] = None
        original = self.write(0, 5, body).read_bytes()
        loaded = self.invoke(readonly=True)
        saved = self.invoke("--save-current", 5)
        self.assertEqual(saved["random_state"], loaded["random_state"])
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        for slot, generation in [(1, 6), (0, 7)]:
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"]["population"], current_wire_state(state)["population"])
            self.assertEqual(wire["state"]["generation"], generation)
            self.assertEqual(self.invoke(readonly=True)["generation"], generation)
            if slot == 1:
                self.invoke("--save-current", generation)

    def test_explicit_save_persists_custom_schedule_without_reseeding_on_load(self):
        from bank_loan_interest import fixtures as interest_fixtures

        interest_root = self.root / "interest"
        interest_fixtures(interest_root, BASE)
        self.write(0, 1)
        inspected = self.invoke(readonly=True)
        self.assertIsNone(inspected["loan_interest_next"])
        saved = self.invoke("--save-current", 1, packs=[BASE, interest_root / "seed-custom"])
        self.assertEqual(saved["loan_interest_next"], inspected["date"] + 60)
        for key in ["date", "random_state", "account", "messages"]:
            self.assertEqual(saved[key], inspected[key])
        restored = self.invoke(readonly=True)
        self.assertEqual(restored["loan_interest_next"], saved["loan_interest_next"])
        body = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
        self.assertEqual(body["version"], 62)
        self.assertEqual(body["state"]["loan_interest_next"], saved["loan_interest_next"])

    def test_world_capacity_survives_inspection_and_saves(self):
        body = records.world_capacity_body(self.body, 512)
        original = self.write(0, 7, body).read_bytes()
        before = {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
        loaded = self.invoke(readonly=True)
        self.assertEqual({p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}, before)
        self.assertEqual(loaded["random_state"], body["state"]["random_state"])
        for slot,generation in [(1,8),(0,9)]:
            self.invoke("--save-current", generation-1)
            wire = json.loads((self.profiles/f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(body["state"])
            expected["generation"] = generation
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"], expected)
            if slot==1:self.assertEqual((self.profiles/"Agent.state0").read_bytes(), original)

    def test_file_server_layout_survives_quiescent_reselection_and_saves(self):
        root = self.root / "changed-file-server"
        model = json.loads((BASE / "manifest.json").read_text())
        manifest = gameplay_pack(root)
        manifest["dependencies"] = {"hacker-elite":model["version"]}
        manifest["requires"].append("file-server-v1")
        rule = copy.deepcopy(model["behaviors"]["world.file-server"])
        rule["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"factory":rule}
        manifest["replacements"] = {"hacker-elite:world.file-server":"factory"}
        write_json(root / "manifest.json",manifest)
        (root / "scripts/flow.lua").write_text('error("File server inspection must not activate the factory")')
        for captured in [False, True]:
            body = records.password_challenge_body(self.body)
            body["version"] = 52 if captured else 51
            if captured:body["state"]["company_world"]["computers"][0]["layout"] = "file-server"
            generation = 10 if captured else 1
            original = self.write(0,generation,body).read_bytes()
            before = {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            packs = [BASE, root]
            loaded = self.invoke(readonly=True,packs=packs)
            self.assertEqual({p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()},before)
            self.assertEqual(loaded["random_state"],body["state"]["random_state"])
            for slot,current in [(1,generation+1),(0,generation+2)]:
                self.invoke("--save-current",current-1,packs=packs)
                wire=json.loads((self.profiles/f"Agent.state{slot}").read_bytes()[8:-4])
                expected=current_wire_state(body["state"]);expected["generation"]=current
                self.assertEqual(wire["version"],62)
                self.assertEqual(wire["state"],expected)
                if slot==1:self.assertEqual((self.profiles/"Agent.state0").read_bytes(),original)

    def test_hardware_orders_canonicalize_without_changing_lan_layout(self):
        body = records.world_capacity_body(self.body, 4)
        state = body["state"]
        router = state["company_world"]["computers"][-1]
        router["security"]["type"] = 0x40
        router["layout"] = "lan-router"
        state["loan_interest_next"] = None
        order = {"category": "memory", "amount": 8, "price": 3000}
        state["world_schedule"] = {"next_sequence": 4, "events": [
            {"kind": "hardware-warning", "date": state["date"] + 10, "sequence": 1, "hardware": order},
            {"kind": "hardware-install", "date": state["date"] + 20, "sequence": 2, "hardware": order},
            {"kind": "loan-interest", "date": state["date"] + 100, "sequence": 3},
        ]}
        for version, generation in [(64, 5), (65, 15)]:
            with self.subTest(version=version):
                body["version"] = version
                if version == 65:
                    router["lan_topology"] = {"nodes": [{"id": 2, "kind": "router", "x": 0, "y": 0, "visibility": 0}],
                                              "links": []}
                original = self.write(0, generation, body).read_bytes()
                loaded = self.invoke(readonly=True)
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
                saved = self.invoke("--save-current", generation)
                self.assertEqual((saved["generation"], saved["storage"]["slot"]), (generation + 1, 1))
                self.assertEqual(saved["random_state"], loaded["random_state"])
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
                wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
                self.assertEqual(wire["version"], 148)
                queue = copy.deepcopy(state["world_schedule"])
                for row in queue["events"][:2]:
                    payload = row.pop("hardware")
                    row["pack"] = dict(owner="hacker-elite", name=row["kind"],
                                       payload=json.dumps(payload, separators=(",", ":"), sort_keys=True))
                    row["kind"] = "pack-stateless"
                self.assertEqual(wire["state"]["world_schedule"], queue)
                self.assertEqual(wire["state"]["company_world"]["computers"][-1].get("lan_topology"),
                                 router.get("lan_topology"))
                self.assertEqual(self.invoke(readonly=True), saved)

    def test_password_challenges_survive_fresh_process_inspection_and_saves(self):
        root = self.root / "changed-initializer"
        model = json.loads((BASE / "manifest.json").read_text())
        manifest = gameplay_pack(root)
        manifest["dependencies"] = {"hacker-elite":model["version"]}
        manifest["requires"].append("initialized-computers-v3")
        rule = copy.deepcopy(model["behaviors"]["world.initialized-computers"])
        rule["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"initializer":rule}
        manifest["replacements"] = {"hacker-elite:world.initialized-computers":"initializer"}
        write_json(root / "manifest.json",manifest)
        (root / "scripts/flow.lua").write_text('error("Password challenge storage must not initialize")')
        packs = [BASE,root]
        for index, challenge in enumerate([None, {"password":"", "difficulty":-1},
                {"password":"password-gate-private-marker", "difficulty":70},
                {"password":"é"*31+"x", "difficulty":-(2**31)},
                {"password":"x"*63, "difficulty":2**31-1}]):
            body = records.password_challenge_body(self.body)
            if challenge is not None:
                body["state"]["company_world"]["computers"][0]["password_challenge"] = challenge
            else:
                body["version"] = 29
            generation = 10 + index*3
            original = self.write(0,generation,body).read_bytes()
            before = {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            loaded = self.invoke(readonly=True,packs=packs)
            self.assertEqual({p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}, before)
            if challenge and challenge["password"]:
                self.assertNotIn(challenge["password"],json.dumps(loaded,ensure_ascii=False))
            for slot, current in [(1,generation+1),(0,generation+2)]:
                self.invoke("--save-current",current-1,packs=packs)
                wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
                expected = current_wire_state(body["state"])
                expected["generation"] = current
                self.assertEqual(wire["version"],62)
                self.assertEqual(wire["state"],expected)
                self.assertEqual(self.invoke(readonly=True,packs=packs)["random_state"],body["state"]["random_state"])
                if slot == 1:
                    self.assertEqual((self.profiles / "Agent.state0").read_bytes(),original)

    def test_progress_and_seizure_state_survives_reselection_and_terminal_opening_rejects(self):
        body = records.gateway_value_body(self.body)
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-terminal-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("terminal inspection must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        loaded = self.invoke(packs=packs, readonly=True)
        expected = copy.deepcopy(body["state"]["obituary"])
        expected["reason"] = loaded["missions"][0]["description"]
        self.assertEqual(loaded["obituary"], expected)
        self.assertEqual(loaded["gateway"]["proximity"], -(2**31))
        self.assertEqual(loaded["progress"], body["state"]["progress"])
        self.assertEqual(loaded["gateway"]["definition_value"], -(2**31))
        self.invoke("--open", "must-not-read-mask", 123, packs=packs, error="Terminal session presentation is unavailable")
        for slot, generation in ((1, 6), (0, 7)):
            self.invoke("--save-current", generation-1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected_wire = current_wire_state(body["state"])
            expected_wire["generation"] = generation
            self.assertEqual(wire, {**body, "version": 62, "state": expected_wire})
            self.assertEqual(self.invoke(packs=packs, readonly=True)["obituary"], expected)
            self.assertEqual(self.invoke(packs=packs, readonly=True)["progress"], body["state"]["progress"])
            self.assertEqual(self.invoke(packs=[BASE], readonly=True)["obituary"], expected)
            if slot == 1: self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        invalid = copy.deepcopy(body)
        invalid["state"]["world_schedule"]["events"][0]["seizure"]["gateway_id"] = 2**31
        prior = (self.profiles / "Agent.state0").read_bytes()
        self.write(1, 8, invalid)
        self.invoke(packs=packs, error="invalid-fields", readonly=True)
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), prior)

    def test_person_name_pools_survive_reselected_inspection_and_saves(self):
        body = records.administrator_body(self.body)
        body["version"] = 35
        body["state"]["person_names"] = {"forenames": "Ada\nZoë", "surnames": "",
                                         "aliases": "Alias Alias\t" + "x" * 65522 + "é"}
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-person-name-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("Naming storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]

        def inspect(selected, error=None):
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            loaded = self.invoke(packs=selected, error=error, readonly=True)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}, before)
            return loaded

        loaded = inspect(packs)
        invalid = copy.deepcopy(body)
        invalid["state"]["person_names"]["surnames"] = "x" * 65537
        invalid_slot = self.write(1, 6, invalid)
        inspect(packs, "invalid-fields")
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        invalid_slot.unlink()
        for slot, generation in ((1, 6), (0, 7)):
            self.invoke("--save-current", generation - 1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(body["state"])
            expected["generation"] = generation
            self.assertEqual(wire, {**body, "version": 62, "state": expected})
            expected_output = {**loaded, "generation": generation, "storage": {**loaded["storage"], "slot": slot}}
            self.assertEqual(inspect(packs), expected_output)
            self.assertEqual(inspect([BASE]), expected_output)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_gateway_instance_id_survives_reselected_inspection_and_saves(self):
        body = records.administrator_body(self.body)
        body["version"] = 34
        body["state"]["gateway"]["instance_id"] = -(2**31)
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-gateway-identity-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("Gateway storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        def inspect(selected, error=None):
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            loaded = self.invoke(packs=selected, error=error, readonly=True)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}, before)
            return loaded
        loaded = inspect(packs)
        self.assertEqual(loaded["gateway"]["instance_id"], -(2**31))
        for value in (False, 0.0, "0", -(2**31)-1, 2**31):
            invalid = copy.deepcopy(body)
            invalid["state"]["gateway"]["instance_id"] = value
            invalid_slot = self.write(1, 6, invalid)
            inspect(packs, "invalid-fields")
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            invalid_slot.unlink()
        for slot, generation in ((1, 6), (0, 7)):
            self.invoke("--save-current", generation - 1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(body["state"])
            expected["generation"] = generation
            self.assertEqual(wire, {**body, "version": 62, "state": expected})
            expected_output = {**loaded, "generation": generation, "storage": {**loaded["storage"], "slot": slot}}
            self.assertEqual(inspect(packs), expected_output)
            self.assertEqual(inspect([BASE]), expected_output)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_company_administrators_survive_reselected_inspection_and_saves(self):
        body = records.administrator_body(self.body)
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-company-administrator-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("Administrator storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        def inspect(selected, error=None):
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            loaded = self.invoke(packs=selected, error=error, readonly=True)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}, before)
            return loaded
        loaded = inspect(packs)
        invalid = copy.deepcopy(body)
        invalid["state"]["company_world"]["companies"][0]["administrator"] = "x" * 128
        invalid_slot = self.write(1, 6, invalid)
        inspect(packs, "invalid-fields")
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        invalid_slot.unlink()
        for slot, generation in ((1, 6), (0, 7)):
            self.invoke("--save-current", generation - 1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(body["state"])
            expected["generation"] = generation
            self.assertEqual(wire, {**body, "version": 62, "state": expected})
            expected_output = {**loaded, "generation": generation, "storage": {**loaded["storage"], "slot": slot}}
            self.assertEqual(inspect(packs), expected_output)
            self.assertEqual(inspect([BASE]), expected_output)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_legal_news_opening_preserves_captured_facts(self):
        body = records.legal_news_body(self.body)
        body["state"]["missions"] = []
        body["state"]["boot_complete"] = True
        self.write(0, 5, body)
        saved = self.invoke(readonly=True)
        opened = self.invoke("--open", self.mask, 12345, readonly=True)
        self.assertEqual(opened["opening"]["origin"], "restored")
        self.assertEqual(opened["news"], saved["news"])
        self.assertEqual(opened["legal_events"], saved["legal_events"])
        self.assertEqual(opened["random_state"], saved["random_state"])

    def test_legal_news_survives_reselection_and_failed_publication(self):
        body = records.legal_news_body(self.body)
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-legal-news-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("legal news storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        loaded = self.invoke(packs=packs, readonly=True)
        self.assertEqual([item["type"] for item in loaded["news"]], [2, -(2**31), 2**31-1])
        self.assertEqual(loaded["news"][0]["data2"], " ")
        self.assertEqual(loaded["news"][1]["details"], "")
        self.assertIsNone(loaded["news"][2]["details"])
        invalid = copy.deepcopy(body)
        invalid["state"]["world_schedule"]["events"][0]["legal"]["wrapped_date"] = 0
        invalid_slot = self.write(1, 6, invalid)
        self.invoke(packs=packs, readonly=True, error="invalid-fields")
        invalid_slot.unlink()
        blocked = self.profiles / "Agent.state1"
        blocked.mkdir()
        self.invoke("--save-current", 5, packs=packs, error="not-regular")
        blocked.rmdir()
        for slot, generation, selected in ((1, 6, packs), (0, 7, [BASE])):
            self.invoke("--save-current", generation - 1, packs=selected)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = copy.deepcopy(body)
            expected["version"] = 62
            expected["state"]["generation"] = generation
            self.assertEqual(wire, expected)
            observed = self.invoke(packs=selected, readonly=True)
            self.assertEqual(observed["legal_events"], loaded["legal_events"])
            self.assertEqual(observed["news"], loaded["news"])
            self.assertEqual(observed["random_state"], loaded["random_state"])
            if slot == 1: self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_actor_connections_survive_reselected_inspection_and_failed_publication(self):
        body = records.actor_body(self.body)
        body["state"] = current_wire_state(body["state"])
        body["version"] = 46
        state = body["state"]
        person = state["population"]["people"][0]
        person["connection"] = {"trace": 255, "cursor": -(2**31),
                                "route": [person["local_host"], "127.0.0.1", person["local_host"]]}
        state["actor_world"]["mailboxes"][0]["connection"] = {"trace": 0, "cursor": 0, "route": []}
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-connection-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("connection storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        before = snapshot(self.profiles)
        loaded = self.invoke(packs=packs, readonly=True)
        self.assertEqual(snapshot(self.profiles), before)
        invalid = copy.deepcopy(body)
        invalid["state"]["population"]["people"][0]["connection"]["trace"] = 256
        invalid_slot = self.write(1, 6, invalid)
        invalid_before = snapshot(self.profiles)
        self.invoke(packs=packs, readonly=True, error="invalid-fields")
        self.assertEqual(snapshot(self.profiles), invalid_before)
        invalid_slot.unlink()
        blocked = self.profiles / "Agent.state1"
        blocked.mkdir()
        before = snapshot(self.profiles)
        self.invoke("--save-current", 5, packs=packs, error="not-regular")
        self.assertEqual(snapshot(self.profiles), before)
        blocked.rmdir()
        for slot, generation, selected in ((1, 6, packs), (0, 7, [BASE])):
            self.invoke("--save-current", generation - 1, packs=selected)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = copy.deepcopy(body)
            expected["version"] = 62
            expected["state"]["generation"] = generation
            self.assertEqual(wire, expected)
            expected_output = {**loaded, "generation": generation, "storage": {**loaded["storage"], "slot": slot}}
            self.assertEqual(self.invoke(packs=selected, readonly=True), expected_output)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_mailbox_remote_host_survives_readonly_and_saved_publication(self):
        body = records.actor_body(self.body)
        body["state"] = current_wire_state(body["state"])
        body["version"] = 54
        mailbox = body["state"]["actor_world"]["mailboxes"][0]
        mailbox["remote_host"] = body["state"]["population"]["people"][0]["local_host"]
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-remote-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("remote host inspection must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        before = snapshot(self.profiles)
        self.invoke(packs=packs, readonly=True)
        self.assertEqual(snapshot(self.profiles), before)
        blocked = self.profiles / "Agent.state1"
        blocked.mkdir()
        blocked_before = snapshot(self.profiles)
        self.invoke("--save-current", 5, packs=packs, error="not-regular")
        self.assertEqual(snapshot(self.profiles), blocked_before)
        blocked.rmdir()
        self.invoke("--save-current", 5, packs=packs)
        wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
        expected = copy.deepcopy(body)
        expected["version"] = 62
        expected["state"]["generation"] = 6
        self.assertEqual(wire, expected)
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        legacy = copy.deepcopy(body); legacy["version"] = 53
        self.write(0, 7, legacy)
        self.invoke(packs=packs, readonly=True, error="invalid-fields")

    def test_actor_ratings_survive_changed_rules_and_failed_publication(self):
        body = records.actor_body(self.body)
        body["state"] = current_wire_state(body["state"])
        body["version"] = 46
        state = body["state"]
        state["population"]["people"][0]["ratings"] = {
            "uplink": -(2**31), "neuromancer": 0, "credit": 2**31-1,
            "uplink_score": 0, "neuromancer_score": -(2**31)}
        state["actor_world"]["mailboxes"][0]["ratings"] = {
            "uplink": None, "neuromancer": -(2**31), "credit": 0,
            "uplink_score": 2**31-1, "neuromancer_score": None}
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-rating-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("rating storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        self.invoke(packs=packs, readonly=True)
        blocked = self.profiles / "Agent.state1"
        blocked.mkdir()
        before = snapshot(self.profiles)
        self.invoke("--save-current", 5, packs=packs, error="not-regular")
        self.assertEqual(snapshot(self.profiles), before)
        blocked.rmdir()
        self.invoke("--save-current", 5, packs=packs)
        saved = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
        expected = copy.deepcopy(body)
        expected["version"] = 62
        expected["state"]["generation"] = 6
        self.assertEqual(saved, expected)
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        self.invoke(packs=[BASE], readonly=True)

    def test_actor_cohort_survives_reselected_inspection_and_saves(self):
        body = records.actor_body(self.body)
        state = body["state"]
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-actor-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("actor storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        def inspect(selected, error=None):
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            loaded = self.invoke(packs=selected, error=error, readonly=True)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}, before)
            return loaded
        loaded = inspect(packs)
        invalid = copy.deepcopy(body)
        invalid["state"]["actor_world"]["order"].append({"kind": "player"})
        invalid_slot = self.write(1, 6, invalid)
        inspect(packs, "invalid-fields")
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        invalid_slot.unlink()
        for slot, generation in ((1, 6), (0, 7)):
            self.invoke("--save-current", generation - 1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected["generation"] = generation
            self.assertEqual(wire, {**body, "version": 62, "state": expected})
            expected_output = {**loaded, "generation": generation, "storage": {**loaded["storage"], "slot": slot}}
            self.assertEqual(inspect(packs), expected_output)
            self.assertEqual(inspect([BASE]), expected_output)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_trace_receivers_survive_reselected_inspection_and_saves(self):
        body = records.trace_receiver_body(self.body)
        state = body["state"]
        original = self.write(0, 5, body).read_bytes()
        replacement = self.root / "never-run-trace-storage"
        records.custom(replacement)
        for name in ("flow.lua", "locations.lua", "date.lua"):
            (replacement / "scripts" / name).write_text('error("storage must not execute Lua")', encoding="utf-8")
        packs = [BASE, replacement]
        def inspect(selected, error=None):
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            loaded = self.invoke(packs=selected, error=error, readonly=True)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}, before)
            return loaded
        loaded = inspect(packs)
        for path in (("missions", 0), ("mission_board", "offers", 0, "mission")):
            invalid = copy.deepcopy(body)
            mission = invalid["state"]
            for key in path:
                mission = mission[key]
            mission["trace_receiver"] = "é" * 32
            bad_slot = self.write(1, 6, invalid)
            inspect(packs, "invalid-fields")
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            bad_slot.unlink()
        for slot, generation in ((1, 6), (0, 7)):
            self.invoke("--save-current", generation - 1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected["generation"] = generation
            self.assertEqual(wire, {**body, "version": 62, "state": expected})
            expected_output = {**loaded, "generation": generation,
                               "storage": {**loaded["storage"], "slot": slot}}
            self.assertEqual(inspect(packs), expected_output)
            self.assertEqual(inspect([BASE]), expected_output)
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_revelation_known_clean_and_unknown_survive_saved_restart(self):
        for value in [None, 0.0, 1.25]:
            with self.subTest(value=value):
                for path in self.profiles.glob("Agent.state*"):
                    path.unlink()
                body = records.password_challenge_body(self.body)
                body["version"] = 60
                target = body["state"]["company_world"]["computers"][0]
                if value is not None:
                    target["revelation_version"] = value
                original = self.write(0, 5, body).read_bytes()
                loaded = self.invoke(readonly=True)
                for slot, generation in [(1, 6), (0, 7)]:
                    before = snapshot(self.profiles)
                    self.invoke(readonly=True)
                    self.assertEqual(snapshot(self.profiles), before)
                    self.invoke("--save-current", generation - 1)
                    wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
                    self.assertEqual(wire["version"], 62)
                    saved = wire["state"]["company_world"]["computers"][0]
                    self.assertEqual(saved.get("revelation_version"), value)
                    self.assertEqual("revelation_version" in saved, value is not None)
                    restored = self.invoke(readonly=True)
                    self.assertEqual(restored, {**loaded, "generation": generation,
                        "storage": {**loaded["storage"], "slot": slot}})
                    if slot == 1:
                        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_known_empty_trace_receivers_remain_distinct_after_resaving(self):
        body = records.trace_receiver_body(self.body)
        body["version"] = 59
        state = body["state"]
        state["missions"][0]["trace_receiver"] = ""
        state["mission_board"]["offers"][0]["mission"].pop("trace_receiver")
        self.write(0, 5, body)
        replacement = self.root / "never-run-empty-trace-storage"
        pack = gameplay_pack(replacement)
        model = json.loads((BASE / "manifest.json").read_text())
        pack["dependencies"] = {"hacker-elite": model["version"]}
        pack["requires"].append("trace-user-mission-v1")
        rule = copy.deepcopy(model["behaviors"]["missions.trace-user"])
        rule["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"query": rule}
        pack["replacements"] = {"hacker-elite:missions.trace-user": "query"}
        (replacement / rule["script"]).write_text('error("inspection must not run trace query")')
        write_json(replacement / "manifest.json", pack)
        packs = [BASE, replacement]
        def stamp():
            return {p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                    for p in self.profiles.iterdir() if p.is_file()}
        before = stamp()
        loaded = self.invoke(packs=packs, readonly=True)
        self.assertEqual(stamp(), before)
        for slot, generation in ((1, 6), (0, 7)):
            self.invoke("--save-current", generation - 1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected["generation"] = generation
            self.assertEqual(wire, {**body, "version": 62, "state": expected})
            before = stamp()
            current = self.invoke(packs=[BASE], readonly=True)
            self.assertEqual(stamp(), before)
            self.assertEqual(current["generation"], generation)
            self.assertEqual(current["missions"], loaded["missions"])

    def test_daily_phase_survives_fresh_process_inspection_and_resaving(self):
        for flag in [None, False, True]:
            with self.subTest(flag=flag):
                for slot in [0, 1]:
                    (self.profiles / f"Agent.state{slot}").unlink(missing_ok=True)
                body = records.account_change_body(self.body); body["version"] = 48
                state = body["state"]; state["loan_interest_next"] = None
                queue = dict(next_sequence=2, events=[dict(kind="loan-interest", date=state["date"]+100, sequence=1)])
                state["world_schedule"] = queue
                if flag is not None: queue["mission_due_enabled"] = flag
                if flag:
                    queue["events"].insert(0, dict(kind="mission-due-check", date=1, sequence=2))
                    queue["next_sequence"] = 3
                original = self.write(0, 5, body).read_bytes()
                loaded = self.invoke(readonly=True)
                expected_queue = copy.deepcopy(queue)
                if flag:
                    row = expected_queue["events"][0]
                    row["kind"] = "pack-stateless"
                    row["pack"] = dict(owner="hacker-elite", name="mission-due-check", payload="")
                for slot, generation in [(1, 6), (0, 7)]:
                    saved = self.invoke("--save-current", generation-1)
                    wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
                    self.assertEqual(wire["version"], 148 if flag else 62)
                    self.assertEqual(wire["state"]["world_schedule"], expected_queue)
                    self.assertEqual(saved.get("mission_due"), loaded.get("mission_due"))
                    self.assertEqual(saved["random_state"], loaded["random_state"])
                    self.assertEqual(saved["date"], loaded["date"])
                    self.assertEqual(self.invoke(readonly=True), saved)
                    if slot == 1: self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_all_file_theft_objectives_are_quiescent_and_survive_slots_and_reselection(self):
        body = records.all_file_theft_body(self.body)
        original = self.write(0,5,body).read_bytes()
        root = self.root / "all-theft-inspection"
        replacement = gameplay_pack(root)
        model = json.loads((BASE / "manifest.json").read_text())
        replacement["id"] = "org.example.all-theft-inspection"
        replacement["dependencies"] = {"hacker-elite":model["version"]}
        replacement["requires"].append("all-file-theft-v1")
        declaration = copy.deepcopy(model["behaviors"]["missions.all-file-theft"])
        declaration["script"] = "scripts/flow.lua"
        replacement["behaviors"] = {"trap":declaration}
        replacement["replacements"] = {"hacker-elite:missions.all-file-theft":"trap"}
        (root / "scripts/flow.lua").write_text('error("ALL theft inspection executed gameplay")')
        write_json(root / "manifest.json",replacement)
        packs = [BASE,root]
        def inspect(error=None):
            before = {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            result = self.invoke(packs=packs,error=error,readonly=True)
            self.assertEqual(before,{p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()})
            return result
        loaded = inspect()
        self.assertEqual(loaded["missions"][0]["all_file_theft"],body["state"]["missions"][0]["all_file_theft"])
        for field,value in [("file_count",1.0),("category",None),("delivery","missing")]:
            invalid = copy.deepcopy(body);invalid["state"]["missions"][0]["all_file_theft"][field] = value
            bad = self.write(1,6,invalid)
            inspect("invalid-fields")
            self.assertEqual((self.profiles/"Agent.state0").read_bytes(),original)
            bad.unlink()
        for slot,generation in [(1,6),(0,7)]:
            self.invoke("--save-current",generation-1,packs=packs)
            wire = json.loads((self.profiles/f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(body["state"]);expected["generation"] = generation
            self.assertEqual(wire["version"],62)
            self.assertEqual(wire["state"],expected)
            self.assertEqual(inspect()["missions"],loaded["missions"])
            self.assertEqual(self.invoke(readonly=True)["missions"],loaded["missions"])
            if slot==1:self.assertEqual((self.profiles/"Agent.state0").read_bytes(),original)

    def test_fine_objectives_are_quiescent_and_survive_slots_and_reselection(self):
        body = records.fine_body(self.body)
        original = self.write(0, 5, body).read_bytes()
        root = self.root / "fine-inspection"
        replacement = gameplay_pack(root)
        model = json.loads((BASE / "manifest.json").read_text())
        replacement["id"] = "org.example.fine-inspection"
        replacement["dependencies"] = {"hacker-elite": model["version"]}
        replacement["requires"].append("world-mail-v9")
        declaration = copy.deepcopy(model["behaviors"]["world.mail"])
        declaration["script"] = "scripts/flow.lua"
        replacement["behaviors"] = {"trap": declaration}
        replacement["replacements"] = {"hacker-elite:world.mail": "trap"}
        (root / "scripts/flow.lua").write_text('error("Fine inspection executed gameplay")')
        write_json(root / "manifest.json", replacement)
        packs = [BASE, root]
        def inspect(error=None):
            before = {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            result = self.invoke(packs=packs, error=error, readonly=True)
            self.assertEqual(before,{p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()})
            return result
        loaded = inspect()
        objective = loaded["missions"][0]["fine"]
        self.assertEqual(objective["payer"], "Captured old payer é")
        self.assertEqual(objective["due_date"], 1)
        self.assertEqual(objective["destination"]["number"], -(2**31))
        self.invoke("--open", self.mask, 12345, packs=packs, error="Fine offer or NPC execution is unavailable", readonly=True)
        for field, value in [("amount", 1.0), ("due_date", 0), ("payer", "")]:
            invalid = copy.deepcopy(body);invalid["state"]["missions"][0]["fine"][field] = value
            bad = self.write(1, 6, invalid)
            inspect("invalid-fields")
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            bad.unlink()
        for slot, generation in [(1,6),(0,7)]:
            self.invoke("--save-current", generation-1, packs=packs)
            wire = json.loads((self.profiles/f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(body["state"]);expected["generation"] = generation
            self.assertEqual(wire["version"],62)
            self.assertEqual(wire["state"],expected)
            self.assertEqual(inspect()["missions"],loaded["missions"])
            self.assertEqual(self.invoke(readonly=True)["missions"],loaded["missions"])
            if slot==1:self.assertEqual((self.profiles/"Agent.state0").read_bytes(),original)

    def test_account_change_objectives_survive_reselected_inspection_and_saves(self):
        body = records.account_change_body(self.body)
        state = body["state"]
        original = self.write(0, 5, body).read_bytes()
        root = self.root / "query-after-save"
        replacement = gameplay_pack(root)
        model = json.loads((BASE / "manifest.json").read_text())
        replacement["id"] = "org.example.saved-account-change"
        replacement["dependencies"] = {"hacker-elite": model["version"]}
        replacement["requires"].append("account-change-mission-v1")
        rule = copy.deepcopy(model["behaviors"]["missions.account-change"])
        rule["script"] = "scripts/flow.lua"
        replacement["behaviors"] = {"query": rule}
        replacement["replacements"] = {"hacker-elite:missions.account-change": "query"}
        (root / "scripts/flow.lua").write_text('error("account-change-private-error")', encoding="utf-8")
        write_json(root / "manifest.json", replacement)
        packs = [BASE, root]
        def inspect(selected, error=None):
            def stamp():
                return {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir() if p.is_file()}
            before = stamp()
            result = self.invoke(packs=selected, error=error, readonly=True)
            self.assertEqual(stamp(), before)
            return result
        loaded = inspect(packs)
        self.assertEqual(loaded["missions"][0]["account_change"], state["missions"][0]["account_change"])
        for error, edit in [("invalid-fields", lambda value: value["state"]["missions"][0]["account_change"].update(amount=1.0)),
                            ("version", lambda value: value.update(version=0))]:
            invalid = copy.deepcopy(body)
            edit(invalid)
            bad_slot = self.write(1, 6, invalid)
            inspect(packs, error)
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            bad_slot.unlink()
        for slot, generation in [(1, 6), (0, 7)]:
            self.invoke("--save-current", generation-1, packs=packs)
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            expected = current_wire_state(state)
            expected["generation"] = generation
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"], expected)
            self.assertEqual(inspect(packs)["missions"], loaded["missions"])
            self.assertEqual(inspect([BASE])["missions"], loaded["missions"])
            if slot == 1: self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_financial_objectives_survive_inspection_and_fresh_process_saves(self):
        body = records.version7(self.body)
        body["version"] = 24
        state = body["state"]
        state.update(population=None, company_world=None, mission_board=None, world_schedule=None,
                     loan_interest_next=state["date"] + 1, player_convictions=None,
                     social_security=None, initialized_world=None, criminal=None,
                     high_security_hacks=None, financial=None)
        for mode, number, receiver in [("Balance", -2147483648, None), ("Loan", 0, None),
                                       ("TraceTransfer", 2147483647, "Captured Élodie")]:
            body["version"] = 26 if receiver else 24
            objective = {"account": number, "mode": mode}
            if receiver: objective["receiver"] = receiver
            for mission in state["missions"]:
                mission.update(type=3, data="", display_file="", contact_terms=None,
                               financial_query=objective)
                mission["details"]["arguments"]["target_file"]["value"] = ""
            original = self.write(0, 5, body).read_bytes()
            loaded = self.invoke(readonly=True)
            self.assertEqual(loaded["missions"][0]["financial_query"], {**objective, "receiver": receiver})
            self.invoke("--save-current", 5)
            wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
            self.assertEqual(wire["version"], 62)
            expected = current_wire_state(state)
            expected["generation"] = 6
            self.assertEqual(wire["state"], expected)
            self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
            restored = self.invoke(readonly=True)
            self.assertEqual(restored["missions"], loaded["missions"])
            (self.profiles / "Agent.state1").unlink()

    def test_record_change_objectives_survive_fresh_process_saves(self):
        body = records.version7(self.body)
        body["version"] = 17
        state = body["state"]
        state.update(population=None, company_world=None, mission_board=None,
                     world_schedule=None, loan_interest_next=state["date"] + 1, player_convictions=None)
        objective = {"record": "Zoë; Smith", "field": "University",
                     "first_fragment": "Résumé\r\n", "second_fragment": ""}
        for mission in state["missions"]:
            mission.update(type=4, data="", display_file="", contact_terms=None,
                           record_change=copy.deepcopy(objective))
        original = self.write(0, 5, body).read_bytes()
        loaded = self.invoke(readonly=True)
        self.assertEqual(loaded["missions"][0]["record_change"], objective)
        for slot, generation in [(1, 6), (0, 7)]:
            saved = self.invoke("--save-current", generation - 1)
            self.assertEqual(saved["random_state"], loaded["random_state"])
            self.assertEqual(saved["date"], loaded["date"])
            wire = json.loads((self.profiles / f"Agent.state{slot}").read_bytes()[8:-4])
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"]["missions"], state["missions"])
            self.assertEqual(wire["state"]["generation"], generation)
            restored = self.invoke(readonly=True)
            self.assertEqual(restored["missions"], saved["missions"])
            if slot == 1:
                self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)

    def test_recognized_damage_recovers_but_load_never_repairs(self):
        self.write(0, 5)
        path = self.write(1, 6)
        damaged = bytearray(path.read_bytes())
        damaged[-1] ^= 1
        for payload in [
            bytes(damaged),
            records.MAGIC,
            records.MAGIC + b"x" * (4 * 1024 * 1024),
        ]:
            with self.subTest(length=len(payload)):
                path.write_bytes(payload)
                selected = self.invoke(readonly=True)
                self.assertEqual(
                    (selected["generation"], selected["storage"]["slot"]), (5, 0)
                )
                self.assertTrue(selected["storage"]["recovered"])
        repaired = self.invoke("--save-current", 5)
        self.assertEqual((repaired["generation"], repaired["storage"]["slot"]), (6, 1))
        self.assertFalse(self.invoke(readonly=True)["storage"]["recovered"])
        (self.profiles / "Agent.state0").unlink()
        path.write_bytes(bytes(damaged))
        self.invoke(error="checksum")
        self.invoke("--create", self.mask, 12345, error="checksum")

    def test_all_deletion_category_survives_save_and_unknown_migration(self):
        body = records.all_file_theft_body(self.body)
        body["version"] = 55
        owners = [*body["state"]["missions"], *(o["mission"] for o in body["state"]["mission_board"]["offers"])]
        for index, mission in enumerate(owners):
            del mission["all_file_theft"]
            mission.update(type=2, all_deletion_category="Captured category é" if index == 0 else "")
        for generation, known in [(7, True), (15, False)]:
            if not known:
                body["version"] = 54
                for mission in owners: del mission["all_deletion_category"]
            self.write(0, generation, body)
            def stamp():
                return {p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                        for p in self.profiles.iterdir() if p.is_file()}
            before = stamp()
            loaded = self.invoke(readonly=True)
            self.assertEqual(stamp(), before)
            if known: self.assertEqual(loaded["missions"][0]["all_deletion_category"], "Captured category é")
            else: self.assertNotIn("all_deletion_category", loaded["missions"][0])
            self.invoke("--save-current", generation)
            wire = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
            expected = current_wire_state(body["state"]); expected["generation"] = generation + 1
            self.assertEqual(wire["version"], 62)
            self.assertEqual(wire["state"], expected)
            before = stamp(); self.invoke(readonly=True)
            self.assertEqual(stamp(), before)

    def test_frame_user_objective_can_be_inspected_and_resaved(self):
        self.write(0, 1)
        self.invoke("--save-current", 1)
        body = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
        mission = body["state"]["missions"][0]
        mission.update(type=5, data="Captured person é", target="", display_file="", frame_user_crime="HACKING")
        self.write(0, 3, body)
        loaded = self.invoke(readonly=True)["missions"][0]
        self.assertEqual((loaded["data"], loaded["target"], loaded["frame_user_crime"]), ("Captured person é", "", "HACKING"))
        self.invoke("--save-current", 3)
        resumed = json.loads((self.profiles / "Agent.state1").read_bytes()[8:-4])
        self.assertEqual(resumed["state"]["missions"][0], mission)

    def test_valid_checksum_semantic_errors_never_fall_back(self):
        self.write(0, 1)
        changes = []
        body = copy.deepcopy(self.body)
        body["version"] = 0
        changes.append((records.record(body), "version"))
        body = copy.deepcopy(self.body)
        body["profile"]["registration"]["password"] = "another code"
        changes.append((records.record(body), "agent-mismatch"))
        body = copy.deepcopy(self.body)
        body["profile"]["gameplay"]["runtime_contract"] = "tampered-runtime"
        changes.append((records.record(body), "invalid-fields"))
        body = copy.deepcopy(self.body)
        body["state"]["links"] = ["127.0.0.1", "127.0.0.1"]
        changes.append((records.record(body), "invalid-fields"))
        changes.append((b"UPLKSESS opaque source record", "unsupported-format"))
        path = self.profiles / "Agent.state1"
        for payload, error in changes:
            with self.subTest(error=error):
                path.write_bytes(payload)
                self.invoke(error=error)
                self.invoke("--save-current", 1, error=error)

    def test_conflicting_generations_and_exhaustion_preserve_records(self):
        self.write(0, 7)
        self.write(1, 7)
        self.invoke(error="conflicting-generations")
        (self.profiles / "Agent.state0").unlink()
        self.write(1, 4294967295)
        self.assertEqual(self.invoke(readonly=True)["generation"], 4294967295)
        self.invoke("--save-current", 4294967295, error="generation-limit")

    def test_nonregular_and_aliased_slot_entries_are_rejected(self):
        self.write(0, 1)
        peer = self.profiles / "Agent.state1"
        peer.mkdir()
        self.invoke(error="not-regular")
        peer.rmdir()
        try:
            os.link(self.profiles / "Agent.state0", peer)
        except OSError as error:
            self.skipTest(f"Hard links unavailable: {error}")
        self.invoke(error="aliased")
        peer.unlink()
        alternate = self.profiles / "agent.state0"
        (self.profiles / "Agent.state0").rename(alternate)
        if "agent.state0" in {p.name for p in self.profiles.iterdir()}:
            self.invoke(error="aliased")

    def test_fresh_completion_required_before_any_slot_or_write(self):
        self.write(0, 1)
        (self.profiles / "Agent.tmp").unlink()
        self.invoke(error="checkpoint")
        self.invoke("--create", self.mask, 12345, error="checkpoint")
        fixture.checkpoint(self.profiles, [BASE])
        self.assertTrue(self.invoke(readonly=True)["found"])

    def test_symbolic_slot_is_not_followed_or_replaced(self):
        self.write(0, 1)
        target = self.root / "external.state"
        payload = records.record(self.body)
        target.write_bytes(payload)
        try:
            (self.profiles / "Agent.state1").symlink_to(target)
        except OSError as error:
            self.skipTest(f"Symbolic links unavailable: {error}")
        self.invoke(error="not-regular")
        self.invoke("--save-current", 1, error="not-regular")
        self.assertEqual(target.read_bytes(), payload)

    def test_saved_bank_robbery_events(self):
        self.write(0, 1)
        self.invoke('--save-current', 1)
        body = json.loads((self.profiles / 'Agent.state1').read_bytes()[8:-4])
        for slot in (0, 1): (self.profiles / f'Agent.state{slot}').unlink()
        replacement = self.root / 'robbery-rules'
        records.custom(replacement)
        for name in ['flow.lua', 'locations.lua', 'date.lua']:
            (replacement / 'scripts' / name).write_text('error("robbery storage must not execute Lua")')
        packs = [BASE, replacement]
        fixture.checkpoint(self.profiles, packs)
        body['profile'] = json.loads((self.profiles / 'Agent.tmp').read_bytes()[8:-4])
        state = body['state']; state['loan_interest_next'] = None
        payload = dict(source_bank='é' * 63 + 'x', source_account='0012', destination_bank='retired bank',
                       destination_account='+012', amount=-(2**31), attempt_date=2**32-1)
        empty = dict(source_bank='', source_account='', destination_bank='', destination_account='',
                     amount=2**31-1, attempt_date=1)
        events = [dict(kind='bank-robbery', date=state['date']+5, sequence=2, robbery=payload),
                  dict(kind='bank-robbery', date=state['date']+5, sequence=3, robbery=empty),
                  dict(kind='loan-interest', date=state['date']+100, sequence=1)]
        body['version'] = 51
        state['world_schedule'] = dict(next_sequence=4, mission_due_enabled=False, events=events)
        self.write(0, 17, body)
        loaded = self.invoke(packs=packs, readonly=True)
        self.assertEqual(loaded['robbery_events'], events[:2])
        legacy = copy.deepcopy(body); legacy['version'] = 50
        legacy['state']['world_schedule']['events'] = events[2:]
        self.write(0, 17, legacy)
        self.assertNotIn('robbery_events', self.invoke(packs=packs, readonly=True))
        legacy['state']['world_schedule']['events'] = events
        self.write(0, 17, legacy)
        self.invoke(packs=packs, error='invalid-fields', readonly=True)
        future = copy.deepcopy(body); future['version'] = 2**32
        self.write(0, 17, future)
        self.invoke(packs=packs, error='version', readonly=True)
        full = copy.deepcopy(body)
        full['state']['world_schedule']['events'] = [
            {**events[0], 'sequence': index} for index in range(2, 257)] + events[2:]
        full['state']['world_schedule']['next_sequence'] = 258
        self.write(0, 17, full)
        self.assertEqual(len(self.invoke(packs=packs, readonly=True)['robbery_events']), 255)
        full['state']['world_schedule']['events'].insert(255, {**events[0], 'sequence': 257})
        self.write(0, 17, full)
        self.invoke(packs=packs, error='invalid-fields', readonly=True)
        bad_events = [None, {**events[0], 'robbery': None}, {**events[0], 'date': 0},
                      {**events[0], 'sequence': 0},
                      {**events[0], 'kind': 'security-reset'}, {**events[0], 'agent': 'PLAYER'},
                      {**events[0], 'robbery': {**payload, 'extra': 1}}]
        missing = copy.deepcopy(events[0]); missing.pop('robbery'); bad_events.append(missing)
        for key in payload:
            value = copy.deepcopy(events[0]); value['robbery'].pop(key); bad_events.append(value)
        for key in ['source_bank', 'source_account', 'destination_bank', 'destination_account']:
            for value in [42, 'x'*128, 'é'*64, 'embedded\0key']:
                bad_events.append({**events[0], 'robbery': {**payload, key: value}})
        for key, values in [('amount', [-(2**31)-1, 2**31, 1.0, True]),
                            ('attempt_date', [0, -1, 2**32, 1.0, True])]:
            for value in values: bad_events.append({**events[0], 'robbery': {**payload, key: value}})
        for event in bad_events:
            invalid = copy.deepcopy(body); invalid['state']['world_schedule']['events'][0] = event
            self.write(0, 17, invalid)
            self.invoke(packs=packs, error='invalid-fields', readonly=True)
        original = self.write(0, 17, body).read_bytes()
        canonical = copy.deepcopy(body)
        canonical['version'] = 148
        packed_events = [
            {
                'kind': 'pack-stateless', 'date': event['date'], 'sequence': event['sequence'],
                'pack': {'owner': 'hacker-elite', 'name': 'bank-robbery',
                         'payload': json.dumps(event['robbery'], ensure_ascii=False, separators=(',', ':'), sort_keys=True)},
            }
            for event in events[:2]
        ] + events[2:]
        canonical['state']['world_schedule']['events'] = packed_events
        for generation, selection in [(18, packs), (19, [BASE])]:
            saved = self.invoke('--save-current', generation-1, packs=selection)
            self.assertEqual(saved['robbery_events'], events[:2])
            self.assertEqual(saved['random_state'], loaded['random_state'])
            self.assertEqual(saved['date'], loaded['date'])
            wire = json.loads((self.profiles / f'Agent.state{saved["storage"]["slot"]}').read_bytes()[8:-4])
            self.assertEqual(wire, {**canonical, 'state': {**canonical['state'], 'generation': generation}})
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}
            self.assertEqual(self.invoke(packs=selection, readonly=True), saved)
            self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}, before)
            if generation == 18: self.assertEqual((self.profiles / 'Agent.state0').read_bytes(), original)
        invalid = copy.deepcopy(wire)
        invalid['state']['world_schedule']['events'][0]['pack']['payload'] = json.dumps({**payload, 'attempt_date': 0})
        (self.profiles / 'Agent.state0').write_bytes(records.record(invalid))
        self.invoke(packs=packs, error='invalid-fields', readonly=True)

        packed = copy.deepcopy(body)
        packed["version"] = 148
        packed["state"]["world_schedule"]["events"] = [
            {
                "kind": "pack-stateless", "date": event["date"], "sequence": event["sequence"],
                "pack": {"owner": "hacker-elite", "name": "bank-robbery", "payload": json.dumps(event["robbery"])},
            }
            for event in events[:2]
        ] + events[2:]
        self.write(0, 20, packed)
        packed_result = self.invoke(readonly=True)
        self.assertEqual((packed_result["generation"], packed_result["storage"]["slot"]), (20, 0))
        self.assertEqual(packed_result["robbery_events"], events[:2])

    def test_current_account_receipts_survive_slots_and_changed_rules(self):
        replacement = self.root / 'receipt-rules'
        records.custom(replacement)
        for name in ['flow.lua', 'locations.lua', 'date.lua']:
            (replacement / 'scripts' / name).write_text('error("receipts must not execute Lua")')
        packs = [BASE, replacement]
        fixture.checkpoint(self.profiles, packs)
        body = records.current_account_body(self.body)
        body['profile'] = json.loads((self.profiles / 'Agent.tmp').read_bytes()[8:-4])
        original = self.write(0, 17, body); original_bytes = original.read_bytes()
        loaded = self.invoke(packs=packs, readonly=True)
        saved = self.invoke('--save-current', 17, packs=packs)
        self.assertEqual(loaded['account'], saved['account'])
        self.assertEqual(self.invoke(packs=packs, readonly=True), saved)
        wire = json.loads((self.profiles / 'Agent.state1').read_bytes()[8:-4])
        self.assertEqual(wire['version'], 62)
        self.assertEqual(wire['state']['account']['logs'], body['state']['account']['logs'])
        self.assertEqual(original.read_bytes(), original_bytes)
        invalid = copy.deepcopy(wire)
        invalid['state']['account']['logs'][2]['original']['date'] = 0
        (self.profiles / 'Agent.state1').write_bytes(records.record(invalid))
        self.invoke(packs=packs, error='invalid-fields', readonly=True)

    def test_custom_restore_and_save_execute_no_startup_rules(self):
        replacement = self.root / "never-execute"
        records.custom(replacement)
        for name in ["flow.lua", "locations.lua", "date.lua"]:
            (replacement / "scripts" / name).write_text(
                'error("storage must not execute Lua")', encoding="utf-8"
            )
        fixture.checkpoint(self.profiles, [BASE, replacement])
        body = copy.deepcopy(self.body)
        body["profile"] = json.loads((self.profiles / "Agent.tmp").read_bytes()[8:-4])
        self.write(0, 1, body)
        loaded = self.invoke(packs=[BASE, replacement], readonly=True)
        saved = self.invoke("--save-current", 1, packs=[BASE, replacement])
        for key in ["date", "random_state", "messages", "missions"]:
            self.assertEqual(loaded[key], saved[key])
        self.assertEqual(self.invoke(readonly=True), saved)


if __name__ == "__main__":
    if "--contract" in sys.argv:
        binary = Path(sys.argv[sys.argv.index("--contract") + 1]).resolve()
        with tempfile.TemporaryDirectory(
            prefix="hacker élite storage contract "
        ) as directory:
            root = Path(directory)
            fixture.checkpoint(root, [BASE])
            before = {p.name: p.read_bytes() for p in root.iterdir()}
            subprocess.run(
                [str(binary), str(DATA), str(BASE), str(root)], check=True, timeout=90
            )
            wire = json.loads((root / "Agent.state1").read_bytes()[8:-4])
            assert wire["version"] == 150
            people = wire["state"]["population"]["people"]
            assert people[0]["connection"] == {"trace": 255, "cursor": -(2**31),
                "route": ["10.20.30.41", "10.20.30.40", "10.20.30.41"]}
            assert people[1]["connection"] == {"trace": 0, "cursor": 0, "route": []}
            assert wire["state"]["actor_world"]["mailboxes"][0]["connection"] == {"trace": 0, "cursor": 2**31-1, "route": []}
            npc = wire["state"]["npc_world"]
            assert npc["player_status"] == -(2**31)
            assert [p["person"] for p in npc["people"]] == [7, 9]
            assert [p["status"] for p in npc["people"]] == [-3, 2**31 - 1]
            assert [m["id"] for m in npc["people"][0]["missions"]] == [7, 3, 2]
            assert [m["type"] for m in npc["people"][0]["missions"]] == [20, 6, 7]
            assert npc["people"][0]["missions"][1]["trace_receiver"] == "Saved receiver é"
            assert npc["people"][1]["missions"] == []
            assert wire["state"]["mission_board"]["next_mission_id"] == 8
            assert wire["state"]["missions"][-1]["fine"]["amount"] == 2**31-1
            assert wire["state"]["missions"][-1]["fine"]["due_date"] == 2**32-1
            assert npc["people"][0]["missions"][0]["fine"]["amount"] == 2**31-1
            events = wire["state"]["world_schedule"]["events"]
            attempts = [e for e in events if e.get("pack", {}).get("name") == "npc-attempt"]
            assert attempts == [
                {"kind": "pack-stateless", "date": wire["state"]["date"] + 20, "sequence": sequence,
                 "pack": {"owner": "hacker-elite", "name": "npc-attempt", "payload": "Saved owner é"}}
                for sequence in (3, 4)
            ]
            read_before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in root.iterdir() if p.is_file()}
            observed = subprocess.run([str(STORAGE), "--load", str(root), "Agent", str(DATA), str(BASE)],
                capture_output=True, text=True, encoding="utf-8", timeout=30, check=True)
            output = json.loads(observed.stdout)
            interest = next(e for e in events if e.get("pack", {}).get("name") == "loan-interest")
            assert interest["kind"] == "pack-stateless"
            assert interest["pack"] == {"owner": "hacker-elite", "name": "loan-interest", "payload": ""}
            assert output["loan_interest_next"] == interest["date"]
            player = output["player_accounts"]
            assert [a["number"] for a in player] == [-17, 2**31-1, wire["state"]["account"]["number"], -17]
            assert [a["balance"] for a in player] == [-(2**31), 2**31-1, 4567, 0]
            assert [a["loan"] for a in player] == [2**31-1, -7, wire["state"]["account"]["loan"], -(2**31)]
            assert "player-account-private-marker" not in observed.stdout + observed.stderr
            selection_root = root / 'selection'
            selected_wire = json.loads((selection_root / 'Agent.state0').read_bytes()[8:-4])
            assert selected_wire['version'] == 148
            selected_state = selected_wire['state']
            assert (selected_state['account']['number'], selected_state['account']['loan']) == (-17, -(2**31))
            assert selected_state['initialized_world']['roles']['player-bank'] != selected_state['account']['bank']
            def inspect_selection(mode='--load', *args, packs=(BASE,)):
                command = [str(STORAGE), mode, str(selection_root), 'Agent', *map(str, args), str(DATA), *map(str, packs)]
                return json.loads(subprocess.run(command, capture_output=True, text=True, timeout=30, check=True).stdout)
            for generation in (2, 3):
                before_selection = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in selection_root.iterdir()}
                inspected = inspect_selection()
                assert {k: inspected['account'][k] for k in ('bank', 'number', 'balance', 'loan')} == {
                    k: selected_state['account'][k] for k in ('bank', 'number', 'balance', 'loan')}
                assert inspected['account']['logs'][0]['description']['key'] == selected_state['account']['logs'][0]['description']['key']
                assert inspected['account']['logs'][1] == selected_state['account']['logs'][1]
                assert {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in selection_root.iterdir()} == before_selection
                saved_selection = inspect_selection('--save-current', generation-1)
                selected_slot = selection_root / f'Agent.state{saved_selection["storage"]["slot"]}'
                emitted = json.loads(selected_slot.read_bytes()[8:-4])
                assert emitted == {**selected_wire, 'state': {**selected_state, 'generation': generation}}
            replacement = root / "never-execute"
            records.custom(replacement)
            for name in ["flow.lua", "locations.lua", "date.lua"]:
                (replacement / "scripts" / name).write_text('error("player account storage must not run Lua")', encoding="utf-8")
            model = json.loads((replacement/"manifest.json").read_text())
            model["requires"].append("all-file-theft-v1")
            declaration = copy.deepcopy(json.loads((BASE/"manifest.json").read_text())["behaviors"]["missions.all-file-theft"])
            declaration["script"] = "scripts/all_theft.lua"
            model["behaviors"]["theft"] = declaration
            model["replacements"]["hacker-elite:missions.all-file-theft"] = "theft"
            (replacement/"scripts/all_theft.lua").write_text('error("ALL theft inspection ran a rule")')
            write_json(replacement/"manifest.json",model)
            replaced = subprocess.run([str(STORAGE), "--load", str(root), "Agent", str(DATA), str(BASE), str(replacement)],
                capture_output=True, text=True, encoding="utf-8", timeout=30, check=True)
            assert json.loads(replaced.stdout)["player_accounts"] == player
            assert "player-account-private-marker" not in replaced.stdout + replaced.stderr
            assert read_before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in root.iterdir() if p.is_file()}
            fine_root = root / "fine-reselection"
            fine_root.mkdir()
            fixture.checkpoint(fine_root, [BASE])
            (fine_root / "Agent.state0").write_bytes(records.record(wire))
            saved_fine = subprocess.run([str(STORAGE), "--save-current", str(fine_root), "Agent", "4",
                str(DATA), str(BASE), str(replacement)], capture_output=True, text=True, encoding="utf-8", timeout=30, check=True)
            output = json.loads(saved_fine.stdout)
            assert output["generation"] == 5
            newer = json.loads((fine_root / f"Agent.state{output['storage']['slot']}").read_bytes()[8:-4])
            def fine_values(state):
                missions = [*state["missions"], *(o["mission"] for o in state["mission_board"]["offers"]),
                            *(m for p in state["npc_world"]["people"] for m in p["missions"])]
                return [(m["id"], m["target"], m["fine"]) for m in missions if m["type"] == 20]
            assert fine_values(newer["state"]) == fine_values(wire["state"])
            assert newer["state"]["random_state"] == wire["state"]["random_state"]
            assert newer["state"]["date"] == wire["state"]["date"]
            theft_root = root/"all-theft-reselection"
            theft_root.mkdir()
            fixture.checkpoint(theft_root,[BASE])
            theft_body = copy.deepcopy(wire)
            theft_state = theft_body["state"]
            theft_state.pop("obituary",None)
            missions = [*theft_state["missions"],*(o["mission"] for o in theft_state["mission_board"]["offers"]),
                        *(m for p in theft_state["npc_world"]["people"] for m in p["missions"])]
            for number,mission in enumerate(m for m in missions if m["type"]==20):
                del mission["fine"]
                mission.update(type=1,data="ALL",display_file="ALL",all_file_theft={
                    "delivery":theft_state["account"]["bank"],"file_count":-(2**31)+number,
                    "total_size":2**31-1-number,"category":"Captured category é"})
                mission["details"]["arguments"]["target_file"] = {"type":"string","value":"ALL"}
            (theft_root/"Agent.state0").write_bytes(records.record(theft_body))
            stamp = lambda: {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in theft_root.iterdir() if p.is_file()}
            before_theft = stamp()
            inspected = subprocess.run([str(STORAGE),"--load",str(theft_root),"Agent",str(DATA),str(BASE),str(replacement)],
                capture_output=True,text=True,timeout=30)
            assert inspected.returncode==0,inspected.stderr
            assert stamp()==before_theft
            assert any("all_file_theft" in m for m in json.loads(inspected.stdout)["missions"])
            saved_theft = subprocess.run([str(STORAGE),"--save-current",str(theft_root),"Agent","4",str(DATA),str(BASE),str(replacement)],
                capture_output=True,text=True,timeout=30,check=True)
            saved_slot = json.loads(saved_theft.stdout)["storage"]["slot"]
            new_theft = json.loads((theft_root/f"Agent.state{saved_slot}").read_bytes()[8:-4])
            expected_theft = copy.deepcopy(theft_state);expected_theft["generation"] = 5
            assert new_theft["version"] == theft_body["version"] and new_theft["state"] == expected_theft
            live_root = root / "unsupported-fine-opening"
            live_root.mkdir()
            fixture.checkpoint(live_root, [BASE])
            live_body = copy.deepcopy(wire)
            live_body["state"].pop("obituary", None)
            (live_root / "Agent.state0").write_bytes(records.record(live_body))
            live_before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in live_root.iterdir()}
            refused = subprocess.run([str(STORAGE), "--open", str(live_root), "Agent", str(root / "absent-mask.tif"),
                "12345", str(DATA), str(BASE)], capture_output=True, text=True, encoding="utf-8", timeout=30)
            assert refused.returncode == 1 and "Fine offer or NPC execution is unavailable" in refused.stderr, refused.stderr
            assert not refused.stdout
            assert live_before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in live_root.iterdir()}
            saved = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in root.iterdir() if p.is_file()}
            subprocess.run([str(binary), str(DATA), str(BASE), str(root), "--inspect-logs"], check=True, timeout=30)
            assert saved == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in root.iterdir() if p.is_file()}
            for name, payload in before.items():
                assert (root / name).read_bytes() == payload
    else:
        unittest.main()
