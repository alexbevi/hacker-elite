# SPDX-License-Identifier: GPL-3.0-or-later

import json
from pathlib import Path
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

from archive_probe import archive, reverse_directory


NAMES = [
    "data.dat", "graphics.dat", "loading.dat", "sounds.dat", "music.dat", "fonts.dat",
    "patch.dat", "patch2.dat", "patch3.dat",
]


class DatasetProbe(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite dataset ")
        self.addCleanup(temporary.cleanup)
        self.parent = Path(temporary.name)
        self.root = self.parent / "game"
        self.root.mkdir()

    def dataset(self, names=NAMES):
        for index, name in enumerate(names):
            payload = name.encode()
            entries = [("shared", payload), (f"only/{name}", payload)]
            entries += [(f"chain/{i}", payload) for i in range(index + 1)]
            data = archive(entries)
            if name == "data.dat":
                data = b"REDSHIRT\0" + bytes(x ^ 0x80 for x in data)
            (self.root / name).write_bytes(data)

    def probe(self, member, variant="windows-linux", directory=None):
        return subprocess.run(
            [PROBE, "--dataset", variant, str(directory or self.root), member],
            cwd=self.parent, capture_output=True, text=True, timeout=5,
        )

    def expect_payload(self, member, payload, variant="windows-linux"):
        result = self.probe(member, variant)
        self.assertEqual(result.returncode, 0, result.stderr)
        fields = dict(line.split("=", 1) for line in result.stdout.splitlines())
        self.assertEqual(int(fields["bytes"]), len(payload))
        self.assertEqual(int(fields["crc32"], 16), zlib.crc32(payload))

    def expect_error(self, member, reason, variant="windows-linux"):
        result = self.probe(member, variant)
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertIn(reason.lower(), result.stderr.lower())

    def test_ordered_nine_archive_manifest(self):
        self.dataset()
        (self.root / "world.dat").write_bytes(archive([("world-only", b"unmounted")]))
        for index, name in enumerate(NAMES):
            with self.subTest(archive=name):
                self.expect_payload(f"CHAIN\\{index}", name.encode())
                self.expect_payload(f"only/{name}", name.encode())
        self.expect_payload("shared", b"data.dat")
        self.expect_error("world-only", "Resource not found")

    def test_directory_discovery_keeps_archive_tree_order_and_loose_overrides(self):
        self.dataset()
        primary = archive([
            ("data/other.txt", b"outside"), ("Data/LANs/t.bin", b"tree root"),
            ("data/lans/z.txt", b"archive z"), ("data/lans/d.txt", b"archive d"),
            ("DATA\\LANS\\b.TXT", b"archive b"), ("data/lans/nested/example.txt", b"nested"),
            ("data/lans/s.txt.bak", b"fragment match"), ("data/lans/b.txt", b"later physical b"),
        ])
        (self.root / "data.dat").write_bytes(reverse_directory(primary))
        (self.root / "patch.dat").write_bytes(archive([
            ("DATA/LANS/D.TXT", b"later archive d"), ("data/lans/m.txt", b"archive m"),
            ("data/lans/y.txt", b"archive y"), ("data/lans_extra/ignored.txt", b"other directory"),
        ]))
        for key, value in [("DaTa/LANs/Z.TXT", b"loose z"), ("DaTa/LANs/local.txt", b"loose only"),
                           ("DaTa/LANs/loose/sub.txt", b"nested loose")]:
            path = self.root / key
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(value)
        result = subprocess.run(
            [PROBE, "--list", "--dataset", "windows-linux", str(self.root), "DATA\\LANs", ".txt"],
            cwd=self.parent, capture_output=True, text=True, timeout=5,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout), [f"data/lans/{key}" for key in (
            "d.txt", "b.txt", "nested/example.txt", "m.txt", "s.txt.bak", "z.txt", "y.txt", "local.txt",
        )])
        self.expect_payload("data/lans/z.txt", b"loose z")
        self.expect_payload("data/lans/d.txt", b"archive d")
        self.expect_payload("data/lans/b.txt", b"archive b")

    def test_mounted_lan_definitions_preserve_the_authored_values(self):
        self.dataset()
        command = [PROBE, "--lan-definitions", "--dataset", "windows-linux", str(self.root)]
        result = subprocess.run(command, capture_output=True, text=True, timeout=5)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout), [])

        source = (Path(__file__).with_name("fixtures") / "lan-definition.txt").read_bytes()
        note = b"Caf\xe9 check:  room 42  "
        primary = source.replace(b"[NOTE]", note)
        primary = primary.replace(b"301 TERMINAL", b"100 FILESERVER 16 90 1 -1 -1 -1\n301 TERMINAL")
        primary = primary.replace(b"\n", b"\r\n")
        (self.root / "data.dat").write_bytes(archive([("DATA\\LANs\\alpha.txt", source)]))
        (self.root / "patch.dat").write_bytes(archive([
            ("data/lans/other.txt", source.replace(b"111.300.4.7", b"222.444.6.8").rstrip(b".\n")),
        ]))
        loose = self.root / "data/lans/ALPHA.txt"
        loose.parent.mkdir(parents=True)
        loose.write_bytes(primary)
        result = subprocess.run(command, capture_output=True, text=True, timeout=5)
        self.assertEqual(result.returncode, 0, result.stderr)
        alpha, other = json.loads(result.stdout)
        self.assertEqual([alpha["source"], other["source"]], ["data/lans/alpha.txt", "data/lans/other.txt"])
        self.assertEqual(bytes.fromhex(alpha["name_hex"]), b"Copper Testing LAN")
        self.assertEqual(bytes.fromhex(alpha["company_hex"]), b"North Shore Diagnostics")
        self.assertEqual(bytes.fromhex(other["address_hex"]), b"222.444.6.8")
        self.assertEqual(alpha["position"], [197, 27])
        self.assertEqual([node["kind"] for node in alpha["nodes"]], [
            "ROUTER", "TERMINAL", "MODEM", "AUTHENTICATION", "LOCK", "MAINSERVER", "HUB",
            "ISOLATIONBRIDGE", "SESSIONKEYSERVER", "RADIOTRANSMITTER", "RADIORECEIVER", "FAXPRINTER", "LOGSERVER",
        ])
        self.assertEqual(alpha["nodes"][0], {"label": 42, "kind": "ROUTER", "point": [13, 97], "security": 1,
                                             "assignments": [-1, -1, -1], "phone_hex": ""})
        self.assertEqual(alpha["nodes"][3]["assignments"], [4, -1, -1])
        self.assertEqual(bytes.fromhex(alpha["nodes"][2]["phone_hex"]), b"01234-567890")
        self.assertEqual(alpha["links"], [{"from": [0, 0.25, 0.125], "to": [1, 1.0, 0.5], "security": 3},
                                          {"from": [1, 0.25, 0.0], "to": [2, 0.5, 1.0], "security": 2}])
        self.assertEqual(alpha["subnets"], [[2, 1]])
        self.assertEqual(alpha["notes"], [[1, note.hex()], [11, b"Follow the copper route.".hex()]])

    def test_malformed_lan_rows_report_the_resource_and_line(self):
        key = "data/lans/fixture.txt"
        source = (Path(__file__).with_name("fixtures") / "lan-definition.txt").read_bytes()
        path = self.root / "fixture.dat"
        for data, problem in [
            (source.replace(b"42 ROUTER 13 97 1 -1 -1 -1", b"42"), "missing LAN node type"),
            (source.replace(b"XPOS +197", b"XPOS +2147483648"), "expected a signed decimal integer"),
            (source.replace(b"0.125", b"nan"), "expected a finite link offset"),
            (source.replace(b"0.125", b"0.125x"), "expected a finite link offset"),
            (source.split(b"LINK", maxsplit=1)[0], "missing section terminator"),
            (source.replace(b"[NOTE]", b"x" * 256), "line exceeds 255 bytes"),
            (source.replace(b"[NOTE]", b"a\0b"), "embedded NUL"),
        ]:
            with self.subTest(problem=problem):
                path.write_bytes(archive([(key, data)]))
                result = subprocess.run([PROBE, "--lan-definitions", str(path), key],
                                        capture_output=True, text=True, timeout=5)
                self.assertEqual(result.returncode, 1, result.stderr)
                self.assertEqual(result.stdout, "")
                self.assertRegex(result.stderr, r"data/lans/fixture\.txt:\d+: ")
                self.assertIn(problem, result.stderr)

    def test_macos_manifest_and_case_insensitive_archive_names(self):
        self.dataset(NAMES[:6])
        (self.root / "data.dat").rename(self.root / "DATA.DAT")
        (self.root / "patch.dat").write_bytes(b"not a ZIP")
        self.expect_payload("ONLY/FONTS.DAT", b"fonts.dat", "macos")
        self.expect_payload("SHARED", b"data.dat", "macos")
        self.expect_error("shared", "patch.dat")

    def test_each_required_archive_missing_or_corrupt(self):
        self.dataset()
        for name in NAMES:
            path = self.root / name
            data = path.read_bytes()
            with self.subTest(archive=name):
                path.unlink()
                self.expect_error("shared", f"Missing required archive: {name}")
                path.write_bytes(b"broken")
                self.expect_error("shared", f"{name}: Not a ZIP archive")
                path.write_bytes(data)

    def test_loose_override_names_depth_and_owned_root(self):
        self.dataset()
        (self.root / "data.dat").write_bytes(archive([
            ("data/mixed.bin", b"archive"), ("a/b/c/d/too-deep", b"archive-deep"),
        ]))
        for name, payload in [
            ("DaTa/Mixed.BIN", b""), ("a/b/c/at-limit", b"depth four"),
            ("a/b/c/d/too-deep", b"loose-deep"), ("a/b/c/d/loose-only", b"hidden"),
            ("café/ß.bin", b"utf8"),
        ]:
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(payload)
        (self.parent / "outside.bin").write_bytes(b"outside")
        self.expect_payload("DATA\\MIXED.BIN", b"")
        self.expect_payload("a/b/c/at-limit", b"depth four")
        self.expect_payload("a/b/c/d/too-deep", b"archive-deep")
        self.expect_payload("CAFé/ß.BIN", b"utf8")
        self.expect_error("a/b/c/d/loose-only", "Resource not found")
        self.expect_error("../outside.bin", "Resource not found")
        self.expect_error(str(self.parent / "outside.bin"), "Resource not found")
        self.expect_error("data/../shared", "Resource not found")

    def test_corrupt_first_archive_member_does_not_fall_back(self):
        self.dataset()
        data = bytearray(archive([("shared", b"first")]))
        name_size, extra_size = struct.unpack_from("<HH", data, 26)
        data[30 + name_size + extra_size] ^= 1
        (self.root / "data.dat").write_bytes(data)
        self.expect_error("shared", "crc")

    def test_oversized_loose_override_does_not_fall_back(self):
        self.dataset()
        with (self.root / "shared").open("wb") as output:
            output.truncate(64 * 1024 * 1024 + 1)
        self.expect_error("shared", "64 MiB limit")

    def test_invalid_root_name_and_variant(self):
        self.dataset()
        self.expect_error("absent", "Resource not found")
        self.expect_error("", "Invalid resource name")
        for directory in (self.root / "absent", self.root / "data.dat"):
            result = self.probe("shared", directory=directory)
            self.assertEqual(result.returncode, 1, result.stderr)
            self.assertIn(str(directory.name), result.stderr)
        self.assertEqual(self.probe("shared", variant="unknown").returncode, 2)

    def test_ambiguous_loose_directory_names(self):
        self.dataset()
        (self.root / "DATA").mkdir()
        if (self.root / "data").exists():
            self.skipTest("Filesystem cannot store case-distinct names")
        (self.root / "data").mkdir()
        (self.root / "DATA/one").write_bytes(b"one")
        (self.root / "data/two").write_bytes(b"two")
        self.expect_error("shared", "Ambiguous loose resource name: data")

    @unittest.skipIf(os.name == "nt", "Windows does not allow literal backslashes in filenames")
    def test_normalized_file_name_collision(self):
        self.dataset()
        (self.root / "data").mkdir()
        (self.root / "data/file").write_bytes(b"nested")
        (self.root / "DATA\\file").write_bytes(b"literal backslash")
        self.expect_error("shared", "Ambiguous loose resource name: data/file")

    def test_symbolic_links_are_not_indexed(self):
        self.dataset()
        outside = self.parent / "outside"
        outside.mkdir()
        (outside / "file").write_bytes(b"outside")
        try:
            (self.root / "linked-file").symlink_to(outside / "file")
            (self.root / "linked-dir").symlink_to(outside, target_is_directory=True)
        except OSError as error:
            self.skipTest(f"Symlink creation unavailable: {error}")
        self.expect_error("linked-file", "Resource not found")
        self.expect_error("linked-dir/file", "Resource not found")


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
