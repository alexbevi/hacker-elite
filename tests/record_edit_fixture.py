# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected record-permission and transient-security fixtures."""
import copy
import json
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack, no_offers


def fixtures(root, base, *, target="records.academic-access", feature="academic-access-v1",
             private_marker="academic-edit-private-marker"):
    model = json.loads((base / 'manifest.json').read_text())
    no_offers(root, model)
    sources = {'custom': 'return {permits=function(op,s,p) return "allowed" end}',
               'denied': 'return {permits=function(op,s,p) return "access-denied" end}',
               'proxy': 'return {permits=function(op,s,p) return "proxy-denied" end}',
               'failure': 'return {permits=function(op,s,p) error("PRIVATE_MARKER") end}',
               'invalid': 'return {permits=function() return "invented" end}',
               'type': 'return {permits=function() return true end}',
               'budget': 'return {permits=function() while true do end end}',
               'host': 'return {permits=function() host.field("Other","unscoped");return "allowed" end}',
               'module': 'error("PRIVATE_MARKER")',
               'fresh': 'local n=0;return {permits=function() n=n+1;if n~=1 then error("retained") end;return "allowed" end}'}
    for name in ['feature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        sources[name] = sources['custom']
    for name, source in sources.items():
        folder = root / name
        m = gameplay_pack(folder)
        m['dependencies'] = {'hacker-elite': model['version']}
        if name != 'feature': m['requires'].append(feature)
        if name == 'no-gameplay': m['requires'].remove('behaviors-v1')
        d = copy.deepcopy(model['behaviors'][target])
        d['script'] = 'scripts/flow.lua'
        if name == 'schema': d['state_schema'] = 1
        if name == 'signature': d['exports']['permits']['arguments'] = ['string']
        if name == 'extra-export': d['exports']['extra'] = copy.deepcopy(d['exports']['permits'])
        m['behaviors'] = {'access': d}
        m['replacements'] = {'hacker-elite:' + target: 'access'}
        write_json(folder / 'manifest.json', m)
        (folder / 'scripts/flow.lua').write_text(source.replace('PRIVATE_MARKER', private_marker))

    folder = root / 'bypass'
    m = gameplay_pack(folder)
    m['dependencies'] = {'hacker-elite': model['version']}
    m['requires'].append('world-security-v10')
    d = copy.deepcopy(model['behaviors']['world.security'])
    d['script'] = 'scripts/flow.lua'
    m['behaviors'] = {'security': d}
    m['replacements'] = {'hacker-elite:world.security': 'security'}
    write_json(folder / 'manifest.json', m)
    source = (base / model['behaviors']['world.security']['script']).read_text()
    old = 'host.system(host.system_type(i), host.system_level(i), host.system_enabled(i), host.system_bypassed(i))'
    assert source.count(old) == 1
    source = source.replace(old, 'host.system(host.system_type(i), host.system_level(i), host.system_enabled(i), host.system_type(i)==1 and host.system_level(i)==5)')
    (folder / 'scripts/flow.lua').write_text(source)
