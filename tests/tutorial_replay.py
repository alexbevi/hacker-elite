# SPDX-License-Identifier: GPL-3.0-or-later
"""Replay a selected tutorial through the real daemon and restored frontend."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from desktop import fixtures
from view_fixture import reload_fixture


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    examples = Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve() if "--rule-packs" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs"
    resources = []
    if "--retail" in sys.argv:
        index = sys.argv.index("--retail")
        variant, directory = sys.argv[index + 1:index + 3]
        resources = [variant, str(Path(directory).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite tutorial replay ") as directory:
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/hud_cpu.lua", Path(directory) / "hud_cpu.lua")
        if not resources:
            root = Path(directory)
            fixtures(root, base)
            reload_fixture(root, "compact-cpu")
            (root / "compact-cpu/src/ui/widgets/failed.lua").write_text("""
return {
  open = function() return "cpu" end,
  compose = function(_, index)
    if index < 0 then
      host.scale("partial_scale", "hacker-elite:hud.cpu.scale", 450, 10, 160, 8)
    else
      host.meter("partial_task " .. index, "", 450, 20 + 12 * index, 160, 10, 200, "priority")
      if index == 1 then error("Rejected second CPU row") end
    end
    return "form"
  end,
  handle = function() return "" end,
}
""")
        result = subprocess.run([str(contract), directory, str(data), str(base),
                                 str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"), str(examples),
                                 *resources],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=120, check=False)
        assert "replay-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(f"Tutorial replay exited {result.returncode}: {result.stderr}")
