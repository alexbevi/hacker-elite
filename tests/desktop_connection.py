# SPDX-License-Identifier: GPL-3.0-or-later
"""Check map dialling and prepared public-server routing with authored data."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images
from map_handoff import fixtures as map_fixtures
from public_server_menu_fixture import menu_images

INSTANT = 'return {start=function() host.show(100,100); host.complete(); return nil end,advance=function() error("completed dialler advanced") end}'


def fixtures(root, base):
    map_fixtures(root, base)
    dialler_images(root)
    menu_images(root)
    original = (base / "scripts/desktop_navigation.lua").read_text()
    prefix = original[: original.index("return {")]
    base_manifest = json.loads((base / "manifest.json").read_text())
    start_cases = {
        "silent": "return nil",
        "redirect": 'host.show_message("org.example.connect:title","org.example.connect:body"); return nil',
        "start-after": 'host.dial_map(); error("discard dial")',
        "start-wrong": "host.dial_map(); return true",
        "start-duplicate": "host.dial_map(); host.dial_map(); return nil",
        "start-budget": "host.dial_map(); while true do end",
        "complete-scope": 'host.connect_route("about"); return nil',
        "feature": "host.dial_map(); return nil",
    }
    complete_cases = {
        "complete-after": 'host.connect_route("about"); error("discard connection")',
        "complete-wrong": 'host.connect_route("about"); return true',
        "complete-duplicate": 'host.connect_route("about"); host.connect_route("about"); return nil',
        "complete-budget": 'host.connect_route("about"); while true do end',
        "bad-page": 'host.connect_route("missing"); return nil',
        "custom-menu": 'host.connect_route("menu"); return nil',
        "custom-suppress": "return nil",
        "custom-redial": 'n=n+1; if n==1 then host.dial_map() else host.connect_route("about") end return nil',
    }
    names = [
        *start_cases,
        *complete_cases,
        "start-scope",
        "requires",
        "public-error",
        "public-message",
        "public-feature",
        "public-missing",
        "dialler-error",
        "dialler-instant",
        "page-message",
    ]
    for name in names:
        directory = root / ("connect-" + name)
        manifest = gameplay_pack(directory)
        manifest["id"] = "org.example.connect"
        manifest["dependencies"] = {"org.hackerelite.base": "0.42.0"}
        manifest["requires"] += [
            "desktop-map-v1",
            "desktop-navigation-v1",
            "desktop-public-server-v1",
        ]
        if name != "feature":
            manifest["requires"].append("desktop-connection-v1")
        if name == "requires":
            manifest["requires"].remove("desktop-navigation-v1")
            manifest["requires"].remove("desktop-map-v1")
        declaration = copy.deepcopy(base_manifest["behaviors"]["desktop.navigation"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"navigation": declaration}
        manifest["replacements"] = {
            "org.hackerelite.base:desktop.navigation": "navigation"
        }
        start = (
            "host.dial_map(); return nil"
            if name == "start-scope"
            else 'present("login"); return nil'
        )
        dial = start_cases.get(name, "host.dial_map(); return nil")
        complete = complete_cases.get(name, 'host.connect_route("about"); return nil')
        source = (
            prefix
            + "local n=0; return {start=function() "
            + start
            + ' end,request=function(source,action) if source=="gateway" then host.show_links("",""); return nil elseif source=="map" and (action=="expand" or action=="close") then host.set_map(action=="expand" and "expanded" or "compact"); return nil elseif source=="public-server" then host.show_public(action); return nil elseif source=="connection" then '
            + complete
            + " else "
            + dial
            + " end end}"
        )
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        if (
            name in complete_cases
            or name.startswith("public-")
            or name == "dialler-instant"
        ):
            dialler = copy.deepcopy(base_manifest["behaviors"]["desktop.dialler"])
            dialler["script"] = "scripts/dialler.lua"
            manifest["requires"].append("desktop-dialler-v1")
            manifest["behaviors"]["dialler"] = dialler
            manifest["replacements"]["org.hackerelite.base:desktop.dialler"] = "dialler"
            (directory / "scripts/dialler.lua").write_text(INSTANT)
        if name == "dialler-error":
            dialler = copy.deepcopy(base_manifest["behaviors"]["desktop.dialler"])
            dialler["script"] = "scripts/dialler.lua"
            manifest["requires"].append("desktop-dialler-v1")
            manifest["behaviors"]["dialler"] = dialler
            manifest["replacements"]["org.hackerelite.base:desktop.dialler"] = "dialler"
            (directory / "scripts/dialler.lua").write_text(
                'return {start=function() host.show(100,100); return nil end,advance=function() host.display("2",2); host.play_sound("sounds/2.wav",0.25); error("discard digit") end}'
            )
        if name.startswith("public-") or name == "page-message":
            kind = (
                "public-server-membership"
                if name == "page-message"
                else "public-server-about"
            )
            behavior = copy.deepcopy(base_manifest["behaviors"]["onboarding." + kind])
            behavior["script"] = "scripts/public.lua"
            manifest["requires"].append(kind + "-v1")
            if name == "public-feature":
                manifest["requires"].remove("desktop-public-server-v1")
            manifest["behaviors"]["public"] = behavior
            manifest["replacements"]["org.hackerelite.base:onboarding." + kind] = (
                "public"
            )
            public = (base / ("scripts/" + kind.replace("-", "_") + ".lua")).read_text()
            if name == "public-error":
                public = public.replace("return nil", 'error("discard page")', 1)
            elif name == "public-message":
                public = 'return {start=function() host.show_message("org.example.connect:title","org.example.connect:body"); return nil end,activate=function() return nil end}'
            elif name == "public-missing":
                public = public.replace(
                    "org.hackerelite.base:public-server.about.body",
                    "org.example.connect:missing",
                )
            elif name == "page-message":
                public = public.replace(
                    "host.request_registration()",
                    'host.show_message("org.example.connect:title","org.example.connect:body")',
                )
            (directory / "scripts/public.lua").write_text(public, encoding="utf-8")
        write_json(directory / "manifest.json", manifest)
        write_json(
            directory / "locales/en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {
                    "title": message("Selected title"),
                    "body": message("Selected body"),
                },
            },
        )


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(
        prefix="hacker élite live connection "
    ) as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                directory,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            check=False,
            timeout=280,
        )
        assert "connection-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
