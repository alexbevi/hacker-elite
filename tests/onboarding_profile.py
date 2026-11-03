# SPDX-License-Identifier: GPL-3.0-or-later

import errno
import gzip
import hashlib
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

PASSWORD = b"private-secret"


def record(name=b"Agent", password=PASSWORD, stage=1, index=3, defcon=0, version=1):
    body = b"UPLKONBD" + struct.pack("<IBBB", version, stage, index, defcon)
    body += name.ljust(64, b"\0") + password.ljust(33, b"\0")
    assert len(body) == 112
    return body + struct.pack("<I", zlib.crc32(body))


def checksum(data):
    return bytes(data[:-4]) + struct.pack("<I", zlib.crc32(data[:-4]))


def identity():
    return {
        "kind": "hacker-elite.gameplay-selection.v1",
        "runtime_contract": "test-runtime",
        "packs": {"org.example.flow": {"dependencies": [], "sha256": "a" * 64}},
        "providers": {"org.example.flow:mission": "org.example.flow:mission"},
    }


def canonical(value):
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"))


def standalone(**changes):
    gameplay = identity()
    body = {
        "version": 1,
        "encoding": "UTF-8",
        "registration": {"name": "Agent", "password": PASSWORD.decode()},
        "stage": 1,
        "gateway": {"index": 3, "defcon": False},
        "gameplay": gameplay,
        "gameplay_sha256": hashlib.sha256(canonical(gameplay).encode()).hexdigest(),
        "state_schemas": {"org.example.flow:mission": 2},
        "releases": {"org.example.flow": "1.0.0"},
    }
    body.update(changes)
    payload = b"HEONBD01" + canonical(body).encode()
    return payload + struct.pack("<I", zlib.crc32(payload))


def gzip_metadata(payload):
    standard = gzip.compress(payload, mtime=0)
    header = b"\x1f\x8b\x08\x1e" + bytes(6)
    header += struct.pack("<H", 6) + b"xy\x02\0zz" + b"name\0comment\0"
    header += struct.pack("<H", zlib.crc32(header) & 0xFFFF)
    return header + standard[10:]


