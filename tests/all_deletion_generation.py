# SPDX-License-Identifier: GPL-3.0-or-later
"""ALL deletion native vectors, isolated replacements, saved state and rollback."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from all_theft_generation import expected
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    source = '''host.file_put("custom-file",3,12)
host.offer(9,777,1,1,date,"CUSTOM CATEGORY","org.example.deletion:description","org.example.deletion:public","org.example.deletion:details","org.example.deletion:money",854)
host.text("target","company",host.source_text("company"))
host.offer_position(host.offer_count())'''
    bodies = {
        'custom': source,
        'empty-category': source.replace('CUSTOM CATEGORY', ''),
        'late': source + ';error("all-theft-private-marker")',
        'empty': 'return nil',
        'budget': 'while true do end',
        'heap': 'return string.rep("x",9000000)',
        'oversize': 'host.file_resize(65537)',
        'bad-position': source.replace('host.offer_count()', '999'),
        'long-category': source.replace('CUSTOM CATEGORY', 'x' * 64),
        'duplicate': source + ';' + source,
    }
    for name in ['file_server', 'delivery_name', 'resource', 'account', 'delivery_capacity', 'delivery_resize']:
        bodies['forbidden-' + name] = 'host.' + name + '();return nil'
    for name in [*bodies, 'module', 'feature', 'signature']:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = 'org.example.deletion'
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature':
            manifest['requires'].append('all-deletion-generation-v1')
        declaration = copy.deepcopy(model['behaviors']['missions.all-deletion-generation'])
        declaration['script'] = 'scripts/generate.lua'
        if name == 'signature':
            declaration['exports']['create']['arguments'] = ['boolean']
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {'org.hackerelite.base:missions.all-deletion-generation': 'rule'}
        script = 'return {all_deletion=function(date,initial,connected) do ' + bodies.get(name, source) + ' end; return nil end}'
        if name == 'module':
            script = 'host.contact();' + script
        write_json(folder / 'manifest.json', manifest)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            key: key for key in ['description', 'public', 'details', 'money']}})
        (folder / 'scripts/generate.lua').write_text(script)
    return bodies


# Strings and whitespace recovered at Generate_DestroyAllFiles 0x0813b820.
STORIES = {
    'SCIENTIFIC': ('Destroy scientific research currently in progress',
        'One of our competitors has unfortunately gained a lead and has nearly completed some scientific research which will be damaging to our corporate agenda.\nBreak into the computer system below and destroy ALL files you find on their file server.  You must also ensure all backups are totally wiped out.\n'),
    'CORPORATE': ('Destroy corporate data of a rival company',
        'We are becoming tired of the competition provided by a rival firm and we have decided to put an end to their activities.\nBreak into their main computer system (ip below) and destroy ALL files on their system.\n'),
    'CUSTOMER': ('Destroy customer records on a sales system',
        'We are in direct competition with another rival sales system and wish to bring our conflict to a quick end.  Break into their primary sales system shown below and delete all files on their computer.\n'),
    'SOFTWARE': ('Destroy rival software in development',
        'As you may be aware we are trying to promote our new software system but another corporation has developed a rival tool which we feel may harm our sales.  Gain access to their main development server (below) and destroy ALL files you find.  You must also ensure all backups are totally destroyed.\n'),
}
RANKS = ['Unregistered', 'Registered', 'Beginner', 'Novice', 'Confident', 'Intermediate',
         'Skilled', 'Experienced', 'Knowledgeable', 'Uber-Skilled', 'Professional']


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker elite ALL deletion ') as directory:
        root = Path(directory)
        bodies = fixtures(root, base)
        cases = [dict(seed=seed, kind=kind, connected=connected, initial=initial)
                 for seed in [1, 2, 4, 7, 10, 42, 12345, 0xffffffff]
                 for kind in [2, 4, 64] for connected, initial in [(False, True), (True, False)]]
        cases += [dict(seed=seed, sparse=True, connected=connected) for seed in [1, 42] for connected in [False, True]]
        cases += [dict(seed=5, initial=True)]  # Customer category under the native scaler.
        cases += [dict(seed=42, existing=True, initial=initial) for initial in [True, False]]
        # Missing resource providers are allowed: deletion must not touch them.
        cases += [dict(seed=42, missing_mask=True, throw_source=True)]
        cases += [dict(full=True), dict(cancelled=True)]
        cases += [dict(provider=name) for name in [*bodies, 'module', 'feature', 'signature']]
        cases = [dict(case, deletion=True) for case in cases]
        write_json(root / 'cases.json', cases)
        outputs = []
        for logging in [[], ['--logging']]:
            result = subprocess.run([str(binary), str(data), str(base), str(root), *logging],
                                    text=True, capture_output=True, timeout=150)
            assert result.returncode == 0, result.stderr
            assert not result.stderr, result.stderr
            outputs.append(json.loads(result.stdout))
        assert outputs[0] == outputs[1], 'Tracing changed ALL deletion state or RNG'
        categories, uncapped = set(), False
        for case, actual in zip(cases, outputs[0], strict=True):
            provider = case.get('provider')
            if case.get('full') or case.get('cancelled') or provider and provider not in ['custom', 'empty-category']:
                assert actual.get('error'), (case, actual)
                if case.get('cancelled'): assert actual['reason'] == 4, actual
                if provider == 'budget': assert actual['reason'] == 1, actual
                if provider == 'heap': assert actual['reason'] == 2, actual
                continue
            assert not actual.get('error'), (case, actual)
            assert actual['maps'] == actual['reads'] == 0, actual
            assert actual['links'] == ['10.20.30.43'], actual
            if provider:
                assert actual['category'] == ('' if provider == 'empty-category' else 'CUSTOM CATEGORY'), actual
                assert actual['payment'] == 777 and actual['maximum'] == 854, actual
                assert [actual[key] for key in ['description', 'public', 'details', 'reason']] == ['description', 'public', 'details', 'money'], actual
                assert any(f and f['title'] == 'custom-file' and f['encrypted'] == 12 for f in actual['files']), actual
                continue
            for key, value in expected(case, actual['world_date']).items():
                assert actual[key] == value, (case, key, actual[key], value)
            category = actual['category']; categories.add(category)
            uncapped |= any(f and f['encrypted'] > 7 for f in actual['files'])
            description, story = STORIES[category]
            assert actual['description'] == description, actual
            assert actual['details'] == story + (
                'It would be in your interests to remove any traces of your actions, as the company will not be pleased when they discover what you have done.\n\n'
                'TARGET COMPUTER : \nLOCATION: Victim Internal\nIP      : 10.20.30.43\n\n'
                'Send a notice of completion to\ninternal@Fixture Company.net\n\nEND'), actual
            assert actual['public'] == (
                f"Payment for this job is {actual['payment']} credits.\n"
                f"This job has been assigned an Uplink difficulty of {actual['difficulty']}.\n"
                f"An UplinkRating of {RANKS[actual['accept']]} or above will be sufficient for automatic acceptance.\n\n"
                + ('\nThe data is stored on a LAN.\n' if case.get('kind') == 64 else '')), actual
            assert actual['reason'] == 'The data will be well protected.', actual
            assert actual['target'] == 'The data is owned by Victim Company', actual
        assert categories == set(STORIES) and uncapped, (categories, uncapped)
        print(len(cases), 'ALL deletion native/default/custom, saved category, private candidate and rollback cases passed')
