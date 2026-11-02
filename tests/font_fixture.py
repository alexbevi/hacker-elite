# SPDX-License-Identifier: GPL-3.0-or-later

"""A generated, unhinted TrueType font with simple rectangles and one kern pair."""

import struct


def checksum(data):
    data += bytes(-len(data) % 4)
    return sum(struct.unpack(f">{len(data) // 4}I", data)) & 0xFFFFFFFF


def font_bytes():
    # At 12pt/96dpi: one pixel per 64 font units. A has a negative bearing;
    # V descends below the baseline, and A/V has one pixel of unfitted kerning.
    boxes = [
        (0, 0, 384, 768),
        None,
        (-128, 0, 512, 768),
        (64, -256, 576, 768),
        (-128, -256, 128, 768),
    ]
    advances = [(512, 0), (256, 0), (640, -128), (640, 64), (256, -128)]
    outlines = bytearray()
    offsets = []
    for box in boxes:
        offsets.append(len(outlines))
        if box is None:
            outlines += bytes(12)
            continue
        x_min, y_min, x_max, y_max = box
        outlines += struct.pack(">hhhhhHH", 1, *box, 3, 0) + bytes([1] * 4)
        outlines += struct.pack(">4h", x_min, x_max - x_min, 0, x_min - x_max)
        outlines += struct.pack(">4h", y_min, 0, y_max - y_min, 0)
    offsets.append(len(outlines))
    mapping = [(32, 1), (65, 2), (86, 3), (106, 4), (256, 2), (65535, 0)]
    cmap = struct.pack(">7H", 4, 16 + 8 * len(mapping), 0, len(mapping) * 2, 8, 2, 4)
    cmap += struct.pack(">6H", *(cp for cp, _ in mapping)) + bytes(2)
    cmap += struct.pack(">6H", *(cp for cp, _ in mapping))
    cmap += struct.pack(
        ">6H", *((index - cp) & 65535 for cp, index in mapping)
    ) + bytes(len(mapping) * 2)
    names = [
        (1, "Synthetic Rectangles"),
        (2, "Regular"),
        (4, "Synthetic Rectangles Regular"),
        (6, "SyntheticRectangles-Regular"),
    ]
    name_data = bytearray()
    name_records = bytearray()
    for identifier, value in names:
        data = value.encode("utf-16-be")
        name_records += struct.pack(
            ">6H", 3, 1, 0x409, identifier, len(data), len(name_data)
        )
        name_data += data
    tables = {
        "head": struct.pack(
            ">IIIIHHQQhhhhHHhhh",
            0x10000,
            0x10000,
            0,
            0x5F0F3CF5,
            3,
            1024,
            0,
            0,
            -128,
            -256,
            576,
            768,
            0,
            1,
            2,
            1,
            0,
        ),
        "hhea": struct.pack(
            ">IhhhH11hH",
            0x10000,
            1024,
            -256,
            256,
            640,
            -128,
            0,
            576,
            1,
            0,
            0,
            0,
            0,
            0,
            0,
            0,
            len(boxes),
        ),
        "maxp": struct.pack(
            ">I14H", 0x10000, len(boxes), 4, 1, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0
        ),
        "hmtx": b"".join(struct.pack(">Hh", *metric) for metric in advances),
        "loca": struct.pack(">6I", *offsets),
        "glyf": bytes(outlines),
        "cmap": struct.pack(">HHHHI", 0, 1, 3, 1, 12) + cmap,
        "name": struct.pack(">HHH", 0, len(names), 6 + len(name_records))
        + name_records
        + name_data,
        "post": struct.pack(">IihhIIIII", 0x30000, 0, -128, 64, 0, 0, 0, 0, 0),
        "kern": struct.pack(">9H", 0, 1, 0, 20, 1, 1, 6, 0, 0)
        + struct.pack(">HHh", 2, 3, -64),
    }
    count = len(tables)
    power = 2 ** (count.bit_length() - 1)
    directory = bytearray(
        struct.pack(
            ">I4H",
            0x10000,
            count,
            power * 16,
            power.bit_length() - 1,
            count * 16 - power * 16,
        )
    )
    payload = bytearray()
    head_offset = None
    for tag, data in sorted(tables.items()):
        offset = 12 + count * 16 + len(payload)
        directory += struct.pack(
            ">4sIII", tag.encode(), checksum(data), offset, len(data)
        )
        if tag == "head":
            head_offset = offset
        payload += data + bytes(-len(data) % 4)
    result = directory + payload
    struct.pack_into(
        ">I", result, head_offset + 8, (0xB1B0AFBA - checksum(result)) & 0xFFFFFFFF
    )
    return bytes(result)
