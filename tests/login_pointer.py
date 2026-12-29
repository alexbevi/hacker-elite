# SPDX-License-Identifier: GPL-3.0-or-later

import os
from pathlib import Path
import subprocess
import sys
import tempfile

from login_fixture import login_dataset
from view_fixture import view_pack

if __name__ == "__main__":
    executable, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    fixtures = Path(__file__).parent / "fixtures"
    with tempfile.TemporaryDirectory(prefix="hacker élite pointer ") as temporary:
        root = Path(temporary)
        login_dataset(root, (fixtures / "pseudo-primary.ttf").read_bytes())
        if "--tooltip" in sys.argv[4:]:
            pack = view_pack(root, "0.1.0", "tooltip-layout", "tooltip")
            (pack / "layout.lua").write_text("""return { compose = function(screen, width, height)
                local x = screen == "invalid" and width or 40
                host.bar(x, height - 20, 300, 20, 8, 3, 12, 20, 25)
                return "form"
            end }
            """)
        env = os.environ.copy()
        if "--native" in sys.argv[4:]:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run(
            [executable, str(root), data, base, str(fixtures / "pseudo-fallback.ttf")],
            cwd=root,
            env=env,
            check=True,
            timeout=75,
        )
