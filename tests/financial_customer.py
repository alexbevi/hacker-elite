# SPDX-License-Identifier: GPL-3.0-or-later
"""Customer bank UI through Desktop, with selected names/permissions and restart."""
import copy
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack, no_offers
from public_service_entry import prepare as public_assets
from tiff_probe import tiff
from view_fixture import bank_navigation_pack, bank_scenario, reload_fixture


def bank_aliases(root, base, model):
    folder = root / "teller"
    manifest = json.loads((folder / "replacement.json").read_text())
    manifest["view_modules"] = {}

    def copy_module(name):
        if name in manifest["view_modules"]:
            return
        module = model["view_modules"][name]
        manifest["view_modules"][name] = module
        destination = folder / module["script"]
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / module["script"], destination)
        for dependency in module.get("imports", []):
            copy_module(dependency)

    menu = model["views"]["bank-menu"]
    entry = model["entry"]
    for name in menu["imports"] + entry["imports"]:
        copy_module(name)
    operations = {
        "bank.account-overview": "bank.preview-account",
        "bank.statement.read": "bank.preview-statement",
        "bank.payment": "bank.preview-payment",
        "bank.public-menu": "bank.preview-exit",
    }
    script = (base / menu["script"]).read_text(encoding="utf-8")
    for original, alias in operations.items():
        script = script.replace(f'"{original}"', f'"{alias}"')
    script = script.replace('  local operation = operations[target]',
                            '  local operation = action == "loans" and "bank.not-registered" or operations[target]')
    (folder / "src/ui/screens/alias_menu.lua").write_text(script, encoding="utf-8")
    manifest["views"]["teller"] = {
        "script": "src/ui/screens/alias_menu.lua", "imports": menu["imports"], "replaces": "hacker-elite:bank-menu",
    }

    app = folder / "src/app"
    app.mkdir(parents=True, exist_ok=True)
    source = (base / entry["script"]).read_text(encoding="utf-8")
    lookup = "local function route_for(operation)"
    aliases = """
routes["bank.preview-account"] = adapted(form("hacker-elite:bank-account", "other", nil, {F9 = "escape"}),
                                         "bank.account-overview")
routes["bank.preview-statement"] = adapted(list("hacker-elite:remote-logs", "logs", "other", {F9 = "escape"}),
                                           "bank.statement.read")
routes["bank.preview-payment"] = adapted(form("hacker-elite:bank-transfer", "other", nil, {F9 = "cancel"}),
                                         "bank.payment")
routes["bank.preview-exit"] = adapted(public_menu, "bank.public-menu")

"""
    assert lookup in source
    (app / "aliases.lua").write_text(source.replace(lookup, aliases + lookup), encoding="utf-8")
    manifest["views"]["routes"] = {
        "script": "src/app/aliases.lua", "imports": entry["imports"], "replaces": "hacker-elite:entry",
    }
    write_json(folder / "aliases.json", manifest)
    wrong = aliases.replace('"bank.account-overview")', '"bank.payment")', 1)
    (app / "wrong_adapter.lua").write_text(source.replace(lookup, wrong + lookup), encoding="utf-8")
    manifest["views"]["routes"]["script"] = "src/app/wrong_adapter.lua"
    write_json(folder / "wrong-adapter.json", manifest)


