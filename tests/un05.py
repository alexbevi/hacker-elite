# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate an original one-note UN05 module and inspect device-free PCM."""

import hashlib
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def un05(square=False):
    def text(value):
        data = value.encode("ascii")
        return struct.pack("<H", len(data)) + data

    channels = 1
    rows = 16
    header = b"UN05" + bytes([channels]) + struct.pack("<5H2B", 1, 0, 1, 1, 1, 6, 125)
    header += bytes(256) + bytes([128]) * 32 + b"\x00"
    header += text("Original test tone") + text("Synthetic") + text("")
    envelope = bytes(5 + 12 * 4)
    instrument = (
        b"\x01"
        + bytes(96)
        + envelope * 2
        + bytes(4)
        + struct.pack("<H", 0)
        + text("Tone")
    )
    sample = struct.pack("<HbBBIIIH", 8363, 0, 64, 128, 64, 0, 64, 18) + text("Loop")
    track = bytes([5, 2, 0, 1, 48]) + bytes([1]) * (rows - 1) + b"\x00"
    patterns = struct.pack("<HHH", rows, 0, len(track)) + track
    wave = (
        bytes((96 if i < 32 else -96) & 255 for i in range(64))
        if square
        else bytes((i * 6 - 96 if i < 32 else 288 - i * 6) & 255 for i in range(64))
    )
    return header + instrument + sample + patterns + wave


if __name__ == "__main__":
    probe, contract = [str(Path(x).resolve()) for x in sys.argv[1:3]]
    with tempfile.TemporaryDirectory(prefix="hacker élite UN05 ") as temp:
        root = Path(temp)
        first, second = root / "triangle.uni", root / "square.uni"
        first.write_bytes(un05())
        second.write_bytes(un05(True))
        result = subprocess.run(
            [contract, str(first), str(second)],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=60,
            check=False,
        )
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        pcm = root / "tone.pcm"
        result = subprocess.run(
            [probe, str(first), str(pcm), "96000", "48000"],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=30,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        info = json.loads(result.stdout)
        data = pcm.read_bytes()
        assert (
            info["rate"] == 48000
            and info["channels"] == 2
            and info["format"] == "s16le"
        )
        assert info["module"] == {
            "channels": 1,
            "positions": 1,
            "patterns": 1,
            "instruments": 1,
            "samples": 1,
        }
        assert info["nonzero_samples"] > 1000
        assert info["frames"] * 4 == len(data) and info["frames"] <= 96000
        assert info["sha256"] == hashlib.sha256(data).hexdigest()
        assert any(struct.unpack("<" + "h" * (len(data) // 2), data))
        again = root / "again.pcm"
        repeated = subprocess.run(
            [probe, str(first), str(again), "96000", "48000"],
            capture_output=True,
            encoding="utf-8",
            timeout=30,
            check=False,
        )
        assert repeated.returncode == 0, repeated.stderr
        assert json.loads(repeated.stdout) == info and again.read_bytes() == data
        saved = first.read_bytes()
        for destination in [first, root]:
            failed = subprocess.run(
                [probe, str(first), str(destination)],
                capture_output=True,
                encoding="utf-8",
                timeout=30,
                check=False,
            )
            assert failed.returncode != 0
        assert first.read_bytes() == saved
        bad = root / "broken.uni"
        bad.write_bytes(b"UN05")
        failed = subprocess.run(
            [probe, str(bad), str(pcm)],
            capture_output=True,
            encoding="utf-8",
            timeout=30,
            check=False,
        )
        assert failed.returncode != 0 and pcm.read_bytes() == data
        print(
            "Independent UN05 fixture, bounded s16le output, geometry and PCM checksum passed"
        )
