# SPDX-License-Identifier: GPL-3.0-or-later
"""Deferred trace claims, native effect order and saved provider selection."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from mission_contact import negotiation_rule
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff


def caught_flow(legal):
    return f'''return {{run = function()
      assert(host.caught_allowed())
      host.apply_prefix()
      host.apply_connection()
      host.apply_response()
      {legal}
      return nil
    end}}'''


def fixtures(root, base, case=None):
    dataset = root / 'dataset'
    dataset.mkdir()
    for name in ['data', 'graphics', 'loading', 'sounds', 'music', 'fonts']:
        entries = [('data/wordlist.txt', b'amber birch cedar dawn ember')] if name == 'data' else []
        if name == 'graphics':
            entries = [('graphics/worldmaplarge_mask_defcon.tif', tiff(1, 1, 3, bytes([255, 255, 255])))]
        (dataset / (name + '.dat')).write_bytes(archive(entries))
    model = json.loads((base / 'manifest.json').read_text())
    mail = (base / model['behaviors']['world.mail']['script']).read_text()
    variants = {
        'custom-query': [('missions.trace-user', 'trace-user-mission-v1', 'return {evaluate=function()return "completed" end}')],
        'query-error': [('missions.trace-user', 'trace-user-mission-v1', 'error("trace-mail-private-query")')],
        'late-query-error': [('missions.trace-user', 'trace-user-mission-v1', 'return {evaluate=function(_,_,r)if r=="late" then error("trace-mail-private-query")end return "completed" end}')],
        'caught-error': [('world.caught-legal', 'caught-legal-v1', 'return {schedule=function()error("trace-mail-private-caught")end}')],
    }
    flow = 'missions.player-trace-consequences'
    for name in ('selected-legal', 'selected-legal-error'):
        rule = json.dumps('org.example.trace-' + name + ':alternate')
        choice = f'host.select_caught_legal({rule})'
        variants[name] = [(flow, 'pack-caught-legal-rule-v1', caught_flow(choice))]
    variants['legacy-legal-flow'] = [(flow, None, caught_flow('host.apply_legal()'))]
    variants['trace-only-flow'] = [(flow, None, """
        return {run = function()
          assert(host.caught_allowed())
          return nil
        end}
    """)]
    variants['partial-caught-flow'] = [(flow, None, """
        return {run = function()
          assert(host.caught_allowed())
          host.apply_prefix()
          host.apply_connection()
          host.apply_response()
          return nil
        end}
    """)]
    caught = (base / model['behaviors']['world.caught-immediate']['script']).read_text()
    for name, allowed in [('caught-declined', 'false'), ('caught-admitted', 'true')]:
        source = 'local m=(function()\n' + caught + '\nend)();m.admit=function()return ' + allowed + ' end;return m'
        variants[name] = [('world.caught-immediate', 'caught-immediate-v2', source)]
    board = (base / model['behaviors']['missions.board']['script']).read_text()
    variants['auto-custom'] = [('missions.board', 'mission-board-v6', board.replace('host.pay(half,', 'host.pay(17,'))]
    variants['contact-custom'] = [('missions.contact', 'mission-contact-v2', negotiation_rule(20))]
    operation = '  if kind == 6 then host.trace_consequence(index) end'
    identify = '            if kind == 6 then host.identify_hacker(i) end'
    assert mail.count(operation) == mail.count(identify) == 1
    variants['no-consequence'] = [('world.mail', 'world-mail-v14', mail.replace(operation, ''))]
    variants['duplicate-identify'] = [('world.mail', 'world-mail-v14', mail.replace(identify,
        '            if kind == 6 then host.identify_hacker(i);pcall(host.identify_hacker,i) end'))]
    variants['custom-pay'] = [('world.mail', 'world-mail-v14', mail.replace(
        'local amount, body = payment, "completed.full"', 'local amount, body = payment + 17, "completed.full"'))]
    variants['swallowed-error'] = [*variants['caught-error'], ('world.mail', 'world-mail-v14',
        mail.replace(operation, '  if kind == 6 then pcall(host.trace_consequence,index) end'))]
    for name, body in [('unconsumed-identification', 'host.trace_user_result(0);host.identify_hacker(0)'),
                       ('missing-identification', 'host.trace_user_result(0);host.complete(0)')]:
        source = 'local m=(function()\n' + mail + '\nend)();local original=m.process;m.process=function(event)if event=="recipient" then ' + body + ';return "processed" end;return original(event)end;return m'
        variants[name] = [('world.mail', 'world-mail-v14', source)]
    variants['legacy-parent'] = [('world.mail', 'world-mail-v13', mail)]
    for name, replacements in variants.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.trace-' + name
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['behaviors'], pack['replacements'] = {}, {}
        for index, (target, feature, source) in enumerate(replacements):
            if feature:
                pack['requires'].append(feature)
            key = 'rule' + str(index)
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = 'scripts/' + key + '.lua'
            pack['behaviors'][key] = declaration
            pack['replacements']['hacker-elite:' + target] = key
            (folder / declaration['script']).write_text(source)
        if name in ('selected-legal', 'selected-legal-error'):
            pack['requires'].append('caught-legal-v1')
            declaration = copy.deepcopy(model['behaviors']['world.caught-legal'])
            declaration['script'] = 'scripts/alternate.lua'
            pack['behaviors']['alternate'] = declaration
            outcome = 'error("trace-mail-private-caught")' if name == 'selected-legal-error' else 'return nil'
            (folder / declaration['script']).write_text(f'''return {{schedule = function(action, now, player)
              assert((action & 8) ~= 0 and not player)
              local arrest = host.event("arrest", now + 60, "hacker-elite:caught.legal.person.reason")
              host.warning(arrest, now + 30)
              host.schedule(arrest)
              {outcome}
            end}}''')
        write_json(folder / 'manifest.json', pack)
    vectors = json.loads((Path(__file__).parent / 'fixtures/trace-user-mail.json').read_text())
    if case:
        vectors['cases'] = [value for value in vectors['cases'] if value['name'] == case]
        assert len(vectors['cases']) == 1, case
    write_json(root / 'vectors.json', vectors)


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    case = None
    if len(sys.argv) > 4:
        assert len(sys.argv) == 6 and sys.argv[4] == '--case'
        case = sys.argv[5]
    with tempfile.TemporaryDirectory(prefix='he trace-user mail ') as directory:
        root = Path(directory)
        fixtures(root, base, case)
        for phase in ['run', 'restart'] if case in (None, 'full') else ['run']:
            result = subprocess.run([str(binary), str(data), str(base), str(root), phase], capture_output=True, text=True, timeout=300)
            print(result.stdout, end='', flush=True)
            assert result.returncode == 0, result.stderr
            assert 'trace-mail-private' not in result.stdout + result.stderr
    if case:
        print('Trace-user mail case passed:', case)
    else:
        print('Trace-user claims, native order, retries, counter/caught effects, rollback and saved continuation passed')
