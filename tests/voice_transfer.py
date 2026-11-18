# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic Voice Analyser download counts and selected-provider failures."""

import copy
import json
import subprocess
import sys
import tempfile
from fractions import Fraction
from pathlib import Path

from catalog_fixture import write_json
from extended_float import rounded
from gameplay_pack_fixture import gameplay_pack


def references():
    result = []
    for size in (0, 1, 2, 3, 7, 9, 31, 255, 1024, 65535, 65536):
        for modem in (1, 3, 7, 15, 45, 46, 1024, 100000):
            for limit in (1, 50, 2147483647):
                # FSTP rounds the numerator; the non-popping FST after FDIVR
                # does not replace the live binary80 quotient before FMUL.
                size32 = rounded(Fraction(size), 24, -126)
                quotient = rounded(size32 / min(modem, limit), 64)
                count = int(rounded(quotient * 45, 64))
                result.append(dict(size=size, modem=modem, limit=limit, required=count))
    # This would be 104 if the stored binary32 quotient were reloaded.
    assert int(rounded(rounded(Fraction(7, 3), 24, -126) * 45, 64)) == 104
    assert next(x['required'] for x in result if (x['size'], x['modem'], x['limit']) == (7, 3, 2147483647)) == 105
    return result


def fixtures(root, base):
    declaration = json.loads((base / 'manifest.json').read_text())['behaviors']['tasks.voice-transfer']
    for name, source in {
        'custom': 'return {required=function() return 3 end, advance=function(r,c,u) return math.min(r,c+2*u) end}',
        'zero': 'return {required=function() return 0 end, advance=function() return 1 end}',
        'maximum': 'return {required=function() return 2147483647 end, advance=function(r) return r end}',
        'negative': 'return {required=function() return -1 end, advance=function() return -1 end}',
        'large': 'return {required=function() return 2147483648 end, advance=function() return 2147483648 end}',
        'regress': 'return {required=function() return 3 end, advance=function() return 0 end}',
        'extent': 'return {required=function() return 3 end, advance=function(r) return r+1 end}',
        'type': 'return {required=function() return true end, advance=function() return true end}',
        'error': 'return {required=function() error("voice-transfer-private") end, advance=function() error("voice-transfer-private") end}',
        'budget': 'local function f() while true do end end; return {required=f,advance=f}',
        'heap': 'local function f() local x=string.rep("x",9000000); error(x) end; return {required=f,advance=f}',
        'rng': 'return {required=function() return host.random31() end, advance=function() return host.random31() end}',
        'clock': 'return {required=function() return host.date() end, advance=function() return host.date() end}',
        'advance-math': 'return {required=function() return 3 end, advance=function() return host.ext_truncate(host.ext_integer(1)) end}',
        'stale-math': 'local h; return {required=function() h=host.ext_integer(1); return 3 end, advance=function() return host.ext_truncate(h) end}',
        'signature': 'return {required=function() return 1 end, advance=function() return 1 end}',
        'schema': 'return {required=function() return 1 end, advance=function() return 1 end}',
        'feature': 'return {required=function() return 1 end, advance=function() return 1 end}',
        'extra': 'return {required=function() return 1 end, advance=function() return 1 end, other=function() return 1 end}',
        'module-host': 'host.ext_integer(1); return {required=function() return 1 end, advance=function() return 1 end}',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != 'feature':
            manifest['requires'].append('voice-transfer-v1')
        manifest['dependencies'] = {'org.hackerelite.base': '0.236.0'}
        selected = copy.deepcopy(declaration)
        selected['script'] = 'scripts/transfer.lua'
        if name == 'signature':
            selected['exports']['required']['arguments'] = ['integer']
        if name == 'schema':
            selected['state_schema'] = 1
        if name == 'extra':
            selected['exports']['other'] = dict(function='other', arguments=[], result='integer')
        manifest['behaviors'] = {'transfer': selected}
        manifest['replacements'] = {'org.hackerelite.base:tasks.voice-transfer': 'transfer'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/transfer.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='hacker élite voice transfer ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / 'reference.json', references())
        result = subprocess.run([str(binary), str(data), str(base), str(root)], cwd=root,
                                capture_output=True, text=True, timeout=150, check=False)
        assert 'voice-transfer-private' not in result.stdout + result.stderr
        print(result.stdout, end='')
        if result.returncode:
            raise RuntimeError(result.stderr)
