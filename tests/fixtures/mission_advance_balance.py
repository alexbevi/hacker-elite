# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent advance arithmetic and shared native fine-draw expectations."""
from fine_generation import expected as fine_expected


def expected(case, before, variant):
    payment, status = case.get('payment', -101), case.get('status', 2)
    amount = ((abs(payment)//2) * (-1 if payment < 0 else 1) if status == 1
              else payment if status == 2 else None)
    balance = before['account']['balance']
    if amount is not None:
        balance = (balance + amount + 2**31) % 2**32 - 2**31
    fined = amount is not None and (variant == 'forced' or
        (variant not in ('suppress', 'late') and amount < 0 and balance < 0))
    error = amount is not None and (case.get('logs', 0) == 4096 or variant == 'late' or
        (fined and (case.get('full') or variant == 'assignment-error')))
    if error:
        return {'error': True}
    result = {'balance': balance, 'logs': case.get('logs', 0) + (amount is not None), 'fined': fined}
    if fined:
        result['fine'] = fine_expected({'amount': 17 if variant == 'forced' else 500,
            'due': before['date']+60 if variant == 'forced' else ((before['date']+604800)//86400)*86400}, before)
    return result
