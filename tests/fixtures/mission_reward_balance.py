# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent reward arithmetic and ordered fine/completion RNG expectations."""
from fine_generation import expected as fine_expected


def wrap(value):
    return (value + 2**31) % 2**32 - 2**31


def marker(seed):
    seed ^= seed >> 13
    seed ^= (seed << 21) & 0xffffffff
    return seed ^ (seed >> 11)


def expected(case, before, variant):
    payment, status = case.get('payment', -101), case.get('status', 0)
    amount = payment if status == 0 else ((abs(payment)//2) * (-1 if payment < 0 else 1) if status == 1 else None)
    amounts = [-1, -1] if variant == 'order' else [-101, -1000] if variant == 'coupled' else ([] if amount is None else [amount])
    balance, seed = before['account']['balance'], before['random_state']
    fines, hooks, logs = [], [], case.get('logs', 0)
    for change in amounts:
        balance = wrap(balance + change)
        logs += 1
        fined = variant == 'forced' or (variant != 'suppress' and change < 0 and balance < 0)
        if logs > 4096 or (fined and (case.get('full') or variant == 'assignment-error')):
            return {'error': True}
        if fined:
            snapshot = dict(before, random_state=seed)
            fine = fine_expected({'amount': 17 if variant == 'forced' else 500,
                'due': before['date']+60 if variant == 'forced' else ((before['date']+604800)//86400)*86400}, snapshot)
            fines.append(fine)
            seed = fine['seed']
            if variant == 'coupled':
                balance = wrap(balance+1000)
                logs += 1
        if variant == 'order':
            hooks.append({'mission': len(hooks)+1, 'seed': seed, 'balance': balance})
            seed = marker(seed)
    if variant == 'late':
        return {'error': True}
    return {'balance': balance, 'seed': seed, 'logs': logs, 'fines': fines, 'hooks': hooks,
        'completed': 2 if variant == 'order' else 1}
