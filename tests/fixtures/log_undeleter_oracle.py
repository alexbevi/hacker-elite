# SPDX-License-Identifier: GPL-3.0-or-later
"""Per-unit model of Linux LogUnDeleter::Tick, independent of the pack script.

The lost-pair branch is an explicit safe adaptation of native invalid access.
"""
import copy

OUTCOMES = ['unchanged', 'admitted', 'busy', 'empty', 'unsupported',
            'recovering', 'restored', 'finished', 'disconnected', 'lost-slot']


def entry(n):
    original = {'date': 100+n, 'source': '192.0.2.1', 'owner': 'Owner '+str(n),
                'type': n+1, 'suspicious': -7, 'data': ['α evidence', None, '']}
    visible = copy.deepcopy(original)
    visible.update(source='Unknown', owner=' ', type=-1, suspicious=0,
                   data=[None, None, None])
    return [visible, original]


def oracle(case):
    logs = copy.deepcopy(case['bank'])
    phase, slot, required, completed = case['work']
    outcome, restored = 'unchanged', None
    samples = []
    progress = None

    def sample():
        return [phase, slot, required, completed, outcome]

    def paired(index):
        return 0 <= index < len(logs) and all(item is not None for item in logs[index])

    if case['operation'] == 'target':
        if phase != 0:
            outcome = 'busy'
        elif not paired(case['value']):
            outcome = 'empty'
        else:
            slot, required, completed, outcome = case['value'], 60, 0, 'admitted'
    else:
        # Stop at idle: further native units only repeat target pickup.
        for _ in range(case['value']):
            if phase == 0:
                if slot == -1:
                    break
                phase, outcome = 1, 'recovering'
                samples.append(sample())
            elif phase == 1:
                if not case['connected']:
                    outcome = 'disconnected'
                    break
                if not paired(slot):
                    phase, outcome = 2, 'lost-slot'
                    samples.append(sample())
                    break
                completed += 1
                outcome = 'recovering'
                if completed >= required:
                    logs[slot][0] = copy.deepcopy(logs[slot][1])
                    phase, outcome, restored = 2, 'restored', slot
                    progress = None
                    samples.append(sample())
                else:
                    progress = sample()
            else:
                phase, slot, required, completed, outcome = 0, -1, 0, 0, 'finished'
                samples.append(sample())
                break
    if progress is not None:
        samples.append(progress)
    return {'bank': logs, 'work': [phase, slot, required, completed],
            'outcome': OUTCOMES.index(outcome), 'restored': restored, 'samples': samples}


def vectors():
    dense = [entry(i) for i in range(3)]
    sparse = copy.deepcopy(dense)
    sparse[1][0] = None
    sparse[2] = [None, None]
    cases = []

    def add(bank, value, work=None, operation='advance', connected=True, version=1):
        case = {'bank': bank, 'work': work or [0, -1, 0, 0], 'version': version,
                'value': value, 'operation': operation, 'connected': connected}
        case['expected'] = oracle(case)
        cases.append(case)

    for bank in [dense, sparse, []]:
        for version in [-1, 0, 1, 1.5, 2, 4]:
            for slot in [-1, 0, 1, 2, 4095, 4096]:
                add(bank, slot, operation='target', version=version)
    for phase in [1, 2]:
        add(dense, 1, [phase, 0, 60, 3], operation='target')
    for bank in [dense, sparse]:
        for connected in [False, True]:
            for work in [[0, 1, 60, 0], [1, 1, 60, 0], [1, 1, 60, 59], [2, 1, 60, 60]]:
                for units in [0, 1, 2, 59, 60, 61, 62, 2147483647]:
                    add(bank, units, work, connected=connected)
    add(dense, 2147483647)
    maximum = [entry(i) for i in range(4096)]
    add(maximum, 4095, operation='target')
    add(maximum, 62, [0, 4095, 60, 0])
    # Null and allocated-empty data, Unicode and field bounds all survive the copy.
    bounds = [entry(0)]
    bounds[0][1].update(date=0xffffffff, source='s'*23, owner='o'*127,
                        type=-2147483648, suspicious=2147483647,
                        data=[None, '', 'é'*16384])
    add(bounds, 1, [1, 0, 60, 59])
    unchanged = [entry(0)]
    unchanged[0][0] = copy.deepcopy(unchanged[0][1])
    add(unchanged, 1, [1, 0, 60, 59])
    return cases


def chunked_vectors(bank):
    work = [0, 0, 60, 0]
    for _ in range(62):
        case = {'bank': bank, 'work': work, 'version': 1, 'value': 1,
                'operation': 'advance', 'connected': True}
        case['expected'] = oracle(case)
        yield case
        bank = case['expected']['bank']
        work = case['expected']['work']
