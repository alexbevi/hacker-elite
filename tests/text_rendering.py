# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile

from font_fixture import font_bytes


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="hacker élite text ") as temporary:
        font = Path(temporary) / "rectangles.ttf"
        font.write_bytes(font_bytes())
        result = subprocess.run(
            [str(executable), str(font), *sys.argv[2:]],
            stderr=subprocess.PIPE, text=True, timeout=10
        )
        sys.stderr.write(result.stderr)
        result.check_returncode()
        assert "Texture prepared" not in result.stderr, "Successful glyph uploads flooded graphics diagnostics"
        errors = [line for line in result.stderr.splitlines() if "code=texture.sdl-failed" in line]
        assert len(errors) == 1, "Expected one graphics error for the rejected upload"
        diagnostic = errors[0].replace("\\\\", "/")
        for context in (
            "error: ref=HE-", "src/ui/image_texture.cpp:", "trace=Create image texture",
            "texture=glyph-mask", "size=10x12", "sampling=nearest", "renderer=software",
            "sdl=Texture dimensions are limited to 1x1",
        ):
            assert context in diagnostic, f"Missing diagnostic context: {context}"
