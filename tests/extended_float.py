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
    return {"arithmetic": records, "cycles": work_records}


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
