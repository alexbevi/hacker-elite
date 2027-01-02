# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_features, behavior_script, gameplay_pack

if __name__ == '__main__':
    binary,data,base = (Path(p).resolve() for p in sys.argv[1:4])
    model=json.loads((base/'manifest.json').read_text())
    features = behavior_features(base, model)
    mail=behavior_script(base, 'world.mail').read_text().replace('process = function(event)',
        'process = function(event) do host.ratings(900,-16,13,4,13);return "processed" end',1)
    with tempfile.TemporaryDirectory(prefix='he robbery dispatch ') as directory:
        root=Path(directory)
        for name,target,source in [
            ('custom','bank.robbery-outcome','return {resolve=function()host.clear(7,-3);return nil end}'),
            ('no-ratings','bank.robbery-outcome','return {resolve=function() host.complete_clear(); return nil end}'),
            ('rating-retry','world.rating-change', """
             return {rating_change=function(field, delta, player)
               assert(player)
               if field == "neuromancer" then
                 assert(delta == 0 and host.rating("uplink_score") == 310)
                 while true do end
               end
               assert(field == "uplink" and delta == 150 and host.rating("uplink_score") == 160)
               host.ratings(310, -16, 11, 4, 10)
               host.reply("Uplink Corporation", "hacker-elite:mail.skilled.from",
                          "hacker-elite:mail.skilled.subject", "hacker-elite:mail.skilled.body")
               return nil
             end}
             """),
            ('unsupported','bank.robbery-outcome','return {resolve=function()host.unsupported();return nil end}'),
            ('ending-failure','bank.robbery-outcome', '''
             return {resolve=function()
               assert(host.query() == "caught")
               host.capture_obituary("hacker-elite:bank.robbery.disavowed.reason")
               host.pause_session()
               host.complete_caught()
               error("dispatch-private-error")
             end}
             '''),
            ('failure','bank.robbery-outcome','return {resolve=function()if host.amount()==2 then error("dispatch-private-error") end host.clear(150,0);return nil end}'),
            ('skipped-event','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() return nil end}'),
            ('legacy-event','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() '
             'assert(host.reschedule == nil); host.apply(); return nil end}'),
            ('legacy-resolve','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function(payload) '
             'host.resolve_bank_robbery(payload); return nil end}'),
            ('foreign-rule','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() '
             'host.select_robbery_outcome("foreign:outcome"); return nil end}'),
            ('wrong-rule','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() '
             'host.select_robbery_outcome("bank.robbery"); return nil end}'),
            ('missing-rule','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() '
             'host.select_robbery_outcome("bank.absent"); return nil end}'),
            ('selected','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() '
             'host.select_robbery_outcome("dispatch-selected:outcome"); return nil end}'),
            ('selected-caught','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() '
             'host.select_robbery_outcome("dispatch-selected:outcome"); return nil end}'),
            ('changed-event','events.bank-robbery',
             """local amount = [[{"amount":500]]
             return {
                 accepts=function(payload) return payload:sub(1, #amount) == amount end,
                 dispatch=function(payload)
                     host.resolve_bank_robbery([[{"amount":501]] .. payload:sub(#amount + 1))
                     return nil
                 end
             }"""),
            ('duplicate-event','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function(payload) '
             'assert(host.apply_robbery_outcome("bank.robbery-outcome")); host.apply(); return nil end}'),
            ('reselected','bank.robbery','return {evaluate=function(...)return "caught" end}'),
            ('selected-receipts', 'bank.robbery-outcome', '''
             return {resolve = function()
               assert(host.query_robbery_receipts("org.example.flow:receipts") == "caught")
               assert(host.query_robbery_receipts("org.example.flow:receipts") == "caught")
               host.capture_obituary("hacker-elite:bank.robbery.disavowed.reason")
               host.pause_session()
               host.complete_caught()
               return nil
             end}
             '''),
            ('foreign-receipts', 'bank.robbery-outcome', '''
             return {resolve = function()
               host.query_robbery_receipts("foreign:receipts")
               host.complete_clear()
               return nil
             end}
             '''),
            ('changed-receipts', 'bank.robbery-outcome', '''
             return {resolve = function()
               host.query_robbery_receipts("org.example.flow:receipts")
               host.query()
               host.complete_clear()
               return nil
             end}
             '''),
            ('mail-first','world.mail',mail),
        ]:
            path=root/name; manifest=gameplay_pack(path)
            manifest['dependencies']={'hacker-elite':model['version']}
            manifest['requires'] = features.copy()
            declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']='scripts/rule.lua'
            declaration.pop('one_shot', None)
            declaration.pop('event_effect', None)
            (path/declaration['script']).write_text(source)
            manifest['behaviors']={'rule':declaration}
            manifest['replacements']={'hacker-elite:'+target:'rule'}
            if name in ('legacy-event', 'legacy-resolve'):
                manifest['requires'].remove('pack-robbery-event-flow-v1')
                manifest['requires'].remove('pack-robbery-outcome-rule-v1')
            if name == 'legacy-event':
                manifest['behaviors']['events.copied-robbery'] = dict(
                    declaration, event_effect='bank-robbery', one_shot=True)
            if name == 'custom':
                manifest['requires'].remove('robbery-rating-effects-v1')
            if name in ('selected-receipts', 'changed-receipts'):
                manifest['behaviors']['receipts'] = dict(model['behaviors']['bank.robbery'], script='scripts/receipts.lua')
                (path / 'scripts/receipts.lua').write_text('''
return {evaluate = function(_, source, _, _, amount)
    assert(source == "50" and amount == 500)
    assert(host.account_state(0) == "known")
    return "caught"
end}
''', encoding='utf-8')
            if name in ('selected', 'selected-caught'):
                manifest['id'] = 'dispatch-selected'
                outcome = copy.deepcopy(model['behaviors']['bank.robbery-outcome'])
                outcome['script'] = 'scripts/outcome.lua'
                effect = 'host.rating_delta("neuromancer",2); host.rating_delta("uplink",23); host.complete_clear()'
                if name == 'selected':
                    rating = copy.deepcopy(model['behaviors']['world.rating-change'])
                    rating['script'] = 'scripts/rating.lua'
                    rating['exports']['change']['function'] = 'change'
                    (path / rating['script']).write_text("""
return {change=function(field, delta, player)
    assert(player)
    if field == "neuromancer" then
        assert(delta == 2 and host.rating("uplink_score") == 160)
        host.ratings(160, -14, 9, 4, 10)
    else
        assert(field == "uplink" and delta == 23 and host.rating("neuromancer_score") == -14)
        host.ratings(183, -14, 9, 4, 10)
    end
    return nil
end}
""")
                    manifest['behaviors']['rating'] = rating
                    manifest['replacements']['hacker-elite:world.rating-change'] = 'rating'
                if name == 'selected-caught':
                    manifest['requires'].remove('robbery-ending-effects-v1')
                    effect = 'host.caught("dispatch-selected:reason")'
                    write_json(path / 'locales/en.json', {
                        'format_version': 1, 'locale': 'en', 'messages': {
                            'reason': {'format': 'icu-mf1', 'text': 'Fixture ending at {computer} on {date}',
                                       'arguments': {'computer': 'string', 'date': 'string'}},
                        },
                    })
                (path / outcome['script']).write_text('return {resolve=function() ' + effect + '; return nil end}')
                manifest['behaviors']['outcome'] = outcome
            write_json(path/'manifest.json',manifest)
        for name, handler in [
            ('compat-apply', 'legacy-event'),
            ('compat-resolve', 'legacy-resolve'),
            ('compat-mismatch', 'changed-event'),
            ('compat-failure', 'legacy-resolve'),
        ]:
            path = shutil.copytree(root / 'selected', root / name)
            manifest = json.loads((path / 'manifest.json').read_text())
            manifest['requires'].remove('pack-robbery-event-flow-v1')
            manifest['requires'].remove('pack-robbery-outcome-rule-v1')
            selector = 'bank.robbery-outcome-compatibility'
            manifest['behaviors']['selector'] = dict(model['behaviors'][selector], script='scripts/select.lua')
            manifest['replacements'][f'hacker-elite:{selector}'] = 'selector'
            (path / 'scripts/select.lua').write_text(
                'return {select=function() host.bind("dispatch-selected:outcome"); return nil end}')
            shutil.copyfile(root / handler / 'scripts/rule.lua', path / 'scripts/rule.lua')
            if name == 'compat-failure':
                manifest['requires'].remove('robbery-rating-effects-v1')
                del manifest['replacements']['hacker-elite:world.rating-change']
                del manifest['behaviors']['rating']
                shutil.copyfile(root / 'failure' / 'scripts/rule.lua', path / 'scripts/outcome.lua')
            write_json(path / 'manifest.json', manifest)
        path = shutil.copytree(root / 'unsupported', root / 'unsupported-ignored')
        manifest = json.loads((path / 'manifest.json').read_text())
        manifest['id'] = 'org.example.unsupported-ignored'
        manifest['behaviors']['event'] = dict(model['behaviors']['events.bank-robbery'],
                                              script='scripts/event.lua')
        manifest['behaviors']['event'].pop('event_effect', None)
        manifest['behaviors']['event'].pop('one_shot', None)
        manifest['replacements']['hacker-elite:events.bank-robbery'] = 'event'
        (path / 'scripts/event.lua').write_text(
            'return {accepts=function() return true end, dispatch=function() '
            'assert(not host.apply_robbery_outcome("bank.robbery-outcome")); return nil end}')
        write_json(path / 'manifest.json', manifest)
        scenario = Path(__file__).resolve().parent / 'lua/scenarios/bank_robbery_dispatch.lua'
        result=subprocess.run([str(binary),str(data),str(base),str(root),str(scenario)],capture_output=True,text=True,timeout=180)
        assert all(secret not in result.stdout+result.stderr for secret in ['dispatch-private-key','dispatch-private-error'])
        assert result.returncode==0,result
        print(result.stdout,end='')
