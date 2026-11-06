# SPDX-License-Identifier: GPL-3.0-or-later
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from effect_voices import wav
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import write_gateway_catalog
from gateway_layout_fixture import layout_images
from links import scroll_images
from session_startup import fixtures as startup_fixtures
from tiff_probe import tiff


def behavior_pack(root, target, feature, exports, source):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.desktop"
    manifest["requires"].append(feature)
    manifest["dependencies"] = {"org.hackerelite.base": "0.52.0"}
    manifest["behaviors"] = {
        "flow": {
            "script": "scripts/flow.lua",
            "state_schema": None,
            "exports": {
                name: {"function": name, "arguments": args, "result": "nil"}
                for name, args in exports.items()
            },
        }
    }
    manifest["replacements"] = {target: "flow"}
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "locales/en.json",
        {
            "format_version": 1,
            "locale": "en",
            "messages": {
                "title": message("Autre page"),
                "body": message("Choisissez encore"),
                "blank": message(" "),
                "ready": message("Écran du Gateway"),
                "ok": message("OK"),
                "tip": message("Continuer"),
            },
        },
    )
    return manifest


def fixtures(root, base):
    startup_fixtures(root, base)
    write_gateway_catalog(root)
    layout_images(root)
    scroll_images(root)
    (root / "sounds").mkdir(exist_ok=True)
    for sound in ("close", "addlink", "softwaremenu", *(str(digit) for digit in range(1, 10))):
        (root / f"sounds/{sound}.wav").write_bytes(
            wav(struct.pack("<h", 16384) * 22050, bits=16)
        )
    for name in ["worldmaplarge", "worldmaplarge_defcon"]:
        (root / f"graphics/{name}.tif").write_bytes(
            tiff(8, 8, 3, bytes([20, 40, 60]) * 64)
        )
    behavior_pack(
        root / "fast-boot",
        "org.hackerelite.base:session.boot",
        "gateway-boot-v1",
        {"start": [], "advance": []},
        'return {start=function() host.request_completion(); return nil end,advance=function() error("completed boot replayed") end}',
    )
    fast = root / "fast-boot/manifest.json"
    manifest = json.loads(fast.read_text())
    manifest["id"] = "org.example.fastboot"
    write_json(fast, manifest)
    original = (base / "scripts/desktop_navigation.lua").read_text()
    prefix = original[: original.index("return {")]
    requests = {
        "silent": "return nil",
        "defer": 'n=n+1; if n%2==1 then host.show_message("org.example.desktop:title","org.example.desktop:body") else host.show_links("","") end; return nil',
        "duplicate": 'host.show_message("org.example.desktop:title","org.example.desktop:body"); host.show_message("org.example.desktop:title","org.example.desktop:body"); return nil',
        "after-page": 'present("setup"); error("discard page")',
        "after-links": 'host.show_links("",""); error("discard links")',
        "wrong": 'present("setup"); return true',
        "foreign": 'host.show_message("org.unowned:title","org.unowned:body"); return nil',
        "budget": "while true do end",
    }
    for name, request in requests.items():
        behavior_pack(
            root / ("desktop-" + name),
            "org.hackerelite.base:desktop.navigation",
            "desktop-navigation-v1",
            {"start": ["string"], "request": ["string", "string"]},
            prefix
            + "local n=0; return {start=function(kind) present(kind); return nil end,request=function(source,action) "
            + request
            + " end}",
        )
    for name, start in {
        "no-start": "return nil",
        "bad-start": 'host.show_gateway("bad","","","","","","",""); return nil',
        "direct-links": 'host.show_links("",""); return nil',
        "custom": 'host.show_gateway("started","org.example.desktop:blank","org.example.desktop:blank","org.example.desktop:ready","org.example.desktop:ok","org.example.desktop:tip","",""); return nil',
        "module": "return nil",
    }.items():
        source = (
            ('host.show_links("","");' if name == "module" else "")
            + "return {start=function() "
            + start
            + ' end,request=function() host.show_links("",""); return nil end}'
        )
        behavior_pack(
            root / ("desktop-" + name),
            "org.hackerelite.base:desktop.navigation",
            "desktop-navigation-v1",
            {"start": ["string"], "request": ["string", "string"]},
            source,
        )
    manifest = behavior_pack(
        root / "desktop-clock-failure",
        "org.hackerelite.base:session.clock",
        "session-clock-v1",
        {"advance": ["integer", "integer"]},
        'return {advance=function() error("clock stopped") end}',
    )
    manifest["behaviors"]["flow"]["exports"]["advance"]["result"] = "integer"
    manifest["id"] = "org.example.clock"
    write_json(root / "desktop-clock-failure/manifest.json", manifest)
    manifest = behavior_pack(
        root / "desktop-clock-count",
        "org.hackerelite.base:session.clock",
        "session-clock-v1",
        {"advance": ["integer", "integer"]},
        "return {advance=function() return 1 end}",
    )
    manifest["id"] = "org.example.clock"
    manifest["behaviors"]["flow"]["exports"]["advance"]["result"] = "integer"
    write_json(root / "desktop-clock-count/manifest.json", manifest)
    manifest = behavior_pack(
        root / "desktop-header-count",
        "org.hackerelite.base:desktop.header",
        "desktop-header-v1",
        {"select": ["integer"], "resume": [], "logoff": []},
        "local n=0; return {select=function() n=n+1; host.set_speed(n); return nil end,resume=function() host.set_speed(1); return nil end,logoff=function() host.request_logoff(); return nil end}",
    )
    manifest["id"] = "org.example.header"
    write_json(root / "desktop-header-count/manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite desktop ") as temp:
        fixtures(Path(temp), Path(base))
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=280,
            check=False,
        )
        assert "desktop-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
