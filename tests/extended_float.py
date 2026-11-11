# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare portable binary80 arithmetic with an exact rational reference."""
from fractions import Fraction
import json
import math
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile


def power(exponent):
    return Fraction(2) ** exponent


def exponent(value):
    value = abs(value)
    result = value.numerator.bit_length() - value.denominator.bit_length()
    return result - (value < power(result))


def rounded(value, precision, minimum=-16382):
    if not value:
        return value
    shift = max(exponent(value), minimum) - precision + 1
    scaled = abs(value) / power(shift)
    whole, remainder = divmod(scaled.numerator, scaled.denominator)
    if 2 * remainder > scaled.denominator or (2 * remainder == scaled.denominator and whole % 2):
        whole += 1
    return (1 if value > 0 else -1) * whole * power(shift)


def extended(value):
    if not value:
        return {"significand": "0000000000000000", "sign_exponent": 0}
    exp = exponent(value)
    significand = abs(value) / power(exp - 63)
    assert significand.denominator == 1 and 0x8000000000000000 <= significand <= 0xffffffffffffffff
    return {"significand": f"{int(significand):016x}", "sign_exponent": (exp + 16383) | (0x8000 if value < 0 else 0)}


def double_bits(value):
    return struct.pack(">d", value).hex()


def stored(value):
    result = rounded(value, 53, -1022)
    if abs(result) >= power(1024):
        return "overflow"
    if not result:
        return double_bits(-0.0 if value < 0 else 0.0)
    return double_bits(float(result))


def single_stored(value):
    result = rounded(value, 24, -126)
    if abs(result) >= power(128):
        return "overflow"
    if not result:
        return "80000000" if value < 0 else "00000000"
    return struct.pack(">f", float(result)).hex()


def result(value):
    return {"bits": extended(value), "stored": stored(value)}


def vectors():
    rng = random.Random(0x817B060)
    records = []
    for _ in range(500):
        values = [math.ldexp(rng.uniform(0.5, 1.0) * rng.choice([-1, 1]), rng.randint(-1073, 1023)) for _ in range(3)]
        a, b, c = (Fraction(x) for x in values)
        records.append({"input": [double_bits(x) for x in values],
                        "add": result(rounded(a + b, 64)), "sub": result(rounded(a - b, 64)),
                        "mul": result(rounded(a * b, 64)), "div": result(rounded(a / b, 64)),
                        "mul_add": result(rounded(rounded(a * b, 64) + c, 64)),
                        "compare": (a > b) - (a < b)})
    cycles = []
    for work, priority, accumulator in [(1, 2.0 ** -63, 1.0), (1, 0.5, 0.5), (1, 1.0, 1.0),
                                        (3, 1.0 / 3.0, 0.0), (320000, 1.0, 0.9999999999999999)]:
        cycles.append((work, priority, accumulator))
    for _ in range(500):
        cycles.append((rng.randint(0, 320000), rng.random(), rng.random()))
    work_records = []
    for work, priority, accumulator in cycles:
        total = rounded(rounded(work * Fraction(priority), 64) + Fraction(accumulator), 64)
        units = int(rounded(total - 1, 64)) + 1 if total > 1 else 0
        saved = rounded(total, 53, -1022)
        remainder = rounded(rounded(saved - units, 64), 53, -1022) if units else saved
        work_records.append({"work": work, "priority": double_bits(priority), "accumulator": double_bits(accumulator),
                             "total": extended(total), "stored": stored(total), "units": units,
                             "remainder": stored(remainder)})
    singles = []
    for _ in range(500):
        values = [math.ldexp(rng.uniform(-1.0, 1.0), rng.randint(-170, 130)) for _ in range(2)]
        value = rounded(Fraction(values[0]) + Fraction(values[1]), 64)
        singles.append({"input": [double_bits(x) for x in values], "stored": single_stored(value)})
    # Values on either side of a binary32 midpoint; a binary64 store loses the side.
    midpoints = [power(-150), power(-126) - power(-150), power(128) - power(103)]
    for exp in [-126, -1, 0, 20, 100, 127]:
        for low_bit in [0, 1]:
            midpoints.append((1 + low_bit * power(-23) + power(-24)) * power(exp))
    for sign in [-1, 1]:
        for midpoint in midpoints:
            for offset in [-1, 0, 1]:
                values = [sign * float(midpoint), sign * offset * float(power(exponent(midpoint) - 63))]
                value = rounded(Fraction(values[0]) + Fraction(values[1]), 64)
                singles.append({"input": [double_bits(x) for x in values], "stored": single_stored(value)})
    return {"arithmetic": records, "cycles": work_records, "single_stores": singles}


if __name__ == "__main__":
    contract = str(Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory(prefix="hacker élite extended arithmetic ") as directory:
        path = Path(directory) / "rational reference.json"
        path.write_text(json.dumps(vectors()), encoding="utf-8")
        outcome = subprocess.run([contract, str(path)], cwd=directory, capture_output=True,
                                 encoding="utf-8", timeout=45, check=False)
        print(outcome.stdout, end="")
        if outcome.returncode:
            raise RuntimeError(outcome.stderr)
