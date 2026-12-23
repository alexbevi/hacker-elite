# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile

from login_fixture import login_dataset


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="hacker élite login ") as temporary:
        root = Path(temporary)
        login_dataset(root)
        pack = shutil.copytree(sys.argv[3], root / "pack")
        path = pack / "locales/en.json"
        catalog = json.loads(path.read_text())
        for key in ["new-user.label", "retire.label", "options.label", "exit.label", "roster.title", "version"]:
            catalog["messages"]["login." + key] = "A"
        catalog["messages"]["login.help.body"] = "A" * 50 + "\nA\nA"
        path.write_text(json.dumps(catalog), encoding="utf-8")
        subprocess.run(
            [executable, root, sys.argv[2], pack, *sys.argv[4:]], check=True, timeout=15
        )
