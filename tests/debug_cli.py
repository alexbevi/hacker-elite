# SPDX-License-Identifier: GPL-3.0-or-later
"""Debug options must not interfere with bounded startup or require retail assets."""
import subprocess
import re
import sys

binary = sys.argv[1]


def run(*arguments, code=0):
    result = subprocess.run([binary, *arguments], capture_output=True, text=True, timeout=20)
    assert result.returncode == code, result.stderr
    return result


assert not run("--smoke-test").stderr
run("-vv", "--debug", "graphics,sound", "--smoke-test")
run("--smoke-test", "--debug")
general = run("-vv", "--debug=general", "--smoke-test").stderr.splitlines()
assert general and all(re.match(r"^\[general\]\[v[12]\] ", line) for line in general)
assert not run("--debug=mission", "--smoke-test").stderr
assert not run("--debug=tracing", "--smoke-test").stderr
graphics = run("-vv", "--debug=graphics", "--smoke-test").stderr.splitlines()
assert graphics and all(re.match(r"^\[graphics\]\[v[12]\] ", line) for line in graphics)
for arguments in [("-vvvvvv",), ("--debug", "unregistered")]:
    result = run(*arguments, code=1)
    assert "Hacker Elite:" in result.stderr and not result.stdout
help_text = run("--help").stderr
assert "--debug" in help_text and "mission" in help_text and "saveload" in help_text
assert "tracing" in help_text
print("Application debug options and bounded default-silent startup passed")
