# SPDX-License-Identifier: GPL-3.0-or-later
"""BankRobberyEvent original evidence, lazy capture and replacement policy."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

TARGET = 'org.hackerelite.base:bank.robbery'


def receipt(kind=6, counterpart='destination-bank -23', amount='1000', **fields):
    return dict(original=dict(type=kind, data=[counterpart, amount, None], **fields))


def oracle(test):
    reads = []
    def result(outcome): return dict(outcome=outcome, reads=reads)
    identities = [(test.get('source_bank', 'source-bank'), test.get('source_account', '12')),
                  (test.get('destination_bank', 'destination-bank'), test.get('destination_account', '-23'))]
    if test.get('alias'): identities[1] = identities[0]
    if test.get('cancelled') or 'invalid_utf8' in test or any(
            len(value.encode()) > 127 or '\0' in value for key in identities for value in key):
        return result('error')
    if test.get('no_source'): return result('unsupported')
    cached = {}
    for side in (0, 1):
        captured = 0 if identities[side] == identities[0] else 1
        if captured not in cached:
            reads.append(captured)
            if any(test.get(flag, -1) == captured for flag in ('source_error', 'typed_error', 'cancel_capture')) or test.get('invalid_evidence'):
                return result('error')
            cached[captured] = test.get(('source', 'destination')[captured], [])
        bank = cached[captured]
        if bank is None: return result('unsupported')
        if bank == 'missing': continue
        name, number = identities[1 - side]
        for pair in bank:
            log = pair.get('original')
            if log is None or log.get('type', 6) != (6 if side == 0 else 7): continue
            data = log.get('data', [None, None, None])
            if data[0] is not None and data[1] is not None and name in data[0] and number in data[0] and data[1] == str(test.get('amount', 1000)):
                return result('caught')
    return result('clear')


def invoke(binary, data, base, root, cases, replacement=None):
    write_json(root / 'cases.json', cases)
    command = [str(binary), str(data), str(base), str(root)]
    if replacement: command.append(str(replacement))
    completed = subprocess.run(command, text=True, capture_output=True, timeout=120)
    assert completed.returncode == 0 and not completed.stdout and not completed.stderr, completed
    return json.loads((root / 'observed.json').read_text())


def compare(binary, data, base, root, cases):
    observed = invoke(binary, data, base, root, cases)
    for test, actual in zip(cases, observed, strict=True):
        expected = oracle(test)
        assert {k: v for k, v in actual.items() if k != 'failure'} == expected, (test, expected, actual)
    return observed


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he bank robbery ') as folder:
        root = Path(folder)
        cases = [dict(source=source, destination=destination)
                 for source, destination in itertools.product([None, 'missing', [], [receipt()]], repeat=2)]
        # This is substring matching, including separated/reversed tokens and account fragments.
        for kind, counterpart, amount, data3 in itertools.product([1, 6, 7],
                [None, '', 'destination-bank -23', '-23 ... destination-bank', 'destination-bank -234',
                 'DESTINATION-bank -23', 'destination-bank 23'], [None, '', '1000', '01000', '+1000', '-1000'], [None, 'ignored']):
            entry = dict(original=dict(type=kind, data=[counterpart, amount, data3], date=1, suspicious=-2147483648))
            cases.append(dict(source=[entry]))
        for value in [-2147483648, -1, 0, 2147483647]:
            cases.extend([dict(amount=value, source=[receipt(amount=str(value))]),
                          dict(amount=value, source='missing', destination=[receipt(7, 'source-bank 12', str(value))])])
        cases += [dict(source=[dict(original=None)]),
                  dict(source=[dict(visible=dict(type=6, data=['destination-bank -23', '1000', None]), original=dict(type=1))]),
                  dict(source=[receipt()], destination=None, source_error=1),
                  dict(source='missing', destination=[receipt(7, 'source-bank 12')]),
                  dict(source=[dict(original=None), receipt(), dict(original=None)]),
                  dict(alias=True, source=[receipt(7, 'source-bank 12')]),
                  dict(alias=True), dict(cancelled=True), dict(source_error=0), dict(typed_error=0),
                  dict(cancel_capture=0), dict(invalid_evidence=True), dict(no_source=True),
                  dict(source_bank=''), dict(source_bank='x' * 24)]
        # Captured keys are exact strings, including empty, nondecimal and padded keys.
        for account in ['0012', '+12', '-0', ' 12 ', 'acc-é', '']:
            cases += [dict(destination_account=account, source=[receipt(counterpart='destination-bank ' + account)]),
                      dict(source_account=account, source='missing', destination=[receipt(7, 'source-bank ' + account)])]
        cases += [dict(destination_account='0012', source=[receipt(counterpart='destination-bank 12')]),
                  dict(destination_bank='DESTINATION-bank', source=[receipt()]),
                  dict(source_bank='', source_account='', source='missing', destination=[receipt(7, '')]),
                  dict(source_bank='', destination_bank='', source_account='', destination_account=''),
                  dict(source_bank='same-bank', destination_bank='same-bank', source_account='012', destination_account='12',
                       destination=[receipt(7, 'same-bank 012')]),
                  dict(source_bank='same-bank', destination_bank='same-bank', source_account='12', destination_account='12'),
                  dict(source_bank='Same-bank', destination_bank='same-bank', source_account='12', destination_account='12')]
        for field in ['source_bank', 'source_account', 'destination_bank', 'destination_account']:
            for value in ['x' * 127, 'é' * 63 + 'x', 'x' * 128, 'é' * 64, 'embedded\0key']:
                cases.append({field: value})
        cases += [dict(invalid_utf8=field) for field in range(4)]
        observed = compare(binary, data, base, root, cases)
        for test, actual in zip(cases, observed, strict=True):
            if test.get("typed_error") == 0: assert actual["failure"] == 2, actual
        # Full source/destination extents and a maximum-length counterpart stay within declared VM budgets.
        full = [receipt(counterpart='destination-bank -23', amount='wrong') for _ in range(4096)]
        destination = [receipt(7, 'source-bank 12', 'wrong') for _ in range(4096)]
        compare(binary, data, base, root, [dict(source=full, destination=destination),
            dict(source=[receipt(counterpart='x' * (32768 - 21) + ' destination-bank -23')])])

        model = json.loads((base / 'manifest.json').read_text())
        def replacement(name, script, **changes):
            pack = root / name
            manifest = gameplay_pack(pack); manifest['id'] = 'org.example.' + name
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            manifest['requires'].append('bank-robbery-v1')
            declaration = copy.deepcopy(model['behaviors']['bank.robbery']); declaration.update(changes)
            declaration['script'] = 'scripts/query.lua'; (pack / declaration['script']).write_text(script)
            manifest['behaviors'] = {'bank.robbery': declaration}; manifest['replacements'] = {TARGET: 'bank.robbery'}
            write_json(pack / 'manifest.json', manifest); return pack

        for outcome in ('caught', 'clear', 'unsupported'):
            custom = replacement('choose-' + outcome, 'local used=false;return {evaluate=function() assert(not used);used=true;return "' + outcome + '" end}')
            actual = invoke(binary, data, base, root, [dict(source_error=0)] * 2, custom)
            assert actual == [dict(outcome=outcome, reads=[])] * 2, actual
        custom = replacement('raw-keys', '''return {evaluate=function(sb,sa,db,da,amount)
            assert(sb == "same-bank" and db == "same-bank" and sa == "012" and da == "12" and amount == -1)
            assert(host.account_state(0) == "missing" and host.account_state(1) == "known")
            return "unsupported"
        end}''')
        raw = dict(source_bank='same-bank', destination_bank='same-bank', source_account='012', destination_account='12',
                   amount=-1, source='missing')
        assert invoke(binary, data, base, root, [raw], custom) == [dict(outcome='unsupported', reads=[0, 1])]
        source = behavior_script(base, 'bank.robbery').read_text()
        for name, script in [
            ('module', 'host.account_state(0);' + source),
            ('module-contains', 'host.contains("x","x");' + source),
            ('side', 'return {evaluate=function() host.account_state(2);return "clear" end}'),
            ('index', 'return {evaluate=function() host.log_exists(0,-1);return "clear" end}'),
            ('hole', 'return {evaluate=function() host.log_type(0,0);return "clear" end}'),
            ('null-data', 'return {evaluate=function() host.log_data(0,0,1);return "clear" end}'),
            ('field', 'return {evaluate=function() host.log_data(0,0,3);return "clear" end}'),
            ('late', source.replace('return "caught"', 'error("robbery-private-rule")')),
            ('outcome', 'return {evaluate=function() return "paid" end}'),
            ('budget', 'return {evaluate=function() while true do end end}'),
            ('heap', 'return {evaluate=function() local x={} while true do x[#x+1]={1,2,3,4,5} end end}'),
        ]:
            custom = replacement(name, script, **({'limits': dict(heap_bytes=262144, instructions=10000000, host_calls=65536)} if name == 'heap' else {}))
            test = dict(source=[dict(original=dict(type=6))]) if name == 'null-data' else dict(source=[receipt()])
            if name == 'hole': test = dict(source=[dict(original=None)])
            actual = invoke(binary, data, base, root, [test], custom)[0]
            assert actual['outcome'] == 'error', (name, actual)
            if name == 'budget': assert actual['failure'] == 1, actual
            if name == 'heap': assert actual['failure'] == 2, actual
        custom = replacement('host-limit', source, limits=dict(heap_bytes=8388608, instructions=2000000, host_calls=1))
        assert invoke(binary, data, base, root, [dict(source=[receipt()])], custom)[0]['failure'] == 3
        custom = replacement('feature', 'return {evaluate=function() return "clear" end}')
        manifest = json.loads((custom / 'manifest.json').read_text()); manifest['requires'].remove('bank-robbery-v1')
        write_json(custom / 'manifest.json', manifest)
        assert invoke(binary, data, base, root, [{}], custom) == [dict(outcome='error', reads=[])]
        print('Bank robbery original-evidence oracle, lazy scope, signed values, bounds, custom outcomes and failures passed')
