# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

UPLINK = [0,1,2,6,15,35,60,90,125,160,220,300,400,600,1000,1500,2500]
NEURO = [-1024,-512,-128,-32,-16,0,32,64,256,1024,2048]


def signed(value):
    return (value + 2**31) % 2**32 - 2**31


def change(r, field, delta, player, analysis):
    messages = []
    if field == 'uplink':
        old = r[0]
        if delta == 0 or (delta < 0 and old < 3): return messages
        score = signed(r[3] + delta)
        if delta < 0: score = max(2, score)
        current = max((i for i, bound in enumerate(UPLINK) if bound <= score), default=0)
        if score < 2: score, current = 2, 2
        r[0], r[3] = current, score
        if player and current == 6 and old < 6 and not analysis: messages.append('skilled.body')
        if current > old:
            messages.append('uplink.up'); r[2] = max(r[2], current)
        elif current < old: messages.append('uplink.down')
    else:
        old = r[1]
        r[4] = signed(r[4] + delta)
        r[1] = max((i for i, bound in enumerate(NEURO) if bound <= r[4]), default=0)
        if r[1] > old: messages.append('neuromancer.up')
        elif r[1] < old: messages.append('neuromancer.down')
    return messages


def expected(test):
    r = test['ratings'].copy(); messages = []
    history = test['history'] if test.get('record', True) else None
    counts = [2**31-1, -(2**31), 17]
    if test.get('mode') == 'rating':
        messages = change(r, test['field'], test['delta'], test['kind'] == 'player', test.get('analysis', False))
    else:
        counts = [-(2**31), -(2**31)+1, 17]
        if test.get('action', 4) >= 4:
            if test.get('record', True):
                history = (history + '\n' if history is not None and 'None' not in history else '') + 'Unauthorised systems access\n'
            size = test.get('size', 90)
            amount = (abs(size)//10 * (-1 if size < 0 else 1)) + 1
            messages += change(r, 'uplink', -amount, test['kind'] == 'player', test.get('analysis', False))
            messages += change(r, 'neuromancer', -amount, test['kind'] == 'player', test.get('analysis', False))
    return dict(ratings=r, counts=counts, history=history, messages=messages)


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    bodies = {
        'custom': 'host.counters(11,12,13);host.set_convictions("Custom");host.change_rating("neuromancer",7)',
        'error': 'host.counters(1,2,3);error("caught-private-marker")',
        'late': 'host.counters(1,2,3);host.set_convictions("Written");host.change_rating("neuromancer",7);error("caught-private-marker")',
        'module': 'host.counters(1,2,3)', 'feature': 'host.counters(1,2,3)',
        'signature': 'host.counters(1,2,3)', 'schema': 'host.counters(1,2,3)', 'omit': '',
        'duplicate': 'host.counters(1,2,3);host.counters(1,2,3)',
        'field': 'host.counters(1,2,3);host.change_rating("invented",1)',
        'crime-double': 'host.counters(1,2,3);host.set_convictions("A");host.set_convictions("B")',
    }
    ratings = {
        'rating-custom': 'host.ratings(777,888,9,8,-17)',
        'rating-error': 'host.ratings(777,888,9,8,-17);error("caught-private-marker")',
        'rating-missing': '', 'rating-double': 'host.ratings(777,888,9,8,-17);host.ratings(777,888,9,8,-17)',
        'rating-range': 'host.ratings(2147483648,888,9,8,-17)',
        'rating-notice': 'host.ratings(777,888,9,8,-17);host.reply("Sender","org.missing:from","org.missing:subject","org.missing:body")',
        'rating-budget': 'while true do end',
    }
    for name, body in {**bodies, **ratings}.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        is_rating = name in ratings
        feature = 'rating-change-v1' if is_rating else 'caught-immediate-v2'
        if name != 'feature': manifest['requires'].append(feature)
        target = 'world.rating-change' if is_rating else 'world.caught-immediate'
        entry = 'change' if is_rating else 'prepare'
        declaration = copy.deepcopy(model['behaviors'][target]); declaration['script'] = 'scripts/flow.lua'
        declaration['exports'][entry]['function'] = entry
        if name == 'signature': declaration['exports'][entry]['arguments'] = []
        if name == 'schema': declaration['state_schema'] = 1
        manifest['behaviors'] = {'rule': declaration}; manifest['replacements'] = {'org.hackerelite.base:' + target: 'rule'}
        write_json(folder / 'manifest.json', manifest)
        prefix = 'host.counters(1,2,3);' if name == 'module' else ''
        admission = '' if is_rating else 'admit=function(status)return status==0 end,'
        (folder / 'scripts/flow.lua').write_text(prefix + 'return {' + admission + entry + '=function(...) ' + body + ';return nil end}')


def vectors():
    default = dict(kind='agent', ratings=[3,0,10,6,0], history='None\n')
    cases = [default]
    for kind in ['player', 'agent', 'person', 'mailbox']:
        for size in [0, 9, 10, 90, 2**31-1]:
            cases.append({**default, 'kind': kind, 'size': size})
        for action in [0, 1, 2, 3, 4, 9, 16, 24, 31]:
            cases.append({**default, 'kind': kind, 'action': action, 'history': 'Previous conviction'})
        for history in [None, '', 'none', 'A None substring', 'Previous\n']:
            cases.append({**default, 'kind': kind, 'history': history})
        cases.append({**default, 'kind': kind, 'record': False})
        for delta in [-1, 0, 1, -(2**31), 2**31-1]:
            for field in ['uplink', 'neuromancer']:
                cases.append({**default, 'kind': kind, 'mode': 'rating', 'field': field, 'delta': delta})
    for rank, score in enumerate(UPLINK):
        for offset in [-1, 1]:
            cases.append({**default, 'mode': 'rating', 'field': 'uplink', 'delta': offset, 'ratings': [rank,0,-4,score,0]})
    for score in NEURO:
        for offset in [-1, 0, 1]:
            cases.append({**default, 'kind': 'mailbox', 'mode': 'rating', 'field': 'neuromancer', 'delta': offset,
                          'ratings': [3,5,-4,6,score]})
    cases += [{**default, 'ratings': [3,0,10,-(2**31),0]},
              {**default, 'ratings': [16,10,17,2**31-1,2**31-1], 'size': 20},
              {**default, 'kind': 'person', 'ratings': [-17,2**31-1,-(2**31),-(2**31),-(2**31)]},
              {**default, 'kind': 'player', 'mode': 'rating', 'field': 'uplink', 'delta': 1, 'ratings': [5,0,10,59,0], 'analysis': True}]
    cases += [{**default, "history": "x" * (32768 - len("\nUnauthorised systems access\n"))},
              {**default, "kind": "player", "mode": "rating", "field": "uplink", "delta": 1, "ratings": [5,0,10,59,0]}]
    cases += [{**default, "name": "x" * 127}, {**default, "history": "x" * 32764 + "None"}]
    return cases


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he caught prefix ') as directory:
        root = Path(directory); fixtures(root, base); cases = vectors(); write_json(root / 'vectors.json', cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], capture_output=True, text=True, timeout=210)
        assert 'caught-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        if result.returncode: raise RuntimeError(result.stderr)
        actual = json.loads((root / 'actual.json').read_text())
        for case, value in zip(cases, actual, strict=True): assert value == expected(case), (case, value, expected(case))
        print(f'{len(cases)} independent counter/criminal/rating/order vectors passed')
