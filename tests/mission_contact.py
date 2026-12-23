# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from gameplay_pack_fixture import behavior_script
from pathlib import Path
import subprocess
import sys
import tempfile


def draw(seed):
    state = seed ^ (seed >> 13)
    state ^= (state << 21) & 0xffffffff
    state ^= state >> 11
    return state, ((state * 0xDEADBF03) & 0x7fffffff) * 100 // (1 << 31)


def negotiation_rule(increase, advance="payment // 2", reply="hacker-elite:missions.contact.money.agreed"):
    return f"""
local function question(name)
    local payment = host.mission_integer("payment")
    if name == "more-money" then
        payment = payment + {increase}
        host.reply("{reply}")
        host.reply_integer("payment", payment)
        host.terms(payment, 0, true, false)
    elseif name == "half-upfront" then
        host.terms(payment, 1, true, true)
    elseif name == "agree" then
        assert(host.mission_integer("status") == 1)
        host.pay({advance}, "hacker-elite:mail.payment.description")
        return "agreed"
    else
        error("Unexpected test question")
    end
    return "answered"
end
return {{eligible = function() return "eligible" end, question = question}}
"""


def fixtures(root, base):
    native = behavior_script(base, 'missions.contact').read_text()
    custom = '''return {eligible=function() return "eligible" end,question=function(question)
host.terms(322,1,false,false)
host.reply("org.example.contact:changed");host.reply_integer("payment",322)
return "answered"
end}'''
    variants = {'custom':custom,'counter':custom.replace('return {','local count=321\nreturn {').replace('host.terms(322,','count=count+1\nhost.terms(count,'),
        'custom-agreement':custom.replace('question=function(question)', 'question=function(question) if question=="agree" then host.pay(17,"hacker-elite:mail.payment.description");return "agreed" end'),
        'late-error':custom.replace('return "answered"','error("negotiation-private-key")'),
        'module-host':'host.mission_integer("rank")\n'+native,
        'bad-outcome':custom.replace('"answered"','"invented"'),
        'bad-status':custom.replace('host.terms(322,1,','host.terms(322,3,'),
        'double-terms':custom.replace('return "answered"','host.terms(1,0,false,false);return "answered"'),
        'wrong-pay':custom.replace('return "answered"','host.pay(1,"hacker-elite:mail.payment.description");return "answered"'),
        'double-pay':custom.replace('return "answered"','host.pay(1,"hacker-elite:mail.payment.description");host.pay(1,"hacker-elite:mail.payment.description");return "agreed"'),
        'foreign-text':custom.replace('org.example.contact:changed','org.missing:changed'),
        'reply-limit':custom.replace('return "answered"','host.reply("hacker-elite:mail.payment.description");host.reply("hacker-elite:mail.payment.description");return "answered"'),
        'wrong-flow':custom.replace('"answered"','"agreed"'),
        'budget':custom.replace('return "answered"','while true do end'),
        'feature':native,'signature':native,'schema':native}
    model=json.loads((base/'manifest.json').read_text())
    for name,script in variants.items():
        folder=root/name;(folder/'scripts').mkdir(parents=True);(folder/'locales').mkdir()
        declaration=copy.deepcopy(model['behaviors']['missions.contact']);declaration['script']='scripts/contact.lua'
        requires=['catalogs-v1','messageformat-v1','behaviors-v1','mission-contact-v2']
        if name=='feature':requires.remove('mission-contact-v2')
        if name=='signature':declaration['exports']['question']['arguments']=[]
        if name=='schema':declaration['state_schema']=1
        manifest={'format_version':1,'id':'org.example.contact','version':'1.0.0','title':'Synthetic Contact rule',
            'requires':requires,'default_locale':'en','catalogs':{'en':'locales/en.json'},
            'dependencies':{'hacker-elite':model['version']},'script_api':1,'lua':'5.5',
            'behaviors':{'contact':declaration},'replacements':{'hacker-elite:missions.contact':'contact'},
            'provenance':{'author':'Hacker Elite contributors','license':'GPL-3.0-or-later','source':'Synthetic negotiation checks'}}
        (folder/'manifest.json').write_text(json.dumps(manifest));(folder/'scripts/contact.lua').write_text(script)
        (folder/'locales/en.json').write_text(json.dumps({'format_version':1,'locale':'en','messages':{'changed':{
            'format':'icu-mf1','text':'Changed {payment,number,::precision-integer group-off}','arguments':{'payment':'integer'}}}}))
    seeds={}
    for seed in range(1,10000):
        value=draw(seed)[1]
        if value in [0,10,11,30,31,60,61,90,91,99] and value not in seeds: seeds[value]=seed
    assert len(seeds)==10
    vectors=[]
    for question in [3,4,5]:
        ranks=[0,1,2,3,4,5] if question==3 else [0,1,3,6,7,10]
        for rank in ranks:
            for maximum,status in ([(0,0),(101,0),(111,0),(-17,0)] if question==3 else [(111,0),(111,1),(111,2)]):
                for seed in seeds.values():
                    threshold=(rank-3-1)*30+90 if question==3 else (rank-(7 if question==4 else 10))*10+100
                    next_seed,value=draw(seed) if 0<threshold<100 else (seed,None)
                    accepted=threshold>=100 or (value is not None and value<=threshold)
                    vectors.append({'question':question,'rank':rank,'seed':seed,'acceptance':1,'payment':101,
                        'status':status,'maximum':maximum,'expected_payment':maximum if question==3 and accepted and maximum not in [0,101] else 101,
                        'expected_status':(1 if question==4 else 2) if question!=3 and accepted else status,'expected_seed':next_seed})
    (root/'vectors.json').write_text(json.dumps(vectors))
    return len(vectors)


if __name__=='__main__':
    binary,data,base=(Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite negotiation ') as temporary:
        root=Path(temporary);count=fixtures(root,base);(root/'profiles').mkdir()
        for mode in ['prepare','resume']:
            before={p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in (root/'profiles').iterdir()}
            result=subprocess.run([str(binary),str(data),str(base),str(root),mode],capture_output=True,text=True,timeout=120)
            assert 'negotiation-private-key' not in result.stdout+result.stderr
            assert result.returncode==0,result.stderr
            if mode=='prepare':
                for marker in ['Contact eligibility evaluated candidate', 'outcome=criminal-refusal',
                               'Contact random candidate', 'Contact reply candidate',
                               'provider=org.example.contact', 'Contact question evaluation failed',
                               'Contact published', 'outcome=agreed', 'Contact publication rejected',
                               'Contact interrupted']:
                    assert marker in result.stderr,marker
            if mode=='resume':assert before=={p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in (root/'profiles').iterdir()}
            print(result.stdout,end='')
        print(f'{count} independent conditional probability/RNG vectors passed')
