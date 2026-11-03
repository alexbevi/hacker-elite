# SPDX-License-Identifier: GPL-3.0-or-later

import os
from pathlib import Path
import subprocess
import sys
import tempfile

from login_fixture import login_dataset

if __name__ == "__main__":
    executable, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    fixtures = Path(__file__).parent / "fixtures"
    with tempfile.TemporaryDirectory(prefix="hacker élite pointer ") as temporary:
        root = Path(temporary)
        login_dataset(root, (fixtures / "pseudo-primary.ttf").read_bytes())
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
