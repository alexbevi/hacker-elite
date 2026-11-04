# SPDX-License-Identifier: GPL-3.0-or-later
"""Original PCM WAV fixtures and device-free effect voice contracts."""

import hashlib
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def wav(data, channels=1, rate=22050, bits=8, extra=True):
    def chunk(name, data):
        return (
            name
            + struct.pack("<I", len(data))
            + data
            + (b"\0" if len(data) % 2 else b"")
        )

    block = channels * (bits // 8)
    fmt = struct.pack("<HHIIHH", 1, channels, rate, rate * block, block, bits)
    body = b"WAVE" + chunk(b"fmt ", fmt)
    if extra:
        body += chunk(b"JUNK", b"odd")
    body += chunk(b"data", data)
    if extra:
        body += chunk(b"LIST", b"original metadata")
    return b"RIFF" + struct.pack("<I", len(body)) + body


def run(probe, contract):
    with tempfile.TemporaryDirectory(prefix="hacker élite effects ") as temp:
        root = Path(temp)
        fixtures = [
            (
                "mono8",
                wav(bytes([0, 64, 128, 192, 255])),
                [-32768, -16384, 0, 16384, 32512],
                1,
                22050,
            ),
            (
                "mono16",
                wav(struct.pack("<5h", 8192, -8192, 32767, -32768, -1), bits=16),
                [8192, -8192, 32767, -32768, -1],
                1,
                22050,
            ),
            (
                "stereo16",
                wav(
                    struct.pack("<6h", 100, -100, 200, -200, 300, -300),
                    channels=2,
                    rate=44100,
                    bits=16,
                ),
                [100, -100, 200, -200, 300, -300],
                2,
                44100,
            ),
        ]
        paths = []
        for name, data, samples, channels, rate in fixtures:
            path = root / (name + ".wav")
            path.write_bytes(data)
            paths.append(path)
            pcm = root / (name + ".pcm")
            r = subprocess.run(
                [probe, str(path), str(pcm)],
                cwd=root,
                capture_output=True,
                text=True,
                timeout=30,
                check=False,
            )
            assert r.returncode == 0, r.stderr
            expected = struct.pack("<" + "h" * len(samples), *samples)
            assert pcm.read_bytes() == expected
            assert json.loads(r.stdout) == {
                "rate": rate,
                "channels": channels,
                "format": "s16le",
                "frames": len(samples) // channels,
                "sha256": hashlib.sha256(expected).hexdigest(),
            }
        big = root / "large.wav"
        big.write_bytes(wav(bytes(4 * 1024 * 1024), extra=False))
        r = subprocess.run(
            [contract, *map(str, paths), str(big)],
            cwd=root,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        assert r.returncode == 0, r.stderr
        print(r.stdout, end="")
        good = fixtures[0][1]
        invalid = [
            b"",
            good[:11],
            good[:-1],
            good + b"x",
            wav(b"\0", bits=16),
            wav(b"\0" * 6, channels=3),
            wav(b"\0", rate=0),
        ]
        wrong = bytearray(good)
        struct.pack_into("<H", wrong, 20, 3)
        invalid.append(bytes(wrong))
        huge = b"RIFF" + bytes(8 * 1024 * 1024)
        invalid.append(huge)
        corrupt_size = bytearray(good)
        struct.pack_into("<I", corrupt_size, 16, 0xFFFFFFFF)
        invalid.append(bytes(corrupt_size))
        destination = root / "keep.pcm"
        destination.write_bytes(b"preserved")
        for index, data in enumerate(invalid):
            path = root / f"bad{index}.wav"
            path.write_bytes(data)
            r = subprocess.run(
                [probe, str(path), str(destination)],
                cwd=root,
                capture_output=True,
                text=True,
                timeout=30,
                check=False,
            )
            assert r.returncode != 0 and destination.read_bytes() == b"preserved", index
        original = paths[0].read_bytes()
        for output in [paths[0], root]:
            r = subprocess.run(
                [probe, str(paths[0]), str(output)],
                cwd=root,
                capture_output=True,
                text=True,
                timeout=30,
                check=False,
            )
            assert r.returncode != 0
        assert paths[0].read_bytes() == original
        print(
            "Independent mono/stereo PCM, metadata, hashes, RIFF bounds and output failures passed"
        )


if __name__ == "__main__":
    run(*[str(Path(x).resolve()) for x in sys.argv[1:3]])
