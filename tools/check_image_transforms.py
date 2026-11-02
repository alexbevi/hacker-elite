# SPDX-License-Identifier: GPL-3.0-or-later

"""Compare bounded image operations with hash-identified Linux retail functions.

Runs synthetic RGBA inputs under x86 emulation. No original process, graphics
context or retail image data is used. Not a runtime or default test dependency.
"""

from pathlib import Path
import io
import struct
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (
    UC_X86_REG_EIP,
    UC_X86_REG_ESP,
    UC_X86_REG_EAX,
    UC_X86_REG_FPCW,
    UC_X86_REG_FPSW,
    UC_X86_REG_FPTAG,
)


class Native:
    HEAP = 0x20000000
    IO = 0x30000000
    STACK = 0x40000000
    STUBS = 0x50000000
    STOP = 0x51000000

    def __init__(self, path):
        self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        # Linux stack protector reads GS:0x14; these pure operations need no TLS state.
        self.uc.mem_map(0, 4096)
        self.uc.mem_map(self.HEAP, 32 * 1024 * 1024)
        self.uc.mem_map(self.IO, 32 * 1024 * 1024)
        self.uc.mem_map(self.STACK, 1024 * 1024)
        self.uc.mem_map(self.STUBS, 0x20000)
        self.uc.mem_map(self.STOP, 4096)
        elf = ELFFile(io.BytesIO(Path(path).read_bytes()))
        assert elf.elfclass == 32 and elf["e_machine"] == "EM_386"
        base = 0x10000000 if elf["e_type"] == "ET_DYN" else 0
        segments = [s for s in elf.iter_segments() if s["p_type"] == "PT_LOAD"]
        start = min((s["p_vaddr"] for s in segments)) & ~4095
        end = max((s["p_vaddr"] + s["p_memsz"] for s in segments)) + 4095 & ~4095
        self.uc.mem_map(base + start, end - start)
        for s in segments:
            self.uc.mem_write(base + s["p_vaddr"], s.data())
        self.imports = {}
        addresses = {}
        self.symbols = {}
        symbols = elf.get_section_by_name(".dynsym")
        for s in symbols.iter_symbols():
            if s["st_shndx"] != "SHN_UNDEF":
                self.symbols[s.name] = base + s["st_value"]
                continue
            addr = self.STUBS + len(self.imports) * 128
            self.imports[addr] = s.name
            addresses[s.name] = addr
            self.uc.mem_write(addr, b"\xc3")
            # Keep x87 return values in ST(0), preserving the caller's control word.
            if s.name in ["floorf", "ceilf"]:
                mode = b"\x00\x04" if s.name == "floorf" else b"\x00\x08"
                code = (
                    bytes.fromhex("d97c24fe668b4424fe6625fff3660d")
                    + mode
                    + bytes.fromhex("66894424fcd96c24fcd9442404d9fcd96c24fec3")
                )
                self.uc.mem_write(addr, code)
        for section in elf.iter_sections():
            if not isinstance(section, RelocationSection):
                continue
            table = elf.get_section(section["sh_link"])
            for relocation in section.iter_relocations():
                kind = relocation["r_info_type"]
                where = base + relocation["r_offset"]
                addend = self.word(where)
                symbol = table.get_symbol(relocation["r_info_sym"])
                target = (
                    addresses[symbol.name]
                    if symbol["st_shndx"] == "SHN_UNDEF"
                    else base + symbol["st_value"]
                )
                if kind == 8:
                    value = base + addend
                elif kind in (6, 7):
                    value = target
                elif kind == 1:
                    value = target + addend
                elif kind == 2:
                    value = target + addend - where
                elif kind == 5:  # R_386_COPY data is not reached by SetAlpha.
                    continue
                else:
                    raise RuntimeError(f"Unknown relocation {kind}")
                self.uc.mem_write(where, struct.pack("<I", value & 0xFFFFFFFF))
        self.uc.hook_add(
            UC_HOOK_CODE, self.import_call, begin=self.STUBS, end=self.STUBS + 0x1FFFF
        )

    def word(self, address):
        return struct.unpack("<I", self.uc.mem_read(address, 4))[0]

    def import_call(self, uc, address, size, data):
        name = self.imports.get(address)
        if name is None or name in ["floorf", "ceilf"]:
            return
        sp = uc.reg_read(UC_X86_REG_ESP)

        def arg(index):
            return self.word(sp + 4 + index * 4)

        value = 0
        if name == "malloc":
            value = self.heap
            self.heap += arg(0) + 15 & ~15
            assert self.heap < self.HEAP + 32 * 1024 * 1024
        elif name == "free":
            pass
        elif name == "memcpy":
            uc.mem_write(arg(0), bytes(uc.mem_read(arg(1), arg(2))))
            value = arg(0)
        elif name == "glGetIntegerv":
            # Standard 2D pack/unpack state: alignment 4, other fields zero.
            field = arg(0)
            assert field in [
                0xCF0,
                0xCF1,
                0xCF2,
                0xCF3,
                0xCF4,
                0xCF5,
                0xD00,
                0xD01,
                0xD02,
                0xD03,
                0xD04,
                0xD05,
            ], hex(field)
            uc.mem_write(arg(1), struct.pack("<I", 4 if field in [0xCF5, 0xD05] else 0))
        else:
            raise RuntimeError(f"Unhandled import {name}")
        uc.reg_write(UC_X86_REG_EAX, value)
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, self.word(sp))

    def call(self, entry, args):
        self.heap = self.HEAP
        sp = self.STACK + 1024 * 1024 - 4096
        self.uc.mem_write(
            sp, struct.pack("<" + "I" * (len(args) + 1), self.STOP, *args)
        )
        self.uc.reg_write(UC_X86_REG_ESP, sp)
        self.uc.reg_write(UC_X86_REG_FPCW, 0x037F)
        self.uc.reg_write(UC_X86_REG_FPSW, 0)
        self.uc.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        self.uc.emu_start(entry, self.STOP, timeout=10000000, count=50000000)
        assert self.uc.reg_read(UC_X86_REG_EIP) == self.STOP, hex(
            self.uc.reg_read(UC_X86_REG_EIP)
        )
        return self.uc.reg_read(UC_X86_REG_EAX)

    def scale(self, pixels, width, height, new_width, new_height):
        source = self.IO
        destination = self.IO + 16 * 1024 * 1024
        self.uc.mem_write(source, pixels)
        self.uc.mem_write(destination, b"\x00" * (new_width * new_height * 4))
        status = self.call(
            self.symbols["gluScaleImage"],
            [
                0x1908,
                width,
                height,
                0x1401,
                source,
                new_width,
                new_height,
                0x1401,
                destination,
            ],
        )
        assert status == 0, status
        return bytes(self.uc.mem_read(destination, new_width * new_height * 4))

    def alpha(self, pixels, width, height, opacity):
        # Bounded Linux 32-bit Image layout, never an engine ABI declaration.
        image = self.IO
        data = image + 4096
        self.uc.mem_write(image, bytes(24))
        self.uc.mem_write(image + 4, struct.pack("<II", width, height))
        self.uc.mem_write(image + 20, struct.pack("<I", data))
        self.uc.mem_write(data, pixels)
        bits = struct.unpack("<I", struct.pack("<f", opacity))[0]
        self.call(0x08174DD0, [image, bits])
        return bytes(self.uc.mem_read(data, len(pixels)))


