# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise selected startup dates, deterministic draws and candidate rejection."""

import copy
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

PROBE, DATA, BASE = (Path(sys.argv.pop(1)).resolve() for _ in range(3))


def custom(root, source):
    manifest = gameplay_pack(root)
    manifest["requires"].append("session-start-date-v1")
    manifest["dependencies"] = {
        "org.hackerelite.base": json.loads((BASE / "manifest.json").read_text())[
            "version"
        ]
    }
    manifest["behaviors"] = {
        "custom.date": {
            "script": "scripts/flow.lua",
            "exports": {
                "choose": {"function": "choose", "arguments": [], "result": "integer"}
            },
            "state_schema": None,
        }
    }
    manifest["replacements"] = {
        "org.hackerelite.base:session.start-date": "custom.date"
    }
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text(source, encoding="utf-8")
    return manifest


def starting_date(seed):
    state = seed or 1

    def draw(bound):
        nonlocal state
        state ^= state >> 13
        state = (state ^ (state << 21)) & 0xFFFFFFFF
        state ^= state >> 11
        fraction = ((state * 0xDEADBF03) & 0x7FFFFFFF) / 2**31
        return int(fraction * bound)

    date = ((2010 - 1970) * 360 + 30 + 23) * 86400
    target = date + 30 * 86400
    steps = 0
    while date < target:
        hours, minutes = draw(12) - 6, draw(60)
        date += 86400 + hours * 3600 + minutes * 60
        steps += 1
    return date, state, steps


