# SPDX-License-Identifier: GPL-3.0-or-later
"""Native empty-pool ordering over the independent constructor and theft models."""
import copy
from fixtures.internal_services import ConstructorRandom, expected as constructor
from fixtures.name_index import preorder
from all_theft_generation import expected as theft

EXCLUDED={'Player','Government','Uplink','Sample Company','ARC','Arunmor','Darwin Research Associates'}


def selection(seed, companies):
    random=ConstructorRandom(seed)
    kind=random.draw(0,2**31-1)*100//2**31
    index_order = [companies.index(company) for company in preorder(companies)]
    def company():
        rejected=0
        while True:
            index=index_order[random.draw(0,len(index_order)-1)]
            if companies[index]['name'] not in EXCLUDED and companies[index]['type']!=0:
                return index,rejected
            rejected+=1
    employer,first_rejected=company()
    family=random.draw(0,1)
    owner,last_rejected=company()
    return random,kind,family,employer,owner,first_rejected+last_rejected


def expected(case,before):
    companies=before['company_world']['companies']
    random,kind,family,employer,owner,rejected=selection(case['seed'],companies)
    assert (40<=kind<80 if case.get('deletion') else kind<40) and family==1
    name=companies[owner]['name']
    if case.get('custom'):
        random.draw(0,999)
        born=dict(address='77.8.9.10',x=10,y=20,speed=15,action=3,difficulty=45,systems=[],capacity=20,
            files=[],memory=[-1]*20,logs=[],password='own',seed=random.state)
    else:
        born=constructor(dict(seed=random.state,company=name,size=companies[owner]['size']),before)
        random=ConstructorRandom(born['seed'])
    result=dict(born=born,owner=owner,employer=employer,rejected=rejected,offer=None,seed=random.state)
    if owner!=employer:
        files=copy.deepcopy(born['files'])
        for file in files:
            indices=[i for i,index in enumerate(born['memory']) if index==file['id']-1]
            file['start']=indices[0] if indices else 0
        result['offer']=theft(dict(kind=2,initial=False,files=files,capacity=born['capacity'],
            deletion=case.get('deletion',False),prefix=name.encode()[:4].decode(),occupied=[(h['x'],h['y']) for h in before['hosts']]+[(born['x'],born['y'])]),before['date'],random)
        result['seed']=result['offer']['seed']
    if case.get('two'):
        assert owner==employer
        kind=random.draw(0,2**31-1)*100//2**31
        employer=random.draw(0,1)
        family=random.draw(0,1)
        assert kind<80 and family==0 and employer==owner
        random.draw(0,0)
        result['seed']=random.state
    return result
