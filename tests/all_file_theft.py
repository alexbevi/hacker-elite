# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent ALL theft scan and rational binary80 payment vectors."""
import copy
from fractions import Fraction
import json
from pathlib import Path
import random
import re
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from password_breaker import e

SUFFIXES = dict(SCIENTIFIC=b'rsrch', RESEARCH=b'rsrch', CORPORATE=b'corp', CUSTOMER=b'custmr', SOFTWARE=b'softw')


def reference(v):
    def result(outcome, payment=None):
        return dict(outcome=outcome, payment=payment)
    if v['company'] is None:
        return result('source-unavailable')
    suffix = SUFFIXES.get(v['category'])
    if suffix is None:
        return result('unsupported-category')
    company = v['company'].encode()
    prefix = company if len(company) < 4 else company[:4] + b'-' + suffix
    if v['files'] is None:
        return result('delivery-unavailable')
    if v['count'] < 0:
        return result('unsupported-count')
    seen = set()
    size, encrypted, retained = 0, False, None
    for row in v['files']:
        if row is None or prefix not in row['title'].encode():
            continue
        if row.get('encrypted', 0):
            encrypted = True
            continue
        title = row['title'].encode()
        space = title.rfind(b' ')
        if space == -1:
            continue
        matched = re.match(rb'[ \t\r\n\v\f]*([+-]?[0-9]+)', title[space:])
        if matched:
            retained = int(matched[1])
            if not -(2**31) <= retained < 2**31 and v['count'] > 0:
                return result('indeterminate-index')
        if retained is None and v['count'] > 0:
            return result('indeterminate-index')
        if retained is not None and 0 <= retained < v['count'] and retained not in seen:
            size = (size + row['size'] + 2**31) % 2**32 - 2**31
            seen.add(retained)
    if not size:
        return result('encrypted-files' if encrypted else 'missing-files')
    half = int(Fraction(v['total'], 2))
    if size < half:
        return result('insufficient-encrypted-data' if encrypted else 'insufficient-data')
    if size == v['total']:
        return result('completed')
    if v['total']:
        value = int(e(e(Fraction(size, v['total'])) * v['payment']))
        if not -(2**31) <= value < 2**31:
            value = -(2**31)
    else:
        value = -(2**31)
    return result('partial', max(100, int(Fraction(value, 100)) * 100))


