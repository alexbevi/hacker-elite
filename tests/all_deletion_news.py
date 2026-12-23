# SPDX-License-Identifier: GPL-3.0-or-later
"""Native deletion-news text, selected providers and atomic live sweeps."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from session_security_reset import fixtures as reset_fixtures
from security_reset import reference, computer
from mission_generation import Random

INTRO = [
    ' found themselves in the public eye today as one of their primary computer systems suffered a complete failure, resulting in a large amount of lost data.',
    ' again found themselves in trouble as gigaquds of data where wiped from their system.  In a statement today the company claimed it had evidence that the files where deliberately deleted by a malicious hacker.',
    ' are today boosting their security systems as their file servers suffered yet another complete failure.  The company has come under attack on several occasions in the last month by hackers who have yet to be identified.',
]
PARAGRAPHS = {
    'SCIENTIFIC': ('Computer failure blaimed for research loss',
        'The data deleted was the combined results of a large scale scientific test, being conducted by {company} in order to develop new technology.',
        'In a statement today the company said that serious damage had been done and that it could cost the company millions of dollars to perform the research again.'),
    'CORPORATE': ('Major corporation suffers complete data loss',
        'The company found that masses of corporate data has been destroyed.',
        'It is not known how much this will cost the company but there is little doubt that serious damage has been done.  This level of data loss could not occur without serious repurcusions.'),
    'CUSTOMER': ("{company} loses gigaquads of customer data due to 'malicious hackers'",
        'The computer system that was damaged was used to hold customer records and sales data.  It is believed that all backups of the data were also destroyed, leading the company to believe that this was a deliberate act.',
        '{company} today issued a statement saying that they were investigating the incident.'),
    'SOFTWARE': ('Proprietary software source code deleted by hacker',
        'Upon investigating the damaged computer, the company found that much of their software that was still in development had been deleted, along with all source code and back ups.  It was claimed that the revolutionary software would dominate the market once released.',
        '{company} have undoubtably suffered a large loss here, which could cost the company millions.'),
}


def expected(category, recent, company='Fixture Company'):
    headline, second, third = PARAGRAPHS.get(category, ('', '', ''))
    intro = INTRO[0 if 0 <= recent < 2 else 1 if recent == 2 else 2]
    return headline.format(company=company), company + intro + '\n\n' + second.format(company=company) + '\n\n' + third.format(company=company)


def fixtures(root, base):
    reset_fixtures(root, base)
    model = json.loads((base / 'manifest.json').read_text())
    source = 'host.news(42,"org.example.deletion-news:headline","org.example.deletion-news:details")'
    bodies = {'news-custom': source, 'news-late': source + ';error("reset-publication-private-marker")',
              'news-empty': 'return nil', 'news-budget': 'while true do end',
              'news-heap': 'return string.rep("x",9000000)',
              'news-duplicate': source + ';' + source,
              'news-forbidden': 'host.random(0,3)',
              'news-authority': 'host.news(3,"org.example.unselected:title","org.example.unselected:details")',
              'news-invalid': 'host.news(3,"org.hackerelite.base:news.all-deletion.headline","org.hackerelite.base:news.all-deletion.details")'}
    for name in [*bodies, 'news-module', 'news-feature', 'news-signature']:
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['id'] = 'org.example.deletion-news'
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'news-feature': manifest['requires'].append('all-deletion-news-v1')
        declaration = copy.deepcopy(model['behaviors']['world.all-deletion-news'])
        declaration['script'] = 'scripts/news.lua'
        if name == 'news-signature': declaration['exports']['create']['arguments'] = ['boolean']
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.all-deletion-news': 'rule'}
        script = 'return {create=function() do ' + bodies.get(name, source) + ' end;return nil end}'
        if name == 'news-module': script = source + ';' + script
        write_json(folder / 'manifest.json', manifest)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {'headline': 'Custom deletion headline', 'details': 'Custom deletion details'}})
        (folder / 'scripts/news.lua').write_text(script)
    folder = root / 'news-counter'
    manifest = gameplay_pack(folder)
    manifest['id'] = 'org.example.deletion-counter'
    manifest['requires'].append('mission-generation-v16')
    manifest['dependencies'] = {'org.hackerelite.base': model['version']}
    declaration = copy.deepcopy(model['behaviors']['missions.generate'])
    declaration['script'] = 'scripts/counter.lua'
    manifest['behaviors'] = {'counter': declaration}
    manifest['replacements'] = {'org.hackerelite.base:missions.generate': 'counter'}
    write_json(folder / 'manifest.json', manifest)
    counter = behavior_script(base, 'missions.generate').read_text()
    assert 'host.hack_incident(target, 1)' in counter
    (folder / declaration['script']).write_text(counter.replace('host.hack_incident(target, 1)', 'host.hack_incident(target, 2)'))
    cases = [dict(category=category, recent=recent, company=company)
             for category in [*PARAGRAPHS, '', 'unknown category']
             for recent in [0, 1, 2, 3, -1, -2**31, 2**31-1]
             for company in ['Fixture Company', "Zoë's {company}%s"]]
    cases += [dict(provider=name) for name in [*bodies, 'news-module', 'news-feature', 'news-signature']]
    cases += [dict(cancelled=True), dict(category='x'*64)]
    write_json(root / 'queries.json', cases)
    random = Random(12345)
    category = list(PARAGRAPHS)[random.scaled(4)]
    native = reference([computer(accounts=[[1, 'admin']])], random.state, target=0)
    native['category'] = category
    write_json(root / 'native_reset.json', native)
    return cases


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker elite deletion news ') as directory:
        root = Path(directory); cases = fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root), 'deletion-query'], text=True, capture_output=True, timeout=120)
        assert result.returncode == 0 and not result.stderr, result.stderr
        for case, actual in zip(cases, json.loads(result.stdout), strict=True):
            provider = case.get('provider')
            if case.get('cancelled') or len(case.get('category', '')) > 63 or provider and provider != 'news-custom':
                assert actual.get('error'), (case, actual)
                if case.get('cancelled'): assert actual['reason'] == 4, actual
                if provider == 'news-budget': assert actual['reason'] == 1, actual
                if provider == 'news-heap': assert actual['reason'] == 2, actual
                continue
            assert not actual.get('error'), (case, actual)
            assert (actual['date'], actual['target'], actual['data2']) == (100, '10.20.30.41', ' '), actual
            if provider:
                assert (actual['type'], actual['headline'], actual['details']) == (42, 'Custom deletion headline', 'Custom deletion details'), actual
            else:
                assert actual['type'] == 3, actual
                assert (actual['headline'], actual['details']) == expected(case['category'], case['recent'], case['company']), (case, actual)
        records = []
        for logging in [False, True]:
            folder = root / ('logged' if logging else 'quiet'); folder.mkdir(); fixtures(folder, base)
            command = [str(binary), str(data), str(base), str(folder)]
            live = subprocess.run([*command, 'deletion-logged' if logging else 'deletion-live'], text=True, capture_output=True, timeout=150)
            assert live.returncode == 0, live.stderr
            if logging:
                assert live.stderr.count('Deletion news committed') == 4, live.stderr
                assert 'Deletion news rejected' in live.stderr and 'reason=instructions' in live.stderr, live.stderr
            else:
                assert not live.stderr, live.stderr
            saved = {str(p.relative_to(folder)): (p.read_bytes(), p.stat().st_mtime_ns)
                     for home in folder.glob('*-saved') for p in home.rglob('*') if p.is_file()}
            restored = subprocess.run([*command, 'deletion-restart'], text=True, capture_output=True, timeout=120)
            assert restored.returncode == 0 and not restored.stderr, restored.stderr
            assert saved == {str(p.relative_to(folder)): (p.read_bytes(), p.stat().st_mtime_ns)
                             for home in folder.glob('*-saved') for p in home.rglob('*') if p.is_file()}, 'Restore wrote storage'
            records.append({p.name: p.read_bytes() for p in folder.glob('*-continued.bin')})
        assert records[0] == records[1], 'Tracing changed deletion world/RNG/queue'
        print(len(cases), 'native/default/custom deletion news, exact paragraphs, atomic live sweeps and saved continuation cases passed')
