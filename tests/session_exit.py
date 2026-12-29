# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess
import sys
import tempfile
from pathlib import Path

from links import scroll_images
from session_autosave import fixtures
from view_fixture import view_pack

if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite checked exit ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        scroll_images(root)
        for name, choice in (("save-retained-draft", "save"), ("reject-unsafe-exit", "close")):
            pack = view_pack(root, "0.1.0", name, "session-exit")
            (pack / "layout.lua").write_text(
                'return { handle = function(desktop) assert(desktop); return "' + choice + '" end }\n',
                encoding="utf-8",
            )
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=180,
            check=False,
        )
        assert "exit-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
