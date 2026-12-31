# SPDX-License-Identifier: GPL-3.0-or-later
"""Native destruction text/RNG, selected clean recovery and saved publication."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from mission_generation import Random
from session_security_reset import fixtures as reset_fixtures


def fixtures(root, base):
    reset_fixtures(root, base)
    model = json.loads((base / 'manifest.json').read_text())

    def pack(name, target, features, source):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = 'org.example.recovery'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'] += features
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {'hacker-elite:' + target: 'rule'}
        write_json(folder / 'manifest.json', manifest)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'headline': 'Selected recovery headline', 'details': 'Selected recovery details'}})
        (folder / 'scripts/flow.lua').write_text(source)

    news = 'host.random(0,2);host.news(42,"org.example.recovery:headline","org.example.recovery:details")'
    bodies = {
        'recovery-news-custom': news,
        'recovery-news-late': news + ';error("reset-publication-private-marker")',
        'recovery-news-budget': 'while true do end',
        'recovery-news-heap': 'local text=string.rep("x",9000000);error(text)',
        'recovery-news-hosts': 'for i=1,2000 do host.random(0,2) end',
        'recovery-news-empty': '',
        'recovery-news-duplicate': news + ';' + news,
        'recovery-news-range': 'host.random(2,1)',
        'recovery-news-invalid': 'host.news(6,"org.example.recovery:missing","org.example.recovery:details")',
        'recovery-news-authority': 'host.news(6,"org.example.unselected:headline","org.example.unselected:details")',
        'recovery-news-module': news,
        'recovery-news-feature': news,
    }
    for name, source in bodies.items():
        wrapped = 'return {create=function() do ' + source + ' end;return nil end}'
        if name == 'recovery-news-module':
            wrapped = source + ';' + wrapped
        pack(name, 'world.computer-destruction-news',
             [] if name == 'recovery-news-feature' else ['computer-destruction-news-v1'], wrapped)
    reset = behavior_script(base, 'world.security-reset').read_text()
    clean = 'host.recover_in_order(i, "report restart clear-infection acknowledge-deletion")'
    infected = 'host.recover_in_order(i, "restart untrack notify clear-infection acknowledge-deletion")'
    assert reset.count(clean) == reset.count(infected) == 1
    pack('recovery-silent', 'world.security-reset', ['security-reset-v3', 'security-offline-recovery-v1'],
         reset.replace(clean, 'host.recover_clean(i, false)').replace(infected, 'host.recover_infected(i)'))
    pack('recovery-parent-late', 'world.security-reset', ['security-reset-v3', 'security-offline-recovery-v4'],
         reset.replace(clean, clean + ';error("reset-publication-private-marker")'))
    legacy = reset.replace(clean, 'host.recover_with_effects(i, 19)')
    for name, effects in [('recovery-restart-infected', 0), ('recovery-clear-tracked', 16)]:
        pack(name, 'world.security-reset', ['security-reset-v3', 'security-offline-recovery-v3'],
             legacy.replace(infected, f'host.recover_with_effects(i, {effects})'))
    for name in ['scene-launch', 'scene-launch-failed']:
        failure = 'error("reset-publication-private-marker")' if name.endswith('-failed') else ''
        pack(name, 'world.plot-scene', ['plot-scene-v23'], '''
return {run=function(date, act, scene)
    assert(act == 7 and scene == 1)
    local target = host.choose_infection_target(2)
    assert(target == "10.20.30.41")
    host.count_infection_attempt()
    assert(host.infect_computer(target, 1.0, true))
    assert(not host.infect_computer(target, 1.25, false))
    assert(host.infect_computer("10.20.30.42", 1.5, false))
    host.schedule_scene(date + 1200, 7, 2)
    ''' + failure + '''
    return nil
end}''')
        folder = root / name
        manifest = json.loads((folder / 'manifest.json').read_text())
        if failure:
            manifest['requires'].append('plot-outbreak-v1')
        else:
            manifest['requires'].extend(('plot-outbreak-v2', 'campaign-state-v1'))
        observer = copy.deepcopy(model['behaviors']['world.plot-outbreak'])
        observer['script'] = 'scripts/observe.lua'
        manifest['behaviors']['outbreak'] = observer
        manifest['replacements']['hacker-elite:world.plot-outbreak'] = 'outbreak'
        write_json(folder / 'manifest.json', manifest)
        (folder / observer['script']).write_text('''return {observe=function(date, address, active, count)
    assert(count == 5)
    assert((active == 1 and address == "10.20.30.41") or
           (active == 2 and address == "10.20.30.42"))
    if host.campaign_state_get then
        assert(host.campaign_state_get("reported", 0) == active - 1)
        host.campaign_state_set("reported", active)
    end
    host.news(active, "org.example.recovery:headline", "org.example.recovery:details")
    return nil
end}''')
    for name in ['scene-target-fallback', 'scene-target-fallback-failed']:
        failure = 'error("reset-publication-private-marker")' if name.endswith('-failed') else ''
        pack(name, 'world.plot-scene', ['plot-scene-v23', 'internal-services-v1', 'computer-revelation-v1'], '''
return {run=function(date, act, scene)
    assert(act == 7 and scene == 2)
    local target = host.choose_infection_target(6)
    assert(target == "77.8.9.10")
    assert(host.infect_computer(target, 1.25, false))
    assert(host.choose_infection_target(6) == target)
    assert(not host.infect_computer(target, 1.5, false))
    host.schedule_scene(date + 1200, 7, 3)
    ''' + failure + '''
    return nil
end}''')
        folder = root / name
        manifest = json.loads((folder / 'manifest.json').read_text())
        factory = copy.deepcopy(model['behaviors']['world.internal-services'])
        factory['script'] = 'scripts/internal.lua'
        manifest['behaviors']['factory'] = factory
        manifest['replacements']['hacker-elite:world.internal-services'] = 'factory'
        write_json(folder / 'manifest.json', manifest)
        (folder / factory['script']).write_text('''return {internal_services=function(company)
    local address = "77.8.9.10"
    host.computer(address, company .. " Fixture Machine", company, "hacker-elite:world.computer.internal",
        "hacker-elite:world.company.name", 10, 20, true, 1, true, 2, 15, 3, 45, true, true)
    host.bank(address, 3)
    assert(host.file(address, "fixture", 1, 1, 0, 0, 1.0, 0))
    host.account(address, "admin", "fixture-code", 1)
    host.revelation_version(address, 0.0)
    return address
end}''')
    for name in ['plot-cleanup', 'plot-cleanup-failed', 'plot-cleanup-reordered', 'plot-cleanup-reordered-failed']:
        reordered = 'reordered' in name
        draw = 'assert(host.random(0, 2) == 0); remaining = remaining - 1' if reordered else 'host.random(0, 2)'
        failure = 'error("reset-publication-private-marker")' if name.endswith('-failed') else ''
        features = ['messageformat-v1', 'plot-recovery-v5', 'plot-scene-v21']
        if reordered:
            features.append('campaign-state-v1')
        gate_query = ('host.campaign_state_get("recovery-gate", -1)' if reordered
                      else 'host.campaign_recovery_gate()')
        pack(name, 'world.plot-recovery', features, '''
return {recover=function(date, address, version, remaining)
    assert((address == "10.20.30.41" and version == 1.25) or
           (address == "10.20.30.42" and version == 1.5))
    ''' + draw + '''
    assert((remaining == 0 or remaining == 1) and host.recovery_phase() == "offline")
    host.news(40 + remaining, "org.example.recovery:headline", "org.example.recovery:details")
    if remaining == 0 and ''' + gate_query + ''' == 1 and host.campaign_faction() == "arunmor"
            and host.special_completed(24) == 0
            and host.complete_special(24, false, "org.example.recovery:headline") then
        host.record_campaign_victory("org.example.recovery:headline", "SWEEP-CLEAR")
        host.notice(0, "Recovery Office", "org.example.recovery:headline",
            "org.example.recovery:headline", "org.example.recovery:details")
        host.schedule_scene(date + 3600, 4, 2)
        ''' + failure + '''
    end
    return nil
end}''')
        folder = root / name
        manifest = json.loads((folder / 'manifest.json').read_text())
        scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
        scene['script'] = 'scripts/scene.lua'
        manifest['behaviors']['scene'] = scene
        manifest['replacements']['hacker-elite:world.plot-scene'] = 'scene'
        if reordered:
            manifest['requires'] += ['security-reset-v3', 'security-offline-recovery-v4', 'computer-destruction-news-v1']
            for target, script in [('world.security-reset', 'reset'), ('world.computer-destruction-news', 'report')]:
                behavior = copy.deepcopy(model['behaviors'][target])
                behavior['script'] = f'scripts/{script}.lua'
                manifest['behaviors'][script] = behavior
                manifest['replacements']['hacker-elite:' + target] = script
            (folder / 'scripts/reset.lua').write_text(reset.replace(infected,
                'host.recover_in_order(i, "restart notify untrack clear-infection acknowledge-deletion report")'))
            (folder / 'scripts/report.lua').write_text('''return {create=function(deleted)
    assert(deleted)
    local draw = host.random(0, 2)
    host.news(42 + draw, "org.example.recovery:headline", "org.example.recovery:details")
    return nil
end}''')
        write_json(folder / 'manifest.json', manifest)
        path = folder / 'locales/en.json'
        catalog = json.loads(path.read_text())
        catalog['messages']['briefing'] = {'format': 'icu-mf1', 'text': 'Report to {contact} after cleanup.',
                                           'arguments': {'contact': 'string'}}
        write_json(path, catalog)
        arm_gate = ('host.campaign_state_set("recovery-gate", 1)' if reordered
                    else 'host.arm_campaign_recovery()')
        (folder / scene['script']).write_text('''return {run=function(date, act, scene)
    assert(act == 4 and scene == 1)
    host.assign_special(24, 3, 125, "Recovery Office", "org.example.recovery:headline",
        "org.example.recovery:details", "org.example.recovery:briefing")
    ''' + arm_gate + '''
    host.track_infection("10.20.30.41", 1.25)
    host.track_infection("10.20.30.42", 1.5)
    return nil
end}''')
    phase_policy = 'world.plot-recovery-phase-policy'
    for name, result in (('plot-phase-skipped', 'return false'), ('plot-phase-error', 'error("phase policy failed")')):
        pack(name, phase_policy, ['plot-recovery-phase-policy-v1'], f"""