class ProfileRead(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite onboarding ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.active = self.root / "active"
        self.active.mkdir()
        self.profile = self.active / "Agent.usr"
        self.completion = self.active / "Agent.tmp"

    def invoke(self, name="Agent", directory=None):
        result = subprocess.run(
            [PROBE, "--read", str(directory or self.active), name],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
            check=False,
        )
        self.assertEqual(result.stderr, "")
        self.assertNotIn(PASSWORD.decode(), result.stdout)
        self.assertNotIn(PASSWORD.hex(), result.stdout)
        output = json.loads(result.stdout)
        self.assertEqual(result.returncode, 0 if output["error"] is None else 1)
        return output

    def rejects(self, data, code, *, part="profile"):
        (self.profile if part == "profile" else self.completion).write_bytes(data)
        result = self.invoke()
        self.assertIsNone(result["profile"])
        self.assertEqual(
            (result["error"]["code"], result["error"]["record"]), (code, part)
        )

    def test_raw_gzip_zlib_and_optional_gzip_metadata(self):
        for encode in (
            lambda value: value,
            gzip.compress,
            zlib.compress,
            gzip_metadata,
        ):
            with self.subTest(encode=encode):
                data = encode(record())
                self.profile.write_bytes(data)
                before = (
                    hashlib.sha256(data).hexdigest(),
                    self.profile.stat().st_mtime_ns,
                )
                result = self.invoke()
                self.assertEqual(
                    result["profile"],
                    {
                        "format": "scummvm-uplink.onboarding.v1",
                        "name": "Agent",
                        "name_hex": b"Agent".hex(),
                        "stage": 1,
                        "gateway": {"index": 3, "defcon": False},
                        "gameplay_identity": None,
                    },
                )
                self.assertEqual(
                    before,
                    (
                        hashlib.sha256(self.profile.read_bytes()).hexdigest(),
                        self.profile.stat().st_mtime_ns,
                    ),
                )

    def test_all_legacy_gateway_and_stage_values(self):
        for stage in (1, 2):
            for index in range(8):
                for defcon in (0, 1):
                    self.profile.write_bytes(
                        record(stage=stage, index=index, defcon=defcon)
                    )
                    result = self.invoke()["profile"]
                    self.assertEqual(result["stage"], stage)
                    self.assertEqual(
                        result["gateway"], {"index": index, "defcon": bool(defcon)}
                    )

    def test_standalone_identity_and_utf8_round_trip_without_credentials_in_probe(self):
        self.profile.write_bytes(standalone())
        profile = self.invoke()["profile"]
        self.assertEqual(profile["format"], "hacker-elite.onboarding.v1")
        self.assertEqual(profile["gameplay_identity"]["selection"], identity())
        self.assertEqual(
            profile["gameplay_identity"]["state_schemas"],
            {"org.example.flow:mission": 2},
        )
        name = "Élodie"
        path = self.active / (name + ".usr")
        path.write_bytes(standalone(registration={"name": name, "password": "秘密"}))
        self.assertEqual(self.invoke(name)["profile"]["name"], name)

    def test_standalone_integrity_schema_identity_and_encoding_errors(self):
        data = bytearray(standalone())
        data[-1] ^= 1
        self.rejects(data, "checksum_mismatch")
        self.rejects(standalone(version=2), "unsupported_version")
        for changes in (
            {"encoding": "latin-1"},
            {"stage": 1.0},
            {"stage": 3},
            {"gateway": {"index": 8, "defcon": False}},
            {"gateway": {"index": 3, "defcon": 1}},
            {"gameplay_sha256": "0" * 64},
            {"state_schemas": {"org.example.flow:mission": -1}},
            {"state_schemas": {"org.example.flow:mission": 2**32}},
            {"registration": {"name": "Agent", "password": "x\0y"}},
            {"unexpected": 1},
        ):
            with self.subTest(changes=changes):
                self.rejects(standalone(**changes), "invalid_fields")
        for payload in (
            b'HEONBD01{"version":1,"version":1}',
            b'HEONBD01{"password":"\xff"}',
            b"HEONBD01" + b"[" * 33 + b"0" + b"]" * 33,
        ):
            self.rejects(
                payload + struct.pack("<I", zlib.crc32(payload)), "invalid_fields"
            )
        self.rejects(b"HEONBD01" + bytes(256 * 1024), "encoded_size_limit")

    def test_standalone_completion_requires_matching_identity_and_format(self):
        self.profile.write_bytes(standalone())
        self.completion.write_bytes(standalone(stage=2))
        self.assertEqual(self.invoke()["profile"]["stage"], 2)
        self.completion.write_bytes(
            standalone(stage=2, releases={"org.example.flow": "1.0.1"})
        )
        self.assertEqual(self.invoke()["profile"]["stage"], 2)
        self.rejects(record(stage=2), "completion_mismatch", part="completion")
        self.rejects(
            standalone(stage=2, state_schemas={"org.example.flow:mission": 3}),
            "completion_mismatch",
            part="completion",
        )

    def test_unicode_names_and_ascii_case_insensitive_identity(self):
        name = "空 A\u0301"
        (self.active / (name + ".usr")).write_bytes(record(name=name.encode()))
        self.assertEqual(self.invoke(name)["profile"]["name"], name)
        (self.active / "AGENT.usr").write_bytes(record())
        self.assertEqual(self.invoke("AGENT")["profile"]["name"], "Agent")

    def test_matching_completion_is_read_independently_and_wins(self):
        for encode in (lambda value: value, gzip.compress, zlib.compress):
            self.profile.write_bytes(gzip.compress(record()))
            self.completion.write_bytes(encode(record(stage=2)))
            before = {
                path: path.read_bytes() for path in (self.profile, self.completion)
            }
            self.assertEqual(self.invoke()["profile"]["stage"], 2)
            self.assertEqual({path: path.read_bytes() for path in before}, before)

    def test_companion_must_match_credentials_gateway_and_connected_stage(self):
        self.profile.write_bytes(record())
        for completed in (
            record(name=b"AGENT", stage=2),
            record(password=b"different", stage=2),
            record(index=4, stage=2),
            record(defcon=1, stage=2),
            record(stage=1),
        ):
            self.rejects(completed, "completion_mismatch", part="completion")

    def test_corrupt_or_unknown_companion_does_not_fall_back_to_primary(self):
        self.profile.write_bytes(record())
        self.rejects(b"opaque companion", "unsupported_format", part="completion")
        bad = bytearray(record(stage=2))
        bad[-1] ^= 1
        self.rejects(bad, "checksum_mismatch", part="completion")

    def test_identified_size_checksum_and_version_failures(self):
        good = record()
        for data in (good[:8], good[:-1], good + b"\0"):
            self.rejects(data, "invalid_size")
        bad = bytearray(good)
        bad[15] ^= 1
        self.rejects(bad, "checksum_mismatch")
        self.rejects(record(version=2), "unsupported_version")

    def test_field_ranges_terminators_and_required_values(self):
        for values in (
            {"stage": 0},
            {"stage": 3},
            {"index": 8},
            {"defcon": 2},
            {"name": b""},
            {"password": b""},
            {"name": b"A.gent"},
        ):
            self.rejects(record(**values), "invalid_fields")
        for offset in (78, 111):
            bad = bytearray(record())
            bad[offset] = 65
            self.rejects(checksum(bad), "invalid_fields")
        self.rejects(record(name=b"Other"), "name_mismatch")

    def test_maximum_fields_and_legacy_padding_are_retained(self):
        name = "A" * 63
        (self.active / (name + ".usr")).write_bytes(
            record(name=name.encode(), password=b"p" * 32)
        )
        self.assertEqual(self.invoke(name)["profile"]["name"], name)
        padded = bytearray(record())
        padded[30] = 0xFF
        padded[100] = 0xFE
        self.profile.write_bytes(checksum(padded))
        self.assertEqual(self.invoke()["profile"]["name"], "Agent")

    def test_opaque_raw_and_compressed_files_remain_unsupported(self):
        for data in (
            b"",
            b"UPLK",
            b"REDSHIRT" + b"opaque" * 50000,
            gzip.compress(b"foreign" * 50000),
            zlib.compress(b"foreign" * 50000),
        ):
            self.rejects(data, "unsupported_format")
            self.assertEqual(self.profile.read_bytes(), data)

    def test_compressed_checksums_and_truncation(self):
        for encode in (gzip.compress, zlib.compress):
            self.rejects(encode(record()[:-1]), "invalid_size")
            data = bytearray(encode(record()))
            self.rejects(data[:-1], "invalid_compression")
            data[-1] ^= 1
            self.rejects(data, "invalid_compression")
        bad = bytearray(gzip.compress(record()))
        bad[-8] ^= 1
        self.rejects(bad, "invalid_compression")
        bad = bytearray(gzip_metadata(record()))
        bad[31] ^= 1
        self.rejects(bad, "invalid_compression")

    def test_malformed_gzip_headers_are_bounded(self):
        valid = gzip.compress(record())
        bad_method = bytearray(valid)
        bad_method[2] = 0
        bad_flags = bytearray(valid)
        bad_flags[3] = 0xE0
        short_extra = valid[:3] + b"\x04" + valid[4:10] + b"\xff\xff" + valid[10:]
        no_name_end = valid[:3] + b"\x08" + valid[4:10] + b"x" * 20 + valid[-8:]
        for data in (
            b"\x1f\x8b",
            valid[:10],
            bad_method,
            bad_flags,
            short_extra,
            no_name_end,
        ):
            self.rejects(data, "invalid_compression")

    def test_trailing_or_concatenated_streams_are_not_accepted(self):
        for encode in (gzip.compress, zlib.compress):
            data = encode(record())
            self.rejects(data + b"\0", "invalid_compression")
            self.rejects(data + encode(b""), "invalid_compression")

    def test_encoded_and_decoded_size_limits(self):
        self.rejects(b"\x1f\x8b" + bytes(65535), "encoded_size_limit")
        for encode in (gzip.compress, zlib.compress):
            self.rejects(encode(b"UPLKONBD" + bytes(1000000)), "invalid_size")
        # Exact encoded ceiling is parsed rather than reported as oversized.
        self.rejects(b"\x1f\x8b" + bytes(65534), "invalid_compression")

    def test_invalid_names_are_rejected_before_open(self):
        self.profile.write_bytes(record())
        for name in ("", "../Agent", "Agent.other", "a/b", "a\\b", "NUL", "A" * 64):
            result = self.invoke(name)
            self.assertEqual(result["error"]["code"], "invalid_name")
        self.assertEqual(self.profile.read_bytes(), record())

    def test_missing_root_profile_and_nonregular_entries(self):
        missing = self.root / "absent"
        self.assertEqual(self.invoke(directory=missing)["error"]["code"], "io_error")
        self.assertFalse(missing.exists())
        self.assertEqual(self.invoke()["error"]["code"], "io_error")
        file_root = self.root / "file-root"
        file_root.write_bytes(b"opaque")
        self.assertEqual(self.invoke(directory=file_root)["error"]["code"], "io_error")
        self.profile.mkdir()
        self.assertEqual(self.invoke()["error"]["code"], "not_regular")
        self.profile.rmdir()
        self.profile.write_bytes(record())
        self.completion.mkdir()
        result = self.invoke()
        self.assertEqual(
            (result["error"]["code"], result["error"]["record"]),
            ("not_regular", "completion"),
        )

    @unittest.skipUnless(
        os.name == "posix", "Symlinks and raw filename bytes require POSIX"
    )
    def test_symlink_entries_are_not_followed(self):
        target = self.root / "outside"
        target.write_bytes(record())
        self.profile.symlink_to(target)
        self.assertEqual(self.invoke()["error"]["code"], "not_regular")
        self.profile.unlink()
        self.profile.write_bytes(record())
        self.completion.symlink_to(self.root / "absent")
        self.assertEqual(self.invoke()["error"]["record"], "completion")
        self.assertEqual(target.read_bytes(), record())

    @unittest.skipUnless(os.name == "posix", "Raw filename bytes require POSIX")
    def test_legacy_non_utf8_name_bytes_are_preserved_for_explicit_conversion(self):
        name = b"legacy\xff"
        filename = os.path.join(os.fsencode(self.active), name + b".usr")
        try:
            with open(filename, "wb") as output:
                output.write(record(name=name))
        except OSError as error:
            if error.errno in (errno.EILSEQ, errno.EINVAL):
                self.skipTest("Filesystem rejects invalid UTF-8 names")
            raise
        result = self.invoke(name)["profile"]
        self.assertIsNone(result["name"])
        self.assertEqual(result["name_hex"], name.hex())

    def test_wrong_arguments_have_usage_status(self):
        for arguments in (
            [],
            ["--read"],
            ["--read", str(self.active)],
            ["--unknown", str(self.active), "Agent"],
        ):
            result = subprocess.run(
                [PROBE, *arguments],
                cwd=self.root,
                capture_output=True,
                timeout=15,
                check=False,
            )
            self.assertEqual(result.returncode, 2)
            self.assertEqual(result.stdout, b"")
            self.assertIn(b"Usage:", result.stderr)

    @unittest.skipUnless(
        os.name == "posix" and getattr(os, "geteuid", lambda: 0)() != 0,
        "Unreadable files require an unprivileged POSIX user",
    )
    def test_unreadable_source_reports_io_error(self):
        self.profile.write_bytes(record())
        self.profile.chmod(0)
        try:
            result = self.invoke()
            self.assertEqual(result["error"]["code"], "io_error")
            self.assertNotEqual(result["error"]["system"]["value"], 0)
        finally:
            self.profile.chmod(0o600)
        self.assertEqual(self.profile.read_bytes(), record())


if __name__ == "__main__":
    PROBE = str(Path(sys.argv[1]).resolve())
    if "--contract" in sys.argv[2:]:
        binary = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite onboarding contract "
        ) as temporary:
            root = Path(temporary)
            (root / "selected.bin").write_bytes(record())
            (root / "connected.bin").write_bytes(record(stage=2))
            (root / "legacy.bin").write_bytes(
                record(name=b"legacy\xff", password=b"secret\xff")
            )
            selection = canonical(identity()).encode()
            (root / "identity.json").write_bytes(selection)
            (root / "identity.sha256").write_text(hashlib.sha256(selection).hexdigest())
            other = identity()
            other["runtime_contract"] = "different-runtime"
            other_selection = canonical(other).encode()
            (root / "other-identity.json").write_bytes(other_selection)
            (root / "other-identity.sha256").write_text(
                hashlib.sha256(other_selection).hexdigest()
            )
            subprocess.run([binary, str(root)], cwd=root, timeout=15, check=True)
            # Verify published C++ bytes using an independent decoder.
            published = (root / "active" / "Élodie.usr").read_bytes()
            assert published[:8] == b"HEONBD01"
            assert struct.unpack("<I", published[-4:])[0] == zlib.crc32(published[:-4])
            saved = json.loads(published[8:-4])
            assert saved["registration"] == {"name": "Élodie", "password": "sëcret"}
            assert saved["gameplay"] == identity()
            assert saved["gameplay_sha256"] == hashlib.sha256(selection).hexdigest()
            completion = (root / "active" / "Élodie.tmp").read_bytes()
            assert completion[:8] == b"HEONBD01"
            assert struct.unpack("<I", completion[-4:])[0] == zlib.crc32(
                completion[:-4]
            )
            connected = json.loads(completion[8:-4])
            assert connected["stage"] == 2 and saved["stage"] == 1
            assert {
                key: value for key, value in connected.items() if key != "stage"
            } == {key: value for key, value in saved.items() if key != "stage"}
            restarted = subprocess.run(
                [PROBE, "--read", str(root / "active"), "Élodie"],
                cwd=root,
                capture_output=True,
                text=True,
                encoding="utf-8",
                check=True,
                timeout=15,
            )
            assert not restarted.stderr and "sëcret" not in restarted.stdout
            assert json.loads(restarted.stdout)["profile"]["stage"] == 2
            assert (
                json.loads(restarted.stdout)["profile"]["gameplay_identity"][
                    "selection"
                ]
                == identity()
            )
    else:
        unittest.main(argv=[sys.argv[0]])
