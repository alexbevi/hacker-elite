# SPDX-License-Identifier: GPL-3.0-or-later
"""Check session publication, lazy creation and restart without regeneration."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import session_storage as fixtures
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

STORAGE, PROBE, PACK, DATA, BASE = (
    fixtures.STORAGE,
    fixtures.PROBE,
    fixtures.PACK,
    fixtures.DATA,
    fixtures.BASE,
)
records, fixture = fixtures.records, fixtures.fixture


def opening_mode_packs(root):
    base = json.loads((BASE / "manifest.json").read_text())
    for name, mode in (("date-only-mode", "date-only"), ("unavailable-warmup", "warm-up")):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = name
        pack["dependencies"] = {"hacker-elite": base["version"]}
        pack["requires"].append("session-opening-mode-v1")
        pack["behaviors"] = {
            "mode": dict(base["behaviors"]["session.opening-mode"], script="scripts/mode.lua")
        }
        pack["replacements"] = {"hacker-elite:session.opening-mode": "mode"}
        (folder / "scripts/mode.lua").write_text(f'return {{mode = function() return "{mode}" end}}', encoding="utf-8")
        if mode == "warm-up":
            pack["requires"].append("session-start-date-v1")
            pack["behaviors"]["legacy-date"] = {
                "script": "scripts/date.lua",
                "exports": {"choose": {"function": "choose", "arguments": [], "result": "integer"}},
                "state_schema": None,
            }
            pack["replacements"]["hacker-elite:session.start-date"] = "legacy-date"
            (folder / "scripts/date.lua").write_text("return {choose = function() return 1 end}", encoding="utf-8")
        write_json(folder / "manifest.json", pack)


def starting_body(profiles, mask):
    output = json.loads(subprocess.check_output(
        [str(PROBE), "--create", str(profiles), "Agent", str(mask), "12345", str(DATA), str(BASE)],
        encoding="utf-8",
    ))
    return records.starting_body(output, json.loads((profiles / "Agent.tmp").read_bytes()[8:-4]))


def interest_opening_fixtures(root, profiles):
    base = json.loads((BASE / "manifest.json").read_text())
    target = "bank.loan-interest-opening"
    for name in ("selected-interest-opening", "failed-interest-opening"):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = name
        pack["dependencies"] = {"hacker-elite": base["version"]}
        pack["requires"] += ["bank-loan-interest-opening-v1", "bank-loan-interest-v3"]
        pack["behaviors"] = {
            "opening": dict(base["behaviors"][target], script="scripts/flow.lua"),
            "deadline": dict(base["behaviors"]["bank.loan-interest"], script="scripts/deadline.lua"),
        }
        pack["replacements"] = {f"hacker-elite:{target}": "opening"}
        write_json(folder / "manifest.json", pack)
        selector = (
            'return {select = function() host.bind("selected-interest-opening:deadline"); return nil end}'
            if name == "selected-interest-opening" else 'error("selected interest opening failed")'
        )
        (folder / "scripts/flow.lua").write_text(selector, encoding="utf-8")
        (folder / "scripts/deadline.lua").write_text("""
            return {
              initialize = function(now) return now + 60 end,
              evaluate = function() error("opening rule evaluated recurring interest") end
            }
        """, encoding="utf-8")

    mask = root / "interest-mask.tif"
    fixture.mask(mask)
    initial = starting_body(profiles, mask)
    body = records.version7(initial)
    body["version"] = 8
    body["state"]["mission_board"] = None
    for name in ("legacy-interest", "known-interest"):
        directory = root / name
        directory.mkdir()
        fixture.checkpoint(directory, [BASE])
        if name == "known-interest":
            body["version"] = 9
            body["state"]["loan_interest_next"] = body["state"]["date"] - 1
        (directory / "Agent.state0").write_bytes(records.record(body))
    (root / "interest_opening.lua").write_bytes(
        (Path(__file__).parent / "lua/scenarios/interest_opening.lua").read_bytes()
    )
    legacy = root / "legacy-world"
    legacy.mkdir()
    fixture.checkpoint(legacy, [BASE])
    initial["version"] = 2
    initial["state"]["account"].pop("logs")
    initial["state"].pop("remote_files_initialized")
    for host in initial["state"]["hosts"]:
        host.pop("files")
        host.pop("recent_hacks")
    (legacy / "Agent.state0").write_bytes(records.record(initial))


def session_flow_pack(root, base, name, target, feature, source, *, behavior="restore"):
    folder = root / name
    pack = gameplay_pack(folder)
    pack["id"] = name
    pack["dependencies"] = {"hacker-elite": base["version"]}
    if feature:
        pack["requires"].append(feature)
    pack["behaviors"] = {behavior: dict(base["behaviors"][target], script="scripts/flow.lua")}
    pack["replacements"] = {f"hacker-elite:{target}": behavior}
    write_json(folder / "manifest.json", pack)
    (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")


def restore_flow_fixtures(root):
    base = json.loads((BASE / "manifest.json").read_text())
    target = "session.restore-world"
    steps = """
      host.index_actors()
      host.prepare_connections()
      host.prepare_ratings()
      host.prepare_incoming_mail()
      host.prepare_security_and_mail()
      host.prepare_board()
      host.restore_gateway()
      host.restore_company_officials()
      host.prepare_contacts()
    """
    for name, body in {
        "reordered-restore": steps + "host.restore_schedule()",
        "failed-restore": steps + 'host.restore_schedule(); error("restore failed after schedule")',
        "omitted-restore": steps,
        "premature-restore": "host.restore_schedule()",
    }.items():
        session_flow_pack(
            root, base, name, target, "restore-session-world-v1",
            "return {prepare = function(needs_npc_facts)\n"
            "  if needs_npc_facts then host.prepare_npc_facts() end\n"
            + body + "\n  return nil\nend}\n",
        )

    for name, source in {
        "selected-legacy-repair": """
          return {prepare = function(mounted, registered)
            assert(not mounted and registered)
            assert(not host.has_saved_fact("remote_files"))
            assert(not host.has_saved_fact("companies"))
            host.repair_remote_files()
            host.recover_service_roles()
            host.prepare_player_accounts()
            host.prepare_administration()
            return nil
          end}
        """,
        "unavailable-legacy-repair": "return {prepare = function() host.repair_companies(); return nil end}",
        "known-file-repair": "return {prepare = function() host.repair_remote_files(); return nil end}",
    }.items():
        session_flow_pack(root, base, name, "session.restore-repairs", "restore-world-repairs-v1", source)

    for name, cursor in (("retained-login-cursor", "saved"), ("invalid-login-cursor", "-1")):
        session_flow_pack(
            root, base, name, "session.login-world-cursor", None,
            f"return {{select = function(now, saved) assert(saved > now); return {cursor} end}}",
        )

    (root / "session_restore.lua").write_bytes(
        (Path(__file__).parent / "lua/scenarios/session_restore.lua").read_bytes()
    )


def new_world_data_fixtures(root):
    target = "session.new-world-data"
    feature = "new-session-world-data-v1"
    base = json.loads((BASE / "manifest.json").read_text())
    for name, body in {
        "selected-new-world-data": 'assert(not host.needs_step("prepare_social_security")); '
        'assert(host.needs_step("prepare_player_accounts")); host.prepare_player_accounts(); host.prepare_administration()',
        "incomplete-new-world-data": "host.prepare_player_accounts()",
        "unavailable-new-world-data": "host.prepare_password_challenges()",
    }.items():
        session_flow_pack(root, base, name, target, feature,
                          f"return {{prepare = function() {body}; return nil end}}", behavior="prepare")
    session_flow_pack(root, base, "featureless-new-world-data", target, None,
                      'error("The provider was activated before validation")', behavior="prepare")

    legacy = root / "base-without-new-world-data"
    shutil.copytree(BASE, legacy)
    del base["behaviors"][target]
    base["requires"].remove(feature)
    write_json(legacy / "manifest.json", base)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/new_world_data.lua", root / "new_world_data.lua")


class SessionOpening(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite opening ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.profiles = self.root / "profiles"
        self.profiles.mkdir()
        self.mask = self.root / "mask.tif"
        fixture.mask(self.mask)
        fixture.checkpoint(self.profiles, [BASE])
        self.body = starting_body(self.profiles, self.mask)

    def invoke(
        self,
        *,
        mask=None,
        seed=12345,
        packs=None,
        readonly=False,
        error=None,
        locale="en",
    ):
        before = fixtures.snapshot(self.profiles)
        result = subprocess.run(
            [
                str(STORAGE),
                "--open",
                str(self.profiles),
                "Agent",
                str(mask or self.mask),
                str(seed),
                str(DATA),
                *map(str, packs or [BASE]),
                "--locale",
                locale,
            ],
            encoding="utf-8",
            capture_output=True,
            check=False,
            timeout=30,
        )
        self.assertNotIn(fixture.SECRET, result.stdout + result.stderr)
        if readonly or error:
            self.assertEqual(fixtures.snapshot(self.profiles), before)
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

    def test_new_open_saves_once_and_restart_needs_no_mask_or_seed(self):
        self.invoke(mask=self.root / "missing-mask", error="Could not open file")
        self.invoke(locale="bad_locale", error="invalid requested locale")
        created = self.invoke()
        self.assertEqual(created["opening"]["origin"], "created")
        self.assertEqual(created["generation"], 1)
        restored = self.invoke(
            mask=self.root / "missing", seed="not-a-seed", readonly=True
        )
        self.assertEqual(restored["opening"]["origin"], "restored")
        self.assertEqual(
            {k: v for k, v in created.items() if k != "opening"},
            {k: v for k, v in restored.items() if k != "opening"},
        )
        fallback = self.invoke(
            mask=self.root / "missing", seed="not-a-seed", locale="fr", readonly=True
        )
        self.assertEqual(
            fixture.without_rendering(restored), fixture.without_rendering(fallback)
        )
        self.assertEqual(len(restored["messages"]), 1)
        self.assertEqual(len(restored["missions"]), 1)

    def test_candidate_finalization_replacement_and_restore(self):
        custom = self.root / "candidate-finalization"
        base = json.loads((BASE / "manifest.json").read_text())
        target = "session.candidate-finalization"
        pack = gameplay_pack(custom)
        pack["id"] = "candidate-finalization"
        pack["dependencies"] = {"hacker-elite": base["version"]}
        pack["requires"].append("session-finalization-v1")
        pack["behaviors"] = {
            "finalization": dict(base["behaviors"][target], script="scripts/finalization.lua")
        }
        pack["replacements"] = {f"hacker-elite:{target}": "finalization"}
        write_json(custom / "manifest.json", pack)
        script = custom / "scripts/finalization.lua"
        operations = """host.prepare_interest()
            host.prepare_files()
            host.prepare_mail()
            host.prepare_board()
            host.prepare_contacts()"""

        def set_body(body):
            script.write_text(f"return {{finalize = function(files, contacts)\n"
                              f"assert(files and contacts)\n{body}\nreturn nil end}}\n")

        for body, error in (
            (operations.replace("host.prepare_interest()", ""), "flow omitted required steps"),
            ("host.prepare_contacts()\n" + operations, "step is unavailable"),
            (operations + "\nhost.prepare_mail()", "step is unavailable"),
        ):
            with self.subTest(error=error):
                set_body(body)
                fixture.checkpoint(self.profiles, [BASE, custom])
                self.invoke(packs=[BASE, custom], error=error)

        set_body(operations)
        fixture.checkpoint(self.profiles, [BASE, custom])
        created = self.invoke(packs=[BASE, custom])
        self.assertEqual(created["opening"]["origin"], "created")
        self.assertEqual(created["generation"], 1)
        script.write_text('error("restore invoked candidate finalization")\n')
        restored = self.invoke(mask=self.root / "unavailable", packs=[BASE, custom], readonly=True)
        self.assertEqual(restored["opening"]["origin"], "restored")
        self.assertEqual({k: v for k, v in restored.items() if k != "opening"},
                         {k: v for k, v in created.items() if k != "opening"})

    def test_new_game_appends_authored_offers_once(self):
        from mission_board import mission_pack

        pack = self.root / "survey-pack"
        mission_pack(pack, "timed")
        self.invoke(packs=[BASE, pack])
        path = self.profiles / "Agent.state0"
        saved = json.loads(path.read_bytes()[8:-4])
        offers = saved["state"]["mission_board"]["offers"]
        authored = [entry["mission"] for entry in offers if "definition" in entry["mission"]]
        self.assertEqual(len(authored), 1)
        self.assertEqual(authored[0]["definition"], "org.example.timed:relay")
        self.assertEqual(offers[-1]["mission"], authored[0])
        restored = self.invoke(packs=[BASE, pack], mask=self.root / "missing", readonly=True)
        self.assertEqual(restored["opening"]["origin"], "restored")
        self.assertEqual(restored["generation"], saved["state"]["generation"])

    def test_restore_requires_the_saved_mission_definition(self):
        from catalog_fixture import write_json
        from mission_board import mission_pack

        path = self.root / "survey-pack"
        mission_pack(path, "survey")
        manifest = json.loads((path / "manifest.json").read_text())
        self.invoke(packs=[BASE, path])
        saved = self.profiles / "Agent.state0"
        body = json.loads(saved.read_bytes()[8:-4])
        body["state"]["generation"] += 1
        offers = body["state"]["mission_board"]["offers"]
        offer = next(offer for offer in offers if offer["mission"].get("definition") == "org.example.survey:relay")
        mission = offer["mission"]
        offers.remove(offer)
        body["state"]["missions"].append(mission)
        (self.profiles / "Agent.state1").write_bytes(records.record(body))
        self.invoke(readonly=True, error="org.example.survey:relay")

        manifest["missions"] = {"another-job": "sample.flow"}
        write_json(path / "manifest.json", manifest)
        self.invoke(packs=[BASE, path], readonly=True, error="org.example.survey:relay")

        manifest["missions"] = {"relay": "sample.flow"}
        write_json(path / "manifest.json", manifest)
        restored = self.invoke(packs=[BASE, path], readonly=True)
        self.assertEqual(restored["opening"]["origin"], "restored")
        self.assertEqual(restored["generation"], body["state"]["generation"])
        self.assertIn(mission["id"], [item["id"] for item in restored["missions"]])

    def test_selected_player_runtime_survives_restart_and_does_not_rewrite_slots(self):
        from gameplay_pack_fixture import gameplay_pack
        from catalog_fixture import write_json
        custom = self.root / "player-runtime"
        model = json.loads((BASE / "manifest.json").read_text())
        manifest = gameplay_pack(custom)
        manifest.update(id="org.example.player-opening", dependencies={"hacker-elite": model["version"]})
        manifest["requires"].append("player-runtime-v1")
        declaration = copy.deepcopy(model["behaviors"]["world.player-runtime"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"runtime": declaration}
        manifest["replacements"] = {"hacker-elite:world.player-runtime": "runtime"}
        write_json(custom / "manifest.json", manifest)
        script = custom / "scripts/flow.lua"
        script.write_text('''return {prepare=function(new)
          if new then
            host.set("instance_id",71);host.set("proximity",-7)
            host.set("definition_value",-17);host.progress(5,6,65536)
          else host.set("instance_id",72);host.set("definition_value",-19) end
          return nil end}''')
        created = self.invoke(packs=[BASE, custom])
        self.assertEqual(created["gateway"]["instance_id"], 71)
        self.assertEqual(created["gateway"]["proximity"], -7)
        self.assertEqual(created["gateway"]["definition_value"], -17)
        self.assertEqual(created["progress"], dict(lives_ruined=5, systems_destroyed=6, special_missions=65536))
        original = (self.profiles / "Agent.state0").read_bytes()
        default = self.invoke(readonly=True, mask=self.root / "missing")
        self.assertEqual(default["gateway"]["instance_id"], 71)
        self.assertEqual(default["gateway"]["definition_value"], 0)
        self.assertEqual(default["progress"], created["progress"])
        changed = self.invoke(packs=[BASE, custom], readonly=True, mask=self.root / "missing")
        self.assertEqual(changed["gateway"]["instance_id"], 72)
        self.assertEqual(changed["gateway"]["definition_value"], -19)
        self.assertEqual(changed["random_state"], created["random_state"])
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        script.write_text('return {prepare=function() host.set("instance_id",99);error("private-player-runtime-error") end}')
        self.invoke(packs=[BASE, custom], readonly=True, error="Player runtime policy failed")
        self.assertEqual((self.profiles / "Agent.state0").read_bytes(), original)
        self.assertEqual(self.invoke(readonly=True)["gateway"]["instance_id"], 71)

    def test_restore_resets_only_the_active_connection_and_never_saves(self):
        body = copy.deepcopy(self.body)
        body["state"].update(
            generation=7,
            boot_complete=True,
            connected=True,
            route=["127.0.0.1", "128.185.0.8"],
            saved_route=["127.0.0.1", "128.185.0.4"],
        )
        (self.profiles / "Agent.state1").write_bytes(records.record(body))
        restored = self.invoke(
            mask=self.root / "missing", seed="ignored", readonly=True
        )
        self.assertEqual(restored["generation"], 7)
        self.assertTrue(restored["boot_complete"])
        self.assertFalse(restored["connected"])
        self.assertEqual(restored["route"], ["127.0.0.1"])
        self.assertEqual(restored["saved_route"], body["state"]["saved_route"])
        self.assertEqual(
            (restored["date"], restored["random_state"]),
            (body["state"]["date"], body["state"]["random_state"]),
        )
        (self.profiles / "Agent.state0").write_bytes(records.MAGIC)
        recovered = self.invoke(
            mask=self.root / "missing", seed="ignored", readonly=True
        )
        self.assertTrue(recovered["opening"]["recovered"])

    def test_schedule_upgrade_is_selected_readonly_and_known_state_is_preserved(self):
        from bank_loan_interest import fixtures as interest_fixtures

        interest_root = self.root / "interest"
        interest_fixtures(interest_root, BASE)
        body = records.version7(self.body)
        body["version"] = 8
        body["state"]["mission_board"] = None
        path = self.profiles / "Agent.state0"
        path.write_bytes(records.record(body))
        before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}
        self.invoke(packs=[BASE, interest_root / "seed-error"], readonly=True, error="selected seed failed")
        shifted = self.invoke(packs=[BASE, interest_root / "seed-custom"], readonly=True)
        self.assertEqual(shifted["loan_interest_next"], body["state"]["date"] + 60)
        self.assertEqual((shifted["random_state"], shifted["account"], len(shifted["messages"])),
                         (body["state"]["random_state"], body["state"]["account"], len(body["state"]["messages"])))
        self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}, before)
        body["version"] = 9
        body["state"]["loan_interest_next"] = body["state"]["date"] - 1
        path.write_bytes(records.record(body))
        known = self.invoke(packs=[BASE, interest_root / "seed-error"], readonly=True)
        self.assertEqual(known["loan_interest_next"], body["state"]["loan_interest_next"])

    def test_version_two_bank_upgrade_is_readonly_and_uses_only_file_phase(self):
        body = copy.deepcopy(self.body)
        body["version"] = 2
        body["state"]["account"].pop("logs")
        body["state"].pop("remote_files_initialized")
        for host in body["state"]["hosts"]:
            host.pop("files")
            host.pop("recent_hacks")
        path = self.profiles / "Agent.state0"
        path.write_bytes(records.record(body))
        before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}
        opened = self.invoke(mask=self.root / "missing", seed="ignored", readonly=True)
        self.assertTrue(opened["remote_files_initialized"])
        bank = next(host["files"] for host in opened["hosts"] if host["address"] == "128.185.0.4")
        self.assertEqual([entry["data"]["title"] for entry in bank["entries"]],
                         ["Uplink test data", "Random file", "Sample program"])
        self.assertEqual((opened["date"], opened["random_state"], opened["generation"]),
                         (body["state"]["date"], body["state"]["random_state"], 1))
        self.assertEqual({p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.profiles.iterdir()}, before)
        custom = self.root / "file-upgrade"
        source = behavior_script(BASE, "session.initialize").read_text()
        source = source.replace("initialize = function()", 'initialize = function() error("must not initialize")')
        source = source.replace("deliver = function()", 'deliver = function() error("must not deliver")')
        fixture.pack(custom, source=source)
        self.invoke(mask=self.root / "missing", seed="ignored", packs=[BASE,custom], readonly=True)
        source = source.replace("initialize_files = function()", 'initialize_files = function() error("file upgrade failure")')
        (custom / "scripts/flow.lua").write_text(source)
        self.invoke(mask=self.root / "missing", packs=[BASE,custom], error="file upgrade failure", readonly=True)

    def test_bad_existing_state_never_calls_the_new_session_factory(self):
        raw = bytearray(records.record(self.body))
        raw[-1] ^= 1
        path = self.profiles / "Agent.state0"
        path.write_bytes(raw)
        self.invoke(mask=self.root / "missing", seed="ignored", error="checksum")
        body = copy.deepcopy(self.body)
        body["profile"]["registration"]["password"] = "different code"
        path.write_bytes(records.record(body))
        self.invoke(mask=self.root / "missing", seed="ignored", error="agent-mismatch")

    def test_custom_restore_with_known_facts_executes_no_startup_module(self):
        custom = self.root / "custom"
        records.custom(custom)
        for name in ["flow.lua", "locations.lua", "date.lua"]:
            (custom / "scripts" / name).write_text(
                'error("open must not execute startup rules")', encoding="utf-8"
            )
        fixture.checkpoint(self.profiles, [BASE, custom])
        body = records.version7(self.body)
        body["profile"] = json.loads((self.profiles / "Agent.tmp").read_bytes()[8:-4])
        for message in body["state"]["messages"]:
            message["sender"] = "saved@example"
        (self.profiles / "Agent.state0").write_bytes(records.record(body))
        opened = self.invoke(
            mask=self.root / "missing",
            seed="ignored",
            packs=[BASE, custom],
            readonly=True,
        )
        self.assertEqual(opened["opening"]["origin"], "restored")
        self.assertEqual(opened["random_state"], body["state"]["random_state"])


if __name__ == "__main__":
    if "--contract" in sys.argv:
        binary = Path(sys.argv[sys.argv.index("--contract") + 1]).resolve()
        with tempfile.TemporaryDirectory(
            prefix="hacker élite session owners "
        ) as temporary:
            root = Path(temporary)
            live, new = root / "live", root / "new"
            live.mkdir()
            new.mkdir()
            from archive_probe import archive
            from resources_probe import NAMES
            assets = root / "assets"
            (assets / "data").mkdir(parents=True)
            for name in NAMES:
                (assets / name).write_bytes(archive([("fixture", b"unused")]))
            (assets / "data/gatewaydefs.txt").write_text(
                "Columns\nnumgateways 1\nGateway ALPHA       \n15000 0 0 0 0 1 200 200 Test\nmodem 1 2\npower 3 4\n",
                encoding="ascii")

            for path in [live, new]:
                fixture.checkpoint(path, [BASE])
            opening_mode_packs(root)
            interest_opening_fixtures(root, live)
            restore_flow_fixtures(root)
            new_world_data_fixtures(root)
            before = {
                p: p.read_bytes()
                for directory in [live, new]
                for p in directory.iterdir()
            }
            result = subprocess.run(
                [str(binary), str(DATA), str(BASE), str(live), str(new)],
                capture_output=True, text=True, timeout=90,
            )
            assert result.returncode == 0, result.stdout + result.stderr
            assert "Session snapshot verified decoded-slots=0 recovered=0" in result.stderr
            assert "Session snapshot verified decoded-slots=1 recovered=1" in result.stderr
            assert "Session snapshot verified decoded-slots=2 recovered=0" in result.stderr
            for path, payload in before.items():
                assert path.read_bytes() == payload
    else:
        unittest.main()
