# SPDX-License-Identifier: GPL-3.0-or-later

"""Run original Linux FTGL BBox using glyph metrics supplied by the font probe.

This checks layout arithmetic, not native FreeType rasterization. The original
ELF and optional emulator dependencies stay outside the build/test requirements.
"""

import argparse
import hashlib
from pathlib import Path
import random
import struct
import subprocess

from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from check_image_transforms import Native


class NativeBounds(Native):
    def import_call(self, uc, address, size, data):
        name = self.imports.get(address)
        if name not in ["div", "FT_Get_Char_Index", "FT_Get_Kerning"]:
            return super().import_call(uc, address, size, data)
        sp = uc.reg_read(UC_X86_REG_ESP)

        def args(i):
            return self.word(sp + 4 + i * 4)

        value = 0
        stack_bytes = 4
        if name == "div":
            # i386 div_t uses a hidden result pointer, popped by the callee.
            uc.mem_write(
                args(0), struct.pack("<ii", args(1) // args(2), args(1) % args(2))
            )
            value = args(0)
            stack_bytes += 4
        elif name == "FT_Get_Char_Index":
            value = self.indices.get(args(1), 0)
        else:
            assert args(3) == 1  # FT_KERNING_UNFITTED
            x = round(self.kerns.get((args(1), args(2)), 0) * 64)
            uc.mem_write(args(4), struct.pack("<ii", x, 0))
        uc.reg_write(UC_X86_REG_EAX, value)
        uc.reg_write(UC_X86_REG_EIP, self.word(sp))
        uc.reg_write(UC_X86_REG_ESP, sp + stack_bytes)

    def bbox(self, text, records):
        self.indices = {int(row[0]): int(row[1]) for row in records}
        self.kerns = {}
        for i, row in enumerate(records[:-1]):
            self.kerns[(int(row[1]), int(records[i + 1][1]))] = float(row[12])
        # Seed the original cached-glyph path. These layouts are fixtures for
        # this identified 32-bit executable; they are never engine declarations.
        font, container, face, charmap = (self.IO + n for n in [0, 0x100, 0x200, 0x300])
        table, page, vector, glyphs = (
            self.IO + n for n in [0x1000, 0x2000, 0x3000, 0x4000]
        )
        self.uc.mem_write(self.IO, bytes(0x20000))

        def put(address, value):
            self.uc.mem_write(address, struct.pack("<I", value))

        put(font + 0x5C, container)
        put(container, face)
        put(container + 4, charmap)
        put(container + 0x14, vector)
        put(face + 4, face + 0x40)
        put(face + 0x40, 1)
        self.uc.mem_write(face + 0x2C, b"\x01")
        put(charmap + 8, 1)
        put(charmap + 0x10, table)
        put(table, page)
        for row in records:
            cp = int(row[0])
            address = glyphs + cp * 128
            put(page + cp * 4, cp + 1)
            put(vector + (cp + 1) * 4, address)
            self.uc.mem_write(address + 4, struct.pack("<d", float(row[11])))
            x_min, y_min, x_max, y_max = map(float, row[7:11])
            self.uc.mem_write(
                address + 0x1C, struct.pack("<6f", x_min, y_min, 0, x_max, y_max, 0)
            )
        string = self.IO + 0x20000
        out = self.IO + 0x30000
        self.uc.mem_write(string, text + b"\0")
        self.call(0x0818B4A0, [font, string, *[out + i * 4 for i in range(6)]])
        result = struct.unpack("<6f", self.uc.mem_read(out, 24))
        return result[0], result[1], result[3], result[4]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("executable", type=Path)
    parser.add_argument("font", type=Path)
    args = parser.parse_args()
    expected_hash = "ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d"
    if hashlib.sha256(args.executable.read_bytes()).hexdigest() != expected_hash:
        raise ValueError("Original executable identity mismatch")
    font_hash = hashlib.sha256(args.font.read_bytes()).hexdigest()
    native = NativeBounds(args.executable)
    rng = random.Random(20261102)
    texts = [
        b"",
        b"A",
        b"AV",
        b"VA",
        b"jA",
        b" A ",
        b"  ",
        b"A\0V",
        bytes([255, 65, 128]),
        bytes(range(1, 256)),
    ]
    texts += [
        bytes(rng.randrange(1, 256) for _ in range(rng.randrange(1, 100)))
        for _ in range(100)
    ]
    count = 0
    for points in [7, 8, 12]:
        for text in texts:
            result = subprocess.run(
                [
                    str(args.probe.resolve()),
                    str(args.font.resolve()),
                    str(points),
                    text.hex(),
                ],
                check=True,
                capture_output=True,
                text=True,
                timeout=10,
            )
            fields = [line.split("=", 1) for line in result.stdout.splitlines()]
            values = dict(fields)
            records = [value.split(",") for key, value in fields if key == "glyph"]
            bounds = native.bbox(text, records)
            # The probe prints round-trip float32 decimals, not exact double values.
            actual = tuple(
                struct.unpack("<f", struct.pack("<f", float(value)))[0]
                for value in values["bounds"].split(",")
            )
            if bounds != actual or int(abs(bounds[2] - bounds[0]) + 0.5) != int(
                values["width"]
            ):
                raise ValueError(
                    f"Native bounds mismatch: {points}pt {text.hex()}: {bounds} vs {actual}"
                )
            count += 1
    assert hashlib.sha256(args.executable.read_bytes()).hexdigest() == expected_hash
    assert hashlib.sha256(args.font.read_bytes()).hexdigest() == font_hash
    print(
        f"Original BBox: {count} layouts match using probe-supplied glyph/kerning metrics; input hashes unchanged"
    )


if __name__ == "__main__":
    main()
