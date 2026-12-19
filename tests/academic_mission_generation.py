# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent academic selection/arithmetic/text vectors and custom generation."""
from fractions import Fraction as F
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from mission_generation import binary32


SUBJECTS = ['Computing', 'Physics', 'Electrical Engineering', 'Mechanical Engineering',
            'Software Engineering', 'Systems Engineering', 'Management',
            'Artificial Intelligence', 'Philosophy', 'Media studies']
QUALIFICATIONS = ['Diploma in Computing', 'IEEE Accreditation', 'Certified systems engineer',
                  'Btec in IT', 'Registered Uplink Agent']
DESCRIPTIONS = ['Generate a University Degree for a friend', "Improve our associates' academic standing",
                'Help us prove a fellow employee is over-rated', 'Qualifications required for wealthy professional']
REASONS = ['We really need this qualification', 'This qualification will be very useful to us',
           'We really dont like the target', 'This qualification is needed to gain entry']


def expected(case, date, selected_records=None):
    state, offers, next_id = case['seed'], [], 2

    def draw(low, high):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return low + ((state * 0xDEADBF03) & 0xffffffff) % (high - low + 1)

    def scaled(bound):
        return (draw(0, 0x7fffffff) * bound) >> 31

    def normal(mean, variation):
        total = F(0)
        for _ in range(12):
            last = total + F(draw(0, 0x7fffffff), 1 << 31)
            total = binary32(last)
        return max(mean-variation, min(mean+variation, mean + F(variation, 3)*(last-6)))

    weights = {1: [40,40,5,15], 3: [15,15,10,60], 10: [0,0,0,0,30,0,30,10,0,30]}[case['rank']]
    for _ in range(1 if case['live'] else 20):
        value = draw(0,0x7fffffff)*100 // (1 << 31)
        total, kind = 0, 0
        for kind, weight in enumerate(weights,1):
            total += weight
            if value < total:
                break
        draw(1,1)  # The one ordinary employer still consumes a draw.
        if kind in [1,2]:
            draw(0,1)
            draw(0,0)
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
        raw_difficulty = int(normal(3 + family, 2))
        if family != 0 or not case.get('role', True):
            continue
        difficulty = max(3, raw_difficulty)
        payment = int(binary32(normal(difficulty*1000, binary32(F(difficulty*1000)*F(0.3)))))
        acceptance = min(10,difficulty+scaled(2))
        payment = int(F(payment,100))*100
        subtype = scaled(4)
        qualification = QUALIFICATIONS[scaled(5)] if subtype == 3 else None
        field = 'Other' if subtype == 3 else 'University'
        matches = []
        for record in case['records']:
            if field not in record:
                continue
            value = record[field]
            match = [value == 'None', value != 'None' and '1' not in value,
                     value != 'None' and '1' in value, qualification not in value if qualification else False][subtype]
            if match:
                matches.append(record)
        if not matches:
            continue
        person = matches[scaled(len(matches))]['Name']
        if selected_records is not None:
            selected_records.append(person)
        if person == 'Agent':
            continue
        first, second = [('','1'),('1','1'),('3','3'),(qualification,qualification)][subtype]
        if subtype == 0:
            first = SUBJECTS[scaled(10)]
        created = date-scaled(96)*3600-scaled(60)*60
        if case['live']:
            created = date
        request = [f'Provide this person with the following University Degree:\nUNIVERSITY DEGREE :\n   SUBJECT : {first}\n   CLASS   : 1\n',
                   'This person requires a first class degree.\n',
                   'We feel this person scored slightly too highly at his degree.Give him a 3rd class replacement.\n',
                   f"This individual urgently requires a \n'{qualification}' Qualification adding to his record."][subtype]
        details = ('Gain access to the Lua Academy é:\nTARGET COMPUTER DATA :\n   LOCATION: Lua Academy é\n'
                   '   IP      : 10.20.30.41\n\n\n' + request + '\nTARGET INDIVIDUAL :\n   NAME    : ' + person +
                   '\n\n\nSend a notice of completion to\ninternal@Fixture Company.net\n\nEND')
        rank = ['Unregistered','Registered','Beginner','Novice','Confident','Intermediate','Skilled'][acceptance]
        public = (f'Payment for this job is {payment} credits.\nThis job has been assigned an Uplink difficulty of {difficulty}.\n'
                  f'An UplinkRating of {rank} or above will be sufficient for automatic acceptance.\n\n')
        offers.append({'id':next_id,'payment':payment,'maximum':int(F(payment)*F(1.1)),
            'difficulty':difficulty,'minimum':min(10,difficulty),'accept':acceptance,'date':created,
            'record':person,'field':field,'first':first,'second':second,'contact':'internal@Fixture Company.net',
            'target':'10.20.30.41','employer':'Fixture Company','description':DESCRIPTIONS[subtype],
            'details':details,'public':public,'money':REASONS[subtype],'target_info':"He's just a friend of ours."})
        next_id += 1
    offers.sort(key=lambda offer:-offer['date'])
    return {'seed':state,'next':next_id,'offers':offers}


