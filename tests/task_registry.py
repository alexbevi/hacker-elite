# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise actual registry dispatch and session-owned selected Tutorial tasks."""
from pathlib import Path
import subprocess
import sys
import tempfile

from task_cpu_policy import fixtures as cpu_fixtures
from tutorial_progression import fixtures as tutorial_fixtures


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    examples = Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve() if "--rule-packs" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs"
    with tempfile.TemporaryDirectory(prefix="hacker élite shared tasks ") as directory:
        root = Path(directory)
        cpu_fixtures(root / "cpu", base)
        # The work-failure fixture needs a due cycle to reach its work export.
        faulty_work = root / "cpu/work-partial/scripts/flow.lua"
        faulty_work.write_text(faulty_work.read_text().replace("host.publish_cycle(false,0)", "host.publish_cycle(true,2)"))
        tutorial_fixtures(root / "tutorial", base)
        result = subprocess.run([str(contract), str(data), str(base), directory,
                                 str(examples / "org.example.cpu-policy"), str(examples / "org.example.tutorial")],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=100, check=False)
        assert "tutorial-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
