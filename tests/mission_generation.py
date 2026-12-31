# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected generation, rollback, opening and independent numeric vectors."""
from fractions import Fraction as F
from hashlib import sha256
from pathlib import Path
import json
import struct
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from session_startup import fixtures as prepare_startup_resources
from tiff_probe import tiff


def prepare_generation_resources(resources):
    resources.mkdir()
    dataset = {
        'data': [('data/wordlist.txt', b'alpha beta gamma\n')],
        'graphics': [('graphics/worldmaplarge_mask_defcon.tif', tiff(594, 315, 3, b'\xff' * (594 * 315 * 3)))],
    }
    for name in ('data', 'graphics', 'loading', 'sounds', 'music', 'fonts'):
        (resources / (name + '.dat')).write_bytes(archive(dataset.get(name, [])))


def binary32(value):
    return F(struct.unpack('<f', struct.pack('<f', float(value)))[0])


class Random:
    def __init__(self, seed):
        self.state = seed

    def draw(self, low, high):
        self.state ^= self.state >> 13
        self.state ^= (self.state << 21) & 0xffffffff
        self.state ^= self.state >> 11
        return low + ((self.state * 0xDEADBF03) & 0xffffffff) % (high - low + 1)

    def scaled(self, bound):
        return self.draw(0, (1 << 31) - 1) * bound // (1 << 31)

    def password_word(self, words):
        capacity = 100 * ((len(words) + 99) // 100)
        while True:
            slot = self.scaled(capacity)
            if slot < len(words):
                return words[slot]

    def normal(self, mean, variation):
        total = F(0)
        for _ in range(12):
            last = total + F(self.draw(0, 0x7fffffff), 1 << 31)
            total = binary32(last)
        return max(mean - variation, min(mean + variation, mean + F(variation, 3) * (last - 6)))


def expected(seed, date, attempts=20, live=False, connected=None, sparse=False, occupied=()):
    # Rational arithmetic plus explicit binary32 stores independently model the
    # recovered x87 expressions. These vectors do not compare native libc seeds.
    from all_theft_generation import expected as all_theft
    random = Random(seed)
    draw, normal = random.draw, random.normal

    occupied = list(occupied)
    deliveries = {}
    banks = [{'address': address, 'capacity': 0, 'files': []}
             for address in ['10.20.30.41', '10.20.30.43']]
    if sparse:
        banks[1].update(capacity=16, files=[None, {"id":2,"title":"background","size":2,"encrypted":0,"start":8}])
    offers, next_id = [], 2
    theft_descriptions = ["Steal important data from a rival company's file server",
                    'Access a remote system and copy important data files',
                    'Gain access to a rival system and steal research files']
    deletion_descriptions = ['Find and destroy crucial data on a mainframe',
                             'Break into a rival computer system and sabotage files',
                             'Hack into a computer and delete key files']
    for _ in range(attempts):
        kind = draw(0, 0x7fffffff) * 100 // (1 << 31)
        employer = random.scaled(2) + 1
        # Rank 1's native weights are 40/40/5/15 for types 1/2/3/4.
        if kind >= 85:
            family = random.scaled(3)
            normal(3 + family, 2)  # Difficulty comes before the missing service lookup.
            continue
        if kind >= 80:
            continue
        kind = 1 if kind < 40 else 2
        family = random.scaled(2)
        target = random.scaled(2) + 1
        if target == employer:
            continue
        if family == 1:
            bank = banks[target - 1]
            previous = deliveries.get(employer) if kind == 1 else None
            case = dict(kind=2, initial=not live, connected=connected == bank['address'],
                files=bank['files'], capacity=bank['capacity'], prefix=['Fixt','Anot'][target-1],
                occupied=occupied, reuse=bool(previous), deletion=kind == 2)
            if previous:
                case.update(delivery_address=previous['delivery'], delivery_capacity=previous['delivery_capacity'])
            result = all_theft(case, date, random)
            if kind == 1:
                deliveries[employer] = result
                if not previous:
                    occupied.append(result['location'])
            bank.update(capacity=result['capacity'], files=[None if file is None else
                {key:file[key] for key in ['id','title','size','encrypted','start']} for file in result['files']])
            offers.append(dict(id=next_id, type=kind, target=bank['address'], title='ALL',
                contact=['internal@Fixture Company.net','jobs@Another'][employer-1], payment=result['payment'],
                maximum=result['maximum'], difficulty=result['difficulty'], minimum=result['minimum'],
                accept=result['accept'], date=result['date'], description=({
                    'SCIENTIFIC':'Destroy scientific research currently in progress',
                    'CORPORATE':'Destroy corporate data of a rival company',
                    'CUSTOMER':'Destroy customer records on a sales system',
                    'SOFTWARE':'Destroy rival software in development'} if kind == 2 else {
                    'SCIENTIFIC':'Steal valuable scientific research documents',
                    'CORPORATE':'Copy large and secure corporate database',
                    'CUSTOMER':'Break into High Security System and steal customer records',
                    'SOFTWARE':'Copy proprietary source code database'})[result['category']]))
            if kind == 2:offers[-1]['category'] = result['category']
            next_id += 1
            continue
        difficulty = max(2, int(normal(2, 2)))
        mean = difficulty * (800 if kind == 2 else 900)
        payment = int(binary32(normal(mean, binary32(F(mean) * F(0.3)))))
        payment = int(F(payment, 100)) * 100
        acceptance = min(10, difficulty + random.scaled(2))
        size_value = normal(difficulty, binary32(F(difficulty, 3)))
        size = int(size_value) + 1 if kind == 2 else int(binary32(size_value) + 1)
        title = ['Fix', 'Ano'][target - 1] + '-data-' + str(random.scaled(99999))
        encrypted = 0 if kind == 2 or difficulty == 2 else min(7, int(normal(difficulty, difficulty // 2)))
        bank = banks[target - 1]
        files = bank['files']
        if bank['capacity'] - sum(file['size'] for file in files if file) < size:
            bank['capacity'] += size + 2
        index = 0 if not files else random.scaled(len(files))
        new_file = {'id': max([file['id'] for file in files if file] + [0]) + 1, 'title': title, 'size': size,
                    'encrypted': encrypted, 'start': 0}
        if files:
            if files[index]:
                files.append(files[index])
            files[index] = new_file
        else:
            files.append(new_file)
        if bank["address"] != connected:
            files[:] = [file for file in files if file]
            for _ in range(len(files)):
                left, right = random.scaled(len(files)), random.scaled(len(files))
                files[left], files[right] = files[right], files[left]
        if bank['address'] != connected:
            start = 0
            for file in files:
                file['start'] = start
                start += file['size']
        description = (deletion_descriptions if kind == 2 else theft_descriptions)[random.scaled(3)]
        created = date - random.scaled(96) * 3600 - random.scaled(60) * 60
        if live:
            created = date
        offers.append({'id': next_id, 'type': kind, 'target': bank['address'], 'title': title,
                       'contact': ['internal@Fixture Company.net', 'jobs@Another'][employer - 1],
                       'payment': payment, 'maximum': int(F(payment) * F(1.1)), 'difficulty': difficulty, 'minimum': min(10, difficulty),
                       'accept': acceptance, 'date': created, 'description': description})
        next_id += 1
    offers.sort(key=lambda offer: -offer['date'])
    return {'seed': random.state, 'next': next_id, 'offers': offers, 'banks': banks}


if __name__ == '__main__':
    binary, data, base, probe = (Path(value).resolve() for value in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='hacker élite missions ') as directory:
        root = Path(directory)
        source = '''return {file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function() return "declined" end,initialize=function(date, rank)
  host.random(0, 99)
  host.bank_resize(4, 8)
  local id = host.file_offer(1,1, 4, "Lua-owned-brief", 3, 0, 0, 2, 777, 0, 0, date,
    "hacker-elite:world.company.name", "hacker-elite:missions.theft.description.rival",
    "org.example.generation:public", "org.example.generation:details")
  host.offer_text(id, "employer", "company", host.company_name(1))
  return nil
end}'''
        recurring_exports = '''return {file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function() return "declined" end,initialize=function() return nil end, generate=generate,
  next_deadline=function(date,initial) return initial and date or date+10 end}
'''
        live = """local function generate(date, rank, connected)
  host.random(0, 99)
  host.bank_resize(4, 128)
  local title = "Live-" .. host.offer_count()
  local id = host.file_offer(1,1, 4, title, 1, 0, 0, 2, 777 + rank, 0, 0, date,
    "hacker-elite:world.company.name", "hacker-elite:missions.theft.description.rival",
    "org.example.generation:public", "org.example.generation:details")
  host.offer_text(id, "employer", "company", host.company_name(1))
  return nil
end
""" + recurring_exports
        variants = {
            'recurring': live,
            'no-offer': 'local function generate() host.random(0, 999); return nil end\n' + recurring_exports,
            'live-facts-error': live,
            'live-error': live.replace('  return nil\nend', '  error("live failure after file/offer")\nend'),
            'cadence-error': live.replace('or date+10', 'or date'),
            'custom': source,
            'multiple-features': source.replace('return nil', 'assert(type(host.company_index_count) == "function"); return nil', 1),
            'custom-deletion': source.replace('host.file_offer(1,1,', 'host.file_offer(2,1,'),
            'custom-encrypted': source.replace('"Lua-owned-brief", 3, 0, 0,', '"Lua-owned-brief", 3, 17, 0,'),
            'bad-encryption-negative': source.replace('"Lua-owned-brief", 3, 0, 0,', '"Lua-owned-brief", 3, -1, 0,'),
            'bad-encryption-overflow': source.replace('"Lua-owned-brief", 3, 0, 0,', '"Lua-owned-brief", 3, 2147483648, 0,'),
            'old-command': source.replace('"Lua-owned-brief", 3, 0, 0,', '"Lua-owned-brief", 3, 0,'),
            'old-feature': source,
            'bad-kind': source.replace('host.file_offer(1,1,', 'host.file_offer(3,1,'),
            'facts-error': source,
            'late-error': source.replace('return nil', 'error("failed after file and offer")'),
            'budget': source.replace('return nil', 'while true do end'),
            'module-host': 'host.company_count()\n' + source,
            'bad-title': source.replace('"Lua-owned-brief"', '"ALL"'),
            'bad-bank': source.replace('host.bank_resize(4, 8)', 'host.bank_resize(4, 0)'),
            'bad-target': source.replace('host.file_offer(1,1, 4,', 'host.file_offer(1,1, 3,'),
            'bad-date': source.replace('0, 0, date,', '0, 0, 0,'),
            'bad-catalog': source.replace(':public"', ':missing"'),
            'bad-signature': source,
            'no-feature': source,
            'bad-move': source.replace('return nil', 'host.offer_move(1, 1); return nil'),
        }
        model = json.loads((base / 'manifest.json').read_text())
        for name, source in (
            ('generation-seed-off',
             'return {seed_allowed=function(company, board, offers) assert(company and board and offers == 0); '
             'return false end}'),
            ('generation-seed-guard', 'return {seed_allowed=function() error("Saved generation bypasses eligibility") end}'),
        ):
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            target = 'missions.generation-opening'
            manifest['behaviors'] = {'opening': dict(model['behaviors'][target], script='scripts/flow.lua')}
            manifest['replacements'] = {f'hacker-elite:{target}': 'opening'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/flow.lua').write_text(source, encoding='utf-8')
        for name, body in {
            'generation-handler-legacy': 'host.apply(); host.reschedule(host.next_deadline())',
            'generation-handler-named-only': 'assert(host.apply == nil and host.next_deadline == nil); '
                                             'host.generate_mission_offer(); '
                                             'host.reschedule(host.mission_generation_deadline(deadline))',
            'generation-handler-invalid-binding': 'host.apply(); host.reschedule(host.next_deadline())',
            'generation-handler-defer': 'host.reschedule(host.mission_generation_deadline(deadline) + 45)',
            'generation-handler-error': 'host.generate_mission_offer(); host.reschedule(deadline)',
            'generation-handler-incomplete': 'host.prepare_mission_generation(); '
                                             'host.reschedule(host.mission_generation_deadline(deadline))',
        }.items():
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            if name == 'generation-handler-incomplete':
                manifest['requires'].extend(['mission-generation-v25', 'mission-generation-effects-v1'])
            event = 'events.mission-generation'
            declaration = dict(model['behaviors'][event], script='scripts/flow.lua')
            declaration.pop('imports', None)
            manifest['behaviors'] = {'event': declaration}
            manifest['replacements'] = {f'hacker-elite:{event}': 'event'}
            if name in {'generation-handler-named-only', 'generation-handler-invalid-binding'}:
                target = 'world.offer-generation-compatibility'
                manifest['behaviors']['compatibility'] = dict(model['behaviors'][target], script='scripts/compatibility.lua')
                manifest['replacements'][f'hacker-elite:{target}'] = 'compatibility'
                binding = ('host.bind("mission-generation", false)' if name == 'generation-handler-named-only'
                           else 'host.bind("mission-generation-staged", true)')
                (folder / 'scripts/compatibility.lua').write_text(
                    'return {bind = function(owner, event, has_generation)\n'
                    '  if owner == "hacker-elite" and event == "mission-generation" then\n'
                    f'    assert(not has_generation); {binding}\n'
                    '  end\n  return nil\nend}\n', encoding='utf-8')
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/flow.lua').write_text(
                'return {accepts=function(payload) return payload=="" end,'
                f'dispatch=function(_, deadline) {body}; return nil end}}', encoding='utf-8')
        source_exports = model['behaviors']['missions.generate']['exports']
        for name, script in variants.items():
            if 'generate=generate' not in script:
                script = script.replace('end}', 'end, generate=function() return nil end, next_deadline=function(date,initial) return initial and date or date+43200 end}')
            folder = root / name
            (folder / 'scripts').mkdir(parents=True)
            (folder / 'locales').mkdir()
            (folder / 'scripts/generation.lua').write_text(script)
            manifest = {'format_version': 1, 'id': 'org.example.generation', 'version': '1.0.0',
                        'title': 'Changed initial file offers', 'requires': ['catalogs-v1', 'messageformat-v1',
                        'behaviors-v1', 'mission-generation-v15'], 'default_locale': 'en',
                        'catalogs': {'en': 'locales/en.json'}, 'dependencies': {'hacker-elite': model['version']},
                        'script_api': 1, 'lua': '5.5', 'behaviors': {'generate': {'script': 'scripts/generation.lua',
                        'state_schema': None, 'exports': {'initialize': {'function': 'initialize',
                        'arguments': ['integer', 'integer'], 'result': 'nil'}},
                        'limits': {'heap_bytes': 1048576, 'instructions': 100000, 'host_calls': 4096}}},
                        'replacements': {'hacker-elite:missions.generate': 'generate'},
                        'provenance': {'author': 'Hacker Elite contributors', 'license': 'GPL-3.0-or-later',
                                       'source': 'Synthetic replacement for atomic generation checks.'}}
            manifest['behaviors']['generate']['exports'].update({k:v for k,v in source_exports.items() if k != 'initialize'})
            if name in ['facts-error', 'live-facts-error']:
                manifest['requires'].append('mission-contact-facts-v1')
                manifest['behaviors']['facts'] = {'script':'scripts/facts.lua', 'state_schema':None, 'exports':{
                    'mission':{'function':'mission','arguments':[],'result':'boolean'},
                    'convictions':{'function':'convictions','arguments':[],'result':'string'}}}
                manifest['replacements']['hacker-elite:missions.contact-facts'] = 'facts'
                (folder / 'scripts/facts.lua').write_text('''return {convictions=function() return "None" end,
mission=function()
    host.terms(host.mission_integer("payment"),"","","")
    if host.mission_text("producer") == "hacker-elite:missions.generate" then
        error("fact failure after generated file and offer")
    end
    return true
end}''')
            if name == 'custom':
                manifest['requires'].extend(['mission-contact-facts-v2', 'optional-exports-v1'])
                facts = dict(model['behaviors']['missions.contact-facts'], script='scripts/facts.lua')
                manifest['behaviors']['facts'] = facts
                manifest['replacements']['hacker-elite:missions.contact-facts'] = 'facts'
                (folder / 'scripts/facts.lua').write_text("""return {
prepare=function(count)
    for index = 1, count do
        if host.candidate_source(index) == "offer" and host.candidate_text(index, "file") == "Lua-owned-brief" then
            host.prepare_mission(index)
        end
    end
    return nil
end,
convictions=function() error("Unexpected history request") end,
mission=function()
    assert(host.mission_integer("payment") == 777)
    host.terms(809, "", "", "")
    return true
end}
""", encoding='utf-8')
            if name == 'no-offer':
                event = 'events.mission-generation'
                manifest['requires'].extend(['pack-mission-offer-effects-v1', 'pack-event-cadence-v1'])
                manifest['behaviors']['event'] = dict(model['behaviors'][event], script='scripts/event.lua')
                manifest['behaviors']['event'].pop('imports', None)
                manifest['replacements']['hacker-elite:' + event] = 'event'
                (folder / 'scripts/event.lua').write_text("""
return {
    accepts = function(payload) return payload == "" end,
    dispatch = function()
        host.apply_mission_offer_generation("org.example.generation:generate")
        host.reschedule(host.event_deadline("missions.generate"))
        return nil
    end,
}
""", encoding='utf-8')
            if name == 'bad-signature':
                manifest['behaviors']['generate']['exports']['initialize']['arguments'] = []
            if name == 'multiple-features':
                manifest['requires'].append('mission-generation-v25')
            if name == 'no-feature':
                manifest['requires'].remove('mission-generation-v15')
            if name == 'old-feature':
                manifest['requires'] = ['mission-generation-v6' if value == 'mission-generation-v15' else value
                                        for value in manifest['requires']]
            (folder / 'manifest.json').write_text(json.dumps(manifest))
            (folder / 'locales/en.json').write_text(json.dumps({'format_version': 1, 'locale': 'en', 'messages': {
                'public': 'Custom terms', 'details': {'format': 'icu-mf1',
                'text': 'Send {target_file} to {contact}.', 'arguments': {'target_file': 'string', 'contact': 'string'}}}}))
        resources = root / 'reset-resources'
        (resources / 'data').mkdir(parents=True)
        for name in ('data', 'graphics', 'loading', 'sounds', 'music', 'fonts'):
            (resources / (name + '.dat')).write_bytes(archive([]))
        (resources / 'data/wordlist.txt').write_text('alpha ' * 100)
        prepare_generation_resources(root / 'all-file-resources')
        result = subprocess.run([str(binary), str(data), str(base), str(root)], capture_output=True,
                                text=True, check=False, timeout=90)
        assert 'generation-private-key' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        cases = [json.loads(line) for line in result.stdout.splitlines()]
        no_offers = [case for case in cases if 'no_offer' in case]
        assert [case['no_offer'] for case in no_offers] == ['default', 'custom', 'missing-cohort']
        for case in no_offers:
            seed = case['input']
            if case['no_offer'] == 'default':
                wanted = []
                for index in range(2):
                    attempt = expected(seed, case['date'] + index * 43200 + 1, 1, live=True)
                    assert not attempt['offers']
                    seed = attempt['seed']
                    wanted.append(seed)
            elif case['no_offer'] == 'missing-cohort':
                random = Random(seed)
                wanted = []
                # Rank 9 assigns tickets 5..44 to framing and 75..99 to Remove User.
                for ticket, employer in ((37, 0), (91, 1)):
                    assert random.scaled(100) == ticket
                    assert random.scaled(2) == employer
                    wanted.append(random.state)
            else:
                assert expected(seed, case['date'] + 1, 1, live=True)['offers']
                random = Random(seed)
                wanted = []
                for _ in range(2):
                    random.draw(0, 999)
                    wanted.append(random.state)
            assert case['seeds'] == wanted, case
        paired, = [case for case in cases if case.get('paired_generation')]
        assert not expected(paired['input'], paired['date'], 1, live=True)['offers']
        two_attempts = expected(paired['input'], paired['date'], 2, live=True)
        assert len(two_attempts['offers']) == 1 and paired['result'] == two_attempts, paired
        vectors = [case for case in cases if 'no_offer' not in case and not case.get('paired_generation')]
        assert len(vectors) == 35
        assert [v['input'] for v in vectors[:5]] == [1, 12345, 0xffffffff, 0xabcdef01, 314159]
        for vector in vectors:
            assert vector['result'] == expected(vector['input'], vector['date'], 1 if vector.get('live') else 20, vector.get('live', False), vector.get('connected'), vector.get('sparse', False), vector['occupied']), vector
        record = root / 'opening-probe.state'
        wide_record = root / 'opening-probe-many-sites.state'
        accounts_record = root / 'opening-probe-accounts.state'
        profiles = root / 'profiles'
        profile_paths = set(profiles.iterdir())
        paths = [record, wide_record, accounts_record, *profile_paths]
        before = {path: (path.read_bytes(), path.stat().st_mtime_ns) for path in paths}

        def observe(record_path):
            command = [str(probe), '--restore', str(record_path), str(profiles), 'Agent', str(data), str(base),
                       '--observe-initial-offers', 'macos', str(root / 'all-file-resources')]
            result = subprocess.run(command, capture_output=True, text=True, check=True, timeout=20)
            assert not result.stderr
            for private in ('generation-private-key', 'private-bank-password-', 'Saved owner é'):
                assert private not in result.stdout
            return result.stdout

        first = observe(record)
        assert first == observe(record)
        wide = json.loads(observe(wide_record))
        accounts = json.loads(observe(accounts_record))
        assert set(profiles.iterdir()) == profile_paths
        assert {path: (path.read_bytes(), path.stat().st_mtime_ns) for path in paths} == before
        observation = json.loads(first)
        assert observation['financial_account_order'] is None
        assert accounts['financial_account_order'][0] == {
            'address': '10.20.30.41', 'account_numbers': [50, 3, 6],
        }
        for report, path in ((observation, record), (wide, wide_record), (accounts, accounts_record)):
            state = json.loads(before[path][0][8:-4])['state']
            world = state['company_world']
            companies = {company['name']: company.get('native_name', company['name'])
                         for company in world['companies']}
            targetable = {host['address']: host['targetable'] is True for host in state['hosts']}
            assert report['computers'] == [
                dict(address=row['address'], name=row['name'], company=companies[row['company']],
                     type=row['security']['type'], running=row['running'], targetable=targetable[row['address']])
                for row in world['computers']
            ]
        assert len(wide['computers']) > 128 and not wide['computers'][-1]['targetable']
        assert observation['checkpoint_sha256'] == sha256(before[record][0]).hexdigest()
        assert wide['checkpoint_sha256'] == sha256(before[wide_record][0]).hexdigest()
        reference = vectors[1]['result']
        assert observation['initial_random_state'] == 12345 and observation['random_state'] == reference['seed']
        assert observation['offers'] == [
            {key: offer[key] for key in ('id', 'type', 'date', 'payment', 'difficulty')}
            for offer in reference['offers']
        ]
        trace = observation['requests']
        assert trace[:3] == [
            dict(operation='company_index', first=1, second=2, result=1),
            dict(operation='company_index', first=2, second=2, result=2),
            dict(operation='computer_index', first=1, second=4, result=1),
        ], trace[:3]
        random = Random(12345)
        draws = [row for row in trace if row['operation'] in ('random31', 'random')]
        assert draws[:2] == [
            dict(operation='random31', first=0, second=0x7fffffff, result=random.draw(0, 0x7fffffff)),
            dict(operation='random', first=0, second=0x7fffffff, result=random.draw(0, 0x7fffffff)),
        ], draws[:2]
        assert len(draws) == 128
        assert all(
            row['operation'] in ('company_index', 'computer_index') for row in wide['requests'][:128]
        )
        assert wide['requests'][128:] == draws
        assert wide['initial_random_state'] == observation['initial_random_state']
        assert wide['random_state'] == observation['random_state'] and wide['offers'] == observation['offers']
        resources = root / 'standalone-opening'
        resources.mkdir()
        prepare_startup_resources(resources, base)
        mounted_files = {path: path.stat().st_mtime_ns for path in resources.rglob('*') if path.is_file()}
        command = [str(probe), '--observe-new-opening', 'macos', str(resources), 'defcon', '7', str(data), str(base)]
        opened = subprocess.run(command, capture_output=True, text=True, check=True, timeout=240)
        fresh = json.loads(opened.stdout)
        assert fresh['opening_seed'] == 7 and fresh['rank'] == 0 and fresh['map'] == 'defcon'
        assert fresh['companies'] and any(bank['account_count'] for bank in fresh['financial_banks'])
        assert fresh['financial_banks'] == [
            dict(address=row['address'], account_count=len(row['account_numbers']))
            for row in fresh['financial_account_order']
        ]
        assert {bank['address'] for bank in fresh['financial_banks']} <= {
            computer['address'] for computer in fresh['computers']
        }
        draws = [row for row in fresh['requests'] if row['operation'] in ('random', 'random31')]
        assert draws and fresh['initial_random_state'] != fresh['random_state'] and fresh['offers']
        assert {path: path.stat().st_mtime_ns for path in resources.rglob('*') if path.is_file()} == mounted_files
        assert {o['type'] for v in vectors for o in v['result']['offers']} == {1, 2}
        assert any(o['type'] == 2 and o['title'] == 'ALL' for v in vectors for o in v['result']['offers'])
        assert any(v.get('live') and any(o['type'] == 2 for o in v['result']['offers']) for v in vectors)
        assert any(f and f['encrypted'] >= 5 for v in vectors for b in v['result']['banks'] for f in b['files'])
        assert any(v.get('live') and any(f and f['encrypted'] > 0 for b in v['result']['banks'] for f in b['files']) for v in vectors)
        print('35 generation vectors, no-offer recurrence, event order, rollback, opening and saved continuation passed')
