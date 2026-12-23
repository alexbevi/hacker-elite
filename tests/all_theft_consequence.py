# SPDX-License-Identifier: GPL-3.0-or-later
"""ALL theft news wording, metadata and shared completion-factory invariants."""
import copy
from fractions import Fraction
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

HEADLINES = {
    'SCIENTIFIC':'Gigaquads of scientific data copied by hacker',
    'CORPORATE':"No data is secure - GigaQuads stolen in 'impossible' hack",
    'CUSTOMER':'Personal customer data copied by hacker',
    'SOFTWARE':'Two years of software development - stolen',
}


def expected_news(case,date):
    company='Fixture Company'
    count=case.get('recent',0)
    if count==2:
        intro=('A computer hacker entered the Central File Server of '+company+
            ' today and copied a huge portion of computer data to an unknown location.  This incident comes less than a month after a similar incident where their central mainframe was compromised.')
    elif count==3:
        intro=(company+' are once again reviewing their security procedures after revealing that their central mainframe has been compromised for the third time in a month, with massive amounts of confidential data being transfered away.')
    elif count in [0,1]:
        intro=company+' discovered this morning that a massive quantity of computer data had been stolen from one of their Central Mainframes.'
    else:
        intro=(company+' have suffered yet another embarrassing security breach, today revealing that a massive quantity of private data was stolen from their central mainframe.  This system has been targetted repeatedly in recent times.')
    size=int(Fraction(case.get('total',123),10))*10
    category=case.get('category','SOFTWARE')
    data,response='',''
    if category=='SCIENTIFIC':
        data=('The stolen files contained data from a massive scientific research program, which '+company+
            ' had been working on for the past 3 years.\nAround '+str(size)+' Gigaquads of data was copied before the intruder disconnected.')
        response=company+' will undoubtedly try to discover the corporation behind this theft.'
    elif category=='CORPORATE':
        data=('It is believed around '+str(size)+' Gigaquads of confidential corporate data was stolen by this hacker, and it was probably copied to a temporary fileserver somewhere on the web.')
        response=company+' have said that they are considering all options to catch this hacker, and the corporation that paid him.'
    elif category=='CUSTOMER':
        data=("The computer system stored hundreds of GigaQuads of personal data on all of the corporation's customers.  This data is now in the public domain.  Over "+str(size)+' Gigaquads of data was stolen.')
        response=company+' tried to reassure the public today, and issued a statement saying they had brought in Federal Agents to try and find the corporation responsible.'
    elif category=='SOFTWARE':
        data=(company+' had been working on several advanced software products and this computer system was their primary file server.  Most of their proprietary source code has been copied - over '+str(size)+' Gigaquads of data, immediately compromising several of their planned security systems.')
        response='Federal Agents have been called in to help track down the Corporation and the hacker responsible.'
    return dict(date=date,type=4,data1='10.20.30.41',data2=' ',headline=HEADLINES.get(category,''),details=intro+'\n\n'+data+'\n\n'+response)


def draw(seed):
    seed^=seed>>13
    seed^=(seed<<21)&0xffffffff
    seed^=seed>>11
    return seed,((seed*0xDEADBF03)&0x7fffffff)*100//(1 << 31)


def fixtures(root,base):
    model=json.loads((base/'manifest.json').read_text())
    source=behavior_script(base, 'missions.generate').read_text()
    start,end=source.index('    file_completed=function'),source.index('    money_transferred=money_transferred')
    valid='return "declined"'
    bodies={
        'declined':valid,
        'custom-news':'host.theft_news("org.hackerelite.base:missions.theft.news.headline","org.hackerelite.base:missions.theft.news.headline");host.theft_news_argument("headline","category","CUSTOMER");host.theft_news_argument("details","category","SOFTWARE");return "declined"',
        'late':'local t=host.theft_source();host.theft_news("org.hackerelite.base:missions.theft.news.headline","org.hackerelite.base:missions.theft.news.headline");error("theft-consequence-private-marker")',
        'duplicate':'host.theft_news("x","x");host.theft_news("x","x");return "declined"',
        'argument-first':'host.theft_news_argument("headline","category","SOFTWARE");return "declined"',
        'duplicate-argument':'host.theft_news("x","x");host.theft_news_argument("headline","category","SOFTWARE");host.theft_news_argument("headline","category","SOFTWARE");return "declined"',
        'bad-field':'host.theft_news("x","x");host.theft_news_argument("body","category","SOFTWARE");return "declined"',
        'bad-catalog':'host.theft_news("org.hackerelite.base:missing","org.hackerelite.base:missing");return "declined"',
        'bad-size':'host.theft_news("x","x");host.theft_news_argument("headline","category",string.rep("x",32769));return "declined"',
        'forbidden':'host.hack_recent();return "declined"',
        'deletion-scope':'host.theft_total();return "declined"',
        'budget':'while true do end',
        'heap':'local x=string.rep("x",9000000);error(x)',
    }
    for name in [*bodies,'module','feature','factory-late']:
        folder=root/name
        manifest=gameplay_pack(folder)
        manifest['dependencies']={'org.hackerelite.base':model['version']}
        if name!='feature':manifest['requires'].append('mission-generation-v15')
        declaration=copy.deepcopy(model['behaviors']['missions.generate'])
        declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'rule':declaration}
        manifest['replacements']={'org.hackerelite.base:missions.generate':'rule'}
        write_json(folder/'manifest.json',manifest)
        edited=source[:start]+'    file_completed=function(date,hacker) '+bodies.get(name,valid)+' end,\n'+source[end:]
        if name=='factory-late':
            native=source[start:end]
            assert native.count('return "created"')==1
            edited=source[:start]+native.replace('return "created"','error("theft-consequence-private-marker")')+source[end:]
        if name=='module':edited='host.theft_source();'+edited
        (folder/'scripts/flow.lua').write_text(edited)


