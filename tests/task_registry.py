# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise actual registry dispatch and session-owned selected Tutorial tasks."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from gameplay_pack_fixture import gameplay_pack
from task_cpu_policy import fixtures as cpu_fixtures
from tutorial_progression import fixtures as tutorial_fixtures


def traversal_fixtures(root, base):
    target = "tasks.cpu-traversal"
    model = json.loads((base / "manifest.json").read_text())
    declaration = model["behaviors"][target]
    declaration["script"] = "scripts/flow.lua"
    for name, body in {
        "reverse": """
  for index = count, 1, -1 do
    if not host.visited(index) then return index end
  end
  return 0
""",
        "repeated": "  return 1\n",
        "out-of-range": "  return count + 1\n",
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("task-cpu-policy-v1")
        manifest["behaviors"] = {"traversal": declaration}
        manifest["replacements"] = {f"hacker-elite:{target}": "traversal"}
        (folder / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
        (folder / declaration["script"]).write_text(
            "local function next_task(previous, count)\n" + body + "end\n"
            "return {next_task = next_task}\n",
            encoding="utf-8",
        )


def cycle_flow_fixtures(root, base):
    target = "tasks.cpu-cycle-flow"
    model = json.loads((base / "manifest.json").read_text())
    for name, body in {
        "cycle-single": "host.dispatch_next(0)",
        "cycle-repeat-index": "host.dispatch_next(0); host.dispatch_next(0)",
    }.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["dependencies"] = {"hacker-elite": model["version"]}
        pack["requires"].append("task-cpu-policy-v1")
        declaration = dict(model["behaviors"][target], script="scripts/flow.lua")
        pack["behaviors"] = {"cycle": declaration}
        pack["replacements"] = {f"hacker-elite:{target}": "cycle"}
        (folder / "manifest.json").write_text(json.dumps(pack), encoding="utf-8")
        (folder / declaration["script"]).write_text(f"return {{run = function() {body}; return nil end}}", encoding="utf-8")


def selection_fixture(folder, base):
    manifest = gameplay_pack(folder)
    model = json.loads((base / "manifest.json").read_text())
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("task-cpu-policy-v1")
    declaration = model["behaviors"]["tasks.selection"]
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"selection": declaration}
    manifest["replacements"] = {"hacker-elite:tasks.selection": "selection"}
    (folder / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
    (folder / declaration["script"]).write_text("""
local function choose(event, title, version)
  if event == "launch" then return title ~= "Background" end
  if event == "complete-target" then return version < 2.0 end
  if title == "Invalid" then return "wrong type" end
  return title == "Clear_On_Close"
end

return {choose = choose}
""", encoding="utf-8")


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
        traversal_fixtures(root / "traversal", base)
        selection_fixture(root / "selection", base)
        cycle_flow_fixtures(root, base)
        result = subprocess.run([str(contract), str(data), str(base), directory,
                                 str(examples / "org.example.cpu-policy"), str(examples / "org.example.tutorial")],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=100, check=False)
        assert "tutorial-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
