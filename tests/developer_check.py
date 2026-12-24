#!/usr/bin/env python3
"""Exercise selection and target discovery without building game dependencies."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class DeveloperCheck(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="he check ")
        self.addCleanup(self.temporary.cleanup)
        self.source = Path(self.temporary.name) / "source"
        self.build = Path(self.temporary.name) / "build"
        (self.source / "tools").mkdir(parents=True)
        (self.source / "cmake").mkdir()
        for file in ("tools/check.py", "cmake/CheckCommands.cmake"):
            shutil.copyfile(ROOT / file, self.source / file)
        (self.source / "probe.cpp").write_text("int main() { return 0; }\n")
        (self.source / "driver.py").write_text(
            "import os, pathlib, subprocess, sys\n"
            "assert os.environ['HE_CHECK_TEST'] == 'present'\n"
            "assert pathlib.Path.cwd().name == 'working directory'\n"
            "import argparse\n"
            "parser = argparse.ArgumentParser()\n"
            "parser.add_argument('paths', nargs='+')\n"
            "parser.add_argument('--case', choices=['restore'])\n"
            "args = parser.parse_args()\n"
            "pathlib.Path('last selection').write_text(args.case or 'full')\n"
            "for path in args.paths: subprocess.run([path], check=True)\n")
        (self.build / "working directory").mkdir(parents=True)
        (self.source / "CMakeLists.txt").write_text('''
cmake_minimum_required(VERSION 3.28)
project(check_fixture LANGUAGES CXX)
enable_testing()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_executable(direct probe.cpp)
add_executable(second probe.cpp)
add_executable(unselected probe.cpp)
add_test(NAME "direct.test" COMMAND direct)
add_test(NAME directXtest COMMAND unselected)
add_subdirectory(child)
add_test(NAME python-only COMMAND "${Python3_EXECUTABLE}" -c "import sys; print('only Python')")
add_test(NAME fails COMMAND "${Python3_EXECUTABLE}" -c "raise SystemExit(7)")
''')
        (self.source / "child").mkdir()
        (self.source / "child/CMakeLists.txt").write_text('''
add_test(NAME wrapped COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/driver.py"
    "$<TARGET_FILE:direct>" "$<TARGET_FILE:second>")
set_tests_properties(wrapped PROPERTIES ENVIRONMENT HE_CHECK_TEST=present
    WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/working directory" LABELS "domain:fixture;case-selectable" TIMEOUT 30)
''')
        subprocess.run(["cmake", "-S", str(self.source), "-B", str(self.build), "-G", "Ninja"],
                       check=True, capture_output=True)

    def run_check(self, *args):
        return subprocess.run([sys.executable, str(self.source / "tools/check.py"),
                               "--build-dir", str(self.build), *args],
                              text=True, capture_output=True)

    def test_map_before_build_and_preserve_ctest_properties(self):
        result = self.run_check("--list", "--json", "direct.test", "wrapped")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(set(json.loads(result.stdout)), {"direct.test", "wrapped"})
        result = self.run_check("--list", "--json")
        self.assertEqual(result.returncode, 0, result.stderr)
        mapping = json.loads(result.stdout)
        self.assertEqual(mapping["direct.test"]["targets"], ["direct"])
        self.assertEqual(mapping["wrapped"]["targets"], ["direct", "second"])
        self.assertEqual(mapping["python-only"]["targets"], [])
        self.assertEqual(mapping["wrapped"]["labels"], ["case-selectable", "domain:fixture"])
        selection = self.build / "working directory/last selection"
        result = self.run_check("wrapped", "--case", "restore")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(selection.read_text(), "restore")
        result = self.run_check("wrapped", "--case", "unknown")
        self.assertNotEqual(result.returncode, 0)
        result = self.run_check("wrapped", "direct.test")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertRegex(result.stdout, r"100% tests passed[^\n]*out of 2")
        self.assertEqual(selection.read_text(), "full")
        self.assertFalse((self.build / "unselected").exists())

    def test_python_only_and_failure_propagation(self):
        # A resolved selection must not need the fallback for unrelated unbuilt targets.
        (self.source / "cmake/CheckCommands.cmake").unlink()
        result = self.run_check("python-only")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertFalse((self.build / "direct").exists())
        result = self.run_check("fails")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("0% tests passed", result.stdout)

    def test_invalid_selection_and_foreign_checkout_do_not_build(self):
        for names in ((), ("not-a-test",), ("direct.test", "--case", "x"),
                      ("wrapped", "direct.test", "--case", "x"), ("wrapped", "--list", "--case", "x")):
            result = self.run_check(*names)
            self.assertNotEqual(result.returncode, 0)
            self.assertFalse((self.build / "direct").exists())
        cache = self.build / "CMakeCache.txt"
        home_entry = "CMAKE_HOME_DIRECTORY:INTERNAL="
        entries = cache.read_text().splitlines()
        home_index = next(i for i, entry in enumerate(entries) if entry.startswith(home_entry))
        entries[home_index] = home_entry + (self.source / "other").as_posix()
        cache.write_text("\n".join(entries) + "\n")
        result = self.run_check("--list")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("another checkout", result.stderr)

    def test_multi_config_requires_and_uses_selected_configuration(self):
        self.build = Path(self.temporary.name) / "multi build"
        subprocess.run(["cmake", "-S", str(self.source), "-B", str(self.build),
                        "-G", "Ninja Multi-Config"], check=True, capture_output=True)
        result = self.run_check("--list")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("requires --config", result.stderr)
        result = self.run_check("--list", "--json", "--config", "Debug")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout)["direct.test"]["targets"], ["direct"])
        result = self.run_check("--config", "Debug", "direct.test")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
