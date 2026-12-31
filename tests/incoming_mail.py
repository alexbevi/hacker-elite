# SPDX-License-Identifier: GPL-3.0-or-later
import argparse
import copy
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from mission_board import mission_pack


def fixtures(root, base, case):
    model = json.loads((base / 'manifest.json').read_text())
    survey_fixture(root, model)
    legacy_claims = (
        ('legacy-delivery-reply', 'world.plot-reply', 'plot-reply-v13',
         'return {handle = function() return host.special_delivery_claim(17) == "10.20.30.41" end}'),
        ('legacy-delivery-exact', 'world.legacy-delivery-claim', 'legacy-delivery-claim-v1',
         'return {matches = function(body, wording) return body == wording end}'),
    )
    for name, target, feature, source in legacy_claims:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = f'org.example.{name}'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append(feature)
        manifest['behaviors'] = {'rule': dict(model['behaviors'][target], script='scripts/flow.lua')}
        manifest['replacements'] = {'hacker-elite:' + target: 'rule'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source, encoding='utf-8')
    for name, assignment_scope in [('scope-skip', 'skip'), ('scope-widen', 'assignment')]:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = f'org.example.{name}'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('plot-reply-objective-scope-v1')
        target = 'world.plot-reply-objective-scope'
        manifest['behaviors'] = {'scope': dict(model['behaviors'][target], script='scripts/flow.lua')}
        manifest['replacements'] = {'hacker-elite:' + target: 'scope'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(f"""
return {{scope = function(ordered, assignment)
    if not ordered then return "combined" end
    if not assignment then return "contact" end
    return "{assignment_scope}"
end}}
""", encoding='utf-8')
    for name, consume in {
        'custom': 'return kind~="agent"', 'hold': 'return false', 'late': 'if kind=="agent" then error("incoming-private-marker") end;return true',
        'module': 'return true', 'feature': 'return true', 'signature': 'return true', 'schema': 'return true',
        'result': 'return 1', 'budget': 'while true do end',
        'heap': 'local t={};while true do t[#t+1]=string.rep("x",1000000) end',
        'calls': 'for i=1,1000 do host.debug("mission",3,"probe") end;return true',
    }.items():
        if case == 'survey' and name != 'custom':
            continue
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        if name != 'feature': manifest['requires'].append('incoming-mail-v1')
        rule = copy.deepcopy(model['behaviors']['world.incoming-mail'])
        rule['exports'].pop('preserve_history', None)
        rule['script'] = 'scripts/flow.lua'
        if name == 'signature': rule['exports']['consume']['arguments'] = []
        if name == 'schema': rule['state_schema'] = 1
        manifest['behaviors'] = {'incoming': rule}
        manifest['replacements'] = {'hacker-elite:world.incoming-mail': 'incoming'}
        write_json(folder / 'manifest.json', manifest)
        source = 'return {prepare=function(kind)return true end,consume=function(kind) ' + consume + ' end}'
        if name == 'module': source = 'error("incoming-private-marker");' + source
        (folder / 'scripts/flow.lua').write_text(source)

    if case is None:
        other_fixtures(root, base, model)
        contribution_fixtures(root)


def contribution_fixtures(root):
    for name, evaluator in {
        "paid-relay": "return submitted == requested and not encrypted",
        "two-reports": """if submitted ~= requested or encrypted then return false end
            if progress == 0 then host.set_progress(1); return false end
            return progress == 1""",
        "zzz-failure": "while true do end",
    }.items():
        folder = root / name
        mission_pack(folder, name)
        manifest_path = folder / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        operation = "evaluate_progress" if name == "two-reports" else "evaluate"
        arguments = ["string", "string", "boolean"]
        parameters = "requested, submitted, encrypted"
        if operation == "evaluate_progress":
            arguments.append("integer")
            parameters += ", progress"
        manifest["behaviors"]["sample.flow"]["exports"][operation] = {
            "function": operation,
            "arguments": arguments,
            "result": "boolean",
        }
        write_json(manifest_path, manifest)
        script = folder / "scripts/flow.lua"
        script.write_text(script.read_text().rstrip().removesuffix("}") +
                          ", " + operation + " = function(" + parameters + ") " + evaluator + " end }\n")


def survey_fixture(root, model):
    folder = root / 'campaign-contact'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].extend(('plot-reply-v22', 'messageformat-v1', 'campaign-state-v1', 'repeatable-special-v1'))
    reply = copy.deepcopy(model['behaviors']['world.plot-reply'])
    reply['script'] = 'scripts/contact.lua'
    manifest['behaviors'] = {'reply': reply}
    manifest['replacements'] = {'hacker-elite:world.plot-reply': 'reply'}
    write_json(folder / 'manifest.json', manifest)
    write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
        'employer': 'Survey Office', 'objective': 'Survey the relay', 'receipt': 'Relay survey verified',
        'brief': {'format': 'icu-mf1', 'text': 'Report back to {contact}.', 'arguments': {'contact': 'string'}},
        'data-report': {'format': 'icu-mf1', 'text': '{player}, your delivery contains {units,number,::precision-integer group-off} Gq.',
                        'arguments': {'player': 'string', 'units': 'integer'}},
        'delivery-summary': {'format': 'icu-mf1',
                             'text': 'Survey {coverage_kind}, {coverage,number}% covered. Reader {reader}. Payment {payment,number}.',
                             'arguments': {'coverage_kind': 'string', 'coverage': 'integer', 'reader': 'string', 'payment': 'integer'}},
    }})
    (folder / reply['script']).write_text("""return {handle=function(date, recipient, body)
        if recipient ~= "dispatch@survey.net" then return false end
        if body == "Request a survey" and not host.special_assigned(17) then
            assert(host.campaign_state_get("site-visited", -1) == -1)
            host.campaign_state_set("site-visited", 73)
            host.assign_special(17, 5, 271, recipient, "org.example.flow:employer",
                "org.example.flow:objective", "org.example.flow:brief")
            host.schedule_scene(date + 600, 30, 1)
            return true
        end
        if body == "Request two more surveys" then
            for _, payment in ipairs({31, 41}) do
                host.assign_repeatable_special(17, 5, payment, recipient, "org.example.flow:employer",
                    "org.example.flow:objective", "org.example.flow:brief")
            end
            return true
        end
        if body == "Complete one more survey" then
            assert(not host.complete_special(17, false, "org.example.flow:receipt"))
            return host.complete_repeatable_special(17, false, "org.example.flow:receipt")
        end
        if body == "Verified survey: Survey the relay" then
            if host.reply_scope(17) ~= "assignment" then return false end
            assert(host.reply_scope(19) == "skip")
            assert(host.special_assignment_target(17) == "")
            assert(host.campaign_state_get("site-visited", 0) == 73)
            host.campaign_state_set("site-visited", -4)
            return host.complete_special_award(17, 413, 0, 0, "org.example.flow:receipt")
        end
        if body == "Withdraw the duplicate survey" then
            assert(host.special_assignment_contact(17) == recipient)
            assert(host.special_assignment_description(17) == "Survey the relay")
            return host.withdraw_completed_special(17)
        end
        if body == "Deliver the survey records" then
            local key = "org.example.flow:"
            assert(host.reply_text(key .. "objective") == "Survey the relay")
            assert(host.campaign_log_count("absent") == -1)
            assert(not host.campaign_has_news(2, "Nobody", "absent"))
            host.notice(0, recipient, key .. "employer", key .. "objective", key .. "receipt")
            host.campaign_data_notice(recipient, key .. "employer", key .. "receipt", key .. "data-report", 37)
            local notice = host.campaign_delivery_receipt(recipient, key .. "employer", key .. "receipt",
                key .. "delivery-summary", "partial", 61, "alternate", 71)
            host.publish_notice(notice)
            host.credit_player(71, "org.example.flow:receipt")
            host.change_player_score("uplink", 3)
            host.change_player_score("neuromancer", 5)
            host.record_special_completed(18)
            host.continue_reply()
            return false
        end
        host.schedule_scene(date + 900, 30, 2)
        host.campaign_state_set("site-visited", 99)
        host.random(1, 100)
        if body == "Hold this request" then host.defer_reply() end
        return false
    end}""")


