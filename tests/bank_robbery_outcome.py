# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected receipt-to-rating/ending composition, owned candidates and rollback."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

OUTCOME = 'bank.robbery-outcome'


def invoke(binary, data, base, root, cases, replacement=None):
    write_json(root / 'cases.json', cases)
    command = [str(binary), str(data), str(base), str(root)]
    if replacement: command.append(str(replacement))
    result = subprocess.run(command, capture_output=True, text=True, timeout=120)
    assert result.returncode == 0 and not result.stdout and not result.stderr, result
    return json.loads((root / 'observed.json').read_text())


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    model = json.loads((base / 'manifest.json').read_text())
    with tempfile.TemporaryDirectory(prefix='he robbery outcome ') as directory:
        root = Path(directory)
        def check(cases, expected, replacement=None):
            results = invoke(binary, data, base, root, cases, replacement)
            for case, actual, want in zip(cases, results, expected, strict=True):
                assert actual['outcome'] == want, (case, actual, want)
                if want == 'clear' and replacement is None: assert actual['scores'] == [310, -16], actual
            return results

        cases, expected = [], []
        for current, extra, side, mode, amount in itertools.product(
                [False, True], [False, True], ['source', 'destination'], ['original', 'visible', 'both'],
                [-(2**31), -1, 0, 500, 2**31-1]):
            # Extra destination uses a different Player account; current may be the source.
            cases.append(dict(source_current=current, extra_player=extra, amount=amount, **{side+'_receipt': mode}))
            expected.append('clear' if mode == 'visible' else 'caught')
        check(cases, expected)
        check([{}, dict(padded_source=True, source_receipt='original'),
               dict(padded_destination=True, destination_receipt='original'), dict(missing_source=True),
               dict(missing_source=True, destination_receipt='original'), dict(unknown_world=True),
               dict(unknown_progress=True), dict(unknown_progress=True, source_receipt='original'),
               dict(unknown_links=True), dict(unknown_links=True, source_receipt='original'),
               dict(unknown_mail=True), dict(unknown_world=True, unknown_mail=True), dict(cancelled=True)],
              ['clear','clear','clear','clear','error','unsupported','clear','error','clear','error','error','unsupported','error'])
        check([dict(destination_receipt='catalog'), dict(source_current=True, source_receipt='catalog')], ['clear']*2)
        flagged = [dict(old_obituary=True, demo=d, warez=w, source_receipt='original')
                   for d, w in itertools.product([False, True], repeat=2)]
        for case, actual in zip(flagged, check(flagged, ['caught']*4), strict=True):
            assert (actual['demo'], actual['warez']) == (case['demo'], case['warez'])

        def replacement(name, sources, limits=None):
            path = root / name; manifest = gameplay_pack(path); manifest['id'] = 'org.example.' + name
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'] = [
                feature for feature in model['requires'] if feature not in ('views-v1', 'desktop-forms-v1')
            ]
            manifest['behaviors'] = {}; manifest['replacements'] = {}
            for i, (target, script) in enumerate(sources.items()):
                entry = 'replacement'+str(i); declaration = copy.deepcopy(model['behaviors'][target])
                declaration['script'] = 'scripts/'+entry+'.lua'
                for export, signature in declaration['exports'].items(): signature['function'] = export
                if limits and target == OUTCOME: declaration['limits'] = limits
                (path / declaration['script']).write_text(script)
                manifest['behaviors'][entry] = declaration
                manifest['replacements']['hacker-elite:'+target] = entry
            write_json(path / 'manifest.json', manifest); return path

        def rule(body): return 'return {resolve=function() '+body+';return nil end}'
        custom = replacement('choose', {OUTCOME: rule('''
            assert(host.bank(0) ~= "" and host.account(0) == "50")
            assert(host.bank(1) ~= "" and host.account(1) ~= "")
            assert(host.amount() == -1 and host.now()-host.attempt_date() == 3600)
            host.clear(7,-3)''')})
        result = check([dict(amount=-1, unknown_world=True, uplink_delta=7, neuro_delta=-3)], ['clear'], custom)
        assert result[0]['scores'] == [167,-19]
        custom = replacement('unsupported', {OUTCOME: 'local used=false;return {resolve=function() assert(not used);used=true;host.unsupported();return nil end}'})
        check([dict(unknown_world=True, unknown_mail=True, unknown_progress=True)]*2, ['unsupported']*2, custom)
        custom = replacement('caught', {OUTCOME: rule('host.caught("org.example.caught:reason")')})
        write_json(custom/'locales/en.json', dict(format_version=1, locale='en', messages={
            'reason': dict(format='icu-mf1', text='Custom {computer} at {date}', arguments={'computer':'string', 'date':'string'})}))
        check([dict(reason='org.example.caught:reason')], ['caught'], custom)
        custom = replacement('repeat-query', {OUTCOME: rule('assert(host.query() == host.query());host.unsupported()')})
        check([{}, dict(source_receipt='original'), dict(unknown_world=True)], ['unsupported']*3, custom)
        for name in ['feature', 'schema', 'signature']:
            custom = replacement(name, {OUTCOME: rule('host.unsupported()')})
            manifest = json.loads((custom/'manifest.json').read_text())
            if name == 'feature':
                manifest['requires'].remove('pack-robbery-event-flow-v1')
                manifest['requires'].remove('pack-robbery-outcome-rule-v1')
                manifest['requires'].remove('robbery-ending-effects-v1')
                manifest['requires'].remove('robbery-rating-effects-v1')
                manifest['requires'].remove('bank-robbery-outcome-v1')
            elif name == 'schema': manifest['behaviors']['replacement0']['state_schema'] = 1
            else: manifest['behaviors']['replacement0']['exports']['resolve']['arguments'] = ['integer']
            write_json(custom/'manifest.json', manifest)
            if name in ['schema', 'signature']:
                result = subprocess.run([str(binary),str(data),str(base),str(root),str(custom)],
                                        capture_output=True, text=True, timeout=120)
                expected_error = ('unsupported-provider-state\n' if name == 'schema' else
                    "Gameplay selection: provider 'org.example.signature:replacement0' has an incompatible public contract for 'hacker-elite:bank.robbery-outcome'\n")
                assert result.returncode == 1 and not result.stdout and result.stderr == expected_error, result
            else: check([{}], ['error'], custom)
        # The selected child changes receipt policy; the parent must compose it without reapplying default matching.
        custom = replacement('child-choice', {'bank.robbery': 'return {evaluate=function(...)return "caught" end}'})
        check([{}], ['caught'], custom)
        custom = replacement('child-clear', {'bank.robbery': 'return {evaluate=function(...)return "clear" end}'})
        check([dict(source_receipt='original')], ['clear'], custom)
        # Both rating calls run, including zero Neuromancer, and see the prior child's candidate.
        custom = replacement('ordered', {'world.rating-change': '''return {change=function(field,delta,player)
            assert(player)
            if field == "uplink" then
              assert(delta == 150 and host.rating("uplink_score") == 160)
              host.ratings(777,-16,9,4,10)
            else
              assert(field == "neuromancer" and delta == 0 and host.rating("uplink_score") == 777)
              host.ratings(777,888,9,8,10)
            end
            return nil end}'''})
        assert check([{}], ['clear'], custom)[0]['scores'] == [777,888]
        capture = 'host.capture_obituary("hacker-elite:bank.robbery.disavowed.reason")'
        capture_with_date = ('host.capture_obituary_with_date("hacker-elite:bank.robbery.disavowed.reason", '
                             '"hacker-elite:calendar.short", false)')
        finish = 'host.pause_session();host.complete_caught()'
        custom = replacement('numeric-date', {OUTCOME: rule(f'{capture_with_date};{finish}')})
        check([dict(numeric_date=True)], ['caught'], custom)
        custom = replacement('legacy-capture', {OUTCOME: rule(f'{capture};{finish}')})
        check([{}], ['caught'], custom)
        for name, body in {
            'late': 'host.clear(150,0);error("outcome-private-error")',
            'twice': 'host.clear(150,0);host.unsupported()', 'missing': '',
            'side': 'host.bank(2);host.unsupported()', 'account-side': 'host.account(-1);host.unsupported()',
            'range': 'host.clear(2147483648,0)',
            'rating-range': 'host.rating_delta("uplink",2147483648);host.complete_clear()',
            'rating-field': 'host.rating_delta("credit",5);host.complete_clear()',
            'duplicate-rating': 'host.rating_delta("uplink",7);host.rating_delta("uplink",8);host.complete_clear()',
            'mixed-rating': 'host.rating_delta("uplink",7);host.clear(150,0)',
            'rating-before-unsupported': 'host.rating_delta("uplink",7);host.unsupported()',
            'rating-after-clear': 'host.complete_clear();host.rating_delta("uplink",7)',
            'pause-without-obituary': 'host.pause_session();host.complete_caught()',
            'ending-without-pause': f'{capture};host.complete_caught()',
            'duplicate-obituary': f'{capture};{capture};host.pause_session();host.complete_caught()',
            'mixed-ending': f'{capture};host.complete_clear()',
            'bad-date-key': f'{capture_with_date.replace("hacker-elite:calendar.short", "org.missing:date")};{finish}',
            'bad-date-arguments': f'{capture_with_date.replace("false", "true")};{finish}',
            'bad-reason': 'host.caught("org.missing:reason")',
            'wrong-signature': 'host.caught("hacker-elite:session.mail.welcome.subject")',
            'budget': 'while true do end',
        }.items():
            custom = replacement(name, {OUTCOME: rule(body)})
            check([{}], ['error'], custom)
        custom = replacement('module', {OUTCOME:'host.now();'+rule('host.unsupported()')})
        check([{}], ['error'], custom)
        custom = replacement('host-limit', {OUTCOME:rule('host.now();host.unsupported()')},
                             dict(heap_bytes=1048576, instructions=100000, host_calls=1))
        assert check([{}], ['error'], custom)[0]['failure'] == 3
        # Selected child failures retain their categories across the parent host callback.
        for name, source in [('error','error("outcome-private-child")'), ('budget','while true do end')]:
            custom = replacement('query-'+name, {
                OUTCOME: rule('host.query();host.clear(150,0)'),
                'bank.robbery':'return {evaluate=function(...) '+source+' end}'})
            result = check([{}], ['error'], custom)
            if name == 'budget': assert result[0]['failure'] == 1, result
        for name, sources, case in [
            ('rating-late', {'world.rating-change': '''return {change=function(field,delta,player)
                if field == "neuromancer" then error("outcome-private-late") end
                host.ratings(777,888,9,8,10);return nil end}'''}, {}),
            ('balance-late', {'world.player-financial': 'return {prepare=function(new)return nil end,balance=function()error("outcome-private-balance")end}'}, dict(source_receipt='original')),
            ('obituary-late', {'world.obituary':'return {evaluate=function()error("outcome-private-obituary")end}'}, dict(destination_receipt='original')),
        ]:
            custom = replacement(name, sources); check([case], ['error'], custom)
        print('Default/custom robbery outcomes, exact evidence, ordered ratings, terminal capture, codec and private rollback passed')
