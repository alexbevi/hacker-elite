# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise real installed tasks and prepare/publish failures without retail assets."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base, examples):
    declarations = json.loads((base / "manifest.json").read_text())["behaviors"]
    sample = (examples / "org.example.password-breaker/scripts/password_breaker.lua").read_text()

    def terminal(status):
        return '''return {
      target=function(secret, difficulty, security, locked)
        host.publish(0,0,0,#secret,secret,"STATUS",0); return nil
      end,
      advance=function() error("unexpected work") end,
    }'''.replace("STATUS", status)
    sources = {
        "instant": terminal("complete"),
        "retired": terminal("retired"),
        "target-error": '''return {
          target=function() host.random31(); error("task-private-key") end,
          advance=function() error("unexpected") end,
        }''',
        "advance-error": sample[:sample.index("    advance = function")] + '''
          advance=function() host.random31(); error("task-private-key") end,
        }''',
        "remove-error": behavior_script(base, "tasks.cpu-policy").read_text(),
    }
    sources["work-cleanup-errors"] = sources["advance-error"]
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        cpu = name == "remove-error"
        if not cpu and "password=" not in source and "password =" not in source:
            source=source.replace("return {",'return {password=function()error("Unexpected password-only target")end,',1)
        behavior = "tasks.cpu-policy" if cpu else "tasks.password-breaker"
        feature = "task-cpu-policy-v1" if cpu else "password-breaker-v2"
        if cpu:
            source = source.replace('elseif event == "remove" then',
                                    'elseif event == "remove" then\n        error("cpu removal failed")')
        declaration = copy.deepcopy(declarations[behavior])
        declaration["script"] = "scripts/flow.lua"
        manifest["requires"].append(feature)
        manifest["dependencies"] = {"org.hackerelite.base": "0.1.0"}
        manifest["behaviors"] = {"rule": declaration}
        manifest["replacements"] = {"org.hackerelite.base:" + behavior: "rule"}
        if name == "work-cleanup-errors":
            manifest["requires"].append("task-cpu-policy-v1")
            policy = copy.deepcopy(declarations["tasks.cpu-policy"])
            policy["script"] = "scripts/cpu.lua"
            manifest["behaviors"]["cpu"] = policy
            manifest["replacements"]["org.hackerelite.base:tasks.cpu-policy"] = "cpu"
            (folder / "scripts/cpu.lua").write_text(sources["remove-error"].replace(
                'elseif event == "remove" then',
                'elseif event == "remove" then\n        error("cleanup must not hide work failure")'))
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    examples = Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve() if "--rule-packs" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs"
    with tempfile.TemporaryDirectory(prefix="hacker élite password tasks ") as directory:
        fixtures(Path(directory), base, examples)
        result = subprocess.run([str(binary), directory, str(data), str(base), str(examples)],
                                cwd=directory, capture_output=True, text=True, timeout=150, check=False)
        assert "task-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
