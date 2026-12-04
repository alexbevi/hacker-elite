# SPDX-License-Identifier: GPL-3.0-or-later
"""Native central-mainframe draw order, independent of the selected Lua script."""
from fractions import Fraction
from fixtures.internal_services import ConstructorRandom
from fixtures.name_index import preorder


def expected(case, before):
    random = ConstructorRandom(case.get('seed', 1))
    normal = random.normal
    occupied = [(h['x'], h['y']) for h in before['hosts']]
    for _ in range(33):
        while True:
            x, y = random.scaled(593), random.scaled(314)
            if not case.get('alternating') or (x % 2 == 0 and y % 3 == 0):
                break
        if not any(abs(x - a) <= 1 and abs(y - b) <= 1 for a, b in occupied):
            break
    octets = [random.scaled(1000) for _ in range(4)]
    address = '.'.join(str(n) for n in reversed(octets))
    speed = int(normal(5, Fraction(1, 2)))
    size = case.get('size', 3)
    systems = [[kind, max(1, min(5, int(Fraction(size - offset, 3))))] for offset, kind in [(1, 4), (8, 1), (10, 2)]]
    difficulty = int(normal(80, 12))
    capacity = int(normal(100, 40))
    count = int(normal(10, 5))
    memory, files = [-1] * capacity, []
    company = case.get('company', 'Fixture Company').encode()
    for _ in range(count):
        kind = random.scaled(2) + 1
        length = int(normal(6, 4))
        encryption, compression = random.scaled(2), random.scaled(2)
        suffix = random.scaled(99999)
        title = company if len(company) < 3 else company[:3] + ('-data-' if kind == 1 else '-prog-').encode() + str(suffix).encode()
        if compression:
            compression = random.scaled(5)
        if encryption:
            encryption = random.scaled(5)
        start = next((i for i in range(capacity) if i + length <= capacity and all(v < 0 for v in memory[i:i + length])), None)
        if start is not None:
            index = len(files)
            memory[start:start + length] = [index] * length
            files.append(dict(id=index + 1, title=title.decode(), type=kind, size=length, encrypted=encryption,
                              compressed=compression, version=1.0, software=0))
    locations = [*before['hosts'], {'address': address}]
    sources = [host['address'] for host in preorder(locations, 'address')]
    logs = [sources[random.scaled(len(sources))] for _ in range(random.scaled(10))]
    passwords = case.get('words', ['violet', 'orange', 'cyan'] if case.get('provider') == 'words' else ['alpha', 'beta', 'gamma'])
    assert len(random.password_word(passwords)) <= 8
    password = list(random.password_word(passwords).encode())
    password += [0] * (8 - len(password))
    for _ in range(random.scaled(5)):
        slot = random.scaled(8)
        password[slot] = 97 + random.scaled(26)
    password = bytes(password).split(b'\0', 1)[0].decode()
    return dict(address=address, x=x, y=y, speed=speed, difficulty=difficulty, systems=systems,
                capacity=capacity, files=files, memory=memory, logs=logs, password=password, seed=random.state)
