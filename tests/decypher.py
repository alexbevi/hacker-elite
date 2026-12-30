# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare Decypher candidates with independent rational x87/store vectors."""
import copy
from fractions import Fraction
import json
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from password_breaker import Random31, e, variance


def trunc32(value):
    result = int(value)
    return result if -(2**31) <= result < 2**31 else -(2**31)


def references():
    source = random.Random(0x80bce80)
    records = []
    for difficulty in [0, 1, 30, 180, 1000000, 51130563, 51130564, 2147483647]:
        for monitor in [False, True]:
            for _ in range(4):
                seed = source.randrange(1, 2**32)
                rng = Random31(seed)
                nominal = trunc32(e(difficulty * 42))
                required = trunc32(variance(nominal, rng))
                records.append(dict(kind='target', difficulty=difficulty, monitor=monitor, seed=seed,
                    expected=dict(required=required, trace=monitor, random=rng.state)))
    inputs = [(100, p, 0, 1., locked) for p in range(100) for locked in [0, 1, 210, 420]]
    inputs.extend([(-2147483647, -2147483648, 0, 1., 0), (-100, -200, 0, 1., 419)])
    for required in [-2147483648, -1, 0, 1, 7560, 2147483647]:
        for completed in [-2147483648, -1, 0, 1, 2147483647]:
            for units, version in [(0, 1.), (1, .5), (17, 1.1), (2147483647, 1000.)]:
                inputs.append((required, completed, units, version, 0))
    for _ in range(150):
        inputs.append((source.randrange(1, 200000), source.randrange(-100000, 200000),
                       source.randrange(2147483648), source.choice([.01, .5, 1., 1.1, 2.5, 7.75, 1000.]),
                       source.randrange(421)))
    for required, completed, units, version, locked in inputs:
        version = struct.unpack('<f', struct.pack('<f', version))[0]
        increment = trunc32(e(Fraction(units) * Fraction.from_float(version)))
        next_work = (completed + increment + 2**31) % 2**32 - 2**31
        count = locked
        outcome = 'complete' if next_work >= required else 'progress'
        if outcome == 'complete':
            count = 420
        else:
            percent = trunc32(e(e(next_work * 100) / required)) if required else -(2**31)
            if percent >= 100:
                records.append(dict(kind='advance',required=required,completed=completed,units=units,
                    version=version,locked=locked,expected=dict(error=True)))
                continue
            while count < 420 and e(Fraction(count * 100, 420)) <= percent:
                count += 1
        records.append(dict(kind='advance', required=required, completed=completed, units=units,
            version=version, locked=locked,
            expected=dict(completed=next_work, outcome=outcome, locked=count)))
    return records


def sync_lua_vectors(vectors, *, write=False):
    suite = Path(__file__).parent / "lua/game/software/decypher_test.lua"
    start = "local vectors = {\n"
    end = "}\n\nlocal function cases()"
    source = suite.read_text(encoding="utf-8")
    before, rest = source.split(start, 1)
    current, after = rest.split(end, 1)
    rows = []
    for vector in vectors:
        expected = vector["expected"]
        if vector["kind"] != "advance" or "error" in expected:
            continue
        args = tuple(vector[key] for key in ("required", "completed", "units", "version", "locked"))
        result = (expected["completed"], expected["outcome"], expected["locked"])
        rows.append("  {" + ", ".join(json.dumps(value) for value in (*args, *result)) + "},\n")
    generated = "".join(rows)
    if write:
        suite.write_text(before + start + generated + end + after, encoding="utf-8")
    else:
        assert current == generated, "Run python3 tests/decypher.py --write-lua-vectors"


