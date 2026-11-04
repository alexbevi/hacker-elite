# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess
import sys
import tempfile
from pathlib import Path

from session_autosave import fixtures

if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite checked exit ") as temp:
        fixtures(Path(temp), Path(base))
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