class SessionStartDateProbe(unittest.TestCase):
    def invoke(self, seed=12345, packs=None, success=True, environment=None):
        result = subprocess.run(
            [
                str(PROBE),
                "--start-date",
                str(seed),
                str(DATA),
                *map(str, packs or [BASE]),
            ],
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
            env={**os.environ, "LC_ALL": "C", "TZ": "UTC", **(environment or {})},
        )
        if success:
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")
            return json.loads(result.stdout)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertEqual(result.stdout, "")
        return result.stderr

    def test_default_draw_order_state_and_calendar(self):
        for seed in [0, 1, 12345, 2147483647, 2147483648, 4294967295]:
            with self.subTest(seed=seed):
                date, state, steps = starting_date(seed)
                result = self.invoke(seed)
                self.assertEqual(
                    result["provider"], "org.hackerelite.base:session.start-date"
                )
                self.assertEqual(
                    (result["date"], result["random_state"]), (date, state)
                )
                self.assertGreaterEqual(date, 1251331200)
                self.assertLess(date, 1251331200 + 30 * 3600)
                self.assertGreater(steps, 0)
                self.assertEqual(result["fields"]["year"], 2010)
                self.assertEqual(result["fields"]["month"], 3)
        self.assertEqual(self.invoke(0), self.invoke(1))

    def test_custom_rule_can_select_a_different_date(self):
        with tempfile.TemporaryDirectory(prefix="hacker élite date rule ") as temporary:
            root = Path(temporary)
            custom(
                root,
                "return {choose=function() assert(math.random==nil and math.randomseed==nil); return host.date(2010,2,30,1,2,3) end}",
            )
            result = self.invoke(packs=[root, BASE])
            self.assertEqual(result["provider"], "org.example.flow:custom.date")
            self.assertEqual(
                result["fields"],
                {
                    "year": 2010,
                    "month": 2,
                    "day": 30,
                    "hour": 1,
                    "minute": 2,
                    "second": 3,
                },
            )
            self.assertEqual(result["random_state"], 12345)
            self.assertNotEqual(
                result["gameplay_sha256"], self.invoke()["gameplay_sha256"]
            )

    def test_provider_failure_and_invalid_hosts_never_fall_back(self):
        with tempfile.TemporaryDirectory(prefix="hacker elite bad date ") as temporary:
            root = Path(temporary)
            manifest = custom(root, "return {choose=function() return 1 end}")
            for source, diagnostic in [
                (
                    "host.random(0,1); return {choose=function() return 1 end}",
                    "exported invocation",
                ),
                (
                    "return {choose=function() host.random(0,1); error('after draw') end}",
                    "after draw",
                ),
                ("return {choose=function() return host.random(4,3) end}", "reversed"),
                (
                    "return {choose=function() return host.random(-2147483649,0) end}",
                    "signed 32-bit",
                ),
                (
                    "return {choose=function() return host.random(0,1.0) end}",
                    "Wrong host argument type",
                ),
                (
                    "return {choose=function() return host.date(2010,2,31,0,0,0) end}",
                    "invalid calendar",
                ),
                ("return {choose=function() return 0 end}", "invalid session date"),
                (
                    "return {choose=function() return 4294967296 end}",
                    "invalid session date",
                ),
                ("return {choose=function() return 1.0 end}", "kind"),
                (
                    "return {choose=function() while true do end end}",
                    "instruction limit",
                ),
            ]:
                with self.subTest(diagnostic=diagnostic):
                    (root / "scripts/flow.lua").write_text(source, encoding="utf-8")
                    error = self.invoke(packs=[BASE, root], success=False)
                    self.assertIn(diagnostic, error)
            (root / "scripts/flow.lua").write_text(
                "return {choose=function() return 1 end}"
            )
            manifest["requires"].remove("session-start-date-v1")
            write_json(root / "manifest.json", manifest)
            self.assertIn(
                "requires session-start-date-v1",
                self.invoke(packs=[BASE, root], success=False),
            )

    def test_catalog_only_changes_do_not_change_date_or_randomness(self):
        with tempfile.TemporaryDirectory(
            prefix="hacker elite date catalogs "
        ) as temporary:
            root = Path(temporary)
            custom(
                root,
                "return {choose=function() return host.date(2010,3,25,0,0,0)+host.random(0,59) end}",
            )
            before = self.invoke(packs=[BASE, root])
            path = root / "locales/en.json"
            catalog = json.loads(path.read_text())
            catalog["messages"]["sample.text"]["text"] = "Texte modifié é"
            write_json(path, catalog)
            after = self.invoke(
                packs=[BASE, root],
                environment={"LC_ALL": "fr_FR.UTF-8", "TZ": "Pacific/Honolulu"},
            )
            self.assertEqual(before, after)

    def test_feature_and_export_contracts(self):
        with tempfile.TemporaryDirectory(
            prefix="hacker elite date contract "
        ) as temporary:
            root = Path(temporary)
            manifest = custom(root, "return {choose=function() return 1 end}")
            invalid = copy.deepcopy(manifest)
            invalid["requires"].remove("behaviors-v1")
            write_json(root / "manifest.json", invalid)
            self.assertIn(
                "session-start-date-v1 requires behaviors-v1",
                self.invoke(packs=[BASE, root], success=False),
            )
            invalid = copy.deepcopy(manifest)
            invalid["behaviors"]["custom.date"]["exports"]["choose"]["arguments"] = [
                "integer"
            ]
            write_json(root / "manifest.json", invalid)
            self.assertIn(
                "incompatible public contract",
                self.invoke(packs=[BASE, root], success=False),
            )

    def test_seed_parsing(self):
        for seed in ["-1", "+1", "4294967296", "1.0", "1x", ""]:
            self.assertIn("Invalid unsigned", self.invoke(seed, success=False))


if __name__ == "__main__":
    if "--contract" in sys.argv:
        binary = Path(sys.argv[sys.argv.index("--contract") + 1]).resolve()
        with tempfile.TemporaryDirectory(
            prefix="hacker elite date owner "
        ) as temporary:
            root = Path(temporary)
            custom(
                root,
                "return {choose=function() host.random(0,59); error('after draw') end}",
            )
            opening = root / "opening"
            manifest = custom(
                opening,
                """
local function date() return host.date(2010, 2, 27, 0, 0, 0) end
return {
  choose = date,
  opening = function()
    host.opening_rank(3)
    return date()
  end,
  warm_up = function(date)
    host.world_update(date + 3600)
    host.starter(date + 3660, true)
    return date + 3660
  end
}
""",
            )
            manifest["requires"].append("session-world-warm-up-v1")
            manifest["behaviors"]["custom.date"]["exports"].update({
                "opening": {"function": "opening", "arguments": [], "result": "integer"},
                "warm_up": {"function": "warm_up", "arguments": ["integer"], "result": "integer"},
            })
            write_json(opening / "manifest.json", manifest)
            subprocess.run(
                [str(binary), str(DATA), str(BASE), str(root), str(opening)], check=True, timeout=30
            )
    else:
        unittest.main()