def fixtures(root, base):
    manifest = json.loads((base/'manifest.json').read_text())
    default = behavior_script(base, 'tasks.decypher').read_text()
    normal_target = 'host.required(d,m); return nil'
    normal_work = 'host.publish(c,"progress",l); return nil'
    wrap = lambda target, work: ('return {target=function(d,m) '+target+
        ' end, advance=function(r,c,u,v,l) '+work+' end}')
    scripts = {
        'custom': wrap('assert(m and host.system_count() == 1 and host.system_type(0) == 4 and host.system_enabled(0)'
                       ' and not host.system_bypassed(0)); host.random31(); host.required(7,false); return nil',
                       'host.publish(-3,"complete",l); return nil'),
        'bad-index': wrap('host.required(1,host.system_enabled(host.system_count())); return nil', normal_work),
        'hold': wrap(normal_target, 'host.publish(r+1,"progress",l); return nil'),
        'fresh': 'local n=0; '+wrap('n=n+1; host.required(n,m); return nil', 'n=n+1; host.publish(n,"progress",l); return nil'),
        'target-missing': wrap('return nil', normal_work),
        'target-overflow': wrap('host.required(2147483648,m);return nil', normal_work),
        'target-type': wrap('host.required("1",m);return nil', normal_work),
        'target-duplicate': wrap(normal_target.replace('return nil','host.required(d,m);return nil'), normal_work),
        'target-after': wrap('host.required(d,m);host.random31();return nil', normal_work),
        'target-error': wrap('host.random31();host.required(d,m);error("decypher-private-marker")', normal_work),
        'target-phase': wrap('host.publish(0,"progress",0);return nil', normal_work),
        'module-host': 'host.random31();'+default,
        'module-math': 'host.ext_integer(1);'+default,
    }
    for name, body in {
        'missing':'return nil', 'duplicate':'host.publish(c,"progress",l);host.publish(c,"complete",420);return nil',
        'overflow':'host.publish(2147483648,"progress",l);return nil',
        'locked':'host.publish(c,"progress",421);return nil', 'unlock':'host.publish(c,"progress",0);return nil',
        'unknown':'host.publish(c,"invented",l);return nil', 'type':'host.publish(c,true,l);return nil',
        'result':'host.publish(c,"progress",l);return true',
        'late-error':'host.publish(c,"complete",420);error("decypher-private-marker")',
        'random':'host.random31();'+normal_work, 'phase':'host.required(r,false);'+normal_work,
        'budget':'while true do end', 'heap':'local s=string.rep("x",9000000);error(s)',
    }.items():
        scripts[name] = wrap(normal_target, body)
    for name in ['feature', 'schema', 'signature', 'extra-export']:
        scripts[name] = default
    for name, source in scripts.items():
        folder = root/name
        model = gameplay_pack(folder)
        if name != 'feature': model['requires'].append('decypher-v1')
        model['dependencies'] = {'hacker-elite':manifest['version']}
        declaration = copy.deepcopy(manifest['behaviors']['tasks.decypher'])
        declaration['script'] = 'scripts/flow.lua'
        if name in ('custom', 'bad-index'):
            model['requires'].append('decypher-target-systems-v1')
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['target']['arguments'] = ['integer']
        if name == 'extra-export': declaration['exports']['extra'] = declaration['exports']['target']
        model['behaviors'] = {'rule':declaration}
        model['replacements'] = {'hacker-elite:tasks.decypher':'rule'}
        write_json(folder/'manifest.json', model)
        (folder/'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    vectors = references()
    if sys.argv[1:] == ["--write-lua-vectors"]:
        sync_lua_vectors(vectors, write=True)
        sys.exit(0)
    sync_lua_vectors(vectors)
    boundary = [v for v in vectors if v["kind"] == "target" or "error" in v["expected"]]
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite decypher ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root/'vectors.json', boundary)
        result = subprocess.run([str(binary),str(data),str(base),str(root)], capture_output=True,text=True,timeout=100)
        assert 'decypher-private-marker' not in result.stdout+result.stderr
        print(result.stdout,end='')
        assert result.returncode == 0,result.stderr
        print(len(boundary), "independent Decypher target and rejection vectors passed")
