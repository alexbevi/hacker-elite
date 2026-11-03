# SPDX-License-Identifier: GPL-3.0-or-later

import json
import os
import signal
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SUFFIXES = (".state0", ".state1", ".tmp", ".usr")
VALIDATE, COPY_SESSION, COPY_PROFILE, REMOVE_PROFILE, REMOVE_SESSION, COMPLETE = range(
    6
)
OPAQUE = b"\x1f\x8b\x00\xff" + bytes(range(256)) * 800
POSIX_USER = os.name == "posix" and getattr(os, "geteuid", lambda: 0)() != 0


class Retirement(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite retirement ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.active, self.retired = self.root / "active", self.root / "retired"
        self.active.mkdir()
        self.retired.mkdir()

    def fixture(self, name="Agent", suffixes=SUFFIXES):
        for index, suffix in enumerate(suffixes):
            (self.active / (name + suffix)).write_bytes(OPAQUE + bytes([index]))

    def invoke(self, name="Agent", *, active=None, retired=None, limit=None):
        prepare = None
        if limit is not None:
            import resource

            def prepare():
                signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
                resource.setrlimit(resource.RLIMIT_FSIZE, (limit, limit))

        result = subprocess.run(
            [BINARY, str(active or self.active), str(retired or self.retired)],
            input=json.dumps(name),
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
            cwd=self.root,
            preexec_fn=prepare,
        )
        self.assertEqual(result.stderr, "")
        output = json.loads(result.stdout)
        self.assertEqual(result.returncode, 0 if output["succeeded"] else 1)
        self.assertEqual(output["succeeded"], output["stage"] == COMPLETE)
        self.assertEqual(output["error"] == 0, output["succeeded"])
        return output

    def snapshot(self, directory):
        return {
            file.name: file.read_bytes()
            for file in directory.iterdir()
            if file.is_file()
        }

    def test_opaque_bundle_overwrites_then_removes_active(self):
        self.fixture()
        expected = self.snapshot(self.active)
        for suffix in SUFFIXES:
            (self.retired / ("Agent" + suffix)).write_bytes(
                b"older retired data" * 20000
            )
        (self.active / "Agent.usr.bak").write_bytes(b"backup")
        result = self.invoke()
        self.assertTrue(result["succeeded"])
        self.assertEqual(result["companion_copy_error"], 0)
        self.assertEqual(result["companion_remove_error"], 0)
        self.assertEqual(self.snapshot(self.retired), expected)
        self.assertEqual(self.snapshot(self.active), {"Agent.usr.bak": b"backup"})

    def test_missing_optional_files_and_zero_byte_profile(self):
        (self.active / "Agent.usr").write_bytes(b"")
        result = self.invoke()
        self.assertTrue(result["succeeded"])
        self.assertNotEqual(result["companion_copy_error"], 0)
        self.assertNotEqual(result["companion_remove_error"], 0)
        self.assertEqual(self.snapshot(self.retired), {"Agent.usr": b""})
        self.assertEqual(self.snapshot(self.active), {})

    def test_unicode_profile_name(self):
        name = "空 A\u0301"
        self.fixture(name)
        expected = self.snapshot(self.active)
        self.assertTrue(self.invoke(name)["succeeded"])
        self.assertEqual(self.snapshot(self.retired), expected)

    def test_missing_profile_preserves_active_and_prior_retired_profile(self):
        self.fixture(suffixes=(".state0", ".tmp"))
        (self.retired / "Agent.usr").write_bytes(b"prior")
        before = self.snapshot(self.active)
        self.assertEqual(self.invoke()["stage"], COPY_PROFILE)
        self.assertEqual(self.snapshot(self.active), before)
        self.assertEqual((self.retired / "Agent.usr").read_bytes(), b"prior")
        for suffix in (".state0", ".tmp"):
            self.assertEqual(
                (self.retired / ("Agent" + suffix)).read_bytes(),
                before["Agent" + suffix],
            )

    def test_required_profile_destination_failure_preserves_active(self):
        self.fixture()
        (self.retired / "Agent.usr").mkdir()
        before = self.snapshot(self.active)
        self.assertEqual(self.invoke()["stage"], COPY_PROFILE)
        self.assertEqual(self.snapshot(self.active), before)
        self.assertTrue((self.retired / "Agent.usr").is_dir())

    def test_session_failure_precedes_companion_and_profile(self):
        self.fixture()
        before = self.snapshot(self.active)
        (self.retired / "Agent.state1").mkdir()
        (self.retired / "Agent.tmp").write_bytes(b"prior tmp")
        (self.retired / "Agent.usr").write_bytes(b"prior usr")
        result = self.invoke()
        self.assertEqual((result["stage"], result["session_slot"]), (COPY_SESSION, 1))
        self.assertEqual(self.snapshot(self.active), before)
        self.assertEqual(
            (self.retired / "Agent.state0").read_bytes(), before["Agent.state0"]
        )
        self.assertEqual((self.retired / "Agent.tmp").read_bytes(), b"prior tmp")
        self.assertEqual((self.retired / "Agent.usr").read_bytes(), b"prior usr")

    def test_failed_optional_copy_does_not_gate_profile_or_companion_removal(self):
        self.fixture()
        (self.retired / "Agent.tmp").mkdir()
        result = self.invoke()
        self.assertTrue(result["succeeded"])
        self.assertNotEqual(result["companion_copy_error"], 0)
        self.assertEqual(result["companion_remove_error"], 0)
        self.assertEqual(self.snapshot(self.active), {})

    def test_companion_directory_is_preserved_without_gating_profile(self):
        self.fixture(suffixes=(".usr",))
        (self.active / "Agent.tmp").mkdir()
        result = self.invoke()
        self.assertTrue(result["succeeded"])
        self.assertNotEqual(result["companion_remove_error"], 0)
        self.assertTrue((self.active / "Agent.tmp").is_dir())

    def test_nonregular_profile_and_session_are_rejected(self):
        for suffix, stage in ((".usr", COPY_PROFILE), (".state0", COPY_SESSION)):
            with self.subTest(suffix=suffix):
                self.fixture(suffixes=(".usr",))
                path = self.active / ("Agent" + suffix)
                path.unlink(missing_ok=True)
                path.mkdir()
                self.assertEqual(self.invoke()["stage"], stage)
                self.assertTrue(path.is_dir())
                path.rmdir()

    def test_missing_or_non_directory_roots_are_not_created(self):
        self.fixture()
        before = self.snapshot(self.active)
        missing = self.root / "absent"
        file = self.root / "file"
        file.write_bytes(b"opaque root")
        for directory in (missing, file):
            for argument in ("active", "retired"):
                with self.subTest(directory=directory, argument=argument):
                    self.assertEqual(
                        self.invoke(**{argument: directory})["stage"], VALIDATE
                    )
        self.assertFalse(missing.exists())
        self.assertEqual(file.read_bytes(), b"opaque root")
        self.assertEqual(self.snapshot(self.active), before)

    def test_same_root_is_rejected_before_copy(self):
        self.fixture()
        before = self.snapshot(self.active)
        self.assertEqual(self.invoke(retired=self.active / ".")["stage"], VALIDATE)
        self.assertEqual(self.snapshot(self.active), before)

    def test_nested_retired_directory_is_supported(self):
        self.fixture()
        nested = self.active / "usersold"
        nested.mkdir()
        self.assertTrue(self.invoke(retired=nested)["succeeded"])
        self.assertEqual(len(self.snapshot(nested)), 4)

    def test_invalid_names_do_not_reach_storage(self):
        self.fixture()
        before = self.snapshot(self.active)
        for name in (
            "",
            "../Agent",
            "x/Agent",
            "x\\Agent",
            "C:Agent",
            "Agent\x00suffix",
            "Agent\n",
            "NUL",
            "con.txt",
            "LPT9",
            "COM¹",
            "CON .backup",
            "a?",
            "*",
        ):
            with self.subTest(name=name):
                self.assertEqual(self.invoke(name)["stage"], VALIDATE)
        self.assertEqual(self.snapshot(self.active), before)
        self.assertEqual(self.snapshot(self.retired), {})

    def test_hardlink_alias_across_roles_is_rejected_before_any_write(self):
        self.fixture()
        before = self.snapshot(self.active)
        os.link(self.active / "Agent.usr", self.retired / "Agent.tmp")
        self.assertEqual(self.invoke()["stage"], VALIDATE)
        self.assertEqual(self.snapshot(self.active), before)
        self.assertEqual((self.retired / "Agent.tmp").read_bytes(), before["Agent.usr"])

    def test_retired_hardlink_to_unrelated_file_is_never_overwritten(self):
        self.fixture()
        external = self.root / "outside"
        external.write_bytes(b"unrelated data")
        os.link(external, self.retired / "Agent.usr")
        before = self.snapshot(self.active)
        self.assertEqual(self.invoke()["stage"], COPY_PROFILE)
        self.assertEqual(self.snapshot(self.active), before)
        self.assertEqual(external.read_bytes(), b"unrelated data")

    @unittest.skipUnless(
        os.name == "posix", "Symlink creation may require Windows privileges"
    )
    def test_symlink_sources_destinations_and_root_alias(self):
        self.fixture()
        external = self.root / "outside"
        external.write_bytes(b"unrelated")
        profile = self.active / "Agent.usr"
        profile.unlink()
        profile.symlink_to(external)
        self.assertEqual(self.invoke()["stage"], COPY_PROFILE)
        self.assertTrue(profile.is_symlink())
        profile.unlink()
        profile.write_bytes(OPAQUE)
        target = self.retired / "Agent.usr"
        target.symlink_to(external)
        self.assertEqual(self.invoke()["stage"], COPY_PROFILE)
        self.assertEqual(external.read_bytes(), b"unrelated")
        self.assertTrue(target.is_symlink())
        alias = self.root / "alias"
        alias.symlink_to(self.active, target_is_directory=True)
        self.assertEqual(self.invoke(retired=alias)["stage"], VALIDATE)

    @unittest.skipUnless(
        POSIX_USER, "Permission failures require an unprivileged POSIX user"
    )
    def test_unreadable_source_does_not_truncate_retired_profile(self):
        self.fixture()
        source = self.active / "Agent.usr"
        (self.retired / "Agent.usr").write_bytes(b"prior")
        source.chmod(0)
        try:
            self.assertEqual(self.invoke()["stage"], COPY_PROFILE)
            self.assertEqual((self.retired / "Agent.usr").read_bytes(), b"prior")
        finally:
            source.chmod(0o600)

    @unittest.skipUnless(
        POSIX_USER, "Permission failures require an unprivileged POSIX user"
    )
    def test_removal_failure_keeps_retired_copy_and_active_sessions(self):
        self.fixture()
        before = self.snapshot(self.active)
        self.active.chmod(0o500)
        try:
            result = self.invoke()
            self.assertEqual(result["stage"], REMOVE_PROFILE)
            self.assertNotEqual(result["companion_remove_error"], 0)
            self.assertEqual(self.snapshot(self.active), before)
            self.assertEqual(self.snapshot(self.retired), before)
        finally:
            self.active.chmod(0o700)

    @unittest.skipUnless(os.name == "posix", "File-size resource limits require POSIX")
    def test_write_failure_keeps_active_and_can_leave_partial_retired_bytes(self):
        for size in (512, len(OPAQUE)):
            with self.subTest(size=size):
                (self.active / "Agent.usr").write_bytes(OPAQUE[:size])
                before = self.snapshot(self.active)
                result = self.invoke(limit=128)
                self.assertEqual(result["stage"], COPY_PROFILE)
                self.assertEqual(self.snapshot(self.active), before)
                self.assertLessEqual((self.retired / "Agent.usr").stat().st_size, 128)


if __name__ == "__main__":
    BINARY = str(Path(sys.argv[1]).resolve())
    unittest.main(argv=[sys.argv[0]])
