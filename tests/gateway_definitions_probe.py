# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from archive_probe import archive
from resources_probe import NAMES


def document(name=b"Padded gateway  ", bandwidth=2, description=b"Description"):
    return (
        b"Columns\nnumgateways 1\n" + name + b"\n15001 1 2 7 0 "
        + str(bandwidth).encode()
        + b" 200 180 \t" + description + b"\ncpu 8 9\nmem 1 2\n3 4\nmodem 5 6\npower 7 8\n"
    )


class GatewayProbe(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite gateways ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)

    def probe(self, *args):
        return subprocess.run(
            [PROBE, "--gateways", *map(str, args)],
            check=False, cwd=self.root, capture_output=True, text=True, timeout=5,
        )

    def report(self, result, name=b"Padded gateway  ", bandwidth=2, description=b"Description"):
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout), [{
            "name_hex": name.hex(), "image_index": 0, "bandwidth": bandwidth,
            "description_hex": description.hex(), "cost": 15001, "max_upgrades": 7,
            "width": 200, "height": 180, "cpu": [[8, 9]],
            "memory": [[1, 2], [3, 4]], "security": [],
            "modem": [5, 6], "power": [7, 8],
        }])

    def test_archive_and_legacy_bytes(self):
        path = self.root / "gateway fixturé.dat"
        description = b"Legacy \xe9  \t"
        payload = archive([("DATA\\GatewayDefs.TXT", document(b"Legacy \xe9  ", description=description))])
        path.write_bytes(b"REDSHIRT\0" + bytes(x ^ 0x80 for x in payload))
        self.report(self.probe(path, "data/gatewaydefs.txt"), b"Legacy \xe9  ", description=description)

    def test_dataset_precedence_and_selected_parse_failure(self):
        for variant, names in (("windows-linux", NAMES), ("macos", NAMES[:6])):
            with self.subTest(variant=variant):
                root = self.root / variant
                root.mkdir()
                for name in names:
                    (root / name).write_bytes(archive([]))
                (root / "data.dat").write_bytes(archive([
                    ("data/gatewaydefs.txt", document()),
                ]))
                (root / "graphics.dat").write_bytes(archive([
                    ("data/gatewaydefs.txt", document(b"Later archive", 7)),
                ]))
                args = ("--dataset", variant, root)
                self.report(self.probe(*args))
                loose = root / "DaTa" / "GatewayDefs.TXT"
                loose.parent.mkdir()
                loose.write_bytes(document(b"Loose  ", 9))
                self.report(self.probe(*args), b"Loose  ", 9)
                loose.write_bytes(b"broken")
                result = self.probe(*args)
                self.assertEqual(result.returncode, 1, result.stderr)
                self.assertEqual(result.stdout, "")
                self.assertIn("Gateway definitions:", result.stderr)
                loose.unlink()
                self.report(self.probe(*args))

    def test_dynamic_definitions_use_selected_resource_keys(self):
        for name in NAMES:
            (self.root / name).write_bytes(archive([]))

        def bare(name, bandwidth=2):
            return document(name, bandwidth).split(b"\n", 2)[2]

        (self.root / "data.dat").write_bytes(archive([
            ("data/gatewaydefs.txt", document()),
            ("data/gateways/nested/extra.first.txt", bare(b"Archive gateway")),
            ("data/gateways/overlap.txt", bare(b"Lower precedence")),
            ("data/gateways/duplicate.txt", bare(b"Padded gateway  ")),
            ("data/gateways/unusable.txt", bare(b"Zero bandwidth", 0)),
            ("data/gateways/invalid.txt", b"Broken"),
        ]))
        loose = self.root / "data" / "gateways"
        loose.mkdir(parents=True)
        (loose / "overlap.txt").write_bytes(bare(b"Loose \xe9 gateway  ", 5))
        result = self.probe("--dataset", "windows-linux", self.root)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertCountEqual(
            [(bytes.fromhex(row["name_hex"]), row["bandwidth"]) for row in json.loads(result.stdout)],
            [(b"Padded gateway  ", 2), (b"Archive gateway", 2), (b"Loose \xe9 gateway  ", 5)],
        )

    def test_failure_has_no_partial_report(self):
        path = self.root / "truncated.dat"
        path.write_bytes(archive([("gateway", document().replace(
            b"numgateways 1", b"numgateways 2",
        ))]))
        result = self.probe(path, "gateway")
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertIn("unexpected end of file", result.stderr)

    def test_oversized_description_has_no_partial_report(self):
        path = self.root / "description.dat"
        path.write_bytes(archive([("gateway", document(description=b"d" * 256))]))
        result = self.probe(path, "gateway")
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertIn("description exceeds 255 bytes", result.stderr)


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