def main():
    import argparse
    import hashlib
    import random
    import subprocess
    import sys
    import tempfile
    import zlib

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("directory", type=Path, help="Linux retail game directory")
    parser.add_argument(
        "--samples", type=int, default=250, help="Generated scale cases (0–10000)"
    )
    args = parser.parse_args()
    if not 0 <= args.samples <= 10000:
        parser.error("--samples must be between 0 and 10000")
    probe = args.probe.resolve()
    paths = {
        "glu": (
            args.directory / "lib/libGLU.so.1.3.1",
            "701c05352dcd4c695c97865623415567ef92e86d90c2eeed8d12e5cf999ea956",
        ),
        "alpha": (
            args.directory / "uplink.bin.x86",
            "ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d",
        ),
    }
    for path, digest in paths.values():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Native reference identity mismatch: {path}")
    glu = Native(paths["glu"][0])
    alpha = Native(paths["alpha"][0])
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
    from archive_probe import archive
    from tiff_probe import tiff

    def compare(fixture, pixels, width, height, expected, *options):
        fixture.write_bytes(archive([("image.tif", tiff(width, height, 4, pixels))]))
        result = subprocess.run(
            [str(probe), "--image", *map(str, options), str(fixture), "image.tif"],
            check=True,
            capture_output=True,
            text=True,
            timeout=10,
        )
        values = dict(line.split("=", 1) for line in result.stdout.splitlines())
        if int(values["crc32"], 16) != zlib.crc32(expected):
            raise ValueError(
                f"Native mismatch: {width}x{height}, options={options}, expected CRC={zlib.crc32(expected):08x}, got {values['crc32']}"
            )

    rng = random.Random(20261102)
    with tempfile.TemporaryDirectory(prefix="hacker elite transforms ") as temporary:
        fixture = Path(temporary) / "synthetic.dat"
        sizes = [
            (2, 1, 4, 1),
            (2, 2, 1, 1),
            (3, 2, 2, 1),
            (1, 1, 5, 3),
            (1, 7, 1, 3),
            (7, 1, 13, 1),
            (1, 1, 1, 1),
            (8, 6, 4, 3),
        ]
        sizes += [
            tuple(rng.randint(1, 19) for _ in range(4)) for _ in range(args.samples)
        ]
        for width, height, new_width, new_height in sizes:
            pixels = rng.randbytes(width * height * 4)
            expected = glu.scale(pixels, width, height, new_width, new_height)
            compare(
                fixture,
                pixels,
                width,
                height,
                expected,
                "--scale",
                new_width,
                new_height,
            )
        print(f"Bundled 32-bit GLU: {len(sizes)} synthetic scales match")
        pixels = bytes([10, 20, 30, 64, 40, 50, 60, 255])
        opacities = [0, 1, 0.85, 0.7] + [
            struct.unpack("<f", struct.pack("<f", i / 255))[0] for i in range(256)
        ]
        for opacity in opacities:
            compare(
                fixture,
                pixels,
                2,
                1,
                alpha.alpha(pixels, 2, 1, opacity),
                "--alpha",
                opacity,
            )
        print(f"Original SetAlpha: {len(opacities)} synthetic inputs match")
    for path, digest in paths.values():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Native input changed: {path}")
    print("Native input hashes unchanged")


if __name__ == "__main__":
    main()
