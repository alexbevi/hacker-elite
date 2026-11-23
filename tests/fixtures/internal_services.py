# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent native constructor draws, binary32 stores and binary80 arithmetic."""
from fractions import Fraction as F
from fixtures.name_index import preorder
from mission_generation import Random, binary32


def extended(value):
    if not value:
        return F(0)
    sign = -1 if value < 0 else 1
    value = abs(value)
    exponent = value.numerator.bit_length() - value.denominator.bit_length()
    if value < F(2)**exponent:
        exponent -= 1
    unit = F(2)**(exponent-63)
    scaled = value/unit
    whole, rest = divmod(scaled.numerator, scaled.denominator)
    if rest*2 > scaled.denominator or (rest*2 == scaled.denominator and whole % 2):
        whole += 1
    return sign*whole*unit


class ConstructorRandom(Random):
    def password_word(self, words):
        capacity = 100 * ((len(words) + 99) // 100)
        while True:
            slot = self.draw(0, capacity - 1)
            if slot < len(words):
                return words[slot]

    def normal(self, mean, variation):
        mean, variation, total = F(mean), F(variation), F(0)
        for _ in range(12):
            last = F(self.draw(0, 2**31-1), 2**31) + total
            total = binary32(last)
        result = extended(extended(extended(variation/3)*(last-6))+mean)
        return max(mean-variation, min(mean+variation, result))


def expected(case, before):
    random = ConstructorRandom(case.get('seed', 1))
    draw, normal = random.draw, random.normal
    occupied = [(h['x'],h['y']) for h in before['hosts']]
    for _ in range(33):
        while True:
            x, y = draw(0,592), draw(0,313)
            if not case.get('alternating') or (x%2 == 0 and y%3 == 0):
                break
        if not any(abs(x-a)<=1 and abs(y-b)<=1 for a,b in occupied):
            break
    parts = [draw(0,999) for _ in range(4)]
    address = '.'.join(str(n) for n in reversed(parts))
    speed = int(normal(15,F(3,2)))
    size = case.get('size',3)
    systems = [[kind,max(1,min(5,(size-threshold)//3))] for threshold,kind in [(1,4),(8,1),(10,2)] if size>threshold]
    action = 3 if size<5 else 5 if size<12 else 9
    difficulty = int(normal(45,F(27,4)))
    capacity = int(normal(100,40))
    count = int(normal(10,5))
    memory, files = [-1]*capacity, []
    company = case.get('company','Fixture Company').encode()
    for _ in range(count):
        kind = draw(1,2)
        length = int(normal(6,6))
        encryption, compression = draw(0,1), draw(0,1)
        suffix = draw(0,99998)
        title = company if len(company)<3 else company[:3]+('-data-' if kind==1 else '-prog-').encode()+str(suffix).encode()
        if compression:
            compression = draw(0,4)
        if encryption:
            encryption = draw(0,4)
        start = next((i for i in range(capacity) if i+length<=capacity and all(v<0 for v in memory[i:i+length])),None)
        if start is not None:
            index = len(files)
            memory[start:start+length] = [index]*length
            files.append(dict(id=index+1,title=title.decode(),type=kind,size=length,encrypted=encryption,
                compressed=compression,version=1.0,software=0))
    locations = [*before['hosts'], {'address': address}]
    sources = [host['address'] for host in preorder(locations, 'address')]
    logs = [sources[draw(0,len(sources)-1)] for _ in range(draw(0,9))]
    passwords = ['violet','orange','cyan'] if case.get('provider')=='words' else ['alpha','beta','gamma']
    password = random.password_word(passwords)
    return dict(address=address,x=x,y=y,speed=speed,systems=systems,action=action,difficulty=difficulty,
        capacity=capacity,memory=memory,files=files,logs=logs,password=password,seed=random.state)
