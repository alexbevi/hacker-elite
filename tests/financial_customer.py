# SPDX-License-Identifier: GPL-3.0-or-later
"""Customer bank UI through Desktop, with selected names/permissions and restart."""
import copy
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from public_service_entry import prepare as public_assets
from tiff_probe import tiff


def fixtures(root, base):
    public_assets(root, base)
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
    # The two-person page fixture does not populate every bank for mission generation.
    folder=root/'no-offers'
    pack=gameplay_pack(folder);pack['dependencies']={'org.hackerelite.base':model['version']}
    pack['id']='org.example.customer-offers'
    pack['requires'].append('mission-generation-v15')
    d=copy.deepcopy(model['behaviors']['missions.generate']);d['script']='scripts/flow.lua'
    pack['behaviors']={'generation':d}
    pack['replacements']={'org.hackerelite.base:missions.generate':'generation'}
    (folder/'scripts/flow.lua').write_text('return {file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function() return "declined" end,initialize=function() return nil end, generate=function() return nil end, next_deadline=function(date) return date+3600 end}')
    write_json(folder/'manifest.json',pack)
    rule='''return {initialize=function(n,initial)
host.world();host.reference_current()
local t="org.hackerelite.base:world.population.identity"
host.company("Lua Finance","","lua-bank",3,2,-1,7,false)
host.computer("lua-bank","Lua Customer Bank","Lua Finance",t,t,20,30,true,1,true,8,5,9,100,true,true)
host.system("lua-bank",4,2,true);host.financial_bank("lua-bank",999)
host.financial_account("lua-bank",7,50,"lua-secret",3,-200,3000)
host.financial_person(7,-4,0);return nil end}'''
    for name in ['custom','deny','limited','allow','bad-menu','bad-account',
                 'statement-only','statement-denied','bad-statement','current','named']:
        folder=root/name
        pack=gameplay_pack(folder);pack['dependencies']={'org.hackerelite.base':model['version']}
        pack['requires'].append('financial-world-v1')
        d=copy.deepcopy(model['behaviors']['world.financial']);d['script']='scripts/financial.lua'
        pack['behaviors']={'financial':d};pack['replacements']={'org.hackerelite.base:world.financial':'financial'}
        source=rule.replace('"lua-secret",3,','"lua-secret",11,') if name in ['limited','allow'] else rule
        (folder/'scripts/financial.lua').write_text(source)
        if name in ['deny','allow','statement-only','statement-denied']:
            pack['requires'].append('world-authentication-v10')
            d=copy.deepcopy(model['behaviors']['world.authentication']);d['script']='scripts/authentication.lua'
            pack['behaviors']['authentication']=d;pack['replacements']['org.hackerelite.base:world.authentication']='authentication'
            body={'deny':'if operation=="bank.account.read" then return false end',
                  'allow':'if operation=="bank.account.read" or operation=="bank.account.manage" or operation=="bank.statement.read" then return true end',
                  'statement-only':'if operation=="bank.account.read" then return false end',
                  'statement-denied':'if operation=="bank.statement.read" then return false end'}[name]
            source=(base/'scripts/world_authentication.lua').read_text().replace('local threshold\n',body+'\n        local threshold\n')
            (folder/'scripts/authentication.lua').write_text(source)
        if name.startswith('bad-'):
            key={'bad-menu':'desktop.bank.menu.subtitle','bad-account':'desktop.bank.account.subtitle',
                 'bad-statement':'remote.logs.statement.subtitle'}[name]
            pack['requires'].append('translations-v1')
            pack['translations']=[{'namespace':'org.hackerelite.base','locale':'en',
                                   'path':'locales/base-en.json','replaces':[key]}]
            write_json(folder/'locales/base-en.json',{'format_version':1,'locale':'en','messages':{key:message('\U0010ffff')}})
        if name=='current':
            key='software.market.charge.description'
            pack['requires'].append('translations-v1')
            pack['translations']=[{'namespace':'org.hackerelite.base','locale':'en',
                                   'path':'locales/base-en.json','replaces':[key]}]
            write_json(folder/'locales/base-en.json',{'format_version':1,'locale':'en',
                'messages':{key:'Saved purchase é'}})
        write_json(folder/'manifest.json',pack)


if __name__=='__main__':
    binary,data,base=[Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite customer ') as directory:
        root=Path(directory);fixtures(root,base)
        environment=os.environ.copy()
        if '--trace-logging' in sys.argv:environment['HE_BANK_TRACE']='1'
        if '--scenario' in sys.argv:
            scenario=sys.argv[sys.argv.index('--scenario')+1]
            assert scenario in ('default','custom','deny','limited','allow','bad-menu','bad-account',
                                'statement-only','statement-denied','bad-statement','current','named')
            environment['HE_BANK_SCENARIO']=scenario
        if '--retail' in sys.argv:
            environment['HE_BANK_RETAIL']=str(Path(sys.argv[sys.argv.index('--retail')+1]).resolve(strict=True))
        if '--capture' in sys.argv:
            capture=Path(sys.argv[sys.argv.index('--capture')+1]).resolve();capture.mkdir(parents=True,exist_ok=True);environment['HE_BANK_CAPTURE']=str(capture)
        command=[str(binary),str(root),str(data),str(base),str(Path(__file__).parent/'fixtures/calendar-fallback.ttf')]
        phases=[[],['restart']] if environment.get('HE_BANK_SCENARIO','default') in ('default','custom','named') else [[]]
        for suffix in phases:
            before={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for home in root.glob('*-profiles') for p in home.glob('*') if p.is_file()}
            result=subprocess.run([*command,*suffix],env=environment,capture_output=True,text=True,timeout=240)
            print(result.stdout,end='',flush=True)
            assert 'customer-private-key' not in result.stdout+result.stderr
            assert result.returncode==0,result.stderr
            if suffix:assert before=={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for home in root.glob('*-profiles') for p in home.glob('*') if p.is_file()},'Customer UI wrote saved profiles'
