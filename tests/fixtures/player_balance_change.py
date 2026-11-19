# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent balance/overdraft expectations; child draws use the fine oracle."""
from fine_generation import expected as fine_expected


def signed(value):
    value %= 2**32
    return value-2**32 if value>=2**31 else value


def expected(case, before, variant='default'):
    amount=case.get('amount',-1)
    balance=signed(before['account']['balance']+amount)
    fined=(amount<0 and balance<0) if variant not in ('decline','forced') else variant=='forced'
    due=((before['date']+604800)//86400)*86400
    failed=case.get('cancelled') or case.get('bad_caption') or case.get('logs',0)==4096 or (fined and (
        case.get('no_financial') or case.get('full') or case.get('exhausted') or due>2**32-1))
    if failed:return {'error':True}
    result={
        'balance':balance+(1000 if variant=='advance' and fined else 0),
        'logs':case.get('logs',0)+1+(variant=='advance' and fined),
        'log':(before['date'],'unknown','Agent',1,0),
        'description_behavior':'org.hackerelite.base:software.market',
        'missions':len(before['missions'])+fined,
        'fined':fined,
    }
    if fined:
        result['fine']=fine_expected({
            'amount':17 if variant=='forced' else 500,
            'due':before['date']+60 if variant=='forced' else due,
        },before,'custom' if variant=='factory' else 'default')
        result['id']=before['mission_board']['next_mission_id']
        bank=next(c for c in before['company_world']['computers'] if c['address']==before['account']['bank'])
        result['offence']=('It has come to our attention that your bank account below has gone overdrawn, without authorisation.\n\n'
            +bank['name']+'\nAccNo: '+str(before['account']['number'])+'\n')
    return result