return {{admits = function(phase, supported)
    assert(phase == "offline" and supported)
    {result}
end}}
""")
        path = root / name / 'manifest.json'
        manifest = json.loads(path.read_text())
        manifest['id'] = 'org.example.recovery-phase'
        write_json(path, manifest)
    cases = [dict(seed=seed, deleted=deleted) for seed in [*range(1, 51), 12345, 0xffffffff] for deleted in [False, True]]
    cases += [dict(seed=seed, deleted=True, company="Zoë's {company}%s", computer="Machine {name}'s é") for seed in range(1, 10)]
    cases += [dict(provider=name) for name in bodies]
    cases += [dict(cancelled=True), dict(seed=0), dict(company='x' * 64), dict(computer=''), dict(address='')]
    write_json(root / 'recovery-queries.json', cases)
    return cases


def expected(case):
    # Independent native stream sections, not the production catalog.
    native = json.loads((Path(__file__).parent / 'fixtures/computer-destruction-news.json').read_text())
    random = Random(case.get('seed', 12345))
    choices = [random.scaled(3) for _ in range(5)]
    args = dict(company=case.get('company', 'Fixture Company'), computer=case.get('computer', 'Fixture Computer'))
    sections = [native[key][choice].format(**args) for key, choice in zip(
        ['intro', 'method', 'impact', 'response'], choices[1:], strict=True)]
    sections[1] += native['files']['destroyed' if case.get('deleted') else 'salvaged']
    return native['headline'][choices[0]], '\n\n'.join(sections), random.state


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he offline recovery é ') as directory:
        root = Path(directory)
        cases = fixtures(root, base)

        def run(folder, mode):
            result = subprocess.run([str(binary), str(data), str(base), str(folder), mode],
                                    text=True, capture_output=True, timeout=150)
            assert result.returncode == 0, result.stderr
            assert 'reset-publication-private-marker' not in result.stderr
            return result

        run(root, 'scene-launch')
        run(root, 'plot-cleanup')
        home = root / 'plot-cleanup-saved'
        snapshot = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}
        saved = max((json.loads(contents[8:-4]) for p, (contents, _) in snapshot.items() if p.name.startswith('Agent.state')),
                    key=lambda body: body['state']['generation'])
        assert saved['version'] >= 125 and saved['state']['plot_phase'] == {'act': 4, 'scene': 1}
        assert saved['state']['campaign_state']['hacker-elite']['faction'] == 1
        assert saved['state']['campaign_state']['hacker-elite']['recovery-gate'] == 1
        assert 'plot_recovery_gate' not in saved['state']
        assert saved['state']['plot_infections'] == ['10.20.30.41', '10.20.30.42']
        assert 'plot_victory' not in saved['state']
        completed = json.loads((root / 'plot-cleanup-completed.bin').read_bytes()[8:-4])
        assert completed['version'] >= 130 and completed['state']['plot_victory']['code'] == 'SWEEP-CLEAR'
        for body in (saved, completed):
            computers = body['state']['company_world']['computers']
            assert [computer['revelation_date'] for computer in computers
                    if computer['address'] in saved['state']['plot_infections']] == [saved['state']['date']] * 2
        scoped_home = root / 'plot-cleanup-reordered-saved'
        scoped = max((json.loads(path.read_bytes()[8:-4]) for path in scoped_home.glob('Agent.state[01]')),
                     key=lambda body: body['state']['generation'])
        assert scoped['state']['campaign_state']['org.example.recovery']['recovery-gate'] == 1
        assert 'recovery-gate' not in scoped['state']['campaign_state']['hacker-elite']
        run(root, 'plot-cleanup-restart')
        assert snapshot == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}

        query = run(root, 'recovery-query')
        assert not query.stderr, query.stderr
        for case, actual in zip(cases, json.loads(query.stdout), strict=True):
            provider = case.get('provider')
            if provider and provider != 'recovery-news-custom' or case.get('cancelled') or case.get('seed') == 0 or len(case.get('company', '')) > 63 or case.get('computer') == '' or case.get('address') == '':
                assert actual.get('error'), (case, actual)
                if provider == 'recovery-news-budget': assert actual['reason'] == 1
                if provider == 'recovery-news-heap': assert actual['reason'] == 2
                if provider == 'recovery-news-hosts': assert actual['reason'] == 3
                if case.get('cancelled'): assert actual['reason'] == 4
                continue
            assert not actual.get('error'), (case, actual)
            assert (actual['date'], actual['target'], actual['data2']) == (100, '10.20.30.41', ' ')
            if provider:
                random = Random(12345); random.draw(0, 2)
                want = (42, 'Selected recovery headline', 'Selected recovery details', random.state)
            else:
                headline, details, seed = expected(case)
                want = (6 if case.get('deleted') else 5, headline, details, seed)
            assert (actual['type'], actual['headline'], actual['details'], actual['seed']) == want, (case, actual, want)
        records = []
        for logging in [False, True]:
            folder = root / ('logged' if logging else 'quiet'); folder.mkdir(); fixtures(folder, base)
            live = run(folder, 'recovery-logged' if logging else 'recovery-live')
            if logging:
                assert live.stderr.count('Offline recovery committed') == 4, live.stderr
                assert 'Destruction news rejected' in live.stderr and 'reason=instructions' in live.stderr
            else:
                assert not live.stderr, live.stderr
            snapshot = lambda: {str(p.relative_to(folder)): (p.read_bytes(), p.stat().st_mtime_ns)
                for home in folder.glob('*-saved') for p in home.rglob('*') if p.is_file()}
            saved = snapshot()
            assert not run(folder, 'recovery-restart').stderr
            assert snapshot() == saved, 'Read-only recovery continuation wrote storage'
            records.append({p.name: p.read_bytes() for p in folder.glob('recovery-*.bin')})
        assert records[0] == records[1], 'Tracing changed recovery world, RNG or schedule'
    print(len(cases), 'destruction news vectors, selected offline publication and two saved phases passed')
