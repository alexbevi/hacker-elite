# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent type-7 selection, arithmetic, text, saved state and rollback checks."""
from fractions import Fraction as F
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from extended_float import rounded
from gameplay_pack_fixture import gameplay_pack
from mission_generation import binary32, Random
from fixtures.remove_computer_generation import offer as remove_computer_offer
from tiff_probe import tiff

RANKS = ['Unregistered', 'Registered', 'Beginner', 'Novice', 'Confident', 'Intermediate', 'Skilled',
         'Experienced', 'Knowledgeable', 'Uber-Skilled', 'Professional']


class NativeRandom(Random):
    def normal(self, mean, variation):
        mean, variation = F(mean), F(variation)
        total = F(0)
        for _ in range(12):
            last = total + F(self.draw(0, 0x7fffffff), 1 << 31)
            total = binary32(last)
        value = rounded(rounded(rounded(variation / 3, 64) * (last - 6), 64) + mean, 64)
        if value < mean - variation: value = mean - variation
        if value > mean + variation: value = mean + variation
        return value


def expected(case, date, coverage):
    random = NativeRandom(case['seed'])
    draw, normal = random.draw, random.normal
    address, location = '10.20.30.41', 'Fixture Internal'
    owners = ['Agent' if case.get('alias') else 'agent' if case.get('lower') else 'Saved owner é', 'Other owner']
    accounts = [(50, owners[0], case['balances'][0]), (3, owners[1], case['balances'][1]),
                (6, owners[0], case['balances'][2])]
    banks = [] if case.get('offline') or case.get('protected') else [
        (address, location, [] if case.get('no_accounts') else accounts)]
    if case.get('player_bank'):
        # Only the owner matters: every use rejects before the amount draw.
        banks.append(('player', 'Current customer bank', [(50, 'Agent', 0)]))
    if case.get('extra_bank'):
        banks.insert(0, ('10.20.30.40', 'Second bank', [(11, owners[1], 123456), (88, owners[0], 98765)]))
    if case.get('empty_extra_bank'):
        banks.insert(0, ('10.20.30.40', 'Second bank', []))
    offers, next_id = [], 2
    for _ in range(1 if case['live'] else 20):
        kind = draw(0, 0x7fffffff) * 100 // (1 << 31)
        draw(1, 1)  # employer, even for unsupported types
        if 60 <= kind < 70:
            draw(1,1)
            remove_computer_offer(random,date,dict(address='10.20.30.43',name='Captured Mainframe',company='Fixture Company'),next_id,not case['live'])
            next_id += 1
            continue
        if not 30 <= kind < 60 or not banks:
            continue
        source, destination = banks[random.scaled(len(banks))], banks[random.scaled(len(banks))]
        if case.get('phase'):
            continue
        difficulty = int(normal(7, 2))
        if difficulty < 7:
            mean, variation, difficulty = 11900, 3570, 7
            coverage.add('clamped')
        else:
            mean, variation = binary32(F(difficulty * 1700)), binary32(F(difficulty * 1700) * F(0.3))
        raw_payment = normal(mean, variation)
        payment = int(F(int(binary32(raw_payment)), 100)) * 100
        if payment != int(F(int(raw_payment), 100)) * 100: coverage.add('payment-store')
        acceptance = min(10, difficulty + random.scaled(3))
        source_account, destination_account = [
            bank[2][random.scaled(len(bank[2]))] if bank[2] else None for bank in (source, destination)]
        if source_account is None or destination_account is None:
            coverage.add('both-empty' if source_account is destination_account else
                         'empty-source' if source_account is None else 'empty-destination')
            continue
        number, owner, balance = source_account
        to, receiver, destination_balance = destination_account
        if owner == 'Agent' or receiver == 'Agent':
            coverage.add('player-source' if owner == 'Agent' else 'player-destination')
            continue
        if balance < 0: coverage.add('negative-balance')
        amount_mean = binary32(F(balance) * F(0.5))
        amount_variation = binary32(F(balance) * binary32(F(0.4)))
        value = normal(amount_mean, amount_variation)
        amount = int(F(int(value), 500)) * 500
        if amount != int(F(int(binary32(value)), 500)) * 500: coverage.add('direct-amount')
        if amount <= 0:
            coverage.add('nonpositive')
            continue
        if amount > balance:
            amount = int(F(balance) * F(0.9))
            coverage.add('replacement')
        created = date - random.scaled(96) * 3600 - random.scaled(60) * 60
        if case['live']: created = date
        if source[0] == destination[0] and number == to: coverage.add('same-account')
        if source[0] != destination[0]: coverage.add('cross-bank')
        if owner == 'agent': coverage.add('case-sensitive-owner')
        public = (f'Payment for this job is {payment} credits.\nThis job has been assigned an Uplink difficulty of {difficulty}.\n'
                  f'An UplinkRating of {RANKS[acceptance]} or above will be sufficient for automatic acceptance.\n\n')
        details = (f'Break into the following well known financial institute:\nTARGET COMPUTER DATA :\n   LOCATION: {source[1]}\n   IP      : {source[0]}\n\n\n'
                   f'Gain access to account number {number},\nwhich is in the name of {owner}.\nTransfer {amount} credits to the following account:\n'
                   f'   LOCATION: {destination[1]}\n   IP      : {destination[0]}\n   ACCNO   : {to}\n\n\n'
                   'Send a notice of completion to\ninternal@Fixture Company.net\n\nEND')
        offers.append(dict(id=next_id, source=source[0], destination=destination[0], **{'from': number, 'to': to},
            amount=amount, source_balance=balance, destination_balance=destination_balance, difficulty=difficulty,
            payment=payment, minimum=min(10, difficulty), accept=acceptance, date=created,
            maximum=int(F(payment) * F(1.1)), description='Our esteemed colleague wishes to make a donation.',
            public=public, details=details, employer='Fixture Company', contact='internal@Fixture Company.net',
            money='Financial systems are always well guarded.', target_info=source[1],
            security='The bank will be using Proxys and Monitors.'))
        next_id += 1
    offers.sort(key=lambda o: -o['date'])
    return {'seed': random.state, 'next': next_id, 'offers': offers}


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    source = '''local function generate(date)
      assert(host.financial_balance(2,50)==-200 and host.financial_balance(2,6)==-2147483648)
      host.random(0,99)
      local id=host.account_change_offer(1,2,50,2,6,-17,9,777,0,0,date,
        "org.hackerelite.base:world.company.name","org.example.account-generation:description",
        "org.example.account-generation:public","org.example.account-generation:details")
      host.offer_text(id,"employer","company",host.company_name(1))
      host.offer_contact(id,888,"org.hackerelite.base:missions.account-change.money",
        "org.example.account-generation:target","org.hackerelite.base:missions.account-change.security")
      host.offer_text(id,"contact-target","location","Selected source")
      return nil
    end
    return {initialize=generate,generate=generate,next_deadline=function(date,initial)return initial and date or date+123 end,
      file_completed=function()return "declined" end,money_transferred=function()return "declined" end,computer_hacked=function()return "declined" end}
    '''
    variants = {'custom': source, 'module': 'host.financial_balance(2,50)\n'+source,
        'late': source.replace('      return nil', '      error("generation-private-marker"); return nil'),
        'source': source.replace('1,2,50,2,6,', '1,2,99,2,6,'),
        'destination': source.replace('1,2,50,2,6,', '1,2,50,2,99,'),
        'range': source.replace('1,2,50,2,6,-17,', '1,2,50,2,6,2147483648,'),
        'bank': source.replace('1,2,50,2,6,', '1,1,50,2,6,'),
        'date': source.replace('0,0,date,', '0,0,0,'),
        'terms': source.replace('"contact-target","location"', '"contact-target","absent"'),
        'legacy': source, 'cadence': source.replace('return initial and date or date+123', 'host.financial_balance(2,50);return date+123')}
    for name, script in variants.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.account-generation'
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        pack['requires'].extend(['messageformat-v1', 'mission-generation-v17' if name == 'legacy' else 'mission-generation-v18'])
        declaration = copy.deepcopy(model['behaviors']['missions.generate'])
        declaration['script'] = 'scripts/generate.lua'
        pack['behaviors'] = {'generate': declaration}
        pack['replacements'] = {'org.hackerelite.base:missions.generate': 'generate'}
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(script)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'description': 'Custom account change', 'public': 'Selected terms',
            'details': {'format': 'icu-mf1', 'text': 'Contact {contact}', 'arguments': {'contact': 'string'}},
            'target': {'format': 'icu-mf1', 'text': '{location}', 'arguments': {'location': 'string'}}}})


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he account generation ') as directory:
        root = Path(directory)
        mask = tiff(594, 315, 3, bytes([255]) * (594 * 315 * 3))
        for name in ('data', 'graphics', 'loading', 'sounds', 'music', 'fonts'):
            members = []
            if name == 'data':
                members = [('data/wordlist.txt', b'alpha beta gamma\n')]
            if name == 'graphics':
                members = [('graphics/worldmaplarge_mask_defcon.tif', mask)]
            (root / f'{name}.dat').write_bytes(archive(members))
        fixtures(root, base)
        cases = [dict(seed=seed, live=live, balances=balances)
                 for seed in [1, 3, 6, 6772, 12345, 24680, 0xdeadbeef, 0xffffffff]
                 for live in [False, True]
                 for balances in [[-200, 2147483647, -2147483648], [3000, 10001, 20000], [0, 499, 1],
                                  [16777217, 100000049, 2147483647]]]
        for flag in ['alias', 'lower', 'player_bank', 'offline', 'protected', 'closed', 'extra_bank']:
            # Known empty target pools use the factory vectors in the C++ driver.
            coverage_case = {'phase': 'unknown'} if flag in ['offline', 'protected'] else {}
            cases.extend(dict(seed=seed, live=False, balances=[3000, 10001, 20000], **{flag: True}, **coverage_case)
                         for seed in [1, 3, 12345])
        for flag in ['no_accounts', 'empty_extra_bank']:
            cases.extend(dict(seed=seed, live=live, balances=[3000, 10001, 20000], **{flag: True})
                         for seed in [1, 3, 12345] for live in [False, True])
        for phase in ['unknown', 'empty']:
            cases.append(dict(seed=1, live=False, balances=[3000, 10001, 20000], phase=phase))
        admission = next(case for case in cases if case['seed'] == 6772 and case['live']
                         and case['balances'] == [3000, 10001, 20000])
        admission['admission'] = True
        write_json(root / 'cases.json', cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], capture_output=True, text=True, timeout=180)
        assert 'generation-private-marker' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        vectors = [json.loads(line) for line in result.stdout.splitlines()]
        assert len(vectors) == len(cases)
        coverage = set()
        for case, vector in zip(cases, vectors):
            wanted = expected(case, vector['date'], coverage)
            assert vector['result'] == wanted, (case, vector['result'], wanted)
        assert coverage >= {'clamped', 'player-source', 'player-destination', 'negative-balance', 'nonpositive',
                            'same-account', 'cross-bank', 'case-sensitive-owner', 'payment-store', 'direct-amount',
                            'both-empty', 'empty-source', 'empty-destination'}, coverage
        print('Default type-7 numeric/RNG/text vectors, typed save/load and custom rollback passed:', sorted(coverage))
