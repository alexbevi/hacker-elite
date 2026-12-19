#!/usr/bin/env python3
"""Build the executable targets required by an explicit CTest selection, then run it."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def capture(command: list[str]) -> str:
    result = subprocess.run(command, text=True, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stderr.strip() or result.stdout.strip())
    return result.stdout


def cache_value(build: Path, name: str) -> str | None:
    for line in (build / "CMakeCache.txt").read_text().splitlines():
        if line.startswith(name + ":"):
            return line.partition("=")[2]
    return None


def registered_commands(build: Path, config: str) -> dict:
    with tempfile.TemporaryDirectory(prefix="he-check-") as temporary:
        output = Path(temporary) / "commands.json"
        capture(["cmake", f"-DBUILD={build}", f"-DOUTPUT={output}",
                 f"-DCTEST_CONFIGURATION_TYPE={config}",
                 "-P", str(ROOT / "cmake/CheckCommands.cmake")])
        return json.loads(output.read_text())


def inventory(build: Path, config: str | None, names: set[str]) -> tuple[dict, dict]:
    if not (build / "CMakeCache.txt").is_file():
        raise RuntimeError(f"Configure first: cmake -S {ROOT} -B {build}")
    if Path(cache_value(build, "CMAKE_HOME_DIRECTORY") or "").resolve() != ROOT:
        raise RuntimeError("Build directory belongs to another checkout; use this worktree's build")
    query = build / ".cmake/api/v1/query/client-he-check/codemodel-v2"
    reply = build / ".cmake/api/v1/reply"
    if not query.exists() or not list(reply.glob("index-*.json")):
        query.parent.mkdir(parents=True, exist_ok=True)
        query.touch()
        # Reuse this build's cache, generator and dependency settings.
        capture(["cmake", "-S", str(ROOT), "-B", str(build)])
    index = json.loads(max(reply.glob("index-*.json")).read_text())
    model_ref = index["reply"]["client-he-check"]["codemodel-v2"]
    model = json.loads((reply / model_ref["jsonFile"]).read_text())
    configs = model["configurations"]
    if len(configs) > 1 and not config:
        raise RuntimeError("Multi-config build requires --config (for example Debug)")
    matches = [item for item in configs if config is None or item["name"] == config]
    if len(matches) != 1:
        raise RuntimeError(f"Unknown build configuration: {config}")
    artifacts = {}
    for ref in matches[0]["targets"]:
        target = json.loads((reply / ref["jsonFile"]).read_text())
        if target["type"] == "EXECUTABLE":
            for artifact in target.get("artifacts", []):
                artifacts[os.path.normcase(str((build / artifact["path"]).resolve()))] = target["name"]
    ctest = ["ctest", "--test-dir", str(build)]
    if config:
        ctest += ["-C", config]
    selection = []
    if names:
        pattern = "^(" + "|".join(re.escape(name) for name in sorted(names)) + ")$"
        selection = ["-R", pattern]
    tests = json.loads(capture(ctest + selection + ["--show-only=json-v1"]))["tests"]
    # CTest may add fixture setup and cleanup tests to a filtered listing.
    if names:
        tests = [test for test in tests if test["name"] in names]
    commands = {}
    if any("command" not in test for test in tests):
        commands = registered_commands(build, config or matches[0]["name"])
    result = {}
    properties = {}
    for test in tests:
        name = test["name"]
        # CTest resolves configuration-dependent command arguments when possible.
        command = test.get("command", commands.get(name))
        if not command:
            raise RuntimeError(f"Cannot resolve registered command: {name}")
        targets = {artifacts[key] for arg in command
                   if (key := os.path.normcase(str(Path(arg).resolve()))) in artifacts}
        properties[name] = {p["name"]: p["value"] for p in test.get("properties", [])}
        labels = properties[name].get("LABELS", [])
        result[name] = {"targets": sorted(targets), "labels": labels, "command": command}
    return result, {"ctest": ctest + selection, "properties": properties}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("names", nargs="*", help="exact registered CTest names")
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build/dev")
    parser.add_argument("--config")
    parser.add_argument("--case", help="run one scenario from a case-selectable test")
    parser.add_argument("--list", action="store_true", help="show generated target/label map")
    parser.add_argument("--json", action="store_true", help="emit map as JSON (with --list)")
    args = parser.parse_args()
    if not args.names and not args.list:
        parser.error("select explicit test names, or use --list")
    if args.json and not args.list:
        parser.error("--json requires --list")
    if args.case is not None and (len(args.names) != 1 or args.list or not args.case):
        parser.error("--case requires one test name and one case name")
    try:
        tests, commands = inventory(args.build_dir.resolve(), args.config, set(args.names))
        missing = set(args.names) - tests.keys()
        if missing:
            raise RuntimeError("Unknown tests: " + ", ".join(sorted(missing)))
        selected = {n: tests[n] for n in args.names} if args.names else tests
        if args.list:
            if args.json:
                print(json.dumps(selected, indent=2))
            else:
                for name, item in selected.items():
                    print(f"{name}: targets={','.join(item['targets']) or '(none)'} "
                          f"labels={','.join(item['labels'])}")
            return 0
        if args.case:
            name = args.names[0]
            item = selected[name]
            if "case-selectable" not in item["labels"]:
                raise RuntimeError(f"{name} does not support --case")
            properties = commands["properties"][name]
            unsupported = properties.keys() - {"ENVIRONMENT", "LABELS", "TIMEOUT", "WORKING_DIRECTORY"}
            if unsupported:
                raise RuntimeError(f"Case runner cannot apply CTest properties: {', '.join(sorted(unsupported))}")
        targets = sorted({target for item in selected.values() for target in item["targets"]})
        if targets:
            command = ["cmake", "--build", str(args.build_dir.resolve())]
            if args.config:
                command += ["--config", args.config]
            result = subprocess.run(command + ["--target", *targets])
            if result.returncode:
                return result.returncode
        if args.case:
            environment = os.environ.copy()
            environment.update(entry.split("=", 1) for entry in properties.get("ENVIRONMENT", []))
            print(f"Running {name} case {args.case}", flush=True)
            return subprocess.run(item["command"] + ["--case", args.case], env=environment,
                                  cwd=properties["WORKING_DIRECTORY"],
                                  timeout=properties.get("TIMEOUT") or None).returncode
        # Preserve CTest's authored environment, timeouts and working directory.
        return subprocess.run(commands["ctest"] + ["--output-on-failure"]).returncode
    except (OSError, KeyError, ValueError, RuntimeError, subprocess.TimeoutExpired) as error:
        print(f"check: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
