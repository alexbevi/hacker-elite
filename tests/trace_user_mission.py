# SPDX-License-Identifier: GPL-3.0-or-later
"""Native trace-name matching and selected stateless query boundaries."""
import copy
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
        'fresh': 'local used=false;return {evaluate=function()if used then error("trace-user-private-marker") end;used=true;return "receiver-only" end}',
        'result': 'return {evaluate=function()return "trace-user-private-marker" end}',
        'return': 'return {evaluate=function()return 1 end}',
        'error': 'return {evaluate=function()error("trace-user-private-marker") end}',
        'forbidden': 'return {evaluate=function()host.pay(1);return "completed" end}',
        'module': 'error("trace-user-private-marker")',
        'load-call': 'host.ascii_contains("x","x");return {evaluate=function()return "completed" end}',
        'host-utf8': 'return {evaluate=function()host.ascii_contains(string.char(255),"x");return "completed" end}',
        'host-nul': 'return {evaluate=function()host.ascii_contains("x",string.char(0));return "completed" end}',
        'host-large': 'return {evaluate=function()host.ascii_contains(string.rep("x",32769),"x");return "completed" end}',
        'host-name': 'return {evaluate=function()host.ascii_contains("x",string.rep("x",64));return "completed" end}',
        'budget': 'return {evaluate=function()while true do end end}',
        'heap': 'return {evaluate=function()return string.rep("x",8388608) end}',
    }
    for name in [*scripts, 'feature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        folder = root / name
        pack = gameplay_pack(folder)
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': pack['requires'].append('trace-user-mission-v1')
        if name == 'no-gameplay': pack['requires'].remove('behaviors-v1')
        declaration = copy.deepcopy(model['behaviors']['missions.trace-user'])
        declaration['script'] = 'scripts/query.lua'
        if name == 'schema': declaration['state_schema'] = 'org.example.trace-state.v1'
        if name == 'signature': declaration['exports']['evaluate']['arguments'] = []
        if name == 'extra-export': declaration['exports']['other'] = copy.deepcopy(declaration['exports']['evaluate'])
        if name == 'budget': declaration['limits']['instructions'] = 1000
        pack['behaviors'] = {'query': declaration}
        pack['replacements'] = {'org.hackerelite.base:missions.trace-user': 'query'}
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(scripts.get(name, scripts['custom']))


def oracle(case):
    fold = bytes.maketrans(b'ABCDEFGHIJKLMNOPQRSTUVWXYZ', b'abcdefghijklmnopqrstuvwxyz')
    body = case['body'].encode().translate(fold)
    if case['hacker'].encode().translate(fold) in body: return 'completed'
    if case['receiver'] is None: return 'unsupported'
    return 'receiver-only' if case['receiver'].encode().translate(fold) in body else 'not-responsible'


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    cases = json.loads((Path(__file__).parent / 'fixtures/trace-user-mission.json').read_text())
    for case in cases: assert oracle(case) == case['expected'], case
    cases += [dict(hacker=chr(c), receiver='[receiver]', body=chr(c + 32)) for c in range(65, 91)]
    cases += [dict(hacker='Hacker', receiver='', body='A' * 32768),
              dict(hacker='H' * 63, receiver='R' * 63, body='A' * (32768 - 63) + 'h' * 63),
              dict(hacker='Hacker', receiver='张' * 21, body='x' * 32705 + '张' * 21)]
    with tempfile.TemporaryDirectory(prefix='he trace-user query ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / 'vectors.json', cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root), 'vectors'], capture_output=True, text=True, timeout=120)
        assert result.returncode == 0, result.stderr
        assert json.loads(result.stdout) == [oracle(case) for case in cases]
        result = subprocess.run([str(binary), str(data), str(base), str(root), 'custom'], capture_output=True, text=True, timeout=60)
        assert result.returncode == 0 and not result.stdout and not result.stderr, result
    print(len(cases), 'native/independent trace-user vectors, replacements, fresh VMs and safe failures passed')
