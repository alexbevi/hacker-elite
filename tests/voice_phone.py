# SPDX-License-Identifier: GPL-3.0-or-later
"""Native phone presentation, selected answer policy and checked Desktop routing."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import message, write_json
from desktop import fixtures
from view_fixture import reload_fixture, view_pack
from gameplay_pack_fixture import gameplay_pack


def packs(root, base):
    reload_fixture(root, "ringback", routing=True)
    pack = root / "ringback"
    invalid = json.loads((pack / "routing.json").read_text())
    invalid["views"]["routes"]["script"] = "src/app/invalid.lua"
    write_json(pack / "bad-source.json", invalid)
    cross_site = copy.deepcopy(invalid)
    cross_site["views"]["routes"]["script"] = "src/app/cross_site.lua"
    source = (pack / "src/app/main.lua").read_text(encoding="utf-8")
    (pack / "src/app/cross_site.lua").write_text(source.replace('return "call"', 'return "gateway.links"'), encoding="utf-8")
    write_json(pack / "cross-site.json", cross_site)
    timed = json.loads((pack / "routing.json").read_text())
    timed["views"]["landing"] = {"script": "src/app/status_landing.lua", "replaces": "hacker-elite:remote-landing"}
    timed["views"]["status"] = {"script": "src/ui/screens/status.lua"}
    write_json(pack / "timed-form.json", timed)
    model = json.loads((base / 'manifest.json').read_text())
    wake = view_pack(root, model["version"], "phone-wake", "frontend-wake")
    shutil.copyfile(wake / "manifest.json", wake / "original.json")
    shutil.copyfile(base / model["views"]["frontend-wake"]["script"], wake / "layout.lua")
    manifest = json.loads((wake / "original.json").read_text())
    manifest["views"]["window"]["script"] = "earlier.lua"
    write_json(wake / "earlier.json", manifest)
    (wake / "earlier.lua").write_text("""
return {wake = function(now, _, _, _, _, _, _, _, screen, _, remote_delay)
    if remote_delay == 0 then return 7 end
    assert(screen == "desktop" and remote_delay > 0)
    return now % 2 == 0 and 3 or remote_delay + 1000
end}
""", encoding="utf-8")
    caption = view_pack(root, model["version"], "caption-cues", "unused", {"ready": message("Waiting")})
    manifest = json.loads((caption / "manifest.json").read_text())
    del manifest["views"]["window"]["replaces"]
    manifest["dependencies"] = {}
    write_json(caption / "manifest.json", manifest)
    shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/caption-cues/layout.lua", caption / "layout.lua")
    bad_timing = view_pack(root, model["version"], "bad-timing", "remote-phone")
    route_script = (pack / "src/ui/screens/ringback.lua").read_text()
    (bad_timing / "layout.lua").write_text(route_script.replace("return cursor + 1", "return cursor + 2"))
    phases = (base / model["views"]["remote-phone-phases"]["script"]).read_text(encoding="utf-8")
    for name, observation in (("phone-phase-edit", "speaking"), ("phone-phase-invalid", "invalid")):
        folder = view_pack(root, model["version"], name, "remote-phone")
        manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
        manifest["views"]["phases"] = {"script": "phases.lua", "replaces": "hacker-elite:remote-phone-phases"}
        write_json(folder / "manifest.json", manifest)
        (folder / "layout.lua").write_text(route_script, encoding="utf-8")
        (folder / "phases.lua").write_text(
            phases.replace('  return "other"', f'  if phase == "connecting" then return "{observation}" end\n  return "other"'),
            encoding="utf-8")
    variants = {
        'custom': 'return {answer=function(status)return status~=0 end}',
        'fresh': 'local n=0;return {answer=function(status)n=n+1;return n==1 end}',
        'error': 'return {answer=function(status)error("phone-private-marker") end}',
        'result': 'return {answer=function(status)return 1 end}',
        'host': 'return {answer=function(status)return host.random(0,1)==0 end}',
        'budget': 'return {answer=function(status)while true do end end}',
    }
    for name in ['feature','schema','arguments','signature','extra','no-gameplay']:
        variants[name] = variants['custom']
    for name, source in variants.items():
        folder=root/name; m=gameplay_pack(folder)
        m['id']='org.example.phone.'+name
        m['dependencies']={'hacker-elite':model['version']}
        if name!='feature': m['requires'].append('voice-phone-v1')
        if name=='no-gameplay': m['requires'].remove('behaviors-v1')
        d=copy.deepcopy(model['behaviors']['world.voice-phone']);d['script']='scripts/flow.lua'
        if name=='schema': d['state_schema']=1
        if name=='arguments': d['exports']['answer']['arguments']=[]
        if name=='signature': d['exports']['answer']['result']='integer'
        if name=='extra': d['exports']['extra']=d['exports']['answer']
        m['behaviors']={'phone':d};m['replacements']={'hacker-elite:world.voice-phone':'phone'}
        write_json(folder/'manifest.json',m);(folder/'scripts/flow.lua').write_text(source)
    for name, values in {
        'text': {'ringing':'\nCalling é...', 'connected':'\n\nAnswered\nVoice channel open\n'},
        'bad-text': {'lost':'\U0010ffff'},
    }.items():
        folder=root/name;m=gameplay_pack(folder);m['id']='org.example.phone.'+name
        m['dependencies']={'hacker-elite':model['version']};m['requires'].append('translations-v1')
        messages={'remote.phone.'+k:message(v) for k,v in values.items()}
        m['translations']=[{'namespace':'hacker-elite','locale':'en','path':'locales/override.json','replaces':list(messages)}]
        write_json(folder/'locales/override.json',{'format_version':1,'locale':'en','messages':messages})
        write_json(folder/'manifest.json',m)


if __name__=='__main__':
    binary,data,base=(Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite voice phone ') as directory:
        root=Path(directory);fixtures(root,base);packs(root,base)
        tests = Path(__file__).resolve().parent
        command = [binary, root, data, base, tests / "fixtures/calendar-fallback.ttf", tests / "lua/scenarios/phone.lua"]
        if "--case" in sys.argv:
            command.append(sys.argv[sys.argv.index("--case") + 1])
        result = subprocess.run(command, capture_output=True, text=True, timeout=150)
        print(result.stdout, end="")
        assert "phone-private-marker" not in result.stdout + result.stderr
        assert result.returncode == 0, (result.returncode, result.stderr)
        if "--capture" in sys.argv:
            out = Path(sys.argv[sys.argv.index("--capture") + 1])
            out.mkdir(parents=True, exist_ok=True)
            for path in root.glob("*.bmp"):
                shutil.copyfile(path, out / path.name)
