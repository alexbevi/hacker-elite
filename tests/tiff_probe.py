# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

from archive_probe import archive
from resources_probe import NAMES


def pack_codes(codes):
    bits = "".join(f"{code:0{width}b}" for code, width in codes)
    bits += "0" * (-len(bits) % 8)
    return bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8))


def literal_lzw(data):
    widths = (9 if i < 254 else 10 if i < 766 else 11 if i < 1790 else 12 for i in range(len(data)))
    codes = [(256, 9)] + list(zip(data, widths))
    codes.append((257, codes[-1][1]))
    return pack_codes(codes)


def pack_bits(data):
    # Include the legal no-op control before literal chunks.
    output = bytearray([128])
    for i in range(0, len(data), 128):
        chunk = data[i:i + 128]
        output.append(len(chunk) - 1)
        output.extend(chunk)
    return bytes(output)


def tiff(width, height, samples, pixels, *, big=False, compression=1, predictor=1,
         rows=None, fields=None, encoded=None):
    endian = ">" if big else "<"
    rows = rows or height
    strips = []
    row_bytes = width * samples
    for y in range(0, height, rows):
        data = bytearray(pixels[y * row_bytes:min(y + rows, height) * row_bytes])
        if predictor == 2:
            for row in range(0, len(data), row_bytes):
                for x in range(row_bytes - 1, samples - 1, -1):
                    data[row + x] = (data[row + x] - data[row + x - samples]) & 255
        strips.append(literal_lzw(data) if compression == 5 else pack_bits(data) if compression == 32773 else bytes(data))
    if encoded is not None:
        strips = encoded
    tags = {
        256: (4, [width]), 257: (4, [height]), 258: (3, [8] * samples),
        259: (3, [compression]), 262: (3, [1 if samples == 1 else 2]),
        266: (3, [1]), 273: (4, [0] * len(strips)), 274: (3, [1]),
        277: (3, [samples]), 278: (4, [rows]), 279: (4, list(map(len, strips))),
        284: (3, [1]), 339: (3, [1] * samples),
    }
    if samples == 4:
        tags[338] = (3, [1])
    if compression == 5:
        tags[317] = (3, [predictor])
    for tag, value in (fields or {}).items():
        if value is None:
            tags.pop(tag, None)
        else:
            tags[tag] = value
    directory_size = 2 + len(tags) * 12 + 4
    extra_size = sum(len(values) * (2 if kind == 3 else 4)
                     for kind, values in tags.values() if len(values) * (2 if kind == 3 else 4) > 4)
    start = 8 + directory_size + extra_size
    offsets = []
    for strip in strips:
        offsets.append(start)
        start += len(strip)
    if not fields or 273 not in fields:
        tags[273] = (4, offsets)
    entries = bytearray()
    extra = bytearray()
    for tag, (kind, values) in sorted(tags.items()):
        payload = struct.pack(endian + ("H" if kind == 3 else "I") * len(values), *values)
        entries.extend(struct.pack(endian + "HHI", tag, kind, len(values)))
        if len(payload) <= 4:
            entries.extend(payload.ljust(4, b"\0"))
        else:
            entries.extend(struct.pack(endian + "I", 8 + directory_size + len(extra)))
            extra.extend(payload)
    header = (b"MM" if big else b"II") + struct.pack(endian + "HIH", 42, 8, len(tags))
    return header + entries + struct.pack(endian + "I", 0) + extra + b"".join(strips)