def fixtures(root, base):
    public_assets(root, base)
    bank_scenario(root)
    reload_fixture(root, "teller", routing=True)
    reload_fixture(root, "balance", routing=True)
    reload_fixture(root, "remit", routing=True)
    reload_fixture(root, "logbook", routing=True)
    (root/'graphics/software/log.tif').write_bytes(tiff(20,15,3,bytes([80,160,30])*20*15))
    (root / 'data').mkdir(exist_ok=True)
    (root / 'data/companya.txt').write_text('Alpha Beta Gamma Delta Epsilon Zeta Eta Theta Iota Kappa Lambda Mu Nu Xi Omicron Pi discarded\n')
    (root / 'data/companyb.txt').write_text('Net Systems Labs discarded\n')
    (root / 'data/wordlist.txt').write_text('alpha bravo charlie\n')
    for name, w, h in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15)]:
        (root / f'graphics/{name}.tif').write_bytes(tiff(w,h,3,bytes([30,60,90])*w*h))
    for suffix in ['', '_h', '_c']:
        (root / f'graphics/close{suffix}.tif').write_bytes(tiff(13,13,3,bytes([30,60,90])*169))
    model=json.loads((base/'manifest.json').read_text())
    no_offers(root, model)
    bank_aliases(root, base, model)
    teller = root / "teller"
    routing = json.loads((teller / "aliases.json").read_text())
    routing["views"]["input"] = {
        "script": "skip-bank-keys.lua", "replaces": "hacker-elite:desktop-remote-page-input",
    }
    source = (base / "src/app/desktop/remote_page_input.lua").read_text(encoding="utf-8")
    (teller / "skip-bank-keys.lua").write_text(source.replace(
        'local function route(adapter, event)\n',
        'local function route(adapter, event)\n  if adapter == "bank-menu" then return "" end\n',
    ), encoding="utf-8")
    write_json(teller / "routing-skip-keys.json", routing)
    bank_navigation_pack(root, model["version"], "redirect-account")
    for case, missing in (("repay-only", "borrowing"), ("borrow-only", "repayment")):
        folder = shutil.copytree(base, root / case)
        selected = copy.deepcopy(model)
        del selected["behaviors"]["bank.loan-" + missing]
        write_json(folder / "manifest.json", selected)
    rule='''return {initialize=function(n,initial)
host.world();host.reference_current()
local t="hacker-elite:world.population.identity"
host.company("Lua Finance","","lua-bank",3,2,-1,7,false)
host.computer("lua-bank","Lua Customer Bank","Lua Finance",t,t,20,30,true,1,true,8,5,9,100,true,true)
host.system("lua-bank",4,2,true);host.financial_bank("lua-bank",999)
host.financial_account("lua-bank",7,50,"lua-secret",3,-200,3000)
host.financial_person(7,-4,0);return nil end}'''
    for name in ['custom','deny','limited','allow','bad-menu','bad-account',
                 'statement-only','statement-denied','bad-statement','current','target-policy','named']:
        folder=root/name
        pack=gameplay_pack(folder);pack['dependencies']={'hacker-elite':model['version']}
        pack['requires'].append('financial-world-v1')
        d=copy.deepcopy(model['behaviors']['world.financial']);d['script']='scripts/financial.lua'
        pack['behaviors']={'financial':d};pack['replacements']={'hacker-elite:world.financial':'financial'}
        source=rule.replace('"lua-secret",3,','"lua-secret",11,') if name in ['limited','allow'] else rule
        (folder/'scripts/financial.lua').write_text(source)
        if name in ['deny','allow','statement-only','statement-denied']:
            pack['requires'].append('world-authentication-v10')
            d=copy.deepcopy(model['behaviors']['world.authentication']);d['script']='scripts/authentication.lua'
            pack['behaviors']['authentication']=d;pack['replacements']['hacker-elite:world.authentication']='authentication'
            body={'deny':'if operation=="bank.account.read" then return false end',
                  'allow':'if operation=="bank.account.read" or operation=="bank.account.manage" or operation=="bank.statement.read" then return true end',
                  'statement-only':'if operation=="bank.account.read" then return false end',
                  'statement-denied':'if operation=="bank.statement.read" then return false end'}[name]
            source=behavior_script(base, 'world.authentication').read_text().replace('local threshold\n',body+'\n        local threshold\n')
            (folder/'scripts/authentication.lua').write_text(source)
        if name.startswith('bad-'):
            key={'bad-menu':'desktop.bank.menu.subtitle','bad-account':'desktop.bank.account.subtitle',
                 'bad-statement':'remote.logs.statement.subtitle'}[name]
            pack['requires'].append('translations-v1')
            pack['translations']=[{'namespace':'hacker-elite','locale':'en',
                                   'path':'locales/base-en.json','replaces':[key]}]
            write_json(folder/'locales/base-en.json',{'format_version':1,'locale':'en','messages':{key:message('\U0010ffff')}})
        if name=='current':
            key='software.market.charge.description'
            pack['requires'].append('translations-v1')
            pack['translations']=[{'namespace':'hacker-elite','locale':'en',
                                   'path':'locales/base-en.json','replaces':[key]}]
            write_json(folder/'locales/base-en.json',{'format_version':1,'locale':'en',
                'messages':{key:'Saved purchase é'}})
        if name == "target-policy":
            target = "tasks.log-target"
            pack["requires"].append("log-target-task-v1")
            declaration = copy.deepcopy(model["behaviors"][target])
            declaration["script"] = "scripts/log_target.lua"
            pack["behaviors"]["log-target"] = declaration
            pack["replacements"][f"hacker-elite:{target}"] = "log-target"
            (folder / declaration["script"]).write_text(
                """return {choose = function(task, statement, editable)
    assert(task == "log-deleter" and statement and editable)
    return "keep"
end}
""",
                encoding="utf-8",
            )
        write_json(folder/'manifest.json',pack)


if __name__=='__main__':
    binary,data,base=[Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite customer ') as directory:
        root=Path(directory);fixtures(root,base)
        environment=os.environ.copy()
        if '--trace-logging' in sys.argv:environment['HE_BANK_TRACE']='1'
        if '--scenario' in sys.argv or '--case' in sys.argv:
            flag = '--case' if '--case' in sys.argv else '--scenario'
            scenario=sys.argv[sys.argv.index(flag)+1]
            assert scenario in ('default','custom','deny','limited','allow','bad-menu','bad-account',
                                'statement-only','statement-denied','bad-statement','current','target-policy','named','repay-only','borrow-only','redirect-account','aliases')
            environment['HE_BANK_SCENARIO']=scenario
        if '--retail' in sys.argv:
            environment['HE_BANK_RETAIL']=str(Path(sys.argv[sys.argv.index('--retail')+1]).resolve(strict=True))
        if '--capture' in sys.argv:
            capture=Path(sys.argv[sys.argv.index('--capture')+1]).resolve();capture.mkdir(parents=True,exist_ok=True)
        command=[str(binary),str(root),str(data),str(base),str(Path(__file__).parent/'fixtures/calendar-fallback.ttf')]
        phases=[[],['restart']] if environment.get('HE_BANK_SCENARIO','default') in ('default','custom','named') else [[]]
        for suffix in phases:
            before={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for home in root.glob('*-profiles') for p in home.glob('*') if p.is_file()}
            result=subprocess.run([*command,*suffix],env=environment,capture_output=True,text=True,timeout=240)
            print(result.stdout,end='',flush=True)
            assert 'customer-private-key' not in result.stdout+result.stderr
            assert result.returncode==0,result.stderr
            if suffix:assert before=={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for home in root.glob('*-profiles') for p in home.glob('*') if p.is_file()},'Customer UI wrote saved profiles'
        if '--capture' in sys.argv:
            for frame in root.glob('*.bmp'):
                shutil.copyfile(frame, capture / frame.name)
