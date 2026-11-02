# SPDX-License-Identifier: GPL-3.0-or-later

"""Compare image-probe CRCs with tifffile/imagecodecs using an external retail directory."""

import argparse
import hashlib
import io
from pathlib import Path
import subprocess
import zlib
import zipfile

import imagecodecs
import numpy as np
import tifffile


def rgba_pixels(page):
    pixels = page.asarray()
    if page.photometric == 3:
        pixels = (page.colormap[:, pixels] >> 8).transpose(1, 2, 0).astype(np.uint8)
    elif page.bitspersample == 1:
        pixels = pixels.astype(np.uint8) * 255
    if pixels.ndim == 2:
        pixels = np.repeat(pixels[:, :, None], 3, axis=2)
    if pixels.shape[2] == 3:
        pixels = np.concatenate((pixels, np.full((*pixels.shape[:2], 1), 255, dtype=np.uint8)), axis=2)
    if pixels.dtype != np.uint8 or pixels.shape[2] != 4:
        raise ValueError("Reference image is outside the supported RGBA8 conversion")
    return pixels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--variant", choices=["windows-linux", "macos"], required=True)
    args = parser.parse_args()
    probe = args.probe.resolve()
    names = ["graphics.dat", "loading.dat"]
    if args.variant == "windows-linux":
        names += ["patch.dat", "patch2.dat", "patch3.dat"]
    total = 0
    print(f"Reference tools: tifffile {tifffile.__version__}, imagecodecs {imagecodecs.__version__}, numpy {np.__version__}")
    for name in names:
        path = args.directory / name
        raw = path.read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        seen = set()
        count = 0
        decoded = bytes(x ^ 0x80 for x in raw[9:]) if raw.startswith(b"REDSHIRT\0") else raw
        with zipfile.ZipFile(io.BytesIO(decoded)) as archive:
            for info in sorted(archive.infolist(), key=lambda entry: entry.header_offset):
                key = info.filename.replace("\\", "/").translate(str.maketrans("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz"))
                if not key.endswith((".tif", ".tiff")) or key in seen:
                    continue
                seen.add(key)
                with tifffile.TiffFile(io.BytesIO(archive.read(info))) as image:
                    pixels = rgba_pixels(image.pages[0])
                    expected = (pixels.shape[1], pixels.shape[0], pixels.size, zlib.crc32(pixels.tobytes()))
                result = subprocess.run([str(probe), "--image", str(path), info.filename],
                                        capture_output=True, text=True, timeout=10)
                if result.returncode:
                    raise RuntimeError(f"{name}/{info.filename}: {result.stderr.strip()}")
                fields = dict(line.split("=", 1) for line in result.stdout.splitlines())
                actual = (int(fields["width"]), int(fields["height"]), int(fields["bytes"]), int(fields["crc32"], 16))
                if actual != expected:
                    raise RuntimeError(f"{name}/{info.filename}: got {actual}, expected {expected}")
                count += 1
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise RuntimeError(f"Archive changed during validation: {path}")
        print(f"{name}: {count} images matched; SHA-256 {digest}", flush=True)
        total += count
    print(f"Matched {total} images; no retail inputs were written")


if __name__ == "__main__":
    main()
