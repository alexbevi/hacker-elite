# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent framing vectors and composed scheduled births."""
from fractions import Fraction as F
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from fixtures.internal_services import ConstructorRandom, expected as internal_services, extended
from mission_generation import binary32
from remove_computer_generation import fixtures, pack
from remove_user_generation import preorder


def company(random, companies):
    while True:
        selected = companies[random.draw(0, len(companies) - 1)]
        if selected['type'] != 0 and selected['name'] == 'Fixture Company':
            return selected


def terms(random):
    difficulty = min(10, max(9, int(random.normal(9, 2))))
    mean = binary32(F(difficulty * 2200))
    deviation = binary32(extended(mean * F(0.3)))
    quote = int(F(int(binary32(random.normal(mean, deviation))), 100)) * 100
    acceptance = min(10, difficulty + random.draw(0, 2))
    return difficulty, quote, acceptance, random.draw(0, 2)


def seed(branch, actors, difficulty=None):
    companies = [{'type': 2, 'name': 'Fixture Company'}] + [{'type': 0}] * 7
    for candidate in range(1, 1000):
        random = ConstructorRandom(candidate)
        if random.draw(0, 2**31 - 1) * 100 // 2**31 >= 30:
            continue
        company(random, companies)
        random.draw(0, actors - 1)
        rank, _, _, crime = terms(random)
        if crime == branch and (difficulty is None or difficulty == rank):
            return candidate
    raise AssertionError('Missing framing vector')


def empty_bank_recurrence():
    companies = [{'type': 2, 'name': 'Fixture Company'}] + [{'type': 0}] * 7
    for candidate in range(1, 1000):
        random = ConstructorRandom(candidate)
        kind_draw = random.draw(0, 2**31 - 1) * 100 // 2**31
        if not 30 <= kind_draw < 60:
            continue
        company(random, companies)
        for _ in range(2):
            random.draw(0, 0)  # The only running public bank, on both sides.
        for _ in range(24):
            random.draw(0, 2**31 - 1)  # Difficulty and payment normals.
        random.draw(0, 2)  # Acceptance. No account draws for either side.
        after_decline = random.state
        if random.draw(0, 2**31 - 1) * 100 // 2**31 >= 30:
            continue
        company(random, companies)
        random.draw(0, 2)  # The three eligible people are unchanged.
        if terms(random)[-1] != 1:
            continue
        random.draw(0, 0)
        random.draw(0, 95)
        random.draw(0, 59)
        return dict(seed=candidate, after_decline=after_decline, after_offer=random.state)
    raise AssertionError('Missing empty-bank recurrence vector')


def bank_birth(random, before):
    occupied = [(host['x'], host['y']) for host in before['hosts']]
    for _ in range(33):
        x, y = random.draw(0, 592), random.draw(0, 313)
        if not any(abs(x - a) <= 1 and abs(y - b) <= 1 for a, b in occupied):
            break
    address = '.'.join(str(value) for value in reversed([random.draw(0, 999) for _ in range(4)]))
    previous = random.draw(0, 999998)
    random.draw(0, 2)
    word = list(['alpha', 'beta', 'gamma'][random.draw(0, 2)].ljust(8, '\0'))
    for _ in range(random.draw(0, 4)):
        word[random.draw(0, 7)] = chr(97 + random.draw(0, 25))
    return address, previous, ''.join(word).split('\0')[0]


