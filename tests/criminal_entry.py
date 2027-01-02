# SPDX-License-Identifier: GPL-3.0-or-later
"""Criminal entry controls, staged publication, scoped drawing and restore."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import message, write_json
from desktop import fixtures
from effect_voices import wav
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import entry_fixture, reload_fixture, view_pack


def packs(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    pack = view_pack(root, model["version"], "records-route", "remote-records-route")
    manifest = json.loads((pack / "manifest.json").read_text())
    entry = model["entry"]
    modules = {key: model["view_modules"][key] for key in entry["imports"]}
    modules["base_entry"] = entry
    for module in modules.values():
        path = pack / module["script"]
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / module["script"], path)
    manifest["view_modules"] = modules
    manifest["views"]["entry"] = {"script": "entry.lua", "replaces": "hacker-elite:entry", "imports": ["base_entry"]}
    (pack / "layout.lua").write_text('''local function empty() return "" end
local function handle(site, requested)
    assert(site == "criminal" and requested == "")
    return "criminal.records.alternate"
end
return {open = empty, compose = empty, handle = handle}
''', encoding="utf-8")
    (pack / "entry.lua").write_text('''local base = (...).base_entry
local function canonical(operation)
    return operation == "criminal.records.alternate" and "criminal.records" or operation
end
return {
    open = function(operation)
        if operation == "criminal.records" then return "" end
        return base.open(canonical(operation))
    end,
    handle = function(operation, ...) return base.handle(canonical(operation), ...) end,
    compose = function(operation, ...) return base.compose(canonical(operation), ...) end,
}
''', encoding="utf-8")
    write_json(pack / "manifest.json", manifest)
    for name, target, method, route, fallback in [
            ("incompatible-child", "high-security-child", "userid", "criminal.cypher", "method"),
            ("alternate-child", "high-security-child", "cypher", "internal.cypher", "method"),
            ("incompatible-review", "high-security-entry", "review", "criminal.userid", '"challenges"'),
            ("incompatible-return", "authentication-return", "cypher", "criminal.userid", '"challenges"'),
            ("alternate-return", "authentication-return", "cypher", "mainframe.challenges", '"challenges"')]:
        pack = view_pack(root, model["version"], name, target)
        (pack / "layout.lua").write_text(f'''local function empty() return "" end
        local function handle(site, method)
            assert(site == "criminal")
            if method == "{method}" then return "{route}" end
            return site .. "." .. {fallback}
        end
        return {{open = empty, compose = empty, handle = handle}}
        ''', encoding="utf-8")
    for name, adapter in [("redirect-child", "cypher"), ("unavailable-child", "voice"), ("decline-child", "")]:
        pack = view_pack(root, model["version"], name, "high-security-child-route")
        (pack / "layout.lua").write_text(f"""
            local function empty() return "" end
            local function handle(site, requested, first, second, extra)
                assert(site == "criminal" and requested == "password")
                assert(first == "userid" and second == "cypher" and extra == nil)
                return "{adapter}"
            end
            return {{open = empty, compose = empty, handle = handle}}
        """, encoding="utf-8")
    for name, entry in [("hold-sign-in", ""), ("unavailable-sign-in", "criminal.userid")]:
        pack = view_pack(root, model["version"], name, "remote-welcome-sign-in")
        (pack / "layout.lua").write_text(f"""
            local function empty() return "" end
            local function handle(site, requested, review, direct, extra)
                assert(site == "criminal" and requested == "")
                assert(review == "challenges" and direct == "criminal.challenges" and extra == nil)
                return "{entry}"
            end
            return {{open = empty, compose = empty, handle = handle}}
        """, encoding="utf-8")
    high = behavior_script(base, 'world.high-security').read_text()
    for name in ['custom', 'bad-status', 'bad-menu', 'empty', 'voice', 'adjust', 'bad-adjust']:
        folder = root / name
        m = gameplay_pack(folder)
        m['id'] = 'org.example.entry.' + name
        m['dependencies'] = {'hacker-elite': model['version']}
        m['behaviors'], m['replacements'] = {}, {}
        m['requires'].append('high-security-v3')
        d = copy.deepcopy(model['behaviors']['world.high-security'])
        d['script'] = 'scripts/flow.lua'
        m['behaviors']['high'] = d
        m['replacements']['hacker-elite:world.high-security'] = 'high'
        source = high
        if name == 'custom':
            source = source.replace('return security ~= 10',
                'return kind=="password" and security==10 or kind=="cypher" and security~=10')
            source = source.replace('host.grant("Valid", security)', 'host.grant("Lua Verified", 2)')
        elif name in ('adjust', 'bad-adjust'):
            source = """
