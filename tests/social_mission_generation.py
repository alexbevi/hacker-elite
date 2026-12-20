# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent social subtype/filter/arithmetic/text and selected-provider checks."""
from fractions import Fraction as F
from pathlib import Path
import json
import subprocess
import sys
import tempfile

from academic_mission_generation import fixtures as academic_fixtures
from mission_generation import binary32

DESCRIPTIONS = ['Falsify a Social Security document', 'Create part of a new identity']
REQUESTS = ["The man below is living too easily.  Change his Personal Status to read 'Deceased'.\n",
            "The man below recently passed away and we wish to use his identity ourselves. Change his Personal Status to 'Employed'.\n"]


def expected(case, date):
    seed, offers, next_id = case['seed'], [], 2

    def draw(low, high):
        nonlocal seed
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
        return low + ((seed * 0xDEADBF03) & 0xffffffff) % (high-low+1)

    def scaled(bound):
        return (draw(0, 0x7fffffff) * bound) >> 31

    def normal(mean, variation):
        total = F(0)
        for _ in range(12):
            last = total + F(draw(0,0x7fffffff),1 << 31)
            total = binary32(last)
        return max(mean-variation,min(mean+variation,mean+F(variation,3)*(last-6)))

    weights = {1:[40,40,5,15],3:[15,15,10,60],10:[0,0,0,0,30,0,30,10,0,30]}[case['rank']]
    for _ in range(1 if case['live'] else 20):
        value = draw(0,0x7fffffff)*100 // (1 << 31)
        total = 0
        for kind,weight in enumerate(weights,1):
            total += weight
            if value < total: break
        draw(1,1)
        if kind in [1,2]:
            draw(0, 1)
            draw(0, 0)  # Both families select the sole computer owned by the employer.
            continue
        if kind == 8:
            draw(0, 0)  # The high-rank fixture has one mainframe.
            for _ in range(24):  # Difficulty and payment each consume twelve draws.
                draw(0, 0x7fffffff)
            draw(0, 2)
            draw(0, 95)
            draw(0, 59)
            next_id += 1
            continue
        if kind != 4:
            continue
        family = scaled(3)
        raw_difficulty = int(normal(3 + family, 2))
        if family != 1 or not case.get('role', True) or not case.get('known', True):
            continue
        difficulty = max(4, raw_difficulty)
        mean,variation = (4800,F(1440)) if raw_difficulty < 4 else (difficulty*1200,binary32(F(difficulty*1200)*F(0.3)))
        payment = int(binary32(normal(mean,variation)))
        acceptance = min(10,difficulty+scaled(2))
        payment = int(F(payment,100))*100
        subtype = scaled(2)
        matches = [r for r in case['records'] if 'Personal Status' in r and
                   ((subtype == 0 and r['Personal Status'] != 'Deceased') or
                    (subtype == 1 and r['Personal Status'] == 'Deceased'))]
        if not matches: continue
        person = matches[scaled(len(matches))]['Name']
        if person == 'Agent': continue
        created = date-scaled(96)*3600-scaled(60)*60
        if case['live']: created = date
        status = ['Deceased','Employed'][subtype]
        rank = ['Unregistered','Registered','Beginner','Novice','Confident','Intermediate','Skilled','Experienced'][acceptance]
        public = (f'Payment for this job is {payment} credits.\nThis job has been assigned an Uplink difficulty of {difficulty}.\n'
                  f'An UplinkRating of {rank} or above will be sufficient for automatic acceptance.\n\n')
        details = ('Break into the International Social Security Database:\nTARGET COMPUTER DATA :\n'
                   '   LOCATION: Lua Social Store é\n   IP      : 10.20.30.41\n\n\n'+REQUESTS[subtype]+
                   '\nTARGET INDIVIDUAL :\n   NAME    : '+person+'\n\n\nSend a notice of completion to\ninternal@Fixture Company.net\n\nEND')
        offers.append({'id':next_id,'payment':payment,'maximum':int(F(payment)*F(1.1)),
                       'difficulty':difficulty,'minimum':min(10,difficulty),'accept':acceptance,'date':created,
                       'record':person,'field':'Personal Status','first':status,'second':status,
                       'contact':'internal@Fixture Company.net','target':'10.20.30.41','employer':'Fixture Company',
                       'description':DESCRIPTIONS[subtype],'details':details,'public':public,
                       'money':'We need to use the Social Security record very soon',
                       'target_info':"You wouldn't recognise the name.",'security':'You will need to bypass the Proxy server.'})
        next_id += 1
    offers.sort(key=lambda offer:-offer['date'])
    return {'seed':seed,'next':next_id,'offers':offers}


