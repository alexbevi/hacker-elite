# SPDX-License-Identifier: GPL-3.0-or-later

"""Gateway/boot cue delivery, publication failures and retained retries."""

import os
import shutil
import struct
import subprocess
import sys
import tempfile
from login_fixture import returning_agent_command
from pathlib import Path

from effect_voices import wav
from session_startup import fixtures as startup_fixtures
from view_fixture import view_pack


def fixtures(root, base):
    startup_fixtures(root, base)
    shutil.copytree(Path(__file__).parent / "fixtures/view-packs/detour", root / "detour")
    flow = view_pack(root, "0.1.0", "boot-review", "gateway-boot-flow", {
        "retry": "Review boot before publishing.",
    })
    (flow / "layout.lua").write_text('''local delayed = false
    return {
      handle = function(event)
        if event == "return" then return "return" end
        if event == "retry" and not delayed then
          delayed = true
          return "stay"
        end
        return "publish-desktop"
      end,
      retry_prompt = function()
        if delayed then return "unselected:retry" end
        return "boot-review:retry"
      end,
    }
    ''', encoding="utf-8")
    (root / "sounds").mkdir()
    (root / "sounds/custom.wav").write_bytes(
        wav(struct.pack("<h", 16384) * 66150, bits=16)
    )


if __name__ == "__main__":
    contract, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(
        prefix="hacker élite gateway sounds "
    ) as temporary:
        root = Path(temporary)
        fixtures(root, Path(base))
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, str(root), data, base],
            env=env,
            cwd=root,
            capture_output=True,
            text=True,
            timeout=240,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        print(result.stdout, end="")
        # The contract drives gateway/boot through Frontend. This separate shell
        # check confirms app login startup/close.
        preferences = root / "gateway-sounds-app-preferences"
        preferences.mkdir()
        result = subprocess.run(
            returning_agent_command([
                app,
                "--smoke-test",
                "--login",
                "macos",
                str(root),
                data,
                base,
                "--profiles",
                str(root / "active"),
                "--preferences",
                str(preferences),
            ]),
            env=env,
            cwd=root,
            capture_output=True,
            text=True,
            timeout=25,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        print("App login startup/close passed")
