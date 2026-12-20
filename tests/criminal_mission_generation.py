# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent criminal subtype/filter/RNG/arithmetic and selected-provider checks."""
from fractions import Fraction as F
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from mission_generation import binary32

DESCRIPTIONS = ['Help to discredit one of our rivals', 'Help to stop a hacker from ever working again',
                'Clear a criminal record']
REQUESTS = [
    'We need {person} discredited so that any future checks on his background will come up positive.\n'
    'Open his Criminal Record and give him a conviction for Robbery.',
    'We have suspected that {person} was guilty of hacking one of our systems for some time now, '
    'but have been unable to aquire sufficient proof.\n'
    'We wish to discredit him by giving him a computer related criminal record, preventing him from ever '
    'working in the industry again.\nOpen his Criminal Record and give him a new conviction for High tech fraud.',
    'One of our friends in the industry is having some trouble finding employment, due to his criminal '
    'record.  We would be grateful if you could remove all record of his criminal past \n\nTarget individual : {person}']
TARGETS = ["We wouldn't want to give his name out just yet.", 'A hacker who has attacked us before.',
           'Just a friend of ours who needs help.']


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
            last = total + F(draw(0, 0x7fffffff), 1 << 31)
            total = binary32(last)
        return max(mean-variation, min(mean+variation, mean+F(variation, 3)*(last-6)))

    weights = {1: [40,40,5,15], 3: [15,15,10,60], 10: [0,0,0,0,30,0,30,10,0,30]}[case['rank']]
    for _ in range(1 if case['live'] else 20):
        value = draw(0, 0x7fffffff)*100 // (1 << 31)
        total = 0
        for kind, weight in enumerate(weights, 1):
            total += weight
            if value < total:
                break
        draw(1, 1)
        if kind in [1, 2]:
            draw(0, 1)
            draw(0, 0)
            continue
        if kind == 8:
            draw(0, 0)
            for _ in range(24):
                draw(0, 0x7fffffff)
            draw(0, 2)
            draw(0, 95)
            draw(0, 59)
            next_id += 1
            continue
        if kind != 4:
            continue
        family = scaled(3)
        raw = int(normal(3 + family, 2))
        if family != 2 or not case.get('role', True) or not case.get('known', True):
            continue
        difficulty = max(5, raw)
        mean, variation = (7500, F(2250)) if raw < 5 else (difficulty*1500, binary32(F(difficulty*1500)*F(0.3)))
        payment = int(binary32(normal(mean, variation)))
        acceptance = min(10, difficulty+scaled(2))
        payment = int(F(payment, 100))*100
        subtype = scaled(3)
        matches = [r for r in case['records'] if 'Convictions' in r and
                   ((subtype < 2 and r['Convictions'] == 'None') or
                    (subtype == 2 and r['Convictions'] != 'None'))]
        if not matches:
            continue
        person = matches[scaled(len(matches))]['Name']
        if person == 'Agent':
            continue
        created = date-scaled(96)*3600-scaled(60)*60
        if case['live']:
            created = date
        conviction = ['Robbery', 'High tech fraud', 'None'][subtype]
        rank = ['Unregistered','Registered','Beginner','Novice','Confident','Intermediate','Skilled','Experienced'][acceptance]
        public = (f'Payment for this job is {payment} credits.\nThis job has been assigned an Uplink difficulty of {difficulty}.\n'
                  f'An UplinkRating of {rank} or above will be sufficient for automatic acceptance.\n\n')
        details = ('Break into the Global Criminal Database:\nTARGET COMPUTER DATA :\n'
                   '   LOCATION: Lua Criminal Store é\n   IP      : 10.20.30.41\n\n\n'+
                   REQUESTS[subtype].format(person=person)+'\nSend a notice of completion to\ninternal@Fixture Company.net\n\nEND')
        offers.append({'id': next_id, 'payment': payment, 'maximum': int(F(payment)*F(1.1)),
            'difficulty': difficulty, 'minimum': min(10, difficulty), 'accept': acceptance, 'date': created,
            'record': person, 'field': 'Convictions', 'first': conviction, 'second': conviction,
            'contact': 'internal@Fixture Company.net', 'target': '10.20.30.41', 'employer': 'Fixture Company',
            'description': DESCRIPTIONS[subtype], 'details': details, 'public': public,
            'money': 'The police may come after you.' if subtype == 2 else 'The target may have friends.',
            'target_info': TARGETS[subtype], 'security': 'The GCD uses a Proxy security system.'})
        next_id += 1
    offers.sort(key=lambda offer: -offer['date'])
    return {'seed': seed, 'next': next_id, 'offers': offers}


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    source = '''local function generate(date)
  host.random(0,99)
  local target=host.criminal_computer()
  local id=host.record_offer(1,target,"Zoë Person","Convictions","Lua charge","",7,777,0,0,date,
    "org.hackerelite.base:world.company.name","org.example.criminal-generation:description",
    "org.example.criminal-generation:public","org.example.criminal-generation:details")
  host.offer_text(id,"employer","company",host.company_name(1))
  host.offer_text(id,"details","person","Zoë Person")
  host.offer_contact(id,999,"org.example.criminal-generation:money","org.hackerelite.base:missions.criminal.target.rival",
    "org.hackerelite.base:missions.criminal.security")
  return nil
end
return {file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function() return "declined" end,initialize=generate,generate=generate,next_deadline=function(date,initial)return initial and date or date+300 end}
'''
    for name, script in {
        'custom': source,
        'module': 'host.criminal_computer()\n'+source,
        'late': source.replace('  return nil', '  error("criminal-generation-private-marker")'),
        'cadence-host': source.replace('return initial and date or date+300',
                                       'host.criminal_computer();return initial and date or date+300'),
        'old-feature': source,
    }.items():
        folder = root/name
        m = gameplay_pack(folder)
        m['id'] = 'org.example.criminal-generation'
        m['dependencies'] = {'org.hackerelite.base': model['version']}
        m['requires'].append('mission-generation-v6' if name == 'old-feature' else 'mission-generation-v15')
        m['requires'].append('messageformat-v1')
        behavior = copy.deepcopy(model['behaviors']['missions.generate'])
        behavior['script'] = 'scripts/generate.lua'
        m['behaviors'] = {'generate': behavior}
        m['replacements'] = {'org.hackerelite.base:missions.generate': 'generate'}
        m['catalogs'] = {'en': 'locales/en.json'}
        write_json(folder/'manifest.json', m)
        (folder/'scripts/generate.lua').write_text(script)
        write_json(folder/'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'description': 'Lua record job', 'public': 'Lua offer', 'money': 'Lua terms',
            'details': {'format': 'icu-mf1', 'text': '{person}, contact {contact}.',
                        'arguments': {'person': 'string', 'contact': 'string'}}}})


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    mixed = [{'Name': 'Zoë Person', 'Convictions': 'None'}, {'Name': 'Dirty Person', 'Convictions': 'Robbery\n'},
             {'Name': 'Agent', 'Convictions': 'None'}, {'Name': 'Lower None', 'Convictions': 'none'},
             {'Name': 'Empty History', 'Convictions': ''}, {'Name': 'Missing History'},
             {'Name': 'Substring None', 'Convictions': 'None\nOther'}, {'Name': 'Zoë Person', 'Convictions': 'High tech fraud'}]
    with tempfile.TemporaryDirectory(prefix='hacker élite criminal offers ') as directory:
        root = Path(directory)
        fixtures(root, base)
        cases = [{'seed': 1, 'rank': 3, 'live': True, 'verify_lifecycle': True,
                  'records': [{'Name': 'Expiry Person', 'Convictions': 'None'}]}]
        pinned = expected(cases[0], 0)['offers']
        assert len(pinned) == 1
        offer = pinned[0]
        assert (offer['record'], offer['field'], offer['first'], offer['second']) == (
            'Expiry Person', 'Convictions', 'Robbery', 'Robbery')
        assert (offer['payment'], offer['maximum'], offer['difficulty'], offer['minimum'], offer['accept']) == (
            6700, 7370, 5, 5, 6)
        for records in [mixed, [], [{'Name': 'Agent', 'Convictions': 'None'}],
                        [{'Name': 'Agent', 'Convictions': 'Robbery'}],
                        [{'Name': 'Zoë Person', 'Convictions': 'X'*32768}]]:
            for live in [False, True]:
                for seed in range(1, 33):
                    cases.append({'seed': seed, 'rank': 3, 'live': live, 'records': records})
        for rank in [1, 10]:
            for seed in range(1, 17):
                cases.append({'seed': seed, 'rank': rank, 'live': False, 'records': mixed})
        cases += [{'seed': 12345, 'rank': 3, 'live': False, 'records': mixed, 'role': False},
                  {'seed': 12345, 'rank': 3, 'live': False, 'records': mixed, 'known': False},
                  {'seed': 1, 'rank': 3, 'live': True, 'records': mixed, 'role': False}]
        write_json(root/'cases.json', cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], capture_output=True, text=True, timeout=150)
        assert result.returncode == 0, result.stderr
        assert 'criminal-generation-private-marker' not in result.stdout+result.stderr
        vectors = [json.loads(line) for line in result.stdout.splitlines()]
        assert len(vectors) == len(cases)
        for case, vector in zip(cases, vectors):
            wanted = expected(case, vector['date'])
            assert vector['result'] == wanted, (case['seed'], case['rank'], case['live'], vector['result'], wanted)
        offers = [o for v in vectors for o in v['result']['offers']]
        assert {o['description'] for o in offers} == set(DESCRIPTIONS)
        assert any(o['record'] == 'Zoë Person' and o['first'] == 'High tech fraud' for o in offers)
        assert {'Lower None', 'Empty History', 'Substring None'} <= {o['record'] for o in offers}
        assert not any(o['record'] in ['Agent', 'Missing History'] for o in offers)
        print(f'{len(cases)} independent criminal vectors, three subtypes, bank-order filters, no rerolls, custom terms and rollback passed')