class TiffProbe(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite TIFF ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.path = self.root / "images.dat"

    def probe(self, data, *options):
        self.path.write_bytes(archive([("graphics/image.tif", data)]))
        return subprocess.run([PROBE, "--image", *options, str(self.path), "GRAPHICS\\IMAGE.TIF"],
                              cwd=self.root, capture_output=True, text=True, timeout=5)

    def test_image_preparation_options(self):
        image = tiff(2, 1, 4, bytes.fromhex("00254a6f94b9de03"))
        # Both flag orders prepare scale first, then overwrite alpha.
        expected = bytes.fromhex("254a6f7f254a6f7f6f94b97f6f94b97f")
        for options in [("--scale", "4", "1", "--alpha", "0.5"),
                        ("--alpha", "0.5", "--scale", "4", "1")]:
            result = self.probe(image, *options)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(dict(line.split("=") for line in result.stdout.splitlines()),
                             {"width": "4", "height": "1", "bytes": "16", "crc32": f"{zlib.crc32(expected):08x}"})
        for options in [("--scale", "0", "1"), ("--scale", "8192", "8192"),
                        ("--scale", "2x", "1"), ("--alpha", "nan"), ("--alpha", "1.1"),
                        ("--alpha", "0", "--alpha", "1"), ("--scale", "2", "1", "--scale", "2", "1")]:
            with self.subTest(options=options):
                self.assertNotEqual(self.probe(image, *options).returncode, 0)

    def expect_pixels(self, data, width, height, rgba):
        result = self.probe(data)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        fields = dict(line.split("=", 1) for line in result.stdout.splitlines())
        self.assertEqual((int(fields["width"]), int(fields["height"])), (width, height))
        self.assertEqual(int(fields["bytes"]), len(rgba))
        self.assertEqual(int(fields["crc32"], 16), zlib.crc32(rgba))

    def expect_error(self, data, reason=None):
        result = self.probe(data)
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertIn("IMAGE.TIF", result.stderr)
        if reason:
            self.assertIn(reason.lower(), result.stderr.lower())

    def test_formats_byte_orders_and_partial_final_strips(self):
        for samples in (1, 3, 4):
            pixels = bytes(component for i in range(6)
                           for component in ([i * 40] if samples == 1 else [5 + i, 10 + i, 20 + i, 64 + i][:samples]))
            rgba = bytes(component for i in range(6)
                         for component in ([pixels[i]] * 3 + [255] if samples == 1
                                           else list(pixels[i * samples:(i + 1) * samples]) + ([255] if samples == 3 else [])))
            for big in (False, True):
                for compression in (1, 32773, 5):
                    with self.subTest(samples=samples, big=big, compression=compression):
                        data = tiff(2, 3, samples, pixels, big=big, compression=compression,
                                    predictor=2 if compression == 5 else 1, rows=2)
                        self.expect_pixels(data, 2, 3, rgba)

    def test_default_rows_unknown_metadata_and_packbits_repeat(self):
        data = tiff(2, 1, 3, b"\x11" * 6, compression=32773,
                    fields={278: None, 65000: (3, [7])}, encoded=[bytes([128, 251, 17])])
        self.expect_pixels(data, 2, 1, bytes([17, 17, 17, 255]) * 2)

    def test_palette_and_bilevel_assets(self):
        colors = [0] * (256 * 3)
        colors[1], colors[256 + 2], colors[512 + 3] = 65535, 32896, 257
        for big in (False, True):
            for compression in (1, 5, 32773):
                data = tiff(3, 1, 1, bytes([1, 2, 3]), big=big, compression=compression,
                            fields={262: (3, [3]), 320: (3, colors)})
                self.expect_pixels(data, 3, 1, bytes([255, 0, 0, 255, 0, 128, 0, 255, 0, 0, 1, 255]))
            data = tiff(9, 2, 1, b"", big=big, fields={258: (3, [1])},
                        encoded=[bytes([0b10101010, 0b10000000, 0b01010101, 0])])
            rgba = bytes(component for y in range(2) for x in range(9)
                         for component in ([255 if (x + y) % 2 == 0 else 0] * 3 + [255]))
            self.expect_pixels(data, 9, 2, rgba)

    def test_lzw_dictionary_references_width_changes_and_reset(self):
        repeated = pack_codes([(c, 9) for c in [256, 65, 258, 259, 260, 258, 257]])
        self.expect_pixels(tiff(4, 1, 3, b"A" * 12, compression=5, encoded=[repeated]),
                           4, 1, bytes([65, 65, 65, 255]) * 4)
        pixels = bytes(i & 255 for i in range(4500)) + bytes([7, 8, 9])
        codes = [(256, 9)] + [(i & 255, 9 if i < 254 else 10 if i < 766 else 11 if i < 1790 else 12) for i in range(4500)]
        codes += [(256, 12), (7, 9), (8, 9), (9, 9), (257, 9)]
        rgba = b"".join(pixels[i:i + 3] + b"\xff" for i in range(0, len(pixels), 3))
        self.expect_pixels(tiff(1501, 1, 3, pixels, compression=5, encoded=[pack_codes(codes)]), 1501, 1, rgba)

    def test_malformed_headers_directories_and_strip_ranges(self):
        valid = tiff(2, 1, 3, bytes(range(6)))
        for data in (b"", b"not TIFF", b"II+\0" + b"\0" * 20, valid[:7], valid[:20], valid[:-1]):
            with self.subTest(size=len(data)):
                self.expect_error(data)
        self.expect_error(tiff(2, 1, 3, bytes(range(6)), fields={273: (4, [0xffffffff])}))
        self.expect_error(tiff(2, 1, 3, bytes(range(6)), fields={279: (4, [0xffffffff])}))

    def test_rejects_unsupported_formats_and_alpha(self):
        for fields in ({258: (3, [16] * 4)}, {262: (3, [0])}, {274: (3, [4])},
                       {284: (3, [2])}, {266: (3, [2])}, {338: (3, [2])},
                       {338: None}, {339: (3, [3] * 4)}, {259: (3, [8])}):
            with self.subTest(fields=fields):
                self.expect_error(tiff(1, 1, 4, bytes([10, 20, 30, 64]), fields=fields))
        self.expect_error(tiff(1, 1, 3, b"abc", compression=5, fields={317: (3, [3])}))

    def test_dimensions_are_bounded_before_pixel_allocation(self):
        for width, height in ((0, 1), (32768, 1), (4097, 4096)):
            self.expect_error(tiff(1, 1, 3, b"abc", fields={256: (4, [width]), 257: (4, [height])}))

    def test_truncated_packbits_and_invalid_lzw(self):
        self.expect_error(tiff(1, 1, 3, b"abc", compression=32773, encoded=[bytes([255])]))
        for codes in ([256, 300, 257], [256, 1, 257]):
            self.expect_error(tiff(1, 1, 3, b"abc", compression=5,
                                   encoded=[pack_codes([(c, 9) for c in codes])]))

    def test_dataset_image_mode_uses_loose_override(self):
        for name in NAMES[:6]:
            (self.root / name).write_bytes(archive([]))
        (self.root / "data.dat").write_bytes(archive([("image.tif", tiff(1, 1, 3, b"abc"))]))
        (self.root / "image.tif").write_bytes(tiff(1, 1, 3, b"xyz"))
        result = subprocess.run([PROBE, "--image", "--dataset", "macos", str(self.root), "IMAGE.TIF"],
                                capture_output=True, text=True, timeout=5)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(f"crc32={zlib.crc32(b'xyz' + bytes([255])):08x}", result.stdout)


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