def fixtures(root, base):
    manifest = json.loads((base/'manifest.json').read_text())
    source = '''local function generate(date)
  host.random(0,99)
  local id = host.record_offer(1,host.academic_computer(),"Zoë Person","Other","Lua qualification","",
    7,777,0,0,date,"org.hackerelite.base:world.company.name","org.example.academic-generation:description",
    "org.example.academic-generation:public","org.example.academic-generation:details")
  host.offer_text(id,"employer","company",host.company_name(1))
  host.offer_text(id,"details","person","Zoë Person")
  host.offer_contact(id,999,"org.example.academic-generation:money","org.hackerelite.base:missions.academic.target.friend","")
  return nil
end
return {file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function() return "declined" end,initialize=generate,generate=generate,next_deadline=function(date,initial) return initial and date or date+300 end}
'''
    variants = {
        'custom':source,
        'module':'host.academic_computer()\n'+source,
        'late':source.replace('  return nil','  error("after record and terms")'),
        'duplicate':source.replace('  return nil','  host.offer_contact(id,888,"","",""); return nil'),
        'foreign':source.replace('host.offer_contact(id,','host.offer_contact(1,'),
        'long-record':source.replace('"Other","Lua qualification"','"Other","'+('X'*64)+'"'),
        'bad-date':source.replace('7,777,0,0,date,','7,777,0,0,0,'),
        'bad-target':source.replace('host.record_offer(1,host.academic_computer(),','host.record_offer(1,0,'),
        'bad-index':source.replace('  return nil','  host.record_has(2,999,"Name"); return nil'),
        'missing-field':source.replace('  return nil','  host.record_value(2,1,"University"); return nil'),
        'long-query':source.replace('  return nil','  host.contains(string.rep("X",32769),"X"); return nil'),
        'bad-person':source.replace('  return nil','  host.person_known(""); return nil'),
        'overflow':source.replace('host.offer_contact(id,999,','host.offer_contact(id,2147483648,'),
        'bad-catalog':source.replace(':description"',':absent"'),
        'cadence-host':source.replace('return initial and date or date+300','host.record_count(2); return initial and date or date+300'),
        'old-feature':source,
    }
    for name, script in variants.items():
        folder=root/name
        (folder/'scripts').mkdir(parents=True)
        (folder/'locales').mkdir()
        (folder/'scripts/generate.lua').write_text(script)
        behavior=copy.deepcopy(manifest['behaviors']['missions.generate'])
        behavior['script']='scripts/generate.lua'
        custom={'format_version':1,'id':'org.example.academic-generation','version':'1.0.0',
            'title':'Changed academic offers','requires':['catalogs-v1','messageformat-v1','behaviors-v1',
            'mission-generation-v6' if name=='old-feature' else 'mission-generation-v15'],
            'default_locale':'en','catalogs':{'en':'locales/en.json'},'dependencies':{'org.hackerelite.base':manifest['version']},
            'script_api':1,'lua':'5.5','behaviors':{'generate':behavior},
            'replacements':{'org.hackerelite.base:missions.generate':'generate'},
            'provenance':{'author':'Hacker Elite contributors','license':'GPL-3.0-or-later','source':'Synthetic academic generation contract.'}}
        (folder/'manifest.json').write_text(json.dumps(custom))
        (folder/'locales/en.json').write_text(json.dumps({'format_version':1,'locale':'en','messages':{
            'description':'Lua record job','public':'Lua offer','money':'Lua terms',
            'details':{'format':'icu-mf1','text':'{person}, contact {contact}.','arguments':{'person':'string','contact':'string'}}}}))


