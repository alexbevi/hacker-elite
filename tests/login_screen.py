# SPDX-License-Identifier: GPL-3.0-or-later

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from login_fixture import login_dataset
from tiff_probe import tiff

if __name__ == "__main__":
    contract, data, base, fallback = (str(Path(p).resolve()) for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="hacker élite screen ") as temporary:
        root = Path(temporary)
        login_dataset(
            root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
        )
        loading = root / "graphics/loading"
        loading.mkdir(parents=True, exist_ok=True)
        (loading / "filenames.txt").touch()
        (loading / "test.tif").write_bytes(tiff(2, 2, 3, bytes([27, 162, 91]) * 4))
        (loading / "kris.tif").write_bytes(tiff(2, 2, 3, bytes([241, 0, 241]) * 4))
        (loading / "broken.tif").write_bytes(b"invalid")
        alternate = root / "graphics/alternate"
        alternate.mkdir()
        (alternate / "filenames.txt").write_bytes(b"loading/test.tif\tloading/kris.tif")
        (root / "active").mkdir()
        (root / "retired").mkdir()
        (root / "active/Agent.usr").write_bytes(b"opaque agent profile\0\xff")
        tests = Path(__file__).parent
        shutil.copyfile(tests / "lua/scenarios/login.lua", root / "login.lua")
        for pack in ("lobby", "broken-lobby"):
            shutil.copytree(tests / "fixtures/view-packs" / pack, root / pack)
        shutil.copytree(base, root / "bad")
        for path in (root / "bad/locales").glob("*.json"):
            catalog = json.loads(path.read_text())
            catalog["messages"].pop("ui.action.failed.title", None)
            path.write_text(json.dumps(catalog), encoding="utf-8")
        subprocess.run(
            [contract, str(root), data, base, fallback],
            cwd=root,
            timeout=60,
            check=True,
        )
