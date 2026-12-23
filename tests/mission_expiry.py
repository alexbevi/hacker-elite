# SPDX-License-Identifier: GPL-3.0-or-later
"""Check native/custom expiry decisions, shared dispatch and process continuation."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from gameplay_pack_fixture import behavior_script
from catalog_fixture import write_json
from mission_board import mission_pack


def timed_pack(timed):
    mission_pack(timed, "timed")
    path = timed / "manifest.json"
    manifest = json.loads(path.read_text())
    manifest["behaviors"]["sample.flow"]["exports"].update({
        "deadline": {"function": "deadline", "arguments": ["integer"], "result": "integer"},
        "evaluate": {"function": "evaluate", "arguments": ["string", "string", "boolean"],
                     "result": "boolean"},
    })
    write_json(path, manifest)
    script = timed / "scripts/flow.lua"
    script.write_text(script.read_text().rstrip().removesuffix("}") +
                      ", deadline = function(date) return date + 5 end"
                      ", evaluate = function(requested, submitted, encrypted) "
                      "return requested == submitted and not encrypted end }\n")



def fixtures(root, base):
    timed_pack(root / "timed")
    model = json.loads((base / 'manifest.json').read_text())
    native = behavior_script(base, 'missions.expire').read_text()
    custom = (native.replace('host.expire_logs(now - 57600 * 60)', 'host.expire_logs(now - 86400)')
              .replace('host.expire_news(now - 43200 * 60, true)', 'host.expire_news(now - 2 * 86400, false)')
              .replace('(), 2, -1', '(), 1, -1').replace('43200 * 60', '5').replace('10080 * 60', '7'))
    assert custom != native and '(), 1, -1' in custom
    live = '''return {
file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function()return "declined" end,
initialize=function() return nil end,
generate=function(date,rank,connected)
  host.random(0,99)
  host.bank_resize(2,64)
  local id=host.file_offer(1,1,2,"New live file",1,0,0,2,777+rank,0,0,date,
    "org.hackerelite.base:world.company.name", "org.hackerelite.base:missions.theft.description.rival",
    "org.example.expiry:public", "org.example.expiry:details")
  host.offer_text(id,"employer","company",host.company_name(1))
  host.offer_move(id,1)
  return nil
end,
next_deadline=function(date,initial) return initial and date or date+604800 end
}'''
    variants = {
        'custom': custom,
        'silent': native.replace('host.remove(host.offer_id(index))', 'local ignored = index'),
        'late-error': native.replace('expire=function(now)', 'expire=function(now) host.remove(host.offer_id(1)); error("late expiry failure")'),
        'duplicate': native.replace('expire=function(now)', 'expire=function(now) host.remove(host.offer_id(1)); host.remove(host.offer_id(1))'),
        'assigned': native.replace('expire=function(now)', 'expire=function(now) host.remove(1)'),
        'bad-index': native.replace('expire=function(now)', 'expire=function(now) host.offer_date(0)'),
        'module-host': 'host.offer_count()\n' + native,
        'budget': native.replace('return nil', 'while true do end'),
        'wrong': native.replace('return nil', 'return true'),
        'cadence-error': native.replace('or date + 10080 * 60', 'or date'),
        'cadence-large': native.replace('or date + 10080 * 60', 'or 4294967296'),
        'feature': native, 'signature': native, 'schema': native,
        'joint': native,
        'joint-error': native.replace('return nil', 'error("late expiry failure")'),
        'joint-cadence-error': native.replace('or date + 10080 * 60', 'or date'),
        'duplicate-logs': native.replace('host.expire_logs(now - 57600 * 60)',
                                         'host.expire_logs(now - 57600 * 60); host.expire_logs(now)'),
        'duplicate-news': native.replace('host.expire_news(now - 43200 * 60, true)',
                                         'host.expire_news(now - 43200 * 60, true); host.expire_news(now, false)'),
    }
    for name, source in variants.items():
        folder = root / name
        (folder / 'scripts').mkdir(parents=True)
        (folder / 'locales').mkdir()
        declaration = copy.deepcopy(model['behaviors']['missions.expire'])
        declaration['script'] = 'scripts/expiry.lua'
        behaviors = {'expiry': declaration}
        replacements = {'org.hackerelite.base:missions.expire': 'expiry'}
        requires = ['catalogs-v1', 'messageformat-v1', 'behaviors-v1', 'mission-expiry-v1']
        if name == 'custom' or name.startswith(('joint', 'duplicate-')):
            requires.append('world-housekeeping-v1')
        if name.startswith('joint'):
            generate = copy.deepcopy(model['behaviors']['missions.generate'])
            generate['script'] = 'scripts/generate.lua'
            (folder / generate['script']).write_text(live)
            behaviors['generate'] = generate
            replacements['org.hackerelite.base:missions.generate'] = 'generate'
            requires.append('mission-generation-v15')
        if name == 'feature':
            requires.remove('mission-expiry-v1')
        if name == 'signature':
            declaration['exports']['expire']['arguments'] = []
        if name == 'schema':
            declaration['state_schema'] = 1
        manifest = {'format_version': 1, 'id': 'org.example.expiry', 'version': '1.0.0',
                    'title': 'Synthetic mission expiry replacement', 'requires': requires,
                    'default_locale': 'en', 'catalogs': {'en': 'locales/en.json'},
                    'dependencies': {'org.hackerelite.base': model['version']}, 'script_api': 1, 'lua': '5.5',
                    'behaviors': behaviors, 'replacements': replacements,
                    'provenance': {'author': 'Hacker Elite contributors', 'license': 'GPL-3.0-or-later',
                                   'source': 'Synthetic expiry and interleaved-event checks.'}}
        (folder / 'manifest.json').write_text(json.dumps(manifest))
        (folder / 'scripts/expiry.lua').write_text(source)
        (folder / 'locales/en.json').write_text(json.dumps({'format_version': 1, 'locale': 'en', 'messages': {
            'public': 'Live terms', 'details': {'format': 'icu-mf1', 'text': 'Send {target_file} to {contact}.',
            'arguments': {'target_file': 'string', 'contact': 'string'}}}}))


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite expiry ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        modes = [['--prepare']] + [['--resume', name, str(stage)] for stage in [1, 2] for name in ['default', 'custom']]
        for mode in modes:
            result = subprocess.run([str(binary), str(data), str(base), str(root), *mode], capture_output=True,
                                    text=True, check=False, timeout=90)
            assert 'expiry-private-key' not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            print(result.stdout, end='')
