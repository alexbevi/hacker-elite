# SPDX-License-Identifier: GPL-3.0-or-later

import os
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import catalog_fixture, write_json
from gameplay_pack_fixture import gameplay_pack
from login_fixture import login_dataset


def retired_navigation(root, behavior, feature=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.navigation"
    manifest["dependencies"] = {"org.hackerelite.base": "0.225.0"}
    if feature:
        manifest["requires"].append("login-navigation-v1")
    manifest["behaviors"] = {"old.action": {
        "script": "scripts/flow.lua", "state_schema": None,
        "exports": {"activate": {
            "function": "activate", "arguments": ["string"] if behavior == "proceed" else [],
            "result": "nil",
        }},
    }}
    manifest["replacements"] = {"org.hackerelite.base:login." + behavior: "old.action"}
    (root / "scripts/flow.lua").write_text("return {activate=function() return nil end}", encoding="utf-8")
    write_json(root / "manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite navigation ") as temporary:
        root = Path(temporary)
        fixtures = Path(__file__).parent.resolve() / "fixtures"
        login_dataset(root, (fixtures / "pseudo-primary.ttf").read_bytes())
        missing = root / "missing-catalogs"
        missing.mkdir()
        catalog_fixture(missing)
        retired_navigation(root / "retired-feature", "proceed", feature=True)
        for behavior in ["proceed", "new-user", "options"]:
            retired_navigation(root / ("retired-" + behavior), behavior)
        env = os.environ.copy()
        if "--native" in sys.argv[4:]:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run(
            [binary, str(root), data, base, str(fixtures / "pseudo-fallback.ttf")],
            cwd=root, env=env, check=True, timeout=90,
        )
