# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected gateway data/quotes without retail assets or a UI."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    original = behavior_script(base, "gateway.catalogue").read_text()
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["gateway.catalogue"]
    prefix = "org.hackerelite.base:gateway.catalogue.definition.alpha."
    offer = f'host.offer(1, "{prefix}name", "{prefix}description")'
    variants = {
        "module-host": "host.count(); " + original,
        "duplicate": f'return {{catalogue=function() {offer}; {offer}; return nil end, quote=function() return 0 end}}',
        "index": 'return {catalogue=function() host.name(0); return nil end, quote=function() return 0 end}',
        "upper-index": 'return {catalogue=function() host.value(129,"cost"); return nil end, quote=function() return 0 end}',
        "field": 'return {catalogue=function() host.value(1,"missing"); return nil end, quote=function() return 0 end}',
        "text": f'return {{catalogue=function() host.offer(1,"unowned:missing","{prefix}description"); return nil end, quote=function() return 0 end}}',
        "unusable": f'return {{catalogue=function() {offer}; return nil end, quote=function() return 0 end}}',
        "empty": 'return {catalogue=function() return nil end,quote=function() return 0 end}',
        "schema": original,
        "signature": original,
        "feature": original,
        "requires-behavior": original,
    }
    start = original.index("  quote = function(")
    for name, body in {
        "error": 'error("quote failed")',
        "wrong-result": "return true",
        "overflow": "return 2147483648",
        "underflow": "return -2147483649",
        "budget": "while true do end",
        "quote-host": f'{offer}; return 0',
        "negative": "return -2147483648",
    }.items():
        variants[name] = original[:start] + "  quote = function() " + body + " end,\n}\n"
    variants["raw"] = r'''
return {
  catalogue = function()
    assert(host.count() == 1 and host.name(1) == "Legacy \233  ")
    assert(host.description(1) == "Raw \233  \t")
    for field, value in pairs({cost=123,cpus=2,memory=3,upgrades=4,security=5,bandwidth=6,width=200,height=180}) do
      assert(host.value(1,field) == value)
    end
    host.offer(1,"org.example.flow:custom.name","org.example.flow:custom.description")
    return nil
  end,
  quote = function() return host.value(1,"cost") end,
}
'''
    for name, source in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.1.0"}
        if name != "feature":
            manifest["requires"].append("gateway-catalogue-v1")
        if name == "requires-behavior":
            manifest["requires"].remove("behaviors-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["quote"]["result"] = "boolean"
        manifest["behaviors"] = {"gateway": behavior}
        manifest["replacements"] = {"org.hackerelite.base:gateway.catalogue": "gateway"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)
        if name == "raw":
            write_json(folder / "locales/en.json", {
                "format_version": 1, "locale": "en", "messages": {
                    "custom.name": message("Custom gateway é"),
                    "custom.description": message("Explicit custom description"),
                },
            })


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    example = (Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
               if "--rule-pack" in sys.argv else repository / "tests/fixtures/rule-packs/org.example.gateway-catalogue")
    resources = []
    if "--retail" in sys.argv:
        start = sys.argv.index("--retail")
        resources = [sys.argv[start + 1], str(Path(sys.argv[start + 2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite gateway catalogue ") as directory:
        fixtures(Path(directory), base)
        result = subprocess.run([
            str(binary), directory, str(data), str(base),
            str(repository / "tests/fixtures/gateway-catalogue.json"), str(example), *resources,
        ], cwd=directory, capture_output=True, encoding="utf-8", timeout=90, check=False)
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