def other_fixtures(root, base, model):
    folder = root / 'ignore-player'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].append('world-mail-v18')
    rule = copy.deepcopy(model['behaviors']['world.mail'])
    source = (base / rule['script']).read_text()
    rule['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'mail': rule}
    manifest['replacements'] = {'hacker-elite:world.mail': 'mail'}
    write_json(folder / 'manifest.json', manifest)
    anchor = '    if host.sender() ~= "PLAYER" then return "processed" end'
    assert source.count(anchor) == 1
    source = source.replace(anchor, '    if host.sender() == "PLAYER" then return "processed" end')
    route = '    if host.person_recipient_known and host.person_recipient_known() then return recipient end'
    assert source.count(route) == 1
    (folder / 'scripts/flow.lua').write_text(source.replace(route,
        '    if host.person_recipient_known() then return "PLAYER" end'))

    folder = root / 'infection-effects'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].extend(('plot-scene-v34', 'campaign-infection-effects-v1'))
    scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
    scene['script'] = 'scripts/effects.lua'
    manifest['behaviors'] = {'scene': scene}
    manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene'}
    write_json(folder / 'manifest.json', manifest)
    (folder / scene['script']).write_text("""return {run=function(date, act, scene)
        assert(host.infect_computer_effects("10.20.30.41", 1.0, scene - 1))
        return nil
    end}""")

    for name in ('trace-mail-order', 'trace-mail-error'):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('plot-reply-v1')
        reply = copy.deepcopy(model['behaviors']['world.plot-reply'])
        reply['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'reply': reply}
        manifest['replacements'] = {'hacker-elite:world.plot-reply': 'reply'}
        write_json(folder / 'manifest.json', manifest)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'report': 'Station report',
        }})
        source = '''return {handle=function(date, recipient, body)
            local report = "org.example.flow:report"
            local minimum = body == "early" and 100000 or 200000
            host.news(host.random(minimum, minimum + 99999), report, report)
            FAIL
            return true
        end}'''
        (folder / reply['script']).write_text(source.replace('FAIL',
            'if body == "late" then error("incoming-private-marker") end' if name.endswith('-error') else ''))

    target = 'world.connected-sweep'
    for name, before_player, delivery, tail in [
        ('check-post-player-queue',
         'assert(not host.recipient_state_available); host.deliver_recipient_mail()',
         'error("Unexpected post-Player delivery")',
         'assert(host.recipient_order_captured() and host.recipient_state_available()); '
         'assert(not host.recipient_queue_nonempty() and host.recipient_rules_active())'),
        ('hold-early-mail', '',
         'assert(host.recipient_order_captured()); host.deliver_remaining_recipient_mail()', ''),
        ('failed-connected-sweep', 'host.deliver_recipient_mail()',
         'host.deliver_recipient_mail()', 'error("incoming-private-marker")'),
        ('fresh-with-captured-order', '',
         'assert(host.recipient_order_captured()); host.deliver_fresh_recipient_mail()', ''),
        ('repeat-connected-delivery', 'host.deliver_recipient_mail()',
         'host.deliver_remaining_recipient_mail(); host.deliver_recipient_mail()', ''),
    ]:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = f'org.example.{name}'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        declaration = dict(model['behaviors'][target], script='scripts/sweep.lua')
        manifest['behaviors'] = {'sweep': declaration}
        manifest['replacements'] = {'hacker-elite:' + target: 'sweep'}
        write_json(folder / 'manifest.json', manifest)
        (folder / declaration['script']).write_text(f"""return {{
            before_player=function() {before_player} return nil end,
            sweep=function()
                host.computer_activity()
                if host.has_recipient_mail() then {delivery} end
                host.dispatch_due_events()
                {tail}
                return nil
            end
        }}""")

    selector = 'world.connected-sweep-selector'
    target = 'world.connected-sweep'
    for name, before_player, tail in (
        ('selected-sweep-hold', '', ''),
        ('selected-sweep-failure', 'host.deliver_recipient_mail()',
         'host.deliver_remaining_recipient_mail(); error("incoming-private-marker")'),
        ('selected-sweep-invalid', None, ''),
        ('selected-sweep-skipped', 'error("unexpected pre-Player sweep")', ''),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = f'org.example.{name}'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('connected-sweep-selection-v1')
        sweep = copy.deepcopy(model['behaviors'][target])
        sweep['script'] = 'scripts/sweep.lua'
        manifest['behaviors'] = {
            'selector': dict(model['behaviors'][selector], script='scripts/selector.lua'),
            'sweep': sweep,
        }
        manifest['replacements'] = {'hacker-elite:' + selector: 'selector'}
        if before_player is None:
            del sweep['exports']['before_player']
            prefix = ''
        else:
            prefix = f'before_player=function() {before_player} return nil end,'
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/selector.lua').write_text(f"""
return {{select=function()
    host.bind("{manifest['id']}:sweep")
    return nil
end}}
""", encoding='utf-8')
        captured = 'false' if name == 'selected-sweep-skipped' else 'true'
        (folder / 'scripts/sweep.lua').write_text(f"""
return {{
    {prefix}
    sweep=function()
        assert(host.recipient_order_captured() == {captured})
        host.computer_activity()
        host.dispatch_due_events()
        {tail}
        return nil
    end
}}
""", encoding='utf-8')

    target = 'world.connected-admission'
    for name, expected_mail, decision in (
        ('admit-connected-mail', 'true', 'mail'),
        ('decline-connected-mail', 'true', 'false'),
        ('admit-connected-empty', 'false', 'true'),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = f'org.example.{name}'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/admission.lua'
        if name == 'decline-connected-mail':
            del declaration['exports']['admit']
            del declaration['exports']['admit_facts']['optional']
            source = '''local first = true
            return {admit_facts=function(activity, monitor, actor_world_available)
                assert(not activity and not monitor and actor_world_available)
                if first then
                    assert(host.recipient_queue_nonempty())
                    first = false
                end
                return false
            end}'''
        else:
            del declaration['exports']['admit_facts']
            del declaration['exports']['admit']['optional']
            source = (f'return {{admit = function(activity, monitor, mail) '
                      f'assert(not activity and not monitor and mail == {expected_mail}); return {decision} end}}')
        manifest['behaviors'] = {'admission': declaration}
        manifest['replacements'] = {'hacker-elite:' + target: 'admission'}
        if name == 'admit-connected-mail':
            preparation = 'world.connected-preparation'
            manifest['behaviors']['preparation'] = dict(model['behaviors'][preparation], script='scripts/prepare.lua')
            manifest['replacements']['hacker-elite:' + preparation] = 'preparation'
            (folder / 'scripts/prepare.lua').write_text('''return {prepare=function(activity_due)
                assert(not activity_due and host.connected() and host.has_recipient_mail())
                host.deliver_recipient_mail()
                return nil
            end}''', encoding='utf-8')
        write_json(folder / 'manifest.json', manifest)
        (folder / declaration['script']).write_text(source, encoding='utf-8')
    scenario = Path(__file__).parent / 'lua/scenarios/connected_recipient_order.lua'
    shutil.copyfile(scenario, root / scenario.name)

    target = 'world.connected-preparation'
    for name, body in (
        ('omit-connected-recipients',
         'assert(not activity_due and host.connected() and host.actor_world_available() '
         'and host.recipient_queue_nonempty()); return nil'),
        ('reject-empty-preparation', 'assert(not activity_due); error("unexpected empty preparation")'),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = f'org.example.{name}'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        declaration = dict(model['behaviors'][target], script='scripts/prepare.lua')
        manifest['behaviors'] = {'prepare': declaration}
        manifest['replacements'] = {'hacker-elite:' + target: 'prepare'}
        write_json(folder / 'manifest.json', manifest)
        (folder / declaration['script']).write_text(
            f'return {{prepare = function(activity_due) {body} end}}', encoding='utf-8'
        )

    for name, target, feature, source in [
        ('route-ordinary', 'world.plot-mail-routing', None,
         'return {route=function(recipient, available) assert(available); return "ordinary" end}'),
        ('route-retain', 'world.plot-mail-routing', None, 'return {route=function() return "retain" end}'),
        ('route-failure', 'world.plot-mail-routing', None,
         'return {route=function() error("incoming-private-marker") end}'),
        ('report-hold', 'world.campaign-report-flow', None, 'return {run=function() return false end}'),
        ('report-incomplete', 'world.campaign-report-flow', None,
         'return {run=function() assert(host.campaign_contact() == "ordinary"); return false end}'),
        ('report-failure', 'world.campaign-report-flow', None, """return {run=function()
            assert(host.campaign_contact() == "ordinary")
            host.settle_ordinary()
            error("incoming-private-marker")
        end}"""),
        ('legacy-contact', 'world.plot-reply', 'plot-reply-v13',
         'return {handle=function() error("contact requires an assignment") end}'),
        ('legacy-contact-pass', 'world.plot-reply', 'plot-reply-v13',
         'return {handle=function() error("contact requires an assignment") end}'),
    ]:
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = f'org.example.{name}'
        pack['dependencies'] = {'hacker-elite': model['version']}
        if feature:
            pack['requires'].append(feature)
        declaration = dict(model['behaviors'][target], script='scripts/campaign.lua')
        pack['behaviors'] = {'campaign': declaration}
        pack['replacements'] = {'hacker-elite:' + target: 'campaign'}
        if name == 'legacy-contact-pass':
            scope = 'world.plot-reply-scope'
            pack['requires'].append('plot-reply-scope-v1')
            pack['behaviors']['scope'] = dict(model['behaviors'][scope], script='scripts/scope.lua')
            pack['replacements']['hacker-elite:' + scope] = 'scope'
            (folder / 'scripts/scope.lua').write_text("""
return {
    ordered = function(mail_supported, reply_supported)
        assert(mail_supported and not reply_supported)
        return false
    end,
    legacy_claim = function(has_assignment, retain_recipient)
        assert(not has_assignment and retain_recipient)
        return "pass"
    end
}
""", encoding='utf-8')
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(source)

    target = 'world.mail-head-choice'
    for name, body in [
        ('prefer-queued-head', 'assert(predecessor_pending); return false'),
        ('invalid-head-choice', 'return 1'),
        ('failed-head-choice', 'error("incoming-private-marker")'),
    ]:
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = f'org.example.{name}'
        pack['dependencies'] = {'hacker-elite': model['version']}
        declaration = dict(model['behaviors'][target], script='scripts/head.lua')
        pack['behaviors'] = {'head': declaration}
        pack['replacements'] = {'hacker-elite:' + target: 'head'}
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(f"""
            return {{prefer_inbox = function(mailbox, predecessor_pending)
                {body}
            end}}
        """)

    target = 'world.mail-recipient-route'
    for name, body in (
        ('retain-recipient-head', 'assert(inbox and not player); return "retain"'),
        ('consume-recipient-head', 'assert(inbox and not player); return "consume"'),
        ('ordinary-recipient-head', 'if inbox then return "retain" end; assert(player); return "ordinary"'),
        ('invalid-recipient-route', 'assert(inbox and not player); return "report"'),
        ('failed-recipient-route', 'if seen then error("incoming-private-marker") end; seen = true; return "consume"'),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = f'org.example.{name}'
        pack['dependencies'] = {'hacker-elite': model['version']}
        declaration = dict(model['behaviors'][target], script='scripts/route.lua')
        pack['behaviors'] = {'route': declaration}
        pack['replacements'] = {'hacker-elite:' + target: 'route'}
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(f"""
local seen = false
return {{route = function(mailbox, inbox, player)
    {body}
end}}
""", encoding='utf-8')
    scenario = Path(__file__).parent / 'lua/scenarios/recipient_mail_route.lua'
    shutil.copyfile(scenario, root / scenario.name)

    target = 'world.mail-recipient-order'
    for name, body in [
        ('reverse-recipients', 'for index = count, 1, -1 do host.append_recipient(index) end'),
        ('repeat-recipient', 'host.append_recipient(player); host.append_recipient(player)'),
        ('missing-recipient', 'for index = 1, count do if index ~= player then host.append_recipient(index) end end'),
        ('foreign-recipient', 'host.append_recipient(count + 1)'),
    ]:
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = f'org.example.{name}'
        pack['dependencies'] = {'hacker-elite': model['version']}
        declaration = dict(model['behaviors'][target], script='scripts/order.lua')
        pack['behaviors'] = {'order': declaration}
        pack['replacements'] = {'hacker-elite:' + target: 'order'}
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(f"""
            return {{order = function(actors, count, player)
                {body}
                return nil
            end}}
        """)

    for name, query, failure in [
        ('plot-reply', '', ''), ('plot-reply-error', '', 'error("incoming-private-marker")'),
        ('tracer-reply', 'if host.tracer_address() ~= "10.20.30.41" then return false end', ''),
        ('tracer-reply-error', 'if host.tracer_address() ~= "10.20.30.41" then return false end',
         'error("incoming-private-marker")'),
        ('attachment-reply', '', ''),
        ('attachment-reply-error', '', 'host.set_campaign_faction("arc"); error("incoming-private-marker")'),
    ]:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        attachment = name.startswith('attachment-')
        manifest['requires'].append('plot-reply-v9' if attachment else 'plot-reply-v3' if query else 'plot-reply-v1')
        if attachment:
            manifest['requires'] += ['messageformat-v1', 'plot-scene-v18']
        rule = copy.deepcopy(model['behaviors']['world.plot-reply'])
        rule['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'reply': rule}
        manifest['replacements'] = {'hacker-elite:world.plot-reply': 'reply'}
        if attachment:
            scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
            scene['script'] = 'scripts/scene.lua'
            manifest['behaviors']['scene'] = scene
            manifest['replacements']['hacker-elite:world.plot-scene'] = 'scene'
            (folder / scene['script']).write_text("""return {run=function(date, act, scene)
                assert(act == 2 and scene == 1 and host.campaign_faction() == "arunmor")
                assert(host.campaign_act() == act and host.campaign_scene() == scene)
                assert(host.set_campaign_faction == nil and host.set_campaign_phase == nil)
                local mail = host.notice(0, "Survey Dispatch", "org.example.flow:sender",
                    "org.example.flow:subject", "org.example.flow:body")
                host.notice_attach_program(mail, "Survey Toolkit", 1, 1.25, 24)
                return nil
            end}""")
        write_json(folder / 'manifest.json', manifest)
        catalog = folder / 'locales/en.json'
        messages = json.loads(catalog.read_text())
        messages['messages'].update({'sender': 'Field Office', 'subject': 'Report received',
                                     'body': 'The observatory logged your weather report.'})
        if attachment:
            messages['messages'].update({
                'objective': 'Submit the survey decoder', 'receipt': 'Decoder review',
                'briefing': {'format': 'icu-mf1', 'text': 'Send the decoder to {contact}.',
                             'arguments': {'contact': 'string'}},
                'rejected': 'Executable required', 'retry': 'Attach the requested decoder executable.'})
        write_json(catalog, messages)
        source = '''return {handle=function(date, recipient, body)
            if recipient ~= "internal@Arunmor.net" then return false end
            TRACER
            assert(body == "Captured {weather}" or body == "Queued {weather}")
            PROGRAM
            local mail = host.notice(0, "Observatory", "org.example.flow:sender",
                "org.example.flow:subject", "org.example.flow:body")
            host.notice_link(mail, "10.20.30.41")
            host.notice_code(mail, "10.20.30.41", "station", "report-pass")
            if body == "Captured {weather}" then host.schedule_scene(date + 10000, FOLLOWUP) end
            FAIL
            return true
        end}'''
        program = '''if body == "Captured {weather}" then
                assert(not host.attachment_present() and host.campaign_faction() == "unknown")
                assert(host.campaign_program_version("faith") == -1)
                assert(host.campaign_act() == -1 and host.campaign_scene() == -1)
                host.set_campaign_phase(7, 3)
                assert(host.campaign_act() == 7 and host.campaign_scene() == 3)
                host.set_campaign_program_version("faith", 0.25)
                host.assign_special(27, 3, 175, recipient, "org.example.flow:sender",
                    "org.example.flow:objective", "org.example.flow:briefing")
            elseif not host.attachment_present() or host.attachment_type() ~= 2 or
                    host.attachment_title() ~= "Survey decoder" or
                    host.attachment_version() ~= 2.2500002384185791015625 or
                    host.attachment_version() <= host.campaign_program_version("faith") then
                host.notice(0, recipient, "org.example.flow:sender", "org.example.flow:rejected", "org.example.flow:retry")
                return true
            else
                assert(host.campaign_program_version("faith") == 0.25 and host.campaign_faction() == "unknown")
                assert(host.campaign_act() == 7 and host.campaign_scene() == 3)
                host.set_campaign_phase(7, 4)
                host.set_campaign_faction("arunmor")
                host.set_campaign_program_version("faith", host.attachment_version())
                assert(host.complete_special(27, false, "org.example.flow:receipt"))
            end''' if attachment else ''
        followup = '2, 1' if attachment else '32, 1'
        (folder / 'scripts/flow.lua').write_text(source.replace('TRACER', query).replace('FAIL', failure)
            .replace('PROGRAM', program).replace('FOLLOWUP', followup))

    for name, failure in [('special-campaign', ''), ('special-campaign-error', 'error("incoming-private-marker")'),
                          ('special-board', '')]:
        board = name == 'special-board'
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'] += ['messageformat-v1', 'plot-scene-v15' if board else 'plot-scene-v25',
                                 'plot-reply-v4' if board else 'plot-reply-v12']
        if board:
            manifest['requires'].append('special-objectives-v1')
        scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
        reply = copy.deepcopy(model['behaviors']['world.plot-reply'])
        scene['script'] = 'scripts/scene.lua'
        reply['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'scene': scene, 'reply': reply}
        manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene',
                                    'hacker-elite:world.plot-reply': 'reply'}
        write_json(folder / 'manifest.json', manifest)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'employer': 'Field Office', 'objective': 'Report a station survey', 'receipt': 'Station survey payment',
            'public': 'Survey recovery wanted', 'retry-subject': 'Survey delivery incomplete',
            'retry-body': 'Send a new report after the complete set has arrived.',
            'briefing': {'format': 'icu-mf1', 'text': 'Send the survey to {contact}.', 'arguments': {'contact': 'string'}}}})
        direct = '''return {run=function(date, act, scene)
            assert(act == 7 and host.special_completed(31) >= 0)
            if scene == 2 then
                assert(host.special_completed(31) == 1 and not host.special_assigned(31))
                return nil
            end
            assert(scene == 1)
            if host.special_completed(31) == 1 then
                assert(not host.special_assigned(31))
                return nil
            end
            if host.special_assigned(31) then return nil end
            host.random(1, 1)
            host.assign_special(31, 3, 700, "internal@Arunmor.net", "org.example.flow:employer",
                "org.example.flow:objective", "org.example.flow:briefing")
            assert(host.special_assigned(31) and not host.special_assigned(30))
            host.schedule_scene(date + 60, act, scene)
            return nil
        end}'''
        offered = '''return {run=function(date, act, scene)
            assert(act == 7)
            if scene == 3 or scene == 4 then
                assert(host.special_completed(4096) == 1 and not host.expire_special(4096))
                assert(host.expire_special(4097) and not host.expire_special(4097))
                assert(host.special_completed(4097) == 0)
                assert(scene == 3)
                return nil
            end
            assert(scene == 2 and host.special_completed(4096) == 0)
            host.set_campaign_program_version("revelation", 0.625)
            assert(host.campaign_program_version("revelation") == 0.625)
            for number=4096,4097 do
                host.offer_special(number, 3, 700, "internal@Arunmor.net", "org.example.flow:employer",
                    "org.example.flow:objective", "org.example.flow:briefing", "org.example.flow:public",
                    2, number == 4096 and 3 or -1)
            end
            host.special_offer_link(4096, "10.20.30.41")
            host.special_offer_code(4096, "10.20.30.41", "review", "board-code")
            host.schedule_scene(date + 60, act, 3)
            return nil
        end}'''
        (folder / scene['script']).write_text(offered if board else direct)
        delivery = '''local function delivered_units()
            assert(host.delivery_bank_address("missing station") == "")
            assert(host.delivery_bank_address("Fixture Internal") == "")
            assert(host.delivery_slot_count("10.20.30.41") == -1)
            local address = host.delivery_bank_address("Station Survey Drop")
            assert(address == "10.20.30.58")
            local count = host.delivery_slot_count(address)
            local units, seen = 0, {}
            for slot = 0, count - 1 do
                local title = host.delivery_slot_title(address, slot)
                if title:sub(1, 7) == "survey " and host.delivery_slot_encryption(address, slot) == 0 then
                    local number = tonumber(title:sub(8))
                    if number and number >= 0 and number < 2 and not seen[number] then
                        units = units + host.delivery_slot_size(address, slot)
                        seen[number] = true
                    end
                end
            end
            return units
        end
        '''
        settlement = '''return {handle=function(date, recipient, body)
            if recipient ~= "internal@Arunmor.net" then return false end
            assert(not host.complete_special(28, true, "org.example.flow:receipt"))
            if body == "Station survey" then
                VERIFY
                local first = host.special_completed(OBJECTIVE) == 0
                COMPLETE
                assert(host.special_completed(OBJECTIVE) == 1)
                FAIL
            elseif body == "Late survey" then
                assert(not host.complete_special(4097, true, "org.example.flow:receipt"))
                assert(host.special_completed(4097) == 0)
            end
            return true
        end}'''
        verify = '' if board else '''local units = delivered_units()
                if units ~= 10 then
                    host.notice(0, recipient, "org.example.flow:employer", "org.example.flow:retry-subject", "org.example.flow:retry-body")
                    return true
                end'''
        complete = '''assert(host.complete_special(4096, true, "org.example.flow:receipt") == first)''' if board else '''
                assert(not host.complete_special_award(28, 100, 1, -8, "org.example.flow:receipt"))
                assert(host.complete_special_award(31, units * 50, 0, -8, "org.example.flow:receipt") == first)
                if first then host.schedule_scene(date + 7 * 86400, 7, 2) end'''
        (folder / reply['script']).write_text(('' if board else delivery) +
            settlement.replace('OBJECTIVE', '4096' if board else '31').replace('FAIL', failure)
            .replace('VERIFY', verify).replace('COMPLETE', complete))

    folder = root / 'campaign-notice'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'] += ['messageformat-v1', 'plot-scene-v16']
    scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
    scene['script'] = 'scripts/scene.lua'
    manifest['behaviors'] = {'scene': scene}
    manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene'}
    write_json(folder / 'manifest.json', manifest)
    write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
        'sender': 'Field Office', 'subject': 'Survey tools', 'body': 'Use these tools for the next survey.'}})
    (folder / scene['script']).write_text("""return {run=function(date, act, scene)
        assert(act == 7)
        local function notice()
            return host.notice(0, "Field Office", "org.example.flow:sender",
                "org.example.flow:subject", "org.example.flow:body")
        end
        local fitting = notice()
        host.notice_attach_program(fitting, "Superseded", 1, 1.0, 0)
        host.notice_attach_program(fitting, "Survey Analyzer", 2, 1.25, 24)
        local oversized = notice()
        host.notice_attach_program(oversized, "Survey Archive", 65536, 2.0, 25)
        if scene == 2 then error("incoming-private-marker") end
        return nil
    end}""")

    for name in ('infection-objective', 'infection-objective-error'):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'] += ['messageformat-v1', 'plot-scene-v18', 'plot-reply-v11']
        scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
        scene['script'] = 'scripts/scene.lua'
        reply = copy.deepcopy(model['behaviors']['world.plot-reply'])
        reply['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'scene': scene, 'reply': reply}
        manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene',
                                    'hacker-elite:world.plot-reply': 'reply'}
        write_json(folder / 'manifest.json', manifest)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'office': 'Survey Office', 'objective': 'Test the relay fault detector', 'receipt': 'Relay test completed',
            'retry': 'Relay fault unconfirmed', 'body': 'Report back once the test registers.',
            'damage': 'Report relay damage', 'damage-receipt': 'Relay damage confirmed',
            'undamaged': 'Relay damage unconfirmed',
            'briefing': {'format': 'icu-mf1', 'text': 'Send the relay test report to {contact}.',
                         'arguments': {'contact': 'string'}}}})
        (folder / scene['script']).write_text("""return {run=function(date, act, scene)
            assert(act == 7 and scene == 1)
            host.assign_special(26, 3, 250, "internal@Arunmor.net", "org.example.flow:office",
                "org.example.flow:objective", "org.example.flow:briefing")
            return nil
        end}""")
        source = """local function damage()
            if host.special_completed(25) == 1 then return true end
            assert(host.campaign_act() == 7 and host.campaign_scene() == 2)
            local address = host.campaign_computer_address("Survey Relay")
            local running = host.campaign_computer_running(address)
            local pending = host.campaign_deletion_pending(address)
            if running and not pending then
                host.notice(0, "Survey Office", "org.example.flow:office",
                    "org.example.flow:undamaged", "org.example.flow:body")
                return true
            end
            local reduction = running and 0.75 or pending and 1.25 or 0.25
            host.set_campaign_program_version("faith", host.campaign_program_version("faith") - reduction)
            assert(host.complete_special(25, true, "org.example.flow:damage-receipt"))
            host.set_campaign_phase(7, 3)
            FAIL
            return true
        end
        return {handle=function(date, recipient, body)
            if recipient ~= "internal@Arunmor.net" then return false end
            if body == "Damage report" then return damage() end
            if body ~= "Relay report" then return false end
            if host.special_completed(26) == 1 then return true end
            assert(host.campaign_act() == 7 and host.campaign_scene() == 1)
            assert(host.campaign_computer_address("survey relay") == "")
            assert(host.campaign_computer_address("Fixture Public") == "10.20.30.40")
            assert(host.campaign_infection_version("10.20.30.40") == -1)
            local target = host.campaign_computer_address("Survey Relay")
            assert(target == "10.20.30.60")
            assert(host.campaign_infection_version("10.20.30.61") == 0.375)
            local version = host.campaign_infection_version(target)
            if version == 0 then
                host.notice(0, "Survey Office", "org.example.flow:office",
                    "org.example.flow:retry", "org.example.flow:body")
            else
                assert(version == 0.500000059604644775390625)
                assert(host.complete_special(26, false, "org.example.flow:receipt"))
                host.assign_special(25, 2, 120, recipient, "org.example.flow:office",
                    "org.example.flow:damage", "org.example.flow:briefing")
                host.set_campaign_phase(7, 2)
                FAIL
            end
            return true
        end}"""
        failure = 'error("incoming-private-marker")' if name.endswith('error') else ''
        (folder / reply['script']).write_text(source.replace('FAIL', failure))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('binary', type=Path)
    parser.add_argument('data', type=Path)
    parser.add_argument('base', type=Path)
    parser.add_argument('--case', choices=['survey'])
    args = parser.parse_args()
    binary, data, base = (p.resolve() for p in (args.binary, args.data, args.base))
    with tempfile.TemporaryDirectory(prefix='he incoming mail ') as directory:
        root = Path(directory)
        fixtures(root, base, args.case)
        command = [str(binary), str(data), str(base), str(root)]
        if args.case:
            command.append(args.case)
        result = subprocess.run(command, capture_output=True, text=True, timeout=150)
        assert 'incoming-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        if result.returncode: raise RuntimeError(result.stderr)
