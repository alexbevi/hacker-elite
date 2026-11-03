# SPDX-License-Identifier: GPL-3.0-or-later

import hashlib
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gateway_selection import fixtures as gateway_fixtures
from public_server_about import pack

PRESENT = 'host.present("org.example.about:title","org.example.about:subtitle","org.example.about:body","org.example.about:ok","org.example.about:tip",false)'


def fixtures(root, base):
    gateway_fixtures(root, base)
    variants = {
        "custom": "local n=0; return {start=function() "
        + PRESENT
        + '; return nil end,activate=function() n=n+1; if n==1 then host.show_message("org.example.about:title","org.example.about:reply") else host.request_connection() end; return nil end}',
        "silent": "return {start=function() return nil end,activate=function() return nil end}",
        "failed-action": "return {start=function() "
        + PRESENT
        + '; return nil end,activate=function() host.request_connection(); error("discard") end}',
        "wrong-result": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function() host.request_connection(); return true end}",
        "duplicate-effect": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function() host.request_connection(); host.request_connection(); return nil end}",
        "re-present": "return {start=function() "
        + PRESENT
        + "; return nil end,activate=function() "
        + PRESENT
        + "; return nil end}",
        "module": PRESENT
        + "; return {start=function() return nil end,activate=function() return nil end}",
        "missing-feature": "return {start=function() return nil end,activate=function() return nil end}",
    }
    for name, code in {
        "failed-start": PRESENT + '; error("discard")',
        "duplicate-page": PRESENT + "; " + PRESENT,
        "foreign": PRESENT.replace("org.example.about:body", "org.unowned:body"),
        "layout": PRESENT.replace("org.example.about:body", "org.example.about:long"),
        "glyph": PRESENT.replace("org.example.about:body", "org.example.about:glyph"),
        "wrong-type": PRESENT.replace(",false)", ',"false")'),
        "loop": "while true do end",
        "start-request": "host.request_connection()",
    }.items():
        variants[name] = (
            "return {start=function() "
            + code
            + "; return nil end,activate=function() return nil end}"
        )
    for name, source in variants.items():
        target = root / ("explanation-" + name)
        # Reuse its metadata, but fail after staging the page in this contract.
        if target.exists():
            assert name == "failed-start"
            (target / "scripts/page.lua").write_text(source, encoding="utf-8")
            continue
        pack(target, source)
        path = target / "manifest.json"
        manifest = json.loads(path.read_text())
        manifest["requires"] = ["catalogs-v1", "messageformat-v1", "behaviors-v1"]
        if name != "missing-feature":
            manifest["requires"].append("gateway-explanation-v1")
        manifest["replacements"] = {
            "org.hackerelite.base:onboarding.gateway-explanation": "page"
        }
        write_json(path, manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    body = json.loads((Path(base) / "locales/en.json").read_text())["messages"][
        "gateway.explanation.body"
    ]["text"]
    assert len(body.encode()) == 601
    assert hashlib.sha256(body.encode()).hexdigest() == (
        "88668083cc1d93727cf8a72d19f2d0813830535fad096a4b5d05e9388f85d8fa"
    )
    with tempfile.TemporaryDirectory(
        prefix="hacker élite gateway explanation "
    ) as temp:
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
            timeout=120,
            check=True,
        )
