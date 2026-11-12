# SPDX-License-Identifier: GPL-3.0-or-later

import os
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture

if __name__ == "__main__":
    executable, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite message box ") as temporary:
        root = Path(temporary)
        labels = {
            "ui.messagebox.yes": message("Oui"),
            "ui.messagebox.no": message("Non"),
        }
        manifest, _ = translation_fixture(
            root,
            namespace="org.hackerelite.base",
            messages=labels,
            replaces=[],
        )
        manifest["dependencies"]["org.hackerelite.base"] = "0.114.0"
        write_json(root / "manifest.json", manifest)
        env = os.environ.copy()
        if "--native" in sys.argv[4:]:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run(
            [
                executable,
                data,
                base,
                str(root),
                str(Path(__file__).parent / "fixtures"),
            ],
            cwd=root,
            env=env,
            check=True,
            timeout=30,
        )