def fixtures(root, base):
    academic_fixtures(root,base)
    for p in root.rglob('*'):
        if p.suffix not in ['.lua','.json']: continue
        text = p.read_text().replace('org.example.academic-generation','org.example.social-generation')
        text = text.replace('host.academic_computer()','host.social_security_computer()')
        text = text.replace('"Other",','"Personal Status",').replace('Lua qualification','Lua status')
        text = text.replace('"org.hackerelite.base:missions.academic.target.friend","")',
                            '"org.hackerelite.base:missions.social-security.target","org.hackerelite.base:missions.social-security.security")')
        text = text.replace('host.record_count(2); return','host.social_security_computer(); return')
        p.write_text(text)


if __name__ == '__main__':
    binary,data,base = (Path(p).resolve() for p in sys.argv[1:4])
    mixed = [{'Name':'Zoë Person','Personal Status':'Employed'}, {'Name':'Dead Person','Personal Status':'Deceased'},
             {'Name':'Agent','Personal Status':'Deceased'}, {'Name':'Lower deceased','Personal Status':'deceased'},
             {'Name':'Empty Status','Personal Status':''}, {'Name':'Missing Status'},
             {'Name':'Zoë Person','Personal Status':'Deceased'}]
    with tempfile.TemporaryDirectory(prefix='hacker élite social offers ') as temporary:
        root=Path(temporary);fixtures(root,base)
        cases=[{'seed':5,'rank':3,'live':True,'verify_expiry':True,
                'records':[{'Name':'Expiry Person','Personal Status':'Employed'}]}]
        pinned = expected(cases[0], 0)['offers']
        assert len(pinned) == 1
        assert (pinned[0]['record'], pinned[0]['field'], pinned[0]['first'], pinned[0]['second']) == (
            'Expiry Person', 'Personal Status', 'Deceased', 'Deceased')
        assert (pinned[0]['payment'], pinned[0]['maximum'], pinned[0]['difficulty'],
                pinned[0]['minimum'], pinned[0]['accept']) == (4700, 5170, 4, 4, 5)
        for records in [mixed,[],[{'Name':'Agent','Personal Status':'Employed'}],
                        [{'Name':'Agent','Personal Status':'Deceased'}],
                        [{'Name':'Zoë Person','Personal Status':'X'*32768}]]:
            for live in [False,True]:
                for seed in range(1,33):cases.append({'seed':seed,'rank':3,'live':live,'records':records})
        for rank in [1,10]:
            for seed in range(1,17):cases.append({'seed':seed,'rank':rank,'live':False,'records':mixed})
        cases += [{'seed':12345,'rank':3,'live':False,'records':mixed,'role':False},
                  {'seed':12345,'rank':3,'live':False,'records':mixed,'known':False},
                  {'seed':5,'rank':3,'live':True,'records':mixed,'role':False}]
        (root/'cases.json').write_text(json.dumps(cases))
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=240)
        assert result.returncode==0,result.stderr
        vectors=[json.loads(line) for line in result.stdout.splitlines()]
        assert len(vectors)==len(cases)
        for case,vector in zip(cases,vectors):
            wanted=expected(case,vector['date'])
            assert vector['result']==wanted,(case['seed'],case['rank'],case['live'],vector['result'],wanted)
        offers=[o for v in vectors for o in v['result']['offers']]
        assert {o['description'] for o in offers}==set(DESCRIPTIONS)
        assert any(o['record']=='Lower deceased' for o in offers)
        assert any(o['record']=='Empty Status' for o in offers)
        assert not any(o['record'] in ['Agent','Missing Status'] for o in offers)
        print(f'{len(cases)} independent social vectors, both subtypes, bank-order filters, no rerolls, custom terms and rollback passed')
