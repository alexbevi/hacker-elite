# SPDX-License-Identifier: GPL-3.0-or-later
"""Native kind-8 selection, constructor and x87/payment stores."""
from fractions import Fraction as F
import copy
from fixtures.central_mainframe import expected as mainframe
from fixtures.internal_services import ConstructorRandom, extended
from mission_generation import binary32

WEIGHTS = {
    6: [0,15,15,15,20,0,0,0,35],
    7: [0,10,5,15,15,0,0,30,25],
    10: [0,0,0,0,0,30,0,30,10,0,30],
}
EXCLUDED = {'Player','Government','Uplink','Sample Company','ARC','Arunmor','Darwin Research Associates'}
RANKS = ['Unregistered','Registered','Beginner','Novice','Confident','Intermediate','Skilled',
         'Experienced','Knowledgeable','Uber-Skilled','Professional']
DESCRIPTION = 'Elite agent required for destruction of computer system'
MONEY = 'The computer system will be heavily defended.'
PAYMENT_STORE_VECTOR = dict(seed=303001, payment=11700, without_store=11600)


def captions(value):
    value.update(description=DESCRIPTION, money=MONEY,
        target_info='The system is owned by '+value['owner'],
        public=f"Payment for this job is {value['payment']} credits.\nThis job has been assigned an Uplink difficulty of {value['difficulty']}.\n"
               f"An UplinkRating of {RANKS[value['accept']]} or above will be sufficient for automatic acceptance.\n\n",
        details='One of our competitors has made the critical mistake of becoming over dependent on one of their primary computer systems, and we intend to take advantage of this oversight.\n'
                'We want you to put the computer system below out of action, permenantly.\n'
                'Use any means necessary, including virus attacks or system resets, but all data must be destroyed and the system itself must be shut down.\n\n'
                f"Target : {value['location']}\nIP : {value['target']}\nOnce you have completed the task, send a mail to internal@Fixture Company.net and we will determine if you have been successful.\nEND")
    return value


def offer(random, date, target, identity, initial):
    difficulty = int(random.normal(6, 2))
    if difficulty < 6:
        difficulty, mean, deviation = 6, F(9600), F(2880)
    else:
        mean = binary32(F(difficulty * 1600))
        deviation = binary32(extended(F(difficulty * 1600) * F(0.3)))
    raw_payment = random.normal(mean, deviation)
    stored_payment = binary32(raw_payment)
    acceptance = min(10, difficulty + random.draw(0, 2))
    payment = int(F(int(stored_payment), 100)) * 100
    created = date - random.draw(0, 95)*3600 - random.draw(0, 59)*60
    return captions(dict(id=identity, target=target['address'], location=target['name'], difficulty=difficulty,
                payment=payment, minimum=min(10,difficulty), accept=acceptance, date=created if initial else date,
                maximum=int(extended(F(payment)*F(1.1))), owner=target['company'],
                payment_store=payment != int(F(int(raw_payment),100))*100))


def expected(case, before):
    random = ConstructorRandom(case['seed'])
    companies = before['company_world']['companies']
    computers = copy.deepcopy(before['company_world']['computers'])
    hosts = copy.deepcopy(before['hosts'])
    eligible = [c['name'] not in EXCLUDED and c['type'] != 0 for c in companies]
    offers, births = [], []
    next_id = before['mission_board']['next_mission_id']
    if not any(eligible):
        return dict(seed=random.state, offers=offers, births=births, next=next_id)
    def choose_company():
        while True:
            index = random.draw(0, len(companies)-1)
            if eligible[index]: return index
    def candidates(mask):
        by_name = {c['name']: c for c in reversed(computers)}
        resolved = [by_name[c['name']] for c in computers]
        return [c for c in resolved if c['security']['type'] & mask and c['running'] and
                c['company'] != 'Government' and next(h for h in hosts if h['address']==c['address'])['targetable']]
    for _ in range(20 if case.get('initial') else 1):
        value = random.draw(0,2**31-1)*100//2**31
        total, kind = 0, 0
        for index, weight in enumerate(WEIGHTS[case.get('rank',10)]):
            total += weight
            if value < total: kind=index; break
        choose_company()
        if kind in [1,2]:
            family = random.draw(0,1)
            # Existing-mainframe vectors have one employer and no type-2 hosts.
            if family == 1:
                pool = candidates(0x46)
                assert pool
                random.draw(0,len(pool)-1)
        elif kind == 4:
            random.draw(0,2)
        elif kind == 8:
            pool = candidates(4)
            if pool:
                target = pool[random.draw(0,len(pool)-1)]
            else:
                owner = companies[choose_company()]
                born = mainframe(dict(seed=random.state, company=owner['name'], size=owner['size']), dict(hosts=hosts))
                random.state=born['seed'];births.append(born)
                target=dict(address=born['address'],name=owner['name']+' Central Mainframe',company=owner['name'],
                            security=dict(type=4),running=True)
                computers.append(target)
                hosts.append(dict(address=born['address'],x=born['x'],y=born['y'],targetable=True))
            offers.append(offer(random,before['date'],target,next_id,case.get('initial',False)))
            next_id+=1
    offers.sort(key=lambda value:-value['date'])
    return dict(seed=random.state, offers=offers, births=births, next=next_id)