return {
  initialize = function()
    host.require("password", 10)
    host.require("cypher", 10)
    return nil
  end,
  review = function() return nil end,
  satisfied = function(kind, security) return security == 7 end,
  finish = function()
    host.level(0, 7)
    host.deny()
    return nil
  end,
}
"""
        elif name == 'bad-status':
            source = source.replace('satisfied = satisfied,',
                'satisfied = function(k,s) if k=="password" and s==4 then error("entry-private-marker") end return s~=10 end,')
        elif name == 'empty':
            source = source.replace('host.require("password", 10)', '').replace('host.require("cypher", 10)', '')
        elif name == 'voice':
            source = source.replace('host.require("password", 10)', 'host.require("password", 10);host.require("voice", 10)')
        (folder/'scripts/flow.lua').write_text(source)
        if name=='custom':
            m['requires'].append('world-authentication-v10')
            d=copy.deepcopy(model['behaviors']['world.authentication']);d['script']='scripts/auth.lua'
            m['behaviors']['auth']=d;m['replacements']['hacker-elite:world.authentication']='auth'
            (folder/'scripts/auth.lua').write_text(behavior_script(base, 'world.authentication').read_text().replace(
                '["records.read"]=10, ["logs.read"]=1','["records.read"]=10, ["logs.read"]=4'))
        messages = {'remote.criminal.high-security.granted':message('Ready é'),
                    'remote.criminal.high-security.denied':message('Pending')} if name=='custom' else {
                    'remote.criminal.menu.subtitle':message('\U0010ffff')} if name=='bad-menu' else {}
        if name == 'bad-adjust':
            messages = {'remote.criminal.high-security.granted': message('\U0010ffff')}
        if messages:
            m['requires'].append('translations-v1')
            m['translations']=[{'namespace':'hacker-elite','locale':'en','path':'locales/overrides.json','replaces':list(messages)}]
            write_json(folder/'locales/overrides.json',{'format_version':1,'locale':'en','messages':messages})
        write_json(folder/'manifest.json',m)


def entry_assets(root):
    for name,w,h,color in [('userid',220,120,[30,60,90]),('proceed',80,15,[20,40,60]),('proceed_h',80,15,[40,80,120]),
            ('proceed_c',80,15,[60,120,180]),('accessdenied',100,20,[180,0,0]),('accessgranted',100,20,[0,180,0]),
            ('menuscreenoption',16,16,[30,90,120]),('menuscreenoption_h',16,16,[40,120,180]),
            ('menuscreenoption_c',16,16,[60,150,200]),('close_h',13,13,[50,80,90]),('close_c',13,13,[60,90,100])]:
        (root/f'graphics/{name}.tif').write_bytes(tiff(w,h,3,bytes(color)*w*h))
    for name in ['login','done']: (root/f'sounds/{name}.wav').write_bytes(wav(b'\0\0'*22050,bits=16))


def scenarios(root, binary, data, base):
    tests = Path(__file__).resolve().parent
    entry_fixture(root, "signin")
    for name in ("shortcuts", "greeting", "checklist"):
        reload_fixture(root, name, routing=True)
    checklist = root / "checklist"
    invalid = json.loads((checklist / "routing.json").read_text())
    invalid["views"]["routes"]["script"] = "src/app/invalid.lua"
    write_json(checklist / "bad-source.json", invalid)

    command = [binary, root, data, base, tests / "fixtures/calendar-fallback.ttf",
               tests / "fixtures/view-packs", tests / "lua/scenarios/criminal_entry.lua"]
    if "--retail" in sys.argv:
        command.extend(["windows-linux", Path(sys.argv[sys.argv.index("--retail") + 1]).resolve(strict=True)])

    def run(*args):
        result = subprocess.run([*command, *args], cwd=root, capture_output=True, text=True, timeout=180)
        print(result.stdout, end="")
        for marker in ("scenario-private-key", "entry-private-marker"):
            assert marker not in result.stdout + result.stderr
        if result.returncode:
            raise RuntimeError(result.stderr)

    def saved():
        return {p: (p.read_bytes(), p.stat().st_mtime_ns)
                for folder in root.glob("*-profiles") for p in folder.rglob("*") if p.is_file()}

    selected = sys.argv[sys.argv.index("--case") + 1] if "--case" in sys.argv else None
    run(*(["--case", selected] if selected else []))
    before = saved()
    for name in ("default", "custom"):
        if not selected or selected == name:
            run("--resume", name)
            assert saved() == before, "Entry restore wrote storage"


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite criminal entry ") as temp:
        root = Path(temp)
        fixtures(root, base)
        packs(root, base)
        entry_assets(root)
        scenarios(root, binary, data, base)
        if "--capture" in sys.argv:
            out = Path(sys.argv[sys.argv.index("--capture") + 1])
            out.mkdir(parents=True, exist_ok=True)
            for path in root.glob("*.bmp"):
                shutil.copyfile(path, out / path.name)
