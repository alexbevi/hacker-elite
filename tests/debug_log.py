# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the real logger's CLI, filtering, lazy arguments and record boundaries."""
import re
import subprocess
import sys

binary = sys.argv[1]
record = re.compile(r"^\[([a-z]+)( *)\] (.*)$")


def run(*arguments, code=0):
    result = subprocess.run([binary, *arguments], capture_output=True, text=True, timeout=10)
    assert result.returncode == code, result.stderr
    return result


assert not run("--emit").stderr
assert run("--lazy").stdout == "0\n"
assert run("-vvv", "--debug", "sound", "--lazy").stdout == "0\n"
assert run("-v", "--lazy").stdout == "1\n"
assert run("-v", "--throwing").stdout == "continued\n"

components = [line.partition("]")[0][1:].rstrip() for line in run("-v", "--emit").stderr.splitlines()]
width = max(map(len, components))

for flags, count, names, maximum in [
    (["-v"], 15, None, 1),
    (["--debug"], 15, None, 1),
    (["-vvvvv"], 75, None, 5),
    (["-v", "-v", "--debug", "graphics,sound"], 4, {"graphics", "sound"}, 2),
    (["--debug=mission", "--debug=tutorial", "-vvv"], 6, {"mission", "tutorial"}, 3),
    (["--debug=ui", "--debug"], 15, None, 1),
    (["-vv", "--debug=tracing"], 2, {"tracing"}, 2),
    (["-vvv", "--debug=tracing,connections"], 6, {"tracing", "connections"}, 3),
]:
    lines = run(*flags, "--emit").stderr.splitlines()
    assert len(lines) == count, lines
    parsed = [record.fullmatch(line) for line in lines]
    assert all(parsed), lines
    assert all(len(item[1] + item[2]) == width for item in parsed)
    assert {item[1] for item in parsed} == (names or set(components))
    for component in names or components:
        assert [item[3] for item in parsed if item[1] == component] == [
            f"event-{level}" for level in range(1, maximum + 1)
        ]

error = f"[{'saveload':<{width}}] " + r"error: Could not save\nRetry" + "\n"
assert run("--error").stderr == run("-v", "--debug=general", "--error").stderr == error

for flags in [["-vvvvvv"], ["-vvvv", "-vv"], ["-vbad"], ["--debug=nope"],
              ["--debug="], ["--debug=ui,"], ["--debug=,ui"], ["--debug=ui,,sound"]]:
    assert run(*flags, "--emit", code=1).stderr

escaped = run("-v", "--escape").stderr.splitlines()
assert len(escaped) == 1 and record.fullmatch(escaped[0])[3] == r"first\nsecond\t\x00x"
assert len(record.fullmatch(run("-v", "--long").stderr.strip())[3]) == 2051
assert record.fullmatch(run("-v", "--utf8").stderr.strip())[3] == "x" * 2047 + "..."
lines = run("-v", "--threads").stderr.splitlines()
assert len(lines) == 80 and all(record.fullmatch(line) for line in lines)
assert len({record.fullmatch(line)[3] for line in lines}) == 80
print("Debug CLI, filtering, lazy arguments and concurrent records passed")