def references():
    rows = []
    def file(title='Acme-softw 0.dat', size=5, **kw):
        return dict(title=title, size=size, **kw)
    def add(files=(), **kw):
        v = dict(count=2, total=10, payment=1000, category='SOFTWARE', company='Acme Incorporated', files=None if files is None else list(files))
        v.update(kw)
        v['expected'] = reference(v)
        rows.append(v)
    for category, suffix in SUFFIXES.items():
        for company in ['Acme Corporation', 'A', 'ABC', '', 'é日 company', 'éé company', '日本語 company']:
            raw = company.encode()
            prefix = raw if len(raw)<4 else raw[:4]+b'-'+suffix
            # A prefix may end inside UTF-8. Such a prefix cannot be extended with
            # ASCII into a valid title, but it can match bytes inside a valid title.
            if len(raw)>=4 and len(prefix.decode('utf8',errors='ignore').encode())!=len(prefix):
                title = company+' 0.dat'
            else:
                title = 'other '+prefix.decode()+' 0.dat'
            add([file(title)], category=category, company=company)
    for title in ['Acme-softw 0.dat','xxAcme-softw 0.other','Acme-softw +0000garbage','Acme-softw\t0.dat',
                  'Acme-softw 1.dat trailing','Acme-softw 1.dat 0.notdat','Acme-softw -0x','Acme-softw -1.dat',
                  'Acme-softw 2.dat','Acme-softw +2147483647.dat','Acme-softw -2147483648.dat',
                  'Acme-softw 2147483648.dat','Acme-softw -2147483649.dat','Acme-softw +.dat',
                  'acme-softw 0.dat','Acme-softw \t\n+0.x','Acme-softw 0000000000000000000000000000000000000000.dat']:
        add([file(title)])
        add([file('Acme-softw 1.dat',1),file(title)])
    for count in [-2147483648,-1,0,1,2,2147483647]:
        for title in ['Acme-softw 0.dat','Acme-softw wrong','Acme-softw 2147483648.dat']:
            add([file(title)],count=count)
    for files in [[],[None,None],[file(encrypted=1)],[file('Acme-softw no-index',encrypted=8)],
                  [file(size=0),file(size=10)], [file(encrypted=1),file(size=10)],
                  [file(size=1),file(size=9)], [file(size=9),file(size=1)],
                  [None,file(size=5),None,file('Acme-softw 1.dat',5)],
                  [file(size=1),file('Acme-softw 1.dat',1,encrypted=1)],
                  [file('Unrelated 0.dat',20)], [file(type=7,compressed=99,version=1000,software_type=6)]]:
        add(files)
    add([file("x"*45+"Acme-softw 0.dat",1) for _ in range(256)],total=1)
    add([file(size=1) for _ in range(256)],count=2147483647,total=1)
    add([file(f'Acme-softw {i}.dat',256) for i in range(256)],count=256,total=65536)
    for company in [None,'Acme']:
        for category in ['SOFTWARE','UNKNOWN']:
            add(company=company,category=category,files=None)
    rng = random.Random(0x8131cb0)
    for size in [1,3,5,6,10,31,65536]:
        for total in [-2147483648,-11,-1,0,1,3,9,10,11,13,31,65536,2147483647]:
            for payment in [-2147483648,-1001,-1,0,1,99,100,1001,2147483647]:
                add([file(size=size)],total=total,payment=payment)
    for _ in range(100):
        size=rng.randrange(1,65537)
        add([file(size=size)],total=rng.randrange(1,size*2+2),payment=rng.randrange(2147483648))
    # Division and multiply must each round to binary80, without a binary64 store.
    precision = 0
    for total in range(3,100):
        for size in range((total+1)//2,total):
            payment=total*100
            native=int(e(e(Fraction(size,total))*payment))//100*100
            double=int((size/total)*payment)//100*100
            if native!=double:
                add([file(size=size)],total=total,payment=payment)
                precision+=1
                break
    assert precision, 'No binary80 boundary vector'
    return rows


def fixtures(root,base):
    manifest=json.loads((base/'manifest.json').read_text())
    default=behavior_script(base, 'missions.all-file-theft').read_text()
    scripts={
        'custom':'return "completed"', 'partial':'host.payment(-17);return "partial"',
        'fresh':'n=n+1;host.payment(n);return "partial"',
        'unknown':'return "invented"', 'missing-payment':'return "partial"',
        'extra-payment':'host.payment(100);return "completed"',
        'duplicate':'host.payment(100);host.payment(100);return "partial"',
        'overflow':'host.payment(2147483648);return "partial"', 'nil':'return nil', 'type':'return true',
        'late-error':'host.payment(500);error("theft-private-marker")',
        'missing-host':'host.write_save();return "completed"',
        'hole':'host.file_title(0);return "completed"', 'outside':'host.file_size(2);return "completed"',
        'negative-index':'host.file_exists(-1);return "completed"',
        'unknown-source':'host.source_company();return "completed"',
        'unknown-delivery':'host.file_count();return "completed"',
        'budget':'while true do end', 'heap':'local x=string.rep("x",9000000);error(x)',
        'calls':'for i=1,5000 do host.file_count() end;return "completed"',
    }
    for name in ['feature','signature','schema','extra-export','module-host','module-math']:
        scripts[name]=None
    no_behaviors=gameplay_pack(root/'no-behaviors')
    no_behaviors['requires']=['catalogs-v1','all-file-theft-v1']
    for key in ['script_api','lua','behaviors','replacements']:
        del no_behaviors[key]
    write_json(root/'no-behaviors/manifest.json',no_behaviors)
    for name,body in scripts.items():
        folder=root/name
        model=gameplay_pack(folder)
        model['dependencies']={'org.hackerelite.base':manifest['version']}
        if name!='feature':model['requires'].append('all-file-theft-v1')
        declaration=copy.deepcopy(manifest['behaviors']['missions.all-file-theft'])
        declaration['script']='scripts/flow.lua'
        if name=='schema':declaration['state_schema']=1
        if name=='signature':declaration['exports']['evaluate']['arguments']=['integer']
        if name=='extra-export':declaration['exports']['extra']=declaration['exports']['evaluate']
        model['behaviors']={'rule':declaration}
        model['replacements']={'org.hackerelite.base:missions.all-file-theft':'rule'}
        write_json(folder/'manifest.json',model)
        source='return {evaluate=function(...) '+body+' end}' if body else default
        if name=='fresh':source='local n=0;'+source
        if name=='module-host':source='host.source_known();'+source
        if name=='module-math':source='host.ext_integer(1);'+source
        (folder/'scripts/flow.lua').write_text(source)


if __name__=='__main__':
    binary,data,base=(Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite ALL theft ') as directory:
        root=Path(directory)
        fixtures(root,base)
        vectors=references()
        write_json(root/'vectors.json',vectors)
        results=[subprocess.run([str(binary),str(data),str(base),str(root)]+option,
            capture_output=True,text=True,timeout=100) for option in [[],['--debug']]]
        for result in results:
            assert 'theft-private-marker' not in result.stdout+result.stderr
            assert result.returncode==0,result.stderr
            assert not result.stderr,result.stderr
        assert results[0].stdout==results[1].stdout
        print(results[0].stdout,end='')
