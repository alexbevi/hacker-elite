# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile


def verify_native(binary, inventory):
    data = binary.read_bytes()
    assert hashlib.sha256(data).hexdigest() == inventory["program"]["sha256"], (
        "Native binary identity differs"
    )
    assert data[:6] == b"\x7fELF\x01\x01", "Expected little-endian ELF32"
    offset = struct.unpack_from("<I", data, 28)[0]
    size, count = struct.unpack_from("<HH", data, 42)
    loads = []
    for index in range(count):
        kind, file_offset, address, _, file_size, _, _, _ = struct.unpack_from(
            "<8I", data, offset + index * size
        )
        if kind == 1:
            loads.append((address, file_offset, file_size))
    records = [
        (entry["address"], entry["native_text"]) for entry in inventory["messages"]
    ]
    records.extend(
        (entry["address"], entry["text"])
        for entry in inventory["excluded"]
        if "address" in entry and "text" in entry
    )
    for address, text in records:
        location = int(address, 16)
        expected = text.encode("ascii") + b"\0"
        matched = False
        for start, file_offset, file_size in loads:
            if start <= location and location + len(expected) <= start + file_size:
                begin = file_offset + location - start
                assert data[begin : begin + len(expected)] == expected, address
                matched = True
                break
        assert matched, f"{address} is not in file-backed load memory"
    print(f"Native ELF identity and {len(records)} literal mappings verified")


def run(probe, data, pack, evidence, native_binary=None):
    inventory = json.loads(evidence.read_text(encoding="utf-8"))
    if native_binary:
        verify_native(native_binary, inventory)
    with tempfile.TemporaryDirectory(prefix="hacker élite base catalog ") as directory:
        root = Path(directory)
        relocated = root / "base pack"
        shutil.copytree(pack, relocated)
        arguments = root / "arguments.json"

        def query(locale, key, values=None):
            arguments.write_text(
                json.dumps(values or {}, ensure_ascii=False), encoding="utf-8"
            )
            command = [
                str(probe),
                "--format",
                str(data),
                str(arguments),
                locale,
                "org.hackerelite.base:" + key,
                str(relocated),
            ]
            result = subprocess.run(
                command,
                cwd=root,
                capture_output=True,
                text=True,
                encoding="utf-8",
                timeout=20,
            )
            assert result.returncode == 0 and not result.stderr, result.stderr
            return json.loads(result.stdout)

        messages = {
            entry["id"]: entry["native_text"] for entry in inventory["messages"]
        }
        for locale in ("en", "fr"):
            help_text = query(locale, "login.help.body")
            assert help_text["text"] == messages["login.help.body"], help_text
            assert help_text["locale"] == "en" and help_text["fallback"] == (
                locale != "en"
            ), help_text
        for key in ("login.retire.confirm", "login.retire.impossible"):
            agent = "Zoë O'Connor{agent}%s"
            result = query("en", key, {"agent": agent})
            assert result["text"] == messages[key].replace("%s", agent), result
        result = query("en-xa", "login.retire.confirm", {"agent": "O'Connor"})
        assert (
            result["locale"] == "en-xa"
            and not result["fallback"]
            and "O'Connor" in result["text"]
        ), result
        print("Relocated base catalog probe checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    for name in ("probe", "data", "pack", "evidence"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--native-binary", type=Path)
    args = parser.parse_args()
    run(
        *(path.resolve() for path in (args.probe, args.data, args.pack, args.evidence)),
        args.native_binary,
    )