if __name__ == '__main__':
    binary,data,base = (Path(p).resolve() for p in sys.argv[1:4])
    mixed = [{'Name':'Zoë Person','University':'None','Other':'None'},
             {'Name':'Class Two','University':'Physics, Class 2','Other':'None'},
             {'Name':'Class One','University':'Computing, Class 1','Other':'Registered Uplink Agent'},
             {'Name':'Agent','University':'Computer Science, Class 1','Other':'Registered Uplink Agent'},
             {'Name':'Lower None','University':'none','Other':'IEEE Accreditation'},
             {'Name':'Digit Eleven','University':'Version 11','Other':''},
             {'Name':'Empty Field','University':'','Other':'None'},
             {'Name':'Missing Field','Other':'None'},
             {'Name':'Zoë Person','University':'Physics, Class 2','Other':'Registered Uplink Agent'}]
    with tempfile.TemporaryDirectory(prefix='hacker élite academic offers ') as temporary:
        root=Path(temporary)
        fixtures(root,base)
        cases=[]
        for records in [mixed, [], [{'Name':'Agent','University':'None','Other':'None'}],
                        [{'Name':'Zoë Person','University':'X'*32768,'Other':'X'*32768}]]:
            for live in [False,True]:
                for seed in range(1,25):
                    cases.append({'seed':seed,'rank':3,'live':live,'records':records})
        for rank in [1,10]:
            for seed in range(1,13):
                cases.append({'seed':seed,'rank':rank,'live':False,'records':mixed})
        cases.append({'seed':26,'rank':3,'live':False,'records':mixed})  # Artificial Intelligence degree.
        cases.append({'seed':12345,'rank':3,'live':False,'records':mixed,'role':False})
        cases.append({'seed':3,'rank':3,'live':True,'records':mixed,'role':False})
        (root/'cases.json').write_text(json.dumps(cases))
        scheduled_case = {'seed': 13944, 'rank': 3, 'live': True, 'records': [
            {'Name': 'Agent', 'Other': 'X'}, {'Name': 'Synthetic Record', 'Other': 'X'}]}
        (root / 'scheduled-case.json').write_text(json.dumps(scheduled_case))
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=220)
        assert result.returncode == 0,result.stderr
        vectors=[json.loads(line) for line in result.stdout.splitlines()]
        scheduled, = [vector for vector in vectors if vector.get('scheduled')]
        vectors = [vector for vector in vectors if not vector.get('scheduled')]
        selected_records = []
        first = expected(scheduled_case, scheduled['date'], selected_records)
        assert selected_records == ['Agent']
        assert first == {'seed': 2891740189, 'next': 2, 'offers': []}
        second = expected(dict(scheduled_case, seed=first['seed']), scheduled['date'])
        assert second['seed'] == 884131600 and second['next'] == 3
        offer, = second['offers']
        assert (offer['record'], offer['payment'], offer['id'], offer['minimum'], offer['accept']) == (
            'Synthetic Record', 3300, 2, 3, 4)
        assert scheduled['result'] == second, scheduled
        assert len(vectors)==len(cases)
        for case,vector in zip(cases,vectors):
            wanted=expected(case,vector['date'])
            assert vector['result']==wanted, (case['seed'],case['rank'],case['live'],vector['result'],wanted)
        offers=[o for vector in vectors for o in vector['result']['offers']]
        assert {o['description'] for o in offers}==set(DESCRIPTIONS)
        assert {o['first'] for o in offers if o['field']=='Other'}==set(QUALIFICATIONS)
        assert {o['first'] for o in offers if o['description']==DESCRIPTIONS[0]}==set(SUBJECTS)
        assert any(o['record']=='Lower None' for o in offers)
        assert any(o['record']=='Digit Eleven' for o in offers)
        assert any(o['record']=='Empty Field' for o in offers)
        print(f'{len(cases)} default initial/live/empty/player/maximum-field/unknown-role vectors, all subtypes and name pools, custom data/terms, scoped errors and rollback passed')
