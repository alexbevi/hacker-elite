# SPDX-License-Identifier: GPL-3.0-or-later

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from gateway_explanation import fixtures as explanation_fixtures
from public_server_about import pack


def fixtures(root, base):
    explanation_fixtures(root, base)
    previous = root / "base-before-completion"
    shutil.copytree(base, previous)
    manifest = json.loads((previous / "manifest.json").read_text())
    manifest["version"] = "0.18.0"
    write_json(previous / "manifest.json", manifest)
    for locale in ("en", "en-xa"):
        path = previous / f"locales/{locale}.json"
        catalog = json.loads(path.read_text())
        catalog["messages"] = {
            key: value
            for key, value in catalog["messages"].items()
            if not key.startswith("gateway.completion.")
        }
        write_json(path, catalog)
    variants = {
        "complete-start": 'return {start=function() host.request_completion(); host.wait(0); return nil end,advance=function() error("completion was not consumed") end}',
        "custom": 'local n=0; return {start=function() host.reveal_status("org.example.connection:first",2); host.wait(0); return nil end,advance=function() n=n+1; if n==1 then host.reveal_status("org.example.connection:second",2); host.wait(0) else host.request_completion() end; return nil end}',
        "dialler": 'return {start=function() host.cache_dialler(); host.show_dialler(420,190); host.set_dialler("9.0",9); host.wait(0); return nil end,advance=function() host.hide_dialler(); host.reveal_status("org.example.connection:second",0); host.request_completion(); return nil end}',
        "missing-dialler-feature": "return {start=function() host.show_dialler(400,170); return nil end,advance=function() return nil end}",
        "dialler-rollback": 'return {start=function() host.show_dialler(420,190); host.set_dialler("1",1); host.wait(0); return nil end,advance=function() host.hide_dialler(); host.request_completion(); error("discard") end}',
        "silent": "return {start=function() return nil end,advance=function() return nil end}",
        "rollback": 'return {start=function() host.show_image("accepted","key",20,20,32,32); host.wait(0); return nil end,advance=function() host.remove("accepted"); host.show_link("discard",50,50,10); host.request_completion(); error("discard") end}',
        "ordering": 'return {start=function() host.show_link("line",20,20,32); host.show_image("art","key",20,20,32,32); host.send_to_back("art"); return nil end,advance=function() return nil end}',
        "replace": 'return {start=function() host.show_image("accepted","key",20,20,32,32); host.wait(0); return nil end,advance=function() host.remove("accepted"); host.show_link("accepted",30,30,10); return nil end}',
        "module": 'host.remove("private"); return {start=function() return nil end,advance=function() return nil end}',
        "missing-feature": "return {start=function() return nil end,advance=function() return nil end}",
    }
    for name, call in {
        "missing": 'host.remove("absent")',
        "foreign": 'host.remove("onboarding_return")',
        "bounds": 'host.bounds("a","x")',
        "field": 'host.show_link("a",20,20,10); host.bounds("a","private")',
        "path": 'host.cache_image("../private")',
        "surface": "host.request_public_server()",
        "retired-host": "host.request_dialler()",
        "digit": 'host.show_dialler(400,170); host.set_dialler("0",0)',
        "prefix": 'host.show_dialler(400,170); host.set_dialler(string.rep("1",64),1)',
        "cache-type": "host.cache_dialler(1)",
        "wrong-type": "host.cache_image(1)",
        "limit": 'for i=1,65 do host.show_link("a"..i,10,10,10); host.remove("a"..i) end',
        "duplicate": "host.request_completion(); host.request_completion()",
        "loop": "while true do end",
        "wrong-result": "host.request_completion(); do return true end",
    }.items():
        variants[name] = (
            "return {start=function() "
            + call
            + "; return nil end,advance=function() return nil end}"
        )
    for name, source in variants.items():
        target = root / ("connection-" + name)
        pack(target, source, loading=True)
        path = target / "manifest.json"
        manifest = json.loads(path.read_text())
        manifest["id"] = "org.example.connection"
        manifest["requires"] = ["catalogs-v1", "behaviors-v1"] + (
            []
            if name == "missing-feature"
            else ["gateway-connection-v1", "gateway-connection-dialler-v1"]
        )
        if name == "missing-dialler-feature":
            manifest["requires"].remove("gateway-connection-dialler-v1")
        manifest["replacements"] = {
            "org.hackerelite.base:onboarding.gateway-connection": "page"
        }
        if name == "complete-start":
            manifest["behaviors"]["page"]["state_schema"] = 7
        write_json(path, manifest)
        for locale, second in (("en", "Again"), ("fr", "Reprise")):
            path = target / f"locales/{locale}.json"
            catalog = json.loads(path.read_text())
            catalog["messages"].update(
                {"first": message("A\u0301V"), "second": message(second)}
            )
            write_json(path, catalog)


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite gateway connection ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
            ],
            cwd=root,
            timeout=150,
            check=True,
        )
