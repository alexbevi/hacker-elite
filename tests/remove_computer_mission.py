# SPDX-License-Identifier: GPL-3.0-or-later
"""Ordered, exact destruction news matching and selected query failures."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    scripts = {
        'custom': 'return {evaluate=function()return "completed" end}',
        'fresh': 'local used=false;return {evaluate=function()assert(not used);used=true;return "partial" end}',
        'result': 'return {evaluate=function()return "remove-computer-private" end}',
        'return': 'return {evaluate=function()return 1 end}',
        'error': 'return {evaluate=function()error("remove-computer-private")end}',
        'module': 'error("remove-computer-private")',
        'forbidden': 'return {evaluate=function()host.pay(1);return "completed" end}',
        'load-call': 'host.news_count();return {evaluate=function()return "completed" end}',
        'negative': 'return {evaluate=function()host.news_type(-1);return "completed" end}',
        'out-of-range': 'return {evaluate=function()host.news_target(1);return "completed" end}',
        'fraction': 'return {evaluate=function()host.news_type(0.5);return "completed" end}',
        'budget': 'return {evaluate=function()while true do end end}',
        'heap': 'return {evaluate=function()return string.rep("x",8388608)end}',
    }
    for name in [*scripts, 'feature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        folder = root / name
        pack = gameplay_pack(folder)
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': pack['requires'].append('remove-computer-mission-v1')
        if name == 'no-gameplay': pack['requires'].remove('behaviors-v1')
        rule = copy.deepcopy(model['behaviors']['missions.remove-computer'])
        rule['script'] = 'scripts/query.lua'
        if name == 'schema': rule['state_schema'] = 'org.example.destruction.v1'
        if name == 'signature': rule['exports']['evaluate']['arguments'] = []
        if name == 'extra-export': rule['exports']['other'] = copy.deepcopy(rule['exports']['evaluate'])
        if name == 'budget': rule['limits']['instructions'] = 1000
        pack['behaviors'] = {'query': rule}
        pack['replacements'] = {'org.hackerelite.base:missions.remove-computer': 'query'}
        write_json(folder / 'manifest.json', pack)
        (folder / rule['script']).write_text(scripts.get(name, scripts['custom']))


def oracle(case):
    for kind, target in case['news']:
        if target == case['address'] and kind in (5, 6):
            return 'completed' if kind == 6 else 'partial'
    return 'awaiting-news'


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    cases = json.loads((Path(__file__).parent / 'fixtures/remove-computer-mission.json').read_text())
    for case in cases: assert oracle(case) == case['expected']
    rows = list(itertools.product([0, 1, 5, 6], ['target', 'other']))
    cases += [dict(address='target', news=pair) for pair in itertools.product(rows, repeat=2)]
    cases += [dict(address='target', news=[[3,'other']] * 4095 + [[6,'target']]),
              dict(address='target', news=[[5,'other']] * 4096)]
    with tempfile.TemporaryDirectory(prefix='he destruction query ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / 'vectors.json', cases)
        result = subprocess.run([str(binary),str(data),str(base),str(root),'vectors'],capture_output=True,text=True,timeout=120)
        assert result.returncode == 0, result.stderr
        assert json.loads(result.stdout) == [oracle(case) for case in cases]
        result = subprocess.run([str(binary),str(data),str(base),str(root),'custom'],capture_output=True,text=True,timeout=90)
        assert result.returncode == 0 and not result.stdout and not result.stderr, result
    print(len(cases), 'ordered native/independent destruction vectors, replacements and safe failures passed')
