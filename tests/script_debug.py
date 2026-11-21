# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected Lua providers share the C++ logger without changing results or identity."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

binary = str(Path(sys.argv[1]).resolve())
record = re.compile(r"^\[mission *\] .*$")


def run(paths, *flags, code=0):
    result = subprocess.run([binary, *flags, *map(str, paths)], capture_output=True, text=True, timeout=15)
    assert result.returncode == code, result.stderr
    return result


with tempfile.TemporaryDirectory(prefix="he-script-debug-") as temporary:
    root = Path(temporary)
    base = root / "base"
    manifest = gameplay_pack(base)
    manifest["requires"].append("debug-log-v1")
    write_json(base / "manifest.json", manifest)
    source = base / "scripts/flow.lua"
    source.write_text('return {run=function(x) host.debug("mission",2,"accepted") return x+1 end}')
    quiet = run([base])
    verbose = run([base], "-vv", "--debug=mission")
    filtered = run([base], "-vvvvv", "--debug=sound")
    assert quiet.stdout == verbose.stdout == filtered.stdout
    assert not quiet.stderr and not filtered.stderr
    assert "VM ready" not in run([base], "-vv", "--debug=scripts").stderr
    ready = run([base], "-vvv", "--debug=scripts")
    assert ready.stderr.count("VM ready") == 1 and re.search(r"^\[scripts *\] VM ready", ready.stderr, re.MULTILINE)
    lines = verbose.stderr.splitlines()
    assert len(lines) == 2 and all(record.fullmatch(line) for line in lines)
    assert "provider=org.example.flow:sample.flow" in lines[0] and "export=run" in lines[0]
    assert "Host checked result=8" in lines[1]

    custom = root / "custom"
    replacement = gameplay_pack(custom)
    replacement.update(id="org.example.custom", dependencies={"org.example.flow": "1.0.0"},
                       replacements={"org.example.flow:sample.flow": "sample.flow"})
    replacement["requires"].append("debug-log-v1")
    write_json(custom / "manifest.json", replacement)
    custom_source = custom / "scripts/flow.lua"
    custom_source.write_text('return {run=function(x) host.debug("mission",2,"custom\\nline") return x+1 end}')
    result = run([base, custom], "-vv", "--debug=mission")
    assert "provider=org.example.custom:sample.flow" in result.stderr
    assert "behavior=org.example.flow:sample.flow" in result.stderr
    assert len(result.stderr.splitlines()) == 2 and r"custom\nline" in result.stderr
    content_debug = run([base, custom], "-vv", "--debug=content")
    assert content_debug.stdout == run([base, custom]).stdout
    assert "provider=org.example.custom:sample.flow" in content_debug.stderr
    assert all(re.match(r"^\[content *\] ", line)
               for line in content_debug.stderr.splitlines())

    for paths, script, provider in [([base], source, "org.example.flow"),
                                     ([base, custom], custom_source, "org.example.custom")]:
        script.write_text('return {run=function(x) host.debug("tracing",2,"candidate") return x+1 end}')
        quiet = run(paths)
        traced = run(paths, "-vv", "--debug=tracing")
        filtered = run(paths, "-vv", "--debug=connections")
        assert quiet.stdout == traced.stdout == filtered.stdout
        assert not quiet.stderr and not filtered.stderr
        lines = traced.stderr.splitlines()
        assert len(lines) == 1 and re.match(r"^\[tracing *\] ", lines[0])
        assert not run(paths, "-v", "--debug=tracing").stderr
        assert f"provider={provider}:" in lines[0] and "export=run" in lines[0]
        assert "candidate" in lines[0]

    for expression in ['"mission",0,"invalid"', '"mission",6,"invalid"', '"mission",2.0,"invalid"',
                       '"unknown",2,"invalid"', '"mission",2,""', '"mission",2,string.rep("x",1025)',
                       '"mission",2', '"mission",2,"x",4']:
        custom_source.write_text(f'return {{run=function(x) host.debug({expression}) return x+1 end}}')
        for flags in [(), ("-vv", "--debug=mission")]:
            failed = run([base, custom], *flags, code=1)
            assert not failed.stdout and "Host checked" not in failed.stderr
            assert "org.example.custom" in failed.stderr

    source.write_text('return {run=function(x) host.debug("mission",5,"detail") return x+1 end}')
    assert "detail" not in run([base], "-vvvv", "--debug=mission").stderr
    assert "detail" in run([base], "-vvvvv", "--debug=mission").stderr
    source.write_text('host.debug("mission",1,"loading") return {run=function(x) return x+1 end}')
    assert "require an exported invocation" in run([base], code=1).stderr
    source.write_text('return {run=function(x) for i=1,257 do host.debug("mission",1,"bounded") end return x+1 end}')
    assert "host call limit exceeded" in run([base], code=1).stderr
    source.write_text('return {run=function(x) while true do end end}')
    exhausted = run([base], "-v", "--debug=scripts", code=1)
    assert "reason=instruction limit exceeded" in exhausted.stderr, exhausted.stderr
    assert "script=scripts/flow.lua export=run" in exhausted.stderr, exhausted.stderr
    source.write_text('return {run=function(x) error("host.script_private_marker: do not log") end}')
    failed = run([base], "-v", "--debug=scripts", code=1)
    diagnostics = [line for line in failed.stderr.splitlines() if re.match(r"^\[scripts *\] ", line)]
    assert len(diagnostics) == 1 and "line=1" in diagnostics[0]
    assert "script_private_marker" not in diagnostics[0] and "host=none" in diagnostics[0]
    source.write_text('return {run=function(x) host.debug("unknown",1,"private") return x end}')
    rejected = run([base], "-v", "--debug=scripts", code=1)
    assert "reason=host callback rejected line=1 host=debug" in rejected.stderr, rejected.stderr
print("Selected Lua/C++ logging, attribution, filtering, validation and budgets passed")
