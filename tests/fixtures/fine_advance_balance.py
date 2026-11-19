# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent fine assignment/payment order, wrapping and child draw oracle."""
from fine_generation import expected as generate


def expected(case, before, payment, status, policy='default', override=None):
    balance, seed = before['account']['balance'], before['random_state']
    logs, fines = len(before['account']['logs']), []
    amount, due = 37, case.get('due', before['date'] + 604800)
    while True:
        if len(before['missions']) + len(fines) == 256 or before['mission_board']['next_mission_id'] + len(fines) > 2**32-1:
            return {'error': True}
        fine = generate(dict(amount=amount, due=due), dict(before, random_state=seed))
        if fine is None:
            return {'error': True}
        seed = fine['seed']
        fines.append((fine, payment, status))
        delta = override if override is not None else (payment if status == 2 else
            ((abs(payment)//2)*(-1 if payment < 0 else 1) if status == 1 else None))
        if delta is None:
            break
        if logs == 4096:
            return {'error': True}
        logs += 1
        balance = (balance + delta + 2**31) % 2**32 - 2**31
        fined = (policy == 'force' or (policy == 'once' and balance == -1) or
            (policy == 'default' and delta < 0 and balance < 0))
        if not fined:
            break
        amount = 17 if policy in ('force', 'once') else 500
        due = before['date'] + 60 if policy in ('force', 'once') else (before['date'] + 604800)//86400*86400
        payment, status = 0, -1
    return dict(balance=balance, seed=seed, logs=logs, fines=fines)
