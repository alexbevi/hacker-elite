# SPDX-License-Identifier: GPL-3.0-or-later

import errno
import hashlib
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


class Discovery(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite profiles ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)

    def invoke(self, path):
        result = subprocess.run(
            [PROBE, str(path)],
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
            cwd=self.root,
        )
        self.assertEqual(result.stderr, "")
        return result.returncode, json.loads(result.stdout)

    def test_native_markers_order_duplicates_and_opaque_contents(self):
        active = self.root / "active"
        active.mkdir()
        expected_names = {
            "z.usr.bak": "z",
            "A.usr": "A",
            "A.usr.again": "A",
            ".usr": "",
            "middle.USR.part.usr.end": "middle.USR.part",
            "空.usr": "空",
        }
        for name in [*expected_names, "skip.USR", "other.tmp"]:
            (active / name).write_bytes(b"\x1f\x8b\0opaque original data\xff")
        (active / "folder.usr").mkdir()
        expected_names["folder.usr"] = "folder"
        (active / "folder.usr/hidden.usr").write_bytes(b"do not recurse")
        before = {
            file: (
                hashlib.sha256(file.read_bytes()).hexdigest(),
                file.stat().st_mtime_ns,
            )
            for file in active.rglob("*")
            if file.is_file()
        }
        expected = [
            (expected_names[entry.name], entry.name)
            for entry in os.scandir(active)
            if entry.name in expected_names
        ]
        status, result = self.invoke(active)
        self.assertEqual(status, 0)
        self.assertIsNone(result["error"])
        self.assertEqual(
            [(entry["name"], entry["filename"]) for entry in result["entries"]],
            expected,
        )
        for entry in result["entries"]:
            self.assertEqual(
                bytes.fromhex(entry["name_hex"]), entry["name"].encode("utf-8")
            )
            self.assertEqual(
                bytes.fromhex(entry["filename_hex"]), entry["filename"].encode("utf-8")
            )
        self.assertEqual(
            before,
            {
                file: (
                    hashlib.sha256(file.read_bytes()).hexdigest(),
                    file.stat().st_mtime_ns,
                )
                for file in before
            },
        )

    def test_empty_missing_and_non_directory_have_distinct_results(self):
        status, result = self.invoke(self.root)
        self.assertEqual((status, result), (0, {"entries": [], "error": None}))
        missing = self.root / "absent"
        not_directory = self.root / "file"
        not_directory.write_bytes(b"opaque")
        for path in [missing, not_directory]:
            with self.subTest(path=path):
                status, result = self.invoke(path)
                self.assertEqual(status, 1)
                self.assertEqual(result["entries"], [])
                self.assertNotEqual(result["error"]["value"], 0)
                self.assertTrue(result["error"]["category"])
        self.assertFalse(missing.exists())

    @unittest.skipUnless(os.name == "posix", "Raw byte filenames require POSIX")
    def test_invalid_utf8_is_preserved_without_lossy_display(self):
        filename = os.path.join(os.fsencode(self.root), b"legacy\xff.usr")
        try:
            with open(filename, "wb") as output:
                output.write(b"opaque")
        except OSError as error:
            if error.errno in (errno.EILSEQ, errno.EINVAL):
                self.skipTest("This filesystem rejects invalid UTF-8 filenames")
            raise
        status, result = self.invoke(self.root)
        self.assertEqual(status, 0)
        self.assertEqual(
            result["entries"],
            [
                {
                    "name": None,
                    "name_hex": b"legacy\xff".hex(),
                    "filename": None,
                    "filename_hex": b"legacy\xff.usr".hex(),
                }
            ],
        )

    @unittest.skipUnless(
        os.name == "posix" and getattr(os, "geteuid", lambda: 0)() != 0,
        "Directory permission denial requires an unprivileged POSIX user",
    )
    def test_unreadable_active_directory_reports_error(self):
        active = self.root / "locked"
        active.mkdir()
        (active / "hidden.usr").write_bytes(b"opaque")
        active.chmod(0)
        try:
            status, result = self.invoke(active)
            self.assertEqual(status, 1)
            self.assertEqual(result["entries"], [])
            self.assertNotEqual(result["error"]["value"], 0)
        finally:
            active.chmod(0o700)

    @unittest.skipUnless(
        os.name == "posix", "Symlink setup and permission modes require POSIX"
    )
    def test_directories_broken_links_and_unreadable_files_are_names(self):
        active = self.root / "active"
        active.mkdir()
        (active / "directory.usr").mkdir()
        os.symlink("absent", active / "broken.usr")
        profile = active / "locked.usr"
        profile.write_bytes(b"opaque")
        profile.chmod(0)
        try:
            status, result = self.invoke(active)
            self.assertEqual(status, 0)
            self.assertCountEqual(
                [entry["name"] for entry in result["entries"]],
                ["directory", "broken", "locked"],
            )
        finally:
            profile.chmod(0o600)
        self.assertEqual(profile.read_bytes(), b"opaque")


if __name__ == "__main__":
    PROBE = str(Path(sys.argv[1]).resolve())
    if "--contract" in sys.argv[2:]:
        binary = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite profile lifetime "
        ) as temporary:
            root = Path(temporary) / "active"
            root.mkdir()
            subprocess.run([binary, str(root)], check=True, timeout=15, cwd=temporary)
    else:
        unittest.main(argv=[sys.argv[0]])
