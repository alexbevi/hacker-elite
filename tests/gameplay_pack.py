# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

from catalog_fixture import write_json
from gameplay_pack_fixture import SOURCE, gameplay_pack
from mission_packs import authored_pack


class GameplayPack(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="hacker élite pack ")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.manifest = gameplay_pack(self.root)

    def invoke(self):
        write_json(self.root / "manifest.json", self.manifest)
        return subprocess.run(
            [PROBE, str(self.root)],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=60,
        )

    def selected(self):
        result = self.invoke()
        self.assertEqual(result.returncode, 0, result.stderr)
        return json.loads(result.stdout)

    def rejected(self, message):
        result = self.invoke()
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertIn(message, result.stderr)

    def test_validate_mission(self):
        pack = self.root / "relay"
        authored_pack(pack, "probe", 71)
        manifest_path = pack / "manifest.json"
        script = pack / "scripts/flow.lua"
        source = script.read_text()

        def probe(*errors):
            result = subprocess.run(
                [PROBE, "--validate-missions", "123", str(pack), "--icu", ICU_DATA],
                capture_output=True, encoding="utf-8", timeout=60,
            )
            if not errors:
                self.assertEqual(result.returncode, 0, result.stderr)
                return json.loads(result.stdout)
            self.assertEqual(result.returncode, 1, result.stdout)
            for text in ("org.example.probe:relay", "scripts/flow.lua", *errors):
                self.assertIn(text, result.stderr)

        self.assertEqual(probe(), {"date": 123, "missions": [{
            "mission": "org.example.probe:relay", "provider": "org.example.probe:sample.flow",
            "script": "scripts/flow.lua", "offered": True,
        }]})
        script.write_text(source.replace("assert(date > 0)", "if date == 123 then return nil end"))
        self.assertFalse(probe()["missions"][0]["offered"])
        script.write_text("return {")
        probe("org.example.probe:sample.flow")
        script.write_text(source.replace('prefix .. "title"', 'prefix .. "unknown"'))
        probe("org.example.probe:unknown")
        script.write_text(source.replace("evaluate = function", "other = function"))
        probe("evaluate")
        script.write_text(source)
        manifest = json.loads(manifest_path.read_text())
        del manifest["behaviors"]["sample.flow"]["exports"]["evaluate"]
        write_json(manifest_path, manifest)
        probe("Invalid evaluate export")

    def test_canonical_bytes_and_source_hashes(self):
        result = self.selected()["gameplay"]
        record = result["record"]
        expected_source = hashlib.sha256(SOURCE.encode()).hexdigest()
        self.assertEqual(record["scripts"], {"scripts/flow.lua": expected_source})
        self.assertEqual(
            result["scripts"]["scripts/flow.lua"],
            {"bytes": len(SOURCE.encode()), "sha256": expected_source},
        )
        canonical = json.dumps(
            record, sort_keys=True, ensure_ascii=False, separators=(",", ":")
        )
        self.assertEqual(
            result["sha256"], hashlib.sha256(canonical.encode()).hexdigest()
        )
        self.assertEqual(record["requires"], ["behaviors-v1"])
        self.assertEqual(
            record["behaviors"]["sample.flow"]["limits"],
            {"heap_bytes": 8388608, "instructions": 100000, "host_calls": 256},
        )
        for size in [55, 56, 63, 64, 65, 1000000]:
            source = b"--" + b"x" * (size - 2)
            (self.root / "scripts/flow.lua").write_bytes(source)
            record = self.selected()["gameplay"]["record"]
            self.assertEqual(
                record["scripts"]["scripts/flow.lua"],
                hashlib.sha256(source).hexdigest(),
            )

    def test_translation_release_metadata_order_and_relocation_do_not_change_digest(
        self,
    ):
        original = self.selected()["gameplay"]["sha256"]
        self.manifest["title"] = "Changed title é"
        self.manifest["version"] = "2.0.0"
        self.manifest["provenance"]["source"] = "Changed metadata"
        self.manifest["requires"].reverse()
        self.manifest["catalogs"]["fr"] = "locales/fr.json"
        self.manifest["default_locale"] = "fr"
        catalog = {
            "format_version": 1,
            "locale": "fr",
            "messages": {
                "sample.text": {
                    "format": "plain",
                    "text": "Autre texte",
                }
            },
        }
        write_json(self.root / "locales/fr.json", catalog)
        self.manifest["behaviors"]["sample.flow"]["limits"] = {
            "heap_bytes": 8388608,
            "instructions": 100000,
            "host_calls": 256,
        }
        self.assertEqual(self.selected()["gameplay"]["sha256"], original)
        with tempfile.TemporaryDirectory(prefix="hacker élite relocated ") as temporary:
            relocated = Path(temporary) / "pack"
            shutil.copytree(self.root, relocated)
            result = subprocess.run(
                [PROBE, str(relocated)],
                cwd=temporary,
                capture_output=True,
                encoding="utf-8",
                timeout=15,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(json.loads(result.stdout)["gameplay"]["sha256"], original)

    def test_gameplay_changes_and_shared_modules(self):
        original = self.selected()["gameplay"]["sha256"]
        for change in [
            lambda d: d.update(state_schema=1),
            lambda d: d["exports"]["start"].update(result="number"),
            lambda d: d.update(
                limits={"heap_bytes": 8388608, "instructions": 99999, "host_calls": 256}
            ),
        ]:
            before = copy.deepcopy(self.manifest)
            change(self.manifest["behaviors"]["sample.flow"])
            self.assertNotEqual(self.selected()["gameplay"]["sha256"], original)
            self.manifest = before
        (self.root / "scripts/flow.lua").write_bytes(
            (SOURCE + "-- changed code\n").encode("utf-8")
        )
        self.assertNotEqual(self.selected()["gameplay"]["sha256"], original)
        self.manifest["behaviors"]["second"] = copy.deepcopy(
            self.manifest["behaviors"]["sample.flow"]
        )
        self.assertEqual(len(self.selected()["gameplay"]["scripts"]), 1)
        self.manifest["dependencies"] = {"org.example.owner": "1.0.0"}
        self.manifest["replacements"] = {"org.example.owner:sample.flow": "second"}
        replaced = self.selected()["gameplay"]["sha256"]
        self.manifest["dependencies"]["org.example.owner"] = "1.0.1"
        self.assertEqual(self.selected()["gameplay"]["sha256"], replaced)
        self.manifest["catalogs"] = {}
        self.manifest["default_locale"] = None
        self.selected()

    def test_leaf_module_shared_by_behavior_and_view(self):
        module = self.root / "scripts/common.lua"
        module.write_text("return {value = 1}")
        declaration = {"script": "scripts/common.lua"}
        self.manifest["behavior_modules"] = {"common": declaration}
        self.manifest["behaviors"]["sample.flow"]["imports"] = ["common"]
        gameplay = self.selected()["gameplay"]["sha256"]

        view = self.root / "scripts/screen.lua"
        view.write_text('return {open = function() return "screen" end}')
        self.manifest["requires"].append("views-v1")
        self.manifest["view_modules"] = {"common": declaration.copy()}
        self.manifest["views"] = {"screen": {"script": "scripts/screen.lua", "imports": ["common"]}}
        self.assertEqual(self.selected()["gameplay"]["sha256"], gameplay)
        view.write_text('return {open = function() return "other" end}')
        self.assertEqual(self.selected()["gameplay"]["sha256"], gameplay)

        module.write_text("return {value = 2}")
        self.assertNotEqual(self.selected()["gameplay"]["sha256"], gameplay)
        self.manifest["view_modules"]["common"]["imports"] = ["extra"]
        self.manifest["view_modules"]["extra"] = {"script": "scripts/extra.lua"}
        (self.root / "scripts/extra.lua").write_text("return {}")
        self.rejected("file role")

    def test_discovery_does_not_execute_lua(self):
        (self.root / "scripts/flow.lua").write_text(
            "while true do end", encoding="utf-8"
        )
        self.selected()

    def test_opening_schedule_feature_prerequisites(self):
        facts = "world-schedule-facts-v1"
        dated = "world-schedule-deadlines-v1"
        stateless_v1 = "world-schedule-stateless-v1"
        stateless_v2 = "world-schedule-stateless-v2"
        self.manifest["requires"].extend([facts, dated, stateless_v2])
        (self.root / "scripts/flow.lua").unlink()
        self.rejected(f"{stateless_v2} requires {stateless_v1}")
        (self.root / "scripts/flow.lua").write_text(SOURCE, encoding="utf-8")

        owner = self.root / "base"
        policy = gameplay_pack(owner)
        policy["id"] = "hacker-elite"
        self.manifest["dependencies"] = {"hacker-elite": policy["version"]}
        write_json(self.root / "manifest.json", self.manifest)

        def select():
            write_json(owner / "manifest.json", policy)
            return subprocess.run([PROBE, "--selection", str(self.root), str(owner)],
                                  capture_output=True, encoding="utf-8", timeout=60)

        def reject_selection(message):
            result = select()
            self.assertEqual(result.returncode, 1, result.stdout)
            self.assertIn(message, result.stderr)

        policy["feature_prerequisites"] = {stateless_v2: [facts, dated]}
        accepted = select()
        self.assertEqual(accepted.returncode, 0, accepted.stderr)
        digest = json.loads(accepted.stdout)["sha256"]
        policy["feature_prerequisites"][stateless_v2].reverse()
        reordered = select()
        self.assertEqual(reordered.returncode, 0, reordered.stderr)
        self.assertEqual(json.loads(reordered.stdout)["sha256"], digest)

        rules = policy["feature_prerequisites"]
        policy_path = owner / "rules.json"
        policy["feature_prerequisites"] = policy_path.name
        write_json(policy_path, rules)
        external = select()
        self.assertEqual(external.returncode, 0, external.stderr)
        self.assertEqual(json.loads(external.stdout)["sha256"], digest)
        write_json(policy_path, {stateless_v2: [stateless_v1]})
        reject_selection(f"{stateless_v2} requires {stateless_v1}")
        write_json(policy_path, rules)
        script = policy["behaviors"]["sample.flow"]["script"]
        policy["behaviors"]["sample.flow"]["script"] = policy_path.name
        reject_selection("script path is already used by another file role")
        policy["behaviors"]["sample.flow"]["script"] = script
        policy["feature_prerequisites"] = "../rules.json"
        reject_selection("expected lowercase relative portable path")

        policy["feature_prerequisites"] = rules
        policy["feature_prerequisites"][stateless_v2] = [dated]
        changed = select()
        self.assertEqual(changed.returncode, 0, changed.stderr)
        self.assertNotEqual(json.loads(changed.stdout)["sha256"], digest)

        policy["feature_prerequisites"][stateless_v2] = [stateless_v1]
        reject_selection(f"{stateless_v2} requires {stateless_v1}")
        del policy["feature_prerequisites"]
        reject_selection(f"{stateless_v2} requires {stateless_v1}")
        policy["feature_prerequisites"] = {stateless_v2: [dated, dated]}
        reject_selection(f"invalid or duplicate prerequisite '{dated}'")
        policy["feature_prerequisites"] = {stateless_v2: [[facts, stateless_v1], dated]}
        accepted = select()
        self.assertEqual(accepted.returncode, 0, accepted.stderr)
        digest = json.loads(accepted.stdout)["sha256"]
        policy["feature_prerequisites"][stateless_v2] = [dated, [stateless_v1, facts]]
        reordered = select()
        self.assertEqual(reordered.returncode, 0, reordered.stderr)
        self.assertEqual(json.loads(reordered.stdout)["sha256"], digest)
        policy["feature_prerequisites"][stateless_v2] = [[stateless_v1, dated], [dated, stateless_v1]]
        reject_selection("duplicate prerequisite alternatives")
        policy["feature_prerequisites"][stateless_v2] = [[facts, facts]]
        reject_selection(f"invalid or duplicate prerequisite '{facts}'")
        policy["feature_prerequisites"][stateless_v2] = [[]]
        reject_selection("empty prerequisite alternatives")
        self.manifest["feature_prerequisites"] = {}
        self.rejected("feature prerequisites require the configured gameplay policy owner")

    def test_campaign_scene_version_prerequisites(self):
        baseline = self.manifest["requires"]
        for feature, minimum in (
            ("campaign-agent-home-effects-v1", 32),
            ("campaign-version-report-v1", 34),
            ("repeatable-program-delivery-v1", 35),
        ):
            with self.subTest(feature=feature):
                self.manifest["requires"] = baseline + [feature, f"plot-scene-v{minimum - 1}"]
                self.rejected(f"{feature} requires one of")
                for version in (minimum, 41):
                    self.manifest["requires"] = baseline + [feature, "plot-scene-v1", f"plot-scene-v{version}"]
                    self.selected()

        self.manifest["requires"] = baseline + ["plot-scene-v42", "plot-scene-v41"]
        self.rejected("unsupported or duplicate required feature 'plot-scene-v42'")

    def test_campaign_scene_and_program_providers(self):
        self.check_alternatives((
            ("repeatable-special-v1", ("plot-reply-v22", "plot-scene-v41")),
            ("plot-tracer-install-v1", ("plot-program-v4", "plot-program-v5")),
            ("campaign-infection-headlines-v1", ("plot-program-v4", "plot-program-v5", "plot-scene-v41")),
            ("special-assignment-contact-v1", ("plot-recovery-v6", "plot-scene-v41")),
        ))
        self.check_prerequisites((
            ("plot-scene-calendar-v1", ("plot-scene-v41",), ("plot-scene-v40",)),
            ("plot-outbreak-v2", ("campaign-state-v1",), ()),
        ))
        baseline = self.manifest["requires"]
        self.manifest["requires"] = baseline + ["plot-scene-effects-v1"]
        self.rejected("plot-scene-effects-v1 requires one of")
        for provider in (["plot-scene-v1"], ["plot-scene-v24"], ["pack-plot-scene-rule-v1", "world-event-handlers-v1"]):
            self.manifest["requires"] = baseline + ["plot-scene-effects-v1", *provider]
            self.selected()
        self.manifest["requires"].remove("world-event-handlers-v1")
        self.rejected("pack-plot-scene-rule-v1 requires world-event-handlers-v1")

    def check_prerequisites(self, cases):
        baseline = self.manifest["requires"]
        for feature, prerequisites, indirect in cases:
            with self.subTest(feature=feature):
                self.manifest["requires"] = baseline + [feature, *prerequisites, *indirect]
                self.selected()
                for missing in prerequisites:
                    self.manifest["requires"].remove(missing)
                    self.rejected(f"{feature} requires {missing}")
                    self.manifest["requires"].append(missing)
        self.manifest["requires"] = baseline

    def check_alternatives(self, cases):
        baseline = self.manifest["requires"]
        for feature, choices in cases:
            with self.subTest(feature=feature):
                self.manifest["requires"] = baseline + [feature]
                self.rejected(f"{feature} requires one of " + ", ".join(sorted(choices)))
                for choice in choices:
                    self.manifest["requires"] = baseline + [feature, choice]
                    self.selected()
        self.manifest["requires"] = baseline

    def test_opening_flow_feature_prerequisites(self):
        self.check_prerequisites((
            ("opening-authored-events-flow-v1", ("opening-schedule-flow-v1",), ()),
            ("opening-campaign-rule-v1", ("opening-schedule-flow-v1",), ()),
            ("opening-mission-rules-v1", ("opening-missions-v1",), ()),
            ("opening-delivery-v1", ("session-initialize-v6",), ()),
            ("opening-fixed-services-v1", ("fixed-world-opening-v1", "record-opening-v1"), ()),
            ("plot-opening-v4", ("campaign-program-versions-v1", "campaign-state-v1"), ()),
        ))
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]
        self.manifest["requires"] = ["catalogs-v1", "opening-actors-v1"]
        self.rejected("opening-actors-v1 requires behaviors-v1")

    def test_recurring_event_feature_prerequisites(self):
        self.check_prerequisites((
            ("pack-npc-dispatch-effects-v1", ("npc-mission-dispatch-v3", "pack-event-cadence-v1"), ()),
            ("pack-board-housekeeping-v2", ("mission-expiry-v1", "world-event-handlers-v1"), ()),
            ("pack-fine-followup-rule-v1", ("pack-fine-expiry-effects-v1", "fine-failure-v1"),
             ("fine-expiry-v2", "pack-event-cadence-v1")),
            ("bank-loan-interest-sender-v1", ("bank-loan-interest-notice-v1",), ("bank-loan-interest-v3",)),
            ("membership-fee-notice-v1", ("membership-fee-v1",), ()),
        ))
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]
        for feature in ("pack-event-cadence-v1", "pack-event-notice-v2", "world-queue-policy-v1"):
            with self.subTest(feature=feature):
                self.manifest["requires"] = ["catalogs-v1", feature]
                self.rejected(f"{feature} requires behaviors-v1")

    def test_hardware_and_gateway_feature_prerequisites(self):
        baseline = self.manifest["requires"]
        self.check_prerequisites((
            ("hardware-delivery-effects-v1", ("hardware-warning-notice-v1", "hardware-install-notice-v1"), ()),
            ("gateway-order-effects-v1", ("gateway-order-notice-v1",), ()),
            ("gateway-ready-effects-v1", ("gateway-ready-notice-v1",), ()),
        ))
        market_v1 = "hardware-market-v1"
        market_v2 = "hardware-market-v2"
        hardware_delivery = "hardware-delivery-v1"
        self.check_alternatives((
            ("hardware-order-effects-v1", (market_v1, market_v2)),
            ("hardware-delivery-refund-v1", (market_v1, market_v2, hardware_delivery)),
            ("hardware-delivery-driver-v1", (market_v2, hardware_delivery)),
            ("gateway-install-effects-v1", ("gateway-exchange-v1", "gateway-exchange-v2")),
        ))

        self.manifest["requires"] = baseline + ["hardware-delivery-driver-v1", market_v1]
        self.rejected("hardware-delivery-driver-v1 requires one of")
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]
        for feature in (market_v2, "gateway-exchange-v1", "gateway-delivery-selector-v1"):
            with self.subTest(feature=feature):
                self.manifest["requires"] = ["catalogs-v1", feature]
                self.rejected(f"{feature} requires behaviors-v1")

    def test_company_and_financial_world_prerequisites(self):
        worlds = ("company-world-v1", "financial-world-v1", "financial-world-v2")
        self.check_alternatives((
            ("company-mainframe-creation-v1", worlds),
            ("company-lan-creation-v1", worlds),
            ("company-access-terminal-v1", worlds),
        ))
        self.check_prerequisites((
            ("company-factory-v1", ("company-world-v1",), ("financial-world-v2",)),
            ("financial-record-bank-index-v1", ("financial-record-v1",), ()),
            ("financial-record-bank-birth-v1", ("financial-record-bank-index-v1",), ("financial-record-v1",)),
            ("financial-record-agent-code-v1", ("financial-record-v1",), ()),
        ))
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]
        for feature in (
            "bank-loan-borrowing-v1", "bank-loan-borrowing-v2",
            "bank-loan-repayment-v1", "bank-loan-repayment-v2", "bank-loan-terms-v1",
            "financial-world-v1", "financial-world-v2", "financial-record-v1", "bank-transfer-access-v1",
        ):
            with self.subTest(feature=feature):
                self.manifest["requires"] = ["catalogs-v1", feature]
                self.rejected(f"{feature} requires behaviors-v1")

    def test_actor_lifecycle_and_legal_prerequisites(self):
        self.check_prerequisites((
            ("pack-person-legal-rule-v1", ("person-legal-v1",), ()),
            ("pack-caught-legal-rule-v1", ("caught-legal-v1",), ()),
        ))
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]
        for feature in (
            "actor-history-preservation-v1", "actor-ratings-v1", "person-legal-rule-selector-v1",
            "pack-person-legal-rule-v1", "pack-caught-legal-rule-v1", "player-runtime-v1", "obituary-v1",
        ):
            with self.subTest(feature=feature):
                self.manifest["requires"] = ["catalogs-v1", feature]
                self.rejected(f"{feature} requires behaviors-v1")

    def test_catalog_only_campaign_requirements(self):
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]

        for family, legacy_versions, catalog_versions in (
            ("plot-scene", (*range(1, 24), *range(39, 42)), range(24, 39)),
            ("plot-reply", (*range(1, 13), *range(19, 23)), range(13, 19)),
        ):
            for version in legacy_versions:
                feature = f"{family}-v{version}"
                with self.subTest(feature=feature):
                    self.manifest["requires"] = ["catalogs-v1", feature]
                    self.rejected(f"{feature} requires behaviors-v1")
            for version in catalog_versions:
                feature = f"{family}-v{version}"
                with self.subTest(feature=feature):
                    self.manifest["requires"] = ["catalogs-v1", feature]
                    self.selected()

    def test_mission_generation_effects_prerequisites(self):
        versions = tuple(f"mission-generation-v{version}" for version in range(15, 26))
        self.check_alternatives((("mission-generation-effects-v1", versions),))

    def test_catalog_only_mission_generation_requirements(self):
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]

        for version in range(15, 25):
            feature = f"mission-generation-v{version}"
            with self.subTest(feature=feature):
                self.manifest["requires"] = ["catalogs-v1", feature]
                self.rejected(f"{feature} requires behaviors-v1")

        for versions, error in (
            ((25,), None),
            ((26,), "unsupported or duplicate required feature 'mission-generation-v26'"),
            ((25, 24), "mission-generation-v24 requires behaviors-v1"),
        ):
            with self.subTest(versions=versions):
                self.manifest["requires"] = ["catalogs-v1"] + [
                    f"mission-generation-v{version}" for version in versions
                ]
                if error is None:
                    self.selected()
                else:
                    self.rejected(error)

        self.manifest["requires"] = ["catalogs-v1", "mission-generation-v25", "mission-generation-effects-v1"]
        self.rejected("mission-generation-effects-v1 requires behaviors-v1")

    def test_catalog_only_mission_mail_requirements(self):
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]

        self.manifest["requires"] = ["catalogs-v1", "world-mail-v13"]
        self.selected()
        mail_versions = (*range(8, 13), *range(14, 22))
        for feature in (
            *(f"world-mail-v{version}" for version in mail_versions),
            "incoming-mail-v1", "mission-contact-facts-v2", "mission-board-v6",
            "remove-user-mission-v1", "frame-user-mission-v1",
        ):
            with self.subTest(feature=feature):
                self.manifest["requires"] = ["catalogs-v1", feature]
                self.rejected(f"{feature} requires behaviors-v1")

    def test_task_and_world_prerequisites(self):
        self.check_prerequisites((
            ("lan-link-anchors-v1", ("lan-factory-v1",), ()),
            ("software-lan-launch-v1", ("software-launch-v1",), ()),
            ("software-market-quotes-v2", ("software-market-v1",), ()),
            ("pack-robbery-outcome-rule-v1", ("bank-robbery-outcome-v1", "world-event-handlers-v1"), ()),
            ("pack-robbery-event-flow-v1", ("pack-robbery-outcome-rule-v1",), ()),
        ))
        for field in ("dependencies", "script_api", "lua", "behaviors", "replacements"):
            del self.manifest[field]
        for feature in ("voice-transfer-v1", "world-population-v3", "criminal-world-v1", "task-registry-policy-v2"):
            with self.subTest(feature=feature):
                self.manifest["requires"] = ["catalogs-v1", feature]
                self.rejected(f"{feature} requires behaviors-v1")

    def test_bad_declarations(self):
        original = copy.deepcopy(self.manifest)
        mutations = [
            (lambda m: m.update(script_api=2), "script_api"),
            (lambda m: m.update(lua="5.4"), "Lua language"),
            (lambda m: m["requires"].remove("behaviors-v1"), "behaviors-v1"),
            (lambda m: m.update(behaviors={}), "1..512"),
            (lambda m: m.update(behaviors={
                f"sample.rule{index}": m["behaviors"]["sample.flow"] for index in range(513)
            }), "1..512"),
            (lambda m: m.update(replacements={
                f"example.base:sample.rule{index}": "sample.flow" for index in range(513)
            }), "at most 512 behavior replacements"),
            (
                lambda m: m["behaviors"]["sample.flow"]["exports"]["start"].update(
                    result="table"
                ),
                "result kind",
            ),
            (
                lambda m: m["behaviors"]["sample.flow"]["exports"]["start"].update(
                    function="bad.name"
                ),
                "function name",
            ),
            (
                lambda m: m["behaviors"]["sample.flow"].update(state_schema=-1),
                "state_schema",
            ),
            (
                lambda m: m["behaviors"]["sample.flow"].update(
                    limits={"heap_bytes": 1, "instructions": 100000, "host_calls": 256}
                ),
                "limits",
            ),
            (
                lambda m: m["behaviors"]["sample.flow"].update(
                    limits={
                        "heap_bytes": 8388608,
                        "instructions": 100000,
                        "host_calls": 4294967297,
                    }
                ),
                "host_calls",
            ),
            (
                lambda m: m.update(
                    replacements={"org.example.owner:sample.flow": "sample.flow"}
                ),
                "direct dependency",
            ),
            (
                lambda m: (
                    m.update(dependencies={"org.example.owner": "1.0.0"}),
                    m.update(replacements={"org.example.owner:sample.flow": "absent"}),
                ),
                "unknown local",
            ),
            (
                lambda m: m["behaviors"]["sample.flow"].update(script="../flow.lua"),
                "portable path",
            ),
            (
                lambda m: m["behaviors"]["sample.flow"].update(
                    script="locales/en.json"
                ),
                "file role",
            ),
        ]
        for mutate, message in mutations:
            with self.subTest(message=message):
                self.manifest = copy.deepcopy(original)
                mutate(self.manifest)
                self.rejected(message)

    def test_combined_source_input_budget(self):
        payload = b"--" + b"x" * (1024 * 1024 - 2)
        for i in range(65):
            declaration = copy.deepcopy(self.manifest["behaviors"]["sample.flow"])
            declaration["script"] = f"scripts/source{i:03}.lua"
            (self.root / declaration["script"]).write_bytes(payload)
            self.manifest["behaviors"][f"source{i:03}"] = declaration
        self.rejected("64 MiB pack input")

    def test_source_constraints(self):
        for source, message in [
            (b"", "text-only"),
            (b"\x1bLua", "text-only"),
            (b"--\0", "text-only"),
            (b"--\xff", "UTF-8"),
            (b"x" * (1024 * 1024 + 1), "limit"),
        ]:
            (self.root / "scripts/flow.lua").write_bytes(source)
            self.rejected(message)
        (self.root / "scripts/flow.lua").unlink()
        outside = self.root / "outside.lua"
        outside.write_text(SOURCE, encoding="utf-8")
        try:
            (self.root / "scripts/flow.lua").symlink_to(outside)
        except OSError:
            return
        self.rejected("symlink")


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    if sys.argv[1:2] == ["--lifecycle"]:
        executable = Path(sys.argv[2]).resolve()
        with tempfile.TemporaryDirectory(prefix="hacker élite snapshot ") as temporary:
            root = Path(temporary)
            manifest = gameplay_pack(root)
            manifest["behaviors"]["sample.flow"]["limits"] = {
                "heap_bytes": 262144, "instructions": 10000, "host_calls": 1,
            }
            oversized = copy.deepcopy(manifest["behaviors"]["sample.flow"])
            oversized["script"] = "scripts/compile_heap.lua"
            manifest["behaviors"]["sample.compile-heap"] = oversized
            private = copy.deepcopy(manifest["behaviors"]["sample.flow"])
            private.update(script="scripts/private.lua", imports=["count"])
            manifest["behaviors"]["sample.private"] = private
            manifest["behavior_modules"] = {"count": {"script": "scripts/count.lua"}}
            (root / "scripts/private.lua").write_text("local count = (...).count; return {run = count.next}")
            (root / "scripts/count.lua").write_text("""
local calls = 0
return {next = function(x) calls = calls + 1; return x + calls + host.offset() end}
""")
            write_json(root / "manifest.json", manifest)
            (root / oversized["script"]).write_text(
                "return {run = function(x) return x + #'" + "x" * (320 * 1024) + "' end}",
                encoding="utf-8",
            )
            (root / "scripts/flow.lua").write_text("""
assert(type(string.sub) == "function", "library table shared across activations")
counter = 0
return {run = function(x)
    if x == 0 then
        while true do end
    elseif x == -1 then
        return #string.rep("x", 1024 * 1024)
    elseif x == -2 then
        return host.offset() + host.offset()
    elseif x == 41 then
        return x + 1
    end
    counter = counter + 1
    string.sub = nil
    return x + counter + host.offset()
end}
""", encoding="utf-8")
            result = subprocess.run([str(executable), str(root)], stderr=subprocess.PIPE, text=True, timeout=30)
            assert result.returncode == 0, result.stderr
            assert result.stderr.count("Compiled script provider=org.example.flow:sample.flow script=") == 1, result.stderr
            assert result.stderr.count("script=scripts/count.lua") == 1, result.stderr
    else:
        ICU_DATA = sys.argv.pop(1)
        unittest.main()