def verify(case, observed, initial):
    before, after = observed['before'], observed['after']
    random = ConstructorRandom(initial)
    assert random.draw(0, 2**31 - 1) * 100 // 2**31 < 30
    companies = before['company_world']['companies']
    company(random, companies)
    people = [person for person in preorder(observed['actors']) if person['eligible']]
    if case == 'frame-person':
        assert not people
        random.draw(0, 0)
        person = dict(name='ALL', local='10.20.30.40')
        assert after['population']['people'][-1]['name'] == 'ALL'
    else:
        person = people[random.draw(0, len(people) - 1)]
    difficulty, quote, acceptance, branch = terms(random)
    crime = ['HACKING', 'FINANCIAL', 'DESTROYALL'][branch]
    site = ''
    if branch:
        captured = before['company_world']['computers']
        flags = {host['address']: host['targetable'] for host in before['hosts']}
        first = {}
        for computer in captured:
            first.setdefault(computer['name'], computer)
        ordered = [first[item['name']] for item in preorder(captured)]
        mask = 8 if branch == 1 else 2
        pool = [item['address'] for item in ordered if item['security']['type'] & mask and item['running'] and
                flags[item['address']] and item['company'] != 'Government']
        if pool:
            site = pool[random.draw(0, len(pool) - 1)]
        else:
            owner = company(random, companies)
            if case == 'frame-bank-custom':
                site, previous, password = '10.20.30.98', 4321, 'custom-key'
                random.draw(0, 0)
            elif branch == 1:
                site, previous, password = bank_birth(random, before)
            else:
                born = internal_services(dict(seed=random.state, size=owner['size'], company=owner['name']), before)
                site = born['address']
                random = ConstructorRandom(born['seed'])
            new = after['company_world']['computers'][-1]
            assert new['address'] == site and new['security']['type'] == mask and new['company'] == owner['name']
            if branch == 1:
                bank = after['financial']['banks'][-1]
                assert bank['host'] == site and bank['previous_number'] == previous and bank['accounts'] == []
                assert new['password_challenge'] == dict(password=password, difficulty=300)
                assert new['cypher_difficulty'] == 300
    random.draw(0, 95)
    random.draw(0, 59)
    payment = int(extended(F(quote) * F(1.2))) if site else quote
    offer = after['mission_board']['offers'][0]
    mission = offer['mission']
    assert mission['frame_user_crime'] == crime and mission['target'] == site
    assert mission['data'] == person['name'] and mission['links'] == [person['local']] + ([site] if site else [])
    if case == 'frame-shared-site':
        assert mission['links'] == [site, site]
    assert mission['difficulty'] == difficulty and mission['payment'] == payment
    assert offer['minimum_rating'] == difficulty and offer['accept_rating'] == acceptance
    assert offer['date'] == before['date'] and after['random_state'] == random.state
    assert offer['public_details']['arguments']['payment']['value'] == quote
    contact = mission['contact_terms']
    assert contact['maximum_payment'] == int(extended(F(payment) * F(1.1)))
    assert bool(contact['security_information']) == (branch != 2)


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he framing generation ') as directory:
        root = Path(directory)
        fixtures(root, base)
        custom_bank = '''return {public_bank=function(company)
            local address = "10.20.30.98"
            host.computer(address, "Fixture custom bank", company, "org.hackerelite.base:world.computer.bank",
                "org.hackerelite.base:world.company.name", 555, 44, true, 1, true, 8, 5, 9, 100, true, true)
            host.financial_bank(address, 4321)
            host.password_challenge(address, "custom-key", 300)
            host.challenges(address)
            host.cypher(address, 300)
            host.challenge(address, "password", 10)
            host.random(0,0)
            return address
        end}'''
        pack(root, base, 'frame-bank-factory', [('world.public-bank', 'public-bank-v1', custom_bank)])
        pack(root, base, 'frame-bad-factory', [('world.public-bank', 'public-bank-v1',
             custom_bank.replace('return address', 'error("frame-factory-private")'))])
        custom_person = '''return {create=function(kind)
            host.world()
            local id = host.person("ALL", 28, "10.20.30.40", "10.20.30.40", "10.20.30.40", 2, 1, true)
            host.person_status(id, 0)
            host.capture_naming_pools("Ada", "Jones", "")
            host.random(0,0)
            return id
        end}'''
        pack(root, base, 'user-factory', [('world.person-factory', 'person-factory-v1', custom_person)])
        cases = [
            ('frame-hacking', 0, 0), ('frame-financial', 1, 0), ('frame-destruction', 2, 0),
            ('frame-bank-birth', 1, 8), ('frame-internal-birth', 2, 2), ('frame-shared-site', 2, 0),
            ('frame-bank-custom', 1, 8), ('frame-person', 0, 0), ('frame-bad', 1, 8),
        ]
        for case, branch, empty_mask in cases:
            initial = seed(branch, 1 if case == 'frame-person' else 3, 10 if branch == 1 else None)
            write_json(root / (case + '.json'), dict(seed=initial, empty_mask=empty_mask))
            result = subprocess.run([str(binary), str(data), str(base), str(root), '--' + case],
                                    capture_output=True, text=True, timeout=90)
            assert result.returncode == 0, (case, result.stderr)
            if case != 'frame-bad':
                verify(case, json.loads((root / (case + '-observed.json')).read_text()), initial)
        result = subprocess.run([str(binary), str(data), str(base), str(root), '--frame-restore'],
                                capture_output=True, text=True, timeout=90)
        assert result.returncode == 0, result.stderr
        write_json(root / 'frame-empty-bank-recurrence.json', empty_bank_recurrence())
        for case in ['--frame-bank-recurrence', '--frame-bank-custom-recurrence']:
            result = subprocess.run([str(binary), str(data), str(base), str(root), case],
                                    capture_output=True, text=True, timeout=90)
            assert result.returncode == 0, (case, result.stderr)
        print('Framing vectors, scheduled factories, rollback and saved bank recurrence passed')
