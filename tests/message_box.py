# SPDX-License-Identifier: GPL-3.0-or-later

import os
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from view_fixture import view_pack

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
            namespace="hacker-elite",
            messages=labels,
            replaces=[],
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(root / "manifest.json", manifest)
        custom = view_pack(root, "0.1.0", "custom-dialog", "message-box")
        invalid = view_pack(root, "0.1.0", "invalid-dialog", "message-box")
        invalid_pacing = view_pack(root, "0.1.0", "invalid-dialog-pacing", "message-box")
        layout = """
local function compose(kind, width, height, count)
  assert(width == 1024 and height == 768)
  host.reveal(125)
  host.region("panel", 40, 50, 360, 160)
  host.region("title", 50, 55, 300, 20)
  host.region("body", 50, 80, 300, 75)
  host.region("text", 60, 83, 280, 68)
  if kind == "error" then
    host.region("reference", 50, 192, 300, 15)
  end
  for index = 1, count do
    host.action(index, 50 + (index - 1) * 85, 165, 75, 20)
  end
  return "form"
end
return { compose = compose }
"""
        (custom / "layout.lua").write_text(layout)
        (invalid / "layout.lua").write_text(layout.replace(
            'host.action(index,', 'host.action(kind == "choice" and 1 or index,'))
        (invalid_pacing / "layout.lua").write_text(layout.replace("host.reveal(125)", "host.reveal(0)"))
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
                str(custom),
                str(invalid),
                str(invalid_pacing),
            ],
            cwd=root,
            env=env,
            check=True,
            timeout=30,
        )
        for level in [0, 1, 2]:
            result = subprocess.run(
                [executable, data, base, str(root), str(Path(__file__).parent / "fixtures"),
                 "--diagnostics", str(level)],
                cwd=root, env=env, capture_output=True, text=True, check=True, timeout=30,
            )
            opened = [line for line in result.stderr.splitlines() if "Message box opened" in line]
            assert len(opened) == level, result.stderr
            if level:
                assert sum(line.startswith("[ui ") and "title=Failure body=Could not finish\\nRetry ref=HE-12" in line for line in opened) == 1
            if level == 2:
                assert sum(line.startswith("[ui ") and "title=Information body=Ready\\n100%" in line for line in opened) == 1
            assert "Never visible" not in result.stderr, result.stderr
