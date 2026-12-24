# SPDX-License-Identifier: GPL-3.0-or-later

import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack
from session_startup import fixtures as startup_fixtures
from tiff_probe import tiff


def fixtures(root, base):
    startup_fixtures(root, base)
    for stem, size in [("close", 13), *[(f"hud/speed{i}", 15) for i in range(4)]]:
        for suffix, color in [
            ("", (220, 0, 0)),
            ("_h", (0, 0, 220)),
            ("_c", (0, 220, 0)),
        ]:
            target = root / f"graphics/{stem}{suffix}.tif"
            target.parent.mkdir(exist_ok=True, parents=True)
            target.write_bytes(tiff(size, size, 3, bytes(color) * size * size))
    for name,entries,locale in [
        ("french",{"hud.pause.title":"Pause","hud.pause.body":"En attente"},"fr"),
        ("bad-title",{"hud.pause.title":"\U0010ffff"},"en"),
        ("bad-body",{"hud.pause.body":"\U0010ffff"},"en")]:
        pack=root/("hud-"+name);pack.mkdir()
        manifest,_,_=catalog_fixture(pack)
        manifest.update({"id":"org.example.hud-text","requires":["catalogs-v1","translations-v1"],
            "default_locale":None,"catalogs":{},"dependencies":{"hacker-elite":"0.1.0"},
            "translations":[{"namespace":"hacker-elite","locale":locale,"path":f"locales/{locale}.json",
                             "replaces":list(entries) if locale=="en" else []}]})
        write_json(pack/"manifest.json",manifest)
        write_json(pack/f"locales/{locale}.json",{"format_version":1,"locale":locale,"messages":{k:message(v) for k,v in entries.items()}})
    for name,feature in [("feature",True),("target",False)]:
        pack=root/("hud-retired-"+name);manifest=gameplay_pack(pack)
        manifest["dependencies"]={"hacker-elite":"0.1.0"}
        if feature:manifest["requires"].append("desktop-header-v1")
        manifest["behaviors"]={"old.header":{"script":"scripts/flow.lua","state_schema":None,
            "exports":{name:{"function":name,"arguments":["integer"] if name=="select" else [],"result":"nil"} for name in ["select","resume","logoff"]}}}
        manifest["replacements"]={"hacker-elite:desktop.header":"old.header"}
        (pack/"scripts/flow.lua").write_text("return {select=function() return nil end,resume=function() return nil end,logoff=function() return nil end}",encoding="utf-8")
        write_json(pack/"manifest.json",manifest)


def app_checks(app,root,data,base):
    preferences=root/"hud-app-preferences";preferences.mkdir()
    profiles=root/"active"
    before={p:(p.read_bytes(),p.stat().st_mtime_ns) for p in profiles.iterdir()}
    args=[app,"--smoke-test","--login","macos",str(root),data,base,"--profiles",str(profiles),"--preferences",str(preferences),"--fallback",
          str(Path(__file__).parent.resolve()/"fixtures/calendar-fallback.ttf")]
    result=subprocess.run(returning_agent_command(args),cwd=root,capture_output=True,text=True,timeout=40)
    assert result.returncode==0 and not result.stderr,result.stderr
    for name,expected in [("feature","desktop-header-v1"),("target","desktop.header")]:
        result=subprocess.run(returning_agent_command(args+["--pack",str(root/("hud-retired-"+name))]),cwd=root,capture_output=True,text=True,timeout=40)
        assert result.returncode==1 and expected in result.stderr,result.stderr
    assert before=={p:(p.read_bytes(),p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired header API rejection passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite HUD ") as temp:
        fixtures(Path(temp), Path(base))
        tests = Path(__file__).parent
        shutil.copytree(tests / "fixtures/view-packs/compact-header", Path(temp) / "hud-compact")
        shutil.copyfile(tests / "lua/scenarios/hud_header.lua", Path(temp) / "hud_header.lua")
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=130,
            check=False,
        )
        assert "hud-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app")+1]).resolve()),Path(temp),data,base)
