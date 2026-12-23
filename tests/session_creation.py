# SPDX-License-Identifier: GPL-3.0-or-later
"""Check complete session candidates using independent checkpoints, masks and rules."""

import copy
from functools import lru_cache
import hashlib
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from onboarding_profile import canonical, record, standalone
from tiff_probe import tiff

PROBE, PACK, DATA, BASE = (Path(sys.argv.pop(1)).resolve() for _ in range(4))
SECRET = "M9-private-secret"
POINTS = [(20, 20), (50, 50), (70, 70), (150, 150), (250, 200), (400, 250), (520, 280)]
ORIGINAL = [
    (282, 69),
    (514, 104),
    (91, 125),
    (171, 98),
    (138, 88),
    (331, 70),
    (485, 133),
    (547, 244),
]
DEFCON = [
    (295, 75),
    (527, 103),
    (99, 106),
    (175, 94),
    (151, 91),
    (356, 65),
    (483, 126),
    (545, 226),
]


def pack(root, source=None, custom_values=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.session"
    manifest["dependencies"] = {
        "org.hackerelite.base": json.loads((BASE / "manifest.json").read_text())[
            "version"
        ]
    }
    manifest["requires"] += [
        "session-initialize-v6",
        "gateway-locations-v1",
        "session-start-date-v1",
    ]
    init = behavior_script(BASE, "session.initialize").read_text()
    if custom_values:
        init = init.replace('return "Uplink public access system"', 'return "practice@example"')
        init = init.replace("host.cpu(60)", "host.cpu(90)").replace(
            "3000, 3000", "4567, 123"
        )
        init = init.replace(
            'prefix .. "mail.welcome.subject"', '"org.example.session:subject"'
        )
    (root / "scripts/flow.lua").write_text(source if source is not None else init)
    (root / "scripts/locations.lua").write_text(
        'return {coordinate=function(i,defcon,axis) return (defcon and 100 or 50)+i+(axis=="y" and 10 or 0) end}'
    )
    (root / "scripts/date.lua").write_text(
        "return {choose=function() return host.date(2011,2,30,1,2,3) end}"
    )
    manifest["behaviors"] = {
        "initialize": {
            "script": "scripts/flow.lua",
            "exports": {
                name: {"function": name, "arguments": [], "result": "nil"}
                for name in ["initialize", "deliver", "initialize_files"]
            },
            "state_schema": None,
            "limits": {
                "heap_bytes": 8388608,
                "instructions": 100000,
                "host_calls": 1024,
            },
        },
        "locations": {
            "script": "scripts/locations.lua",
            "exports": {
                "coordinate": {
                    "function": "coordinate",
                    "arguments": ["integer", "boolean", "string"],
                    "result": "integer",
                }
            },
            "state_schema": None,
        },
        "date": {
            "script": "scripts/date.lua",
            "exports": {
                "choose": {"function": "choose", "arguments": [], "result": "integer"}
            },
            "state_schema": None,
        },
    }
    manifest["behaviors"]["initialize"]["exports"]["message_sender"] = {
        "function": "message_sender", "arguments": ["integer", "string", "string"], "result": "string"
    }
    manifest["behaviors"]["initialize"]["exports"]["computer_name"] = {
        "function": "computer_name", "arguments": ["string"], "result": "string"
    }
    manifest["replacements"] = {
        "org.hackerelite.base:session.initialize": "initialize",
        "org.hackerelite.base:world.gateway-locations": "locations",
        "org.hackerelite.base:session.start-date": "date",
    }
    manifest["catalogs"]["fr"] = "locales/fr.json"
    write_json(root / "manifest.json", manifest)
    for locale, text in [("en", "A custom contract"), ("fr", "Contrat personnalisé")]:
        write_json(
            root / f"locales/{locale}.json",
            {
                "format_version": 1,
                "locale": locale,
                "messages": {"subject": message(text)},
            },
        )
    return manifest


def selection(packs):
    return json.loads(
        subprocess.check_output(
            [str(PACK), "--selection", *map(str, packs), "--icu", str(DATA)], text=True
        )
    )


def checkpoint(root, packs, *, index=3, defcon=True, stage=2, gameplay=None):
    selected = selection(packs)
    gameplay = gameplay or selected["record"]
    for value, suffix in [(1, "usr"), (stage, "tmp")]:
        payload = standalone(
            registration={"name": "Agent", "password": SECRET},
            stage=value,
            gateway={"index": index, "defcon": defcon},
            gameplay=gameplay,
            gameplay_sha256=hashlib.sha256(canonical(gameplay).encode()).hexdigest(),
            state_schemas={},
            releases={"org.hackerelite.base": "fixture"},
        )
        (root / f"Agent.{suffix}").write_bytes(payload)
    if stage == 1:
        (root / "Agent.tmp").unlink()
    return selected


def mask(path, points=POINTS):
    pixels = bytearray(594 * 315 * 3)
    for x, y in points:
        pixels[(y * 594 + x) * 3] = 255
    path.write_bytes(tiff(594, 315, 3, pixels))


def expected(seed, points, home):
    state = seed or 1

    def raw():
        nonlocal state
        state ^= state >> 13
        state = (state ^ (state << 21)) & 0xFFFFFFFF
        state ^= state >> 11
        return (state * 0xDEADBF03) & 0xFFFFFFFF

    def draw(lo, hi):
        return lo + raw() % (hi - lo + 1)

    def scaled_draw(bound):
        return int((raw() & 0x7FFFFFFF) / 2**31 * bound)

    hosts = [("127.0.0.1", home)]

    def place(address):
        for _ in range(33):
            point = points[draw(0, len(points) - 1)]
            if not any(
                abs(point[0] - p[0]) <= 1 and abs(point[1] - p[1]) <= 1
                for _, p in hosts
            ):
                break
        hosts.append((address, point))

    for address in ["234.773.0.666", "458.615.48.651", "128.185.0.8", "128.185.0.4"]:
        place(address)
    while True:
        bank = ".".join(str(draw(0, 999)) for _ in range(4))
        if bank not in {address for address, _ in hosts}:
            break
    place(bank)
    account = scaled_draw(999999) + scaled_draw(999999)
    date = ((2010 - 1970) * 360 + 30 + 23) * 86400
    target = date + 30 * 86400
    while date < target:
        hours, minutes = scaled_draw(12) - 6, scaled_draw(60)
        date += 86400 + hours * 3600 + minutes * 60
    return hosts, bank, account, date, state


def without_rendering(value):
    if isinstance(value, dict):
        return {k: without_rendering(v) for k, v in value.items() if k != "rendered"}
    if isinstance(value, list):
        return [without_rendering(v) for v in value]
    return value


@lru_cache(maxsize=2)
def initial_fixture(*, create_world=False):
    # Cache only bytes from the read-only base selection. Each case owns copies.
    with tempfile.TemporaryDirectory(prefix="hacker élite baseline ") as directory:
        root = Path(directory)
        profiles = root / "profiles"
        profiles.mkdir()
        image = root / "mask.tif"
        mask(image)
        checkpoint(profiles, [BASE])
        output = None
        if create_world:
            output = subprocess.check_output(
                [str(PROBE), "--create", str(profiles), "Agent", str(image),
                 "12345", str(DATA), str(BASE)]
            )
        return (
            image.read_bytes(),
            tuple((p.name, p.read_bytes()) for p in sorted(profiles.iterdir())),
            output,
        )


class SessionCreation(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite session ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.profiles = self.root / "profiles"
        self.profiles.mkdir()
        self.image = self.root / "mask.tif"
        image, profiles, _ = initial_fixture()
        self.image.write_bytes(image)
        for name, data in profiles:
            (self.profiles / name).write_bytes(data)

    def invoke(self, *, seed=12345, packs=None, locale="en", error=None):
        paths = [*self.profiles.iterdir(), self.image]
        before = {p: p.read_bytes() for p in paths}
        result = subprocess.run(
            [
                str(PROBE),
                "--create",
                str(self.profiles),
                "Agent",
                str(self.image),
                str(seed),
                str(DATA),
                *map(str, packs or [BASE]),
                "--locale",
                locale,
            ],
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=25,
            env={**os.environ, "LC_ALL": "C", "TZ": "Pacific/Honolulu"},
        )
        self.assertNotIn(SECRET, result.stdout + result.stderr)
        self.assertEqual({p: p.read_bytes() for p in paths}, before)
        self.assertEqual(
            set(self.profiles.iterdir()),
            {p for p in paths if p.parent == self.profiles},
        )
        if error is not None:
            self.assertEqual(result.returncode, 1, result.stdout)
            self.assertEqual(result.stdout, "")
            self.assertIn(error, result.stderr)
            return None
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        return json.loads(result.stdout)

    def test_default_complete_state_and_draw_order(self):
        for seed, index, defcon in [
            (12345, 3, True),
            (0, 0, False),
            (4294967295, 7, True),
        ]:
            with self.subTest(seed=seed, index=index, defcon=defcon):
                checkpoint(self.profiles, [BASE], index=index, defcon=defcon)
                state = self.invoke(seed=seed)
                hosts, bank, account, date, random = expected(
                    seed, POINTS, (DEFCON if defcon else ORIGINAL)[index]
                )
                self.assertEqual(
                    [(h["address"], (h["x"], h["y"])) for h in state["hosts"]], hosts
                )
                self.assertEqual(
                    (
                        state["account"]["bank"],
                        state["account"]["number"],
                        state["date"],
                        state["random_state"],
                    ),
                    (bank, account, date, random),
                )
                self.assertEqual(
                    state["links"],
                    [
                        "128.185.0.4",
                        "128.185.0.8",
                        bank,
                        "458.615.48.651",
                        "234.773.0.666",
                    ],
                )
                self.assertEqual(state["account"]["balance"], 3000)
                self.assertEqual(state["account"]["loan"], 3000)
                self.assertEqual(state["gateway"]["definition"], "Gateway ALPHA       ")
                self.assertEqual(state["gateway"]["cpus"], [60])
                self.assertEqual(state["gateway"]["memory"], 24)
                self.assertEqual(
                    state["ratings"], {"uplink": 1, "neuromancer": 5, "credit": 10}
                )
                self.assertFalse(state["boot_complete"])
                self.assertFalse(state["connected"])
                self.assertEqual(state["generation"], 0)
                welcome = state["messages"][0]
                mission = state["missions"][0]
                self.assertEqual(welcome["date"], date)
                self.assertEqual(welcome["subject"]["rendered"], "Welcome to Uplink")
                self.assertEqual(welcome["credential_addresses"], ["128.185.0.8"])
                self.assertEqual(mission["target"], "128.185.0.8")
                self.assertEqual(mission["links"], ["128.185.0.4"])
                self.assertEqual(
                    mission["details"]["arguments"],
                    {
                        "contact": "internal@Uplink.net",
                        "target_file": "Uplink Test Data",
                    },
                )
                self.assertIn("'Uplink Test Data'", mission["details"]["rendered"])
                self.assertNotIn("password", state)

    def test_retry_bound_and_last_mask_row_column(self):
        mask(self.image, [(5, 5)])
        state = self.invoke()
        hosts, _bank, account, date, random = expected(12345, [(5, 5)], DEFCON[3])
        self.assertEqual(
            [(h["address"], (h["x"], h["y"])) for h in state["hosts"]], hosts
        )
        self.assertEqual(
            (state["account"]["number"], state["date"], state["random_state"]),
            (account, date, random),
        )
        mask(self.image, [(593, 0), (0, 314)])
        self.invoke(error="no host locations")
        self.image.write_bytes(tiff(2, 2, 3, bytes([255]) * 12))
        self.invoke(error="594 by 315")

    def test_custom_values_shared_locations_and_localization(self):
        custom = self.root / "custom"
        pack(custom, custom_values=True)
        checkpoint(self.profiles, [BASE, custom])
        english = self.invoke(packs=[BASE, custom])
        french = self.invoke(packs=[custom, BASE], locale="fr")
        self.assertEqual(without_rendering(english), without_rendering(french))
        self.assertEqual(english["gateway"]["cpus"], [90])
        self.assertEqual(english["account"]["balance"], 4567)
        self.assertEqual(
            (english["hosts"][0]["x"], english["hosts"][0]["y"]), (103, 113)
        )
        self.assertEqual(
            french["messages"][0]["subject"]["rendered"], "Contrat personnalisé"
        )
        self.assertNotEqual(
            english["messages"][0]["subject"]["rendered"],
            french["messages"][0]["subject"]["rendered"],
        )
        fallback = self.invoke(packs=[BASE, custom], locale="de")
        self.assertEqual(without_rendering(english), without_rendering(fallback))

    def test_connected_checkpoint_accepts_older_gameplay(self):
        expected = self.invoke()
        selected = selection([BASE])
        changed = copy.deepcopy(selected["record"])
        changed["runtime_contract"] = "old-runtime"
        checkpoint(self.profiles, [BASE], gameplay=changed)
        expected["gameplay_sha256"] = hashlib.sha256(canonical(changed).encode()).hexdigest()
        self.assertEqual(self.invoke(), expected)

    def test_bad_checkpoint(self):
        checkpoint(self.profiles, [BASE], stage=1)
        self.invoke(error="connected standalone")
        for stage, suffix in [(1, "usr"), (2, "tmp")]:
            (self.profiles / f"Agent.{suffix}").write_bytes(record(stage=stage))
        self.invoke(error="connected standalone")

    def test_initializer_can_remember_distinct_accounts_at_one_host(self):
        custom = self.root / "multiple-account-codes"
        source = behavior_script(BASE, "session.initialize").read_text().replace(
            'host.code(internal, "agent")',
            'host.code(internal, "agent"); host.code(bank, "agent")',
        )
        pack(custom, source=source)
        checkpoint(self.profiles, [BASE, custom])
        state = self.invoke(packs=[BASE, custom])
        bank = state["account"]["bank"]
        self.assertEqual(state["credential_addresses"].count(bank), 2)
        self.assertEqual(len(state["credential_addresses"]), 3)

    def test_selected_initializer_owns_full_file_metadata(self):
        custom = self.root / "custom-files"
        source = behavior_script(BASE, "session.initialize").read_text()
        source = source.replace('"File_Copier", 2, 1, 0, 0, 1.0, 1, 14',
                                '"Custom data", 1, 2, 4, 1, 1.25, 0, 10')
        pack(custom, source=source)
        checkpoint(self.profiles, [BASE, custom])
        state = self.invoke(packs=[BASE, custom])
        bank = state["gateway"]["files"]
        self.assertEqual(bank["entries"][0], {"id": 1, "data": {
            "title": "Custom data", "type": 1, "size": 2, "encrypted": 4,
            "compressed": 1, "version": 1.25, "software_type": 0}})
        self.assertEqual(bank["memory"][10:12], [0, 0])
        self.assertEqual(bank["memory"][14], -1)
        self.assertEqual(bank["entries"][2]["data"]["software_type"], 10)

    def test_initializer_can_assign_a_named_deletion_mission(self):
        custom = self.root / "deletion-assignment"
        source = behavior_script(BASE, "session.initialize").read_text().replace(
            "host.mission(1, 1, 1, 0,", "host.mission(1, 2, 1, 0,")
        pack(custom, source=source)
        checkpoint(self.profiles, [BASE, custom])
        state = self.invoke(packs=[BASE, custom])
        self.assertEqual(state["missions"][0]["type"], 2)
        self.assertEqual(state["missions"][0]["data"], "Uplink test data")

    def test_provider_errors_discard_the_complete_candidate(self):
        custom = self.root / "custom"
        manifest = pack(custom)
        source = behavior_script(BASE, "session.initialize").read_text()
        cases = [
            (source.replace("host.stats(21, 1, 5, 10, 1)", ""), "omitted"),
            (
                source.replace('1.0, 1, 15)', '1.0, 1, 14)'),
                "cannot be placed",
            ),
            (
                source.replace(
                    'local public = "234.773.0.666"', 'local public = "127.0.0.1"'
                ),
                "Duplicate host",
            ),
            (
                source.replace('prefix .. "mail.welcome.body"', '"org.other:body"'),
                "namespace",
            ),
            (
                source.replace(
                    "host.mission_link(1, test)", 'host.mission_link(1, "absent")'
                ),
                "Invalid session",
            ),
            (source.replace('host.code(internal, "agent")', ""), "known credentials"),
            (
                source.replace(
                    "deliver = function()", "deliver = function() host.cpu(90)"
                ),
                "wrong initialization phase",
            ),
        ]
        for candidate, error in cases:
            with self.subTest(error=error):
                (custom / "scripts/flow.lua").write_text(candidate)
                checkpoint(self.profiles, [BASE, custom])
                self.invoke(packs=[BASE, custom], error=error)
        (custom / "scripts/flow.lua").write_text(source)
        manifest["requires"].remove("session-initialize-v6")
        write_json(custom / "manifest.json", manifest)
        checkpoint(self.profiles, [BASE, custom])
        self.invoke(packs=[BASE, custom], error="requires session-initialize-v6")

    def test_automatic_seed_is_a_complete_candidate(self):
        state = self.invoke(seed="auto")
        self.assertEqual(state["initial_random_state"]["algorithm"], "linux-glibc")
        self.assertEqual(len(state["initial_random_state"]["words"]), 31)
        self.assertNotEqual(state["random_state"], state["initial_random_state"])
        self.assertEqual(len(state["hosts"]), 6)
        self.assertEqual(state["messages"][0]["date"], state["date"])

    def test_sender_query_signature_and_retired_requirement(self):
        custom = self.root / "sender-signature"
        manifest = pack(custom)
        for arguments, result in [([], "string"), (["integer", "string", "string"], "nil")]:
            with self.subTest(arguments=arguments, result=result):
                manifest["behaviors"]["initialize"]["exports"]["message_sender"] = {
                    "function": "message_sender", "arguments": arguments, "result": result
                }
                write_json(custom / "manifest.json", manifest)
                rejected = subprocess.run(
                    [str(PACK), "--selection", str(BASE), str(custom), "--icu", str(DATA)],
                    capture_output=True, text=True, check=False,
                )
                self.assertEqual(rejected.returncode, 1)
                self.assertIn("incompatible public contract", rejected.stderr)
        manifest["requires"].remove("session-initialize-v6")
        manifest["requires"].append("session-initialize-v3")
        write_json(custom / "manifest.json", manifest)
        rejected = subprocess.run(
            [str(PACK), "--selection", str(BASE), str(custom), "--icu", str(DATA)],
            capture_output=True, text=True, check=False,
        )
        self.assertEqual(rejected.returncode, 1)
        self.assertIn("session-initialize-v3", rejected.stderr)


if __name__ == "__main__":
    if "--contract" in sys.argv:
        binary = Path(sys.argv[sys.argv.index("--contract") + 1]).resolve()
        with tempfile.TemporaryDirectory(
            prefix="hacker elite candidate owners "
        ) as temporary:
            root = Path(temporary)
            custom = root / "custom"
            failing = root / "failing"
            custom_manifest = pack(custom, custom_values=True)
            custom_manifest["requires"].append("opening-delivery-v1")
            write_json(custom / "manifest.json", custom_manifest)
            script = custom / "scripts/flow.lua"
            script.write_text(script.read_text().replace(
                "deliver = function()",
                "deliver = function()\n    host.random(0, 59)",
            ))
            failing_manifest = pack(
                failing,
                source="""
return {
  initialize = function()
    host.random(0, 59)
    error("after draw")
  end,
  deliver = function()
    local prefix = "org.hackerelite.base:session.mail.welcome."
    host.message(1, "PLAYER", prefix .. "from", prefix .. "subject", prefix .. "body")
    host.random(0, 59)
    error("after deferred delivery")
  end,
  initialize_files = function() return nil end,
  message_sender = function() return "" end,
  computer_name = function() return "" end
}
""",
            )
            failing_manifest["requires"].append("opening-delivery-v1")
            write_json(failing / "manifest.json", failing_manifest)
            subprocess.run(
                [str(binary), str(DATA), str(BASE), str(custom), str(failing)],
                check=True,
                timeout=60,
            )
    else:
        unittest.main()
