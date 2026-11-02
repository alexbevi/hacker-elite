# SPDX-License-Identifier: GPL-3.0-or-later

import io
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import zipfile
import zlib


PROBE = str(Path(sys.argv.pop(1)).resolve())


def archive(entries, method=zipfile.ZIP_STORED):
    output = io.BytesIO()
    with zipfile.ZipFile(output, "w", compression=method) as writer:
        for name, payload in entries:
            writer.writestr(name, payload)
    return output.getvalue()


def directory_offset(data):
    end = data.rfind(b"PK\x05\x06")
    return struct.unpack_from("<I", data, end + 16)[0], end


class ArchiveProbe(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker-elite-archive-")
        self.addCleanup(temporary.cleanup)
        self.path = Path(temporary.name) / "fixturé.dat"

    def probe(self, data, member):
        self.path.write_bytes(data)
        return subprocess.run(
            [PROBE, str(self.path), member], capture_output=True, text=True, timeout=5
        )

    def expect_payload(self, data, member, payload):
        result = self.probe(data, member)
        self.assertEqual(result.returncode, 0, result.stderr)
        fields = dict(line.split("=", 1) for line in result.stdout.splitlines())
        self.assertEqual(int(fields["bytes"]), len(payload))
        self.assertEqual(int(fields["crc32"], 16), zlib.crc32(payload))

    def expect_error(self, data, member, reason):
        result = self.probe(data, member)
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertIn(reason.lower(), result.stderr.lower())

    def test_stored_deflated_and_redshirt_members(self):
        payload = bytes(range(256)) * 4
        entries = [("folder/", b""), ("DATA\\Mixed.BIN", payload), ("empty", b"")]
        for method in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
            plain = archive(entries, method)
            for wrapped in (False, True):
                data = b"REDSHIRT\0" + bytes(x ^ 0x80 for x in plain) if wrapped else plain
                with self.subTest(method=method, wrapped=wrapped):
                    self.expect_payload(data, "data/mixed.bin", payload)
                    self.expect_payload(data, "EMPTY", b"")
                    self.expect_error(data, "folder/", "Member not found")

    def test_first_physical_duplicate_with_reversed_directory(self):
        data = archive([("DATA\\Same", b"first"), ("data/same", b"second")])
        self.expect_payload(data, "data/same", b"first")
        start, end = directory_offset(data)
        records = []
        position = start
        while position < end:
            self.assertEqual(data[position : position + 4], b"PK\x01\x02")
            length = 46 + sum(struct.unpack_from("<HHH", data, position + 28))
            records.append(data[position : position + length])
            position += length
        reversed_directory = data[:start] + b"".join(reversed(records)) + data[end:]
        self.expect_payload(reversed_directory, "DaTa\\SaMe", b"first")

    def test_long_and_utf8_member_names(self):
        first = "long/" + "a" * 530 + "first"
        second = "long/" + "a" * 530 + "second"
        data = archive([(first, b"one"), (second, b"two"), ("café/ß.bin", b"unicode")])
        self.expect_payload(data, first, b"one")
        self.expect_payload(data, second, b"two")
        self.expect_payload(data, "CAFé/ß.BIN", b"unicode")

    def test_missing_archive_and_member(self):
        missing = subprocess.run(
            [PROBE, str(self.path), "absent"], capture_output=True, text=True, timeout=5
        )
        self.assertEqual(missing.returncode, 1)
        self.assertIn("Could not open archive", missing.stderr)
        self.expect_error(archive([]), "absent", "Member not found")

    def test_malformed_and_unsupported_wrapper(self):
        valid = archive([("file", b"value")])
        for data in (b"", b"garbage", b"REDSHIRT\0", valid[:-10]):
            with self.subTest(size=len(data)):
                self.expect_error(data, "file", "ZIP archive")
        self.expect_error(b"REDSHRT2\0" + valid, "file", "REDSHRT2")

    def test_corrupt_first_member_does_not_fall_back(self):
        data = bytearray(archive([("File", b"first"), ("file", b"second")]))
        name_size, extra_size = struct.unpack_from("<HH", data, 26)
        data[30 + name_size + extra_size] ^= 1
        self.expect_error(data, "FILE", "crc")

    def test_unsupported_compression_and_encryption(self):
        original = archive([("file", b"value")])
        central, _ = directory_offset(original)
        unsupported = bytearray(original)
        struct.pack_into("<H", unsupported, 8, 99)
        struct.pack_into("<H", unsupported, central + 10, 99)
        self.expect_error(unsupported, "file", "unsupported")
        encrypted = bytearray(original)
        struct.pack_into("<H", encrypted, 6, 1)
        struct.pack_into("<H", encrypted, central + 8, 1)
        self.expect_error(encrypted, "file", "encrypt")

    def test_declared_member_limit_before_decompression(self):
        data = bytearray(archive([("file", b"value")], zipfile.ZIP_DEFLATED))
        central, _ = directory_offset(data)
        struct.pack_into("<I", data, 22, 64 * 1024 * 1024 + 1)
        struct.pack_into("<I", data, central + 24, 64 * 1024 * 1024 + 1)
        self.expect_error(data, "file", "64 MiB limit")

    def test_embedded_nul_in_member_name(self):
        data = bytearray(archive([("filename", b"value")]))
        central, _ = directory_offset(data)
        data[30 + 4] = 0
        data[central + 46 + 4] = 0
        self.expect_error(data, "filename", "Invalid archive member name")


if __name__ == "__main__":
    unittest.main()
