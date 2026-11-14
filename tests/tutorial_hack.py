# SPDX-License-Identifier: GPL-3.0-or-later
"""Run all three tutorial chapters through one live task, real controls and rules."""

from pathlib import Path
import os
import subprocess
import sys
import tempfile

from desktop import fixtures
from tiff_probe import tiff


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    examples = (
        Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve()
        if "--rule-packs" in sys.argv
        else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs"
    )
    retail = []
    if "--retail" in sys.argv:
        index = sys.argv.index("--retail")
        retail = [
            sys.argv[index + 1],
            str(Path(sys.argv[index + 2]).resolve(strict=True)),
        ]
    scenario = []
    if "--scenario" in sys.argv:
        index = sys.argv.index("--scenario")
        scenario = ["--scenario", sys.argv[index + 1]]
    with tempfile.TemporaryDirectory(prefix="hacker élite tutorial hack ") as directory:
        root = Path(directory)
        if not retail:
            fixtures(root, base)
            (root / "graphics/gateway").mkdir(exist_ok=True)
            (root / "graphics/gateway/gateway_t0.tif").write_bytes(
                tiff(200, 140, 3, bytes([40, 70, 90]) * 200 * 140)
            )
            (root / "graphics/software").mkdir(exist_ok=True)
            for family in ("audioon", "audiooff"):
                for suffix in ("", "_h", "_c"):
                    (root / f"graphics/software/{family}{suffix}.tif").write_bytes(
                        tiff(20, 13, 3, bytes([40, 70, 90]) * 20 * 13)
                    )
            for name, width, height in [
                ("userid", 220, 120),
                ("proceed", 80, 15),
                ("proceed_h", 80, 15),
                ("proceed_c", 80, 15),
            ]:
                (root / f"graphics/{name}.tif").write_bytes(
                    tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
                )
        result = subprocess.run(
            [
                str(contract),
                directory,
                str(data),
                str(base),
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                str(examples),
                *retail,
                *scenario,
            ],
            cwd=root,
            env=os.environ.copy(),
            capture_output=True,
            encoding="utf-8",
            timeout=600,
            check=False,
        )
        assert "hack-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(
                f"Tutorial hack exited {result.returncode}: {result.stderr}"
            )
