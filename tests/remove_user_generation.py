# SPDX-License-Identifier: GPL-3.0-or-later
"""Native Remove User offer vectors and checked scheduled person birth."""
from fractions import Fraction as F
from pathlib import Path
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from fixtures.internal_services import ConstructorRandom, extended
from mission_generation import binary32
from remove_computer_generation import fixtures, pack


def preorder(actors):
    if not actors:
        return []
    first, *rest = actors
    return [first] + preorder([row for row in rest if row['name'] <= first['name']]) + preorder(
        [row for row in rest if row['name'] > first['name']])


def verify(mode, observed, seed):
    before, after = observed['before'], observed['after']
    random = ConstructorRandom(seed)
    assert random.draw(0, 2**31 - 1) * 100 // 2**31 >= 70
    companies = before['company_world']['companies']
    while companies[random.draw(0, len(companies) - 1)]['name'] != 'Fixture Company':
        pass
    difficulty = max(8, int(random.normal(8, 2)))
    mean = binary32(F(difficulty * 1900))
    deviation = binary32(extended(F(difficulty * 1900) * F(0.3)))
    payment = int(F(int(binary32(random.normal(mean, deviation))), 100)) * 100
    acceptance = min(10, difficulty + random.draw(0, 2))
    offer = after['mission_board']['offers'][0]
    mission = offer['mission']
    pool = [row['name'] for row in preorder(observed['actors']) if row['eligible']]
    if mode == 'user':
        assert len(pool) >= 2
        assert mission['data'] == pool[random.draw(0, len(pool) - 1)]
    elif mode == 'user-custom':
        assert not pool and mission['data'] == 'ALL'
        random.draw(0, 0)
    else:
        assert not pool and mission['data'] == after['population']['people'][-1]['name']

    if mode != 'user-birth':
        random.draw(0, 95)
        random.draw(0, 59)
        assert after['random_state'] == random.state
    assert mission['type'] == 10 and mission['id'] == before['mission_board']['next_mission_id']
    assert mission['difficulty'] == difficulty and mission['payment'] == payment
    assert offer['minimum_rating'] == min(10, difficulty) and offer['accept_rating'] == acceptance
    assert offer['date'] == before['date'] and mission['contact'] == 'internal@Fixture Company.net'
    assert mission['contact_terms']['maximum_payment'] == int(extended(F(payment) * F(1.1)))


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he remove user ') as directory:
        root = Path(directory)
        fixtures(root, base)
        custom = '''return {create=function(kind)
            assert(kind == "person")
            host.world()
            local id = host.person("ALL", 28, "10.20.30.40", "10.20.30.40", "10.20.30.40", 2, 1, true)
            host.person_status(id, 0)
            host.capture_naming_pools("Ada", "Jones", "")
            host.random(0,0)
            return id
        end}'''
        pack(root, base, 'user-factory', [('world.person-factory', 'person-factory-v1', custom)])
        seed = next(seed for seed in range(1, 1000) if ConstructorRandom(seed).draw(0, 2**31 - 1) * 100 // 2**31 >= 70)
        write_json(root / 'user.json', dict(seed=seed))
        for mode in ['user', 'user-birth', 'user-custom', 'user-restore']:
            result = subprocess.run([str(binary), str(data), str(base), str(root), '--' + mode],
                                    capture_output=True, text=True, timeout=90)
            assert result.returncode == 0, result.stderr
            if mode != 'user-restore':
                verify(mode, json.loads((root / (mode + '-observed.json')).read_text()), seed)
        print('Remove User offer vectors, ordered selection, person birth, admission and saved reopening passed')