def cases():
    seed=next(s for s in range(1,100) if draw(s)[1]>29)
    values=[dict(category=category,recent=recent,seed=seed,save=(recent==0))
        for category in [*HEADLINES,'RESEARCH','Unknown','','scientific']
        for recent in [-2147483648,-2,0,1,2,3,4,2147483647]]
    values += [dict(category='SCIENTIFIC',total=total,seed=seed)
        for total in [-2147483648,-19,-9,-1,0,9,10,19,2147483647]]
    values += [dict(npc=False,distinct=distinct,save=True,seed=12345) for distinct in [False,True]]
    created=next(s for s in range(1,100) if draw(s)[1]<30)
    values += [dict(seed=created,save=True),dict(seed=seed,missing_link=True)]
    values += [dict(npc=False,seed=1,save=True,**{key:True}) for key in
        ['unknown','full','missing_source','missing_objective','empty_words','cancelled','cancel_after_news']]
    for name in ['late','duplicate','argument-first','duplicate-argument','bad-field','bad-catalog','bad-size',
                 'forbidden','module','budget','heap','factory-late']:
        values.append(dict(provider=name,npc=False))
    values += [dict(provider='deletion-scope',deletion=True),
               dict(provider='declined',unknown=True,missing_source=True,missing_link=True),
               dict(provider='custom-news',save=True),dict(provider='feature')]
    return values


if __name__=='__main__':
    binary,data,base=(Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite ALL theft consequence ') as directory:
        root=Path(directory)
        fixtures(root,base)
        vectors=cases()
        write_json(root/'cases.json',vectors)
        outputs=[]
        for option in [[],['--logging']]:
            result=subprocess.run([str(binary),str(data),str(base),str(root),*option],capture_output=True,text=True,timeout=150)
            assert result.returncode==0,result.stderr
            assert not result.stderr,result.stderr
            assert 'theft-consequence-private-marker' not in result.stdout+result.stderr
            outputs.append(json.loads(result.stdout))
        assert outputs[0]==outputs[1], 'Tracing changed consequence state, RNG or text'
        for case,actual in zip(vectors,outputs[0]['results'],strict=True):
            provider=case.get('provider')
            error=any(case.get(k) for k in ['unknown','full','missing_source','missing_objective','empty_words','cancelled','cancel_after_news'])
            if provider=='declined':
                assert actual['outcome']==4 and not actual['published'] and actual['reads']==0 and actual['seed']==case.get('seed',1)
                continue
            if provider=='custom-news':
                assert actual['outcome']==4 and actual['seed']==1 and actual['reads']==0 and actual['news']['headline']==HEADLINES['CUSTOMER']
                assert actual['news']['details']==HEADLINES['SOFTWARE']
                continue
            if error or provider:
                assert actual=={'error':True},(case,actual)
                continue
            assert actual['published'] and not actual['reported'] and actual['news_count']==3,(case,actual)
            assert actual['news']==expected_news(case,outputs[0]['date']),(case,actual)
            if case.get('npc',True):
                next_seed,chance=draw(case.get('seed',1))
                if chance>29:assert actual['outcome']==2 and actual['seed']==next_seed and actual['reads']==0
                else:assert actual['outcome']==0 and actual['reads']==(0 if case.get('distinct') else 1),(case,actual)
            else:assert actual['outcome']==0 and actual['reads']==(0 if case.get('distinct') else 1),(case,actual)
        print(len(vectors),'ALL theft news, completion-factory, replacement, rollback and saved-candidate checks passed')
