# SPDX-License-Identifier: GPL-3.0-or-later
"""Native command-page contracts and actual default/custom Desktop shutdowns."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import reload_fixture, view_pack


def legacy_plot_program(model, script):
    declaration = copy.deepcopy(model['behaviors']['world.plot-program'])
    del declaration['exports']['execute_facts']
    del declaration['exports']['execute']['optional']
    declaration['script'] = script
    return declaration


if __name__ == '__main__':
    binary, data, base, font = [Path(p).resolve() for p in sys.argv[1:5]]
    selected = sys.argv[5:]
    if selected and (len(selected) != 2 or selected[0] != "--case" or not selected[1]):
        raise ValueError("Expected --case NAME")
    with tempfile.TemporaryDirectory(prefix='he console page é ') as directory:
        root = Path(directory)
        (root / 'ui').mkdir()
        fixtures(root / 'ui', base)
        reload_fixture(root, 'terminal', routing=True)
        terminal = root / 'terminal'
        bad_queue = view_pack(root, "0.1.0", "invalid-queue", "console-queue")
        (bad_queue / "layout.lua").write_text("""
local entries, primed, invalid
local function open()
    entries, primed, invalid = {}, false, false
    return nil
end
local function compose()
    return invalid and 123456 or (entries[1] or 0)
end
local function handle(operation, first, count)
    if operation == "take" then return table.remove(entries, 1) end
    invalid = primed
    primed = true
    for id = first, first + count - 1 do entries[#entries + 1] = id end
    return #entries
end
return {open = open, compose = compose, handle = handle}
""", encoding="utf-8")
        original = json.loads((terminal / 'original.json').read_text())
        invalid_state = copy.deepcopy(original)
        invalid_state["views"]["state"] = {"script": "invalid-state.lua", "replaces": "hacker-elite:console-state"}
        (terminal / "invalid-state.lua").write_text("""
local directory, sys_deleted
local function open(initial_directory, deleted)
    directory, sys_deleted = initial_directory, not deleted
    return nil
end
local function compose() return directory end
local function handle() return sys_deleted end
return {open = open, compose = compose, handle = handle}
""", encoding="utf-8")
        write_json(terminal / "invalid-state.json", invalid_state)
        queue_only = copy.deepcopy(original)
        queue_only["views"]["queue"] = {"script": "queue.lua", "replaces": "hacker-elite:console-queue"}
        shutil.copyfile(bad_queue / "layout.lua", terminal / "queue.lua")
        write_json(terminal / "queue-only.json", queue_only)
        policies = (
            ("hold-update", "console-update", "", 'return "wait"'),
            ("invalid-update", "console-update", "", 'return "unknown"'),
            ("front-placement", "console-queue-placement", "", 'return "front"'),
            ("invalid-placement", "console-queue-placement", "action",
             'return action == "delete" and "unknown" or "back"'),
        )
        for name, target, parameters, body in policies:
            replacement = copy.deepcopy(original)
            script = name + ".lua"
            replacement["views"]["policy"] = {"script": script, "replaces": "hacker-elite:" + target}
            (terminal / script).write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function({parameters}) {body} end}}
""", encoding="utf-8")
            write_json(terminal / (name + ".json"), replacement)
        history_script = """
local rows
local function open(count)
    rows = {}
    for i = 1, count do rows[i] = "" end
    return nil
end
local function compose(row)
    return rows[row]
end
local function handle(action, row, caption)
    if action == "roll" then
        for i = 1, row - 1 do rows[i] = "" end
    end
    rows[row] = CAPTION
    return nil
end
return {open = open, compose = compose, handle = handle}
"""
        for name, caption in (("clear-history", "caption"), ("invalid-history", '""')):
            replacement = copy.deepcopy(original)
            script = name + ".lua"
            replacement["views"]["history"] = {"script": script, "replaces": "hacker-elite:console-history"}
            (terminal / script).write_text(history_script.replace("CAPTION", caption), encoding="utf-8")
            write_json(terminal / (name + ".json"), replacement)
        console_layout = """
local key = "hacker-elite:remote.console."
local function open() return "/" end
local function compose(directory)
    for row = 0, 20 do
        host.region("console_text " .. row, 22, 50 + row * 15, 390, 15, "output", "")
        host.region_caption(key .. "blank", style)
    end
    if explicit_submit then
        host.region("selected draft", 30, 390, 290, 25, "", "")
        host.text("selected submit", key .. "post", "button", 320, 390, 70, 25, "", "")
        host.editor("edit", "selected draft", "boxed")
        host.inputs("", explicit_submit)
    else
        if editor_caption then
            host.text("console_typehere", key .. "blank", "text", 20, 371, 355, 15, "edit", "")
        else
            host.region("console_typehere", 20, 371, 355, 15, "edit", "")
        end
        host.text("console_post", key .. "post", "button", 375, 371, 55, 15, "submit", "")
    end
    return directory .. ":>"
end
"""
        mismatched_handler = """
local function handle(directory, action)
    if action == "text" then return directory end
    assert(action == "execute")
    for slot = 1, host.extent("files") do
        if host.present("files", slot) and host.file_name(slot) == "Broken Sensor" then
            assert(host.command("console.run-file", tostring(slot)) == "declined")
            return directory
        end
    end
    error("Missing alternate program in fixture")
end
"""
        wrong_command_handler = """
local function handle(directory, action)
    if action == "execute" then host.command("console.shutdown", "") end
    return directory
end
"""
        rejected_directory_handler = """
local function handle(directory, action)
    if action == "submit" then
        host.prompt(directory .. ":>")
        host.enqueue("cd", "usr", 0)
    elseif action == "cd" then
        host.prompt("usr:>")
        error("Rejected Console directory change")
    end
    return directory
end
"""
        sparse_read_handler = """
local function handle(directory, action, value)
    if action == "submit" then
        if value == "log" then
            assert(host.extent("logs") >= 1 and not host.present("logs", 1))
            host.value(1, "source", 0)
        else
            assert(host.extent("files") >= 1 and not host.present("files", 1))
            host.file_number(1, "size")
        end
    end
    return directory
end
"""
        for name, style, handler in (
            ("centered", "clipped-button", "local function handle(directory) return directory end"),
            ("nonregion-editor", "inset-wrapped", "local function handle(directory) return directory end"),
            ("mismatched", "inset-wrapped", mismatched_handler),
            ("wrong-command", "inset-wrapped", wrong_command_handler),
            ("rejected-directory", "inset-wrapped", rejected_directory_handler),
            ("sparse-read", "inset-wrapped", sparse_read_handler),
        ):
            replacement = copy.deepcopy(original)
            script = name + ".lua"
            replacement["views"]["console"] = {"script": script, "replaces": "hacker-elite:remote-console"}
            exports = "\nreturn {open = open, compose = compose, handle = handle}\n"
            setup = f'local style = "{style}"\nlocal explicit_submit = nil\n'
            editor_caption = "true" if name == "nonregion-editor" else "false"
            setup += f"local editor_caption = {editor_caption}\n"
            (terminal / script).write_text(setup + console_layout + handler + exports, encoding="utf-8")
            write_json(terminal / (name + ".json"), replacement)
        for name, submit in (("declared-input", "selected submit"), ("missing-submit", "unregistered")):
            replacement = copy.deepcopy(original)
            path = f"{name}.lua"
            replacement["views"]["console"] = {"script": path, "replaces": "hacker-elite:remote-console"}
            setup = f'local style = "inset-wrapped"\nlocal explicit_submit = "{submit}"\nlocal editor_caption = false\n'
            handler = """
local function handle(directory, action, value)
    if action == "submit" then
        local prompt = directory .. ":>"
        assert(value == prompt .. "return route" or value == prompt .. "post route")
        host.prompt(prompt)
    end
    return directory
end
return {open = open, compose = compose, handle = handle}
"""
            (terminal / path).write_text(setup + console_layout + handler, encoding="utf-8")
            write_json(terminal / f"{name}.json", replacement)
        shutil.copyfile(Path(__file__).parent / 'lua/scenarios/console.lua', root / 'console.lua')
        for name in ('worldmaplarge_mask_new', 'worldmaplarge_mask_defcon'):
            (root / f'ui/graphics/{name}.tif').write_bytes(tiff(8, 8, 3, bytes([255, 255, 255]) * 64))
        shutil.copyfile(Path(__file__).parent / 'fixtures/console-native.json', root / 'console-native.json')
        folder = root / 'selected'
        manifest = gameplay_pack(folder)
        model = json.loads((base / 'manifest.json').read_text())
        manifest['requires'] += ['console-operations-v1', 'plot-program-v1', 'console-program-feedback-v1']
        manifest['dependencies'] = {'hacker-elite': model['version']}
        declaration = copy.deepcopy(model['behaviors']['world.console'])
        declaration['script'] = 'scripts/flow.lua'
        program = legacy_plot_program(model, 'scripts/program.lua')
        feedback = dict(model['behaviors']['world.console-program-feedback'], script='scripts/feedback.lua')
        manifest['behaviors'] = {'rule': declaration, 'program': program, 'feedback': feedback}
        manifest['replacements'] = {'hacker-elite:world.console': 'rule',
                                    'hacker-elite:world.plot-program': 'program',
                                    'hacker-elite:world.console-program-feedback': 'feedback'}
        write_json(folder / 'manifest.json', manifest)
        source = behavior_script(base, 'world.console').read_text()
        marker = 'if directory == "usr" then host.format_files()'
        assert source.count(marker) == 1
        (folder / 'scripts/flow.lua').write_text(source.replace(marker, 'if directory == "usr" then return false'))
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'headline': 'Field instruments calibrated', 'details': 'The station recorded a fresh reading.'}})
        (folder / program['script']).write_text('''return {execute=function(date, address, title, version, trace)
    assert(address == "10.20.30.41" and trace == 0)
    if title == "CaLiBrAtIoN PrObE" then
        assert(version == 2.5)
    else
        assert(title == "Calibration Probe" or title == "Broken Sensor" or title == "Silent Probe")
        assert(version == 1.25)
    end
    local kind = host.random(100, 999)
    host.news(kind, "org.example.flow:headline", "org.example.flow:details")
    if title == "Broken Sensor" then error("synthetic program failure") end
    host.schedule_scene(date + 10, 8, 1)
    return nil
end}''')
        (folder / feedback['script']).write_text('''return {describe=function(program, tracer, infection)
    assert(not tracer and infection == 0)
    if program == "silent probe" then error("synthetic feedback failure") end
    assert(program == "calibration probe")
    return "faith-succeeded"
end}''')
        feedback = view_pack(root, model["version"], "campaign-feedback", "campaign-task-feedback")
        shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/campaign_feedback.lua", feedback / "layout.lua")
        rejected_feedback = view_pack(root, model["version"], "invalid-campaign-feedback", "campaign-task-feedback")
        (rejected_feedback / "layout.lua").write_text("""
local function empty() return "" end
local function handle(event)
    host.play("revelation.wav", 60)
    error("fixture rejected automatic release feedback")
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")

        dispatch_target = "tasks.revelation-dispatch"
        folder = root / "extra-release"
        dispatch = gameplay_pack(folder)
        dispatch["id"] = "org.example.extra-release"
        dispatch["requires"].append("revelation-dispatch-v1")
        dispatch["dependencies"] = {"hacker-elite": model["version"]}
        declaration = dict(model["behaviors"][dispatch_target], script="scripts/flow.lua")
        dispatch["behaviors"] = {"dispatch": declaration}
        dispatch["replacements"] = {"hacker-elite:" + dispatch_target: "dispatch"}
        write_json(folder / "manifest.json", dispatch)
        (folder / declaration["script"]).write_text("""
local function dispatch(pending, terminal)
    assert(pending == 1 and not terminal)
    assert(host.start_next())
    host.start_next()
    return nil
end
return {dispatch = dispatch}
""", encoding="utf-8")

        launch_target = "tasks.revelation-launch"
        for name, finish in (
            ("alternate-release-launch", "return nil"),
            ("invalid-release-launch", 'error("fixture rejected launch recipe")'),
        ):
            folder = root / name
            pack = gameplay_pack(folder)
            pack["id"] = "org.example." + name
            pack["requires"].append("revelation-launch-v1")
            pack["dependencies"] = {"hacker-elite": model["version"]}
            declaration = copy.deepcopy(model["behaviors"][launch_target])
            declaration["script"] = "scripts/flow.lua"
            pack["behaviors"] = {"launch": declaration}
            pack["replacements"] = {"hacker-elite:" + launch_target: "launch"}
            write_json(folder / "manifest.json", pack)
            (folder / declaration["script"]).write_text(f"""
return {{prepare = function()
    host.launch("ReleaseProbe", "alternate-release")
    {finish}
end}}
""", encoding="utf-8")

        for name, enabled in (("outbreak-release", True), ("outbreak-silent", False)):
            pack = root / name
            manifest = gameplay_pack(pack)
            manifest["id"] = "org.example." + name
            manifest["requires"] += ["plot-outbreak-v2", "campaign-state-v1"]
            if enabled:
                manifest["requires"].append("plot-outbreak-release-v1")
            manifest["dependencies"] = {"hacker-elite": model["version"]}
            declaration = copy.deepcopy(model["behaviors"]["world.plot-outbreak"])
            declaration["script"] = "scripts/flow.lua"
            manifest["behaviors"] = {"outbreak": declaration}
            manifest["replacements"] = {"hacker-elite:world.plot-outbreak": "outbreak"}
            write_json(pack / "manifest.json", manifest)
            scene = 5 if enabled else 7
            release = "host.revelation_release()" if enabled else ""
            (pack / declaration["script"]).write_text(f"""
return {{observe = function(date, address, active, attempts)
    if active == 20 then
        host.schedule_scene(date + 10, 5, {scene})
        {release}
    end
    return nil
end}}
""")

        folder = root / "scene-release-fact"
        fact = gameplay_pack(folder)
        fact["id"] = "org.example.scene-release-fact"
        fact["requires"].append("revelation-release-fact-v1")
        fact["dependencies"] = {"hacker-elite": model["version"]}
        target = "world.revelation-release-fact"
        fact["behaviors"] = {"release": dict(model["behaviors"][target], script="scripts/flow.lua")}
        fact["replacements"] = {"hacker-elite:" + target: "release"}
        write_json(folder / "manifest.json", fact)
        (folder / "scripts/flow.lua").write_text(
            'return {released = function() return host.scene_marker() == 7 end}', encoding="utf-8"
        )

        for name, outcome in [('cleanup-notice', 'return nil'), ('cleanup-encoded', 'return nil'),
                              ('cleanup-error', 'error("late cleanup error")')]:
            folder = root / name
            recovery = gameplay_pack(folder)
            recovery['requires'] += ['messageformat-v1', 'plot-scene-v21',
                                     'plot-recovery-v5' if name == 'cleanup-error' else 'plot-recovery-v6']
            if name == 'cleanup-encoded':
                recovery['requires'] += ['campaign-winning-code-v1', 'special-assignment-contact-v1']
            recovery['dependencies'] = {'hacker-elite': model['version']}
            declaration = copy.deepcopy(model['behaviors']['world.plot-recovery'])
            declaration['script'] = 'scripts/flow.lua'
            scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
            scene['script'] = 'scripts/scene.lua'
            recovery['behaviors'] = {'recovery': declaration, 'scene': scene}
            recovery['replacements'] = {'hacker-elite:world.plot-recovery': 'recovery',
                                        'hacker-elite:world.plot-scene': 'scene'}
            write_json(folder / 'manifest.json', recovery)
            write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
                'headline': 'Field station restored', 'details': 'The cleanup crew confirmed a clean system.',
                'office': 'Field Office', 'victory': 'All field stations are clean.',
                'award': 'Clearance code FIELD-7', 'follow-up': 'Routine monitoring resumed',
                'objective': 'Clear the final station', 'receipt': 'Field cleanup award',
                'briefing': {'format': 'icu-mf1', 'text': 'Report to {contact} after cleanup.',
                             'arguments': {'contact': 'string'}}}})
            (folder / scene['script']).write_text('''return {run=function(date, act, scene)
    assert(act == 8)
    if scene == 1 then
        assert(host.campaign_recovery_gate() == -1)
        host.assign_special(23, 3, 175, "Field Office", "org.example.flow:office",
            "org.example.flow:objective", "org.example.flow:briefing")
        host.arm_campaign_recovery()
        return nil
    end
    assert(scene == 2)
    host.notice(0, "Field Office", "org.example.flow:office", "org.example.flow:follow-up", "org.example.flow:details")
    return nil
end}''')
            (folder / declaration['script']).write_text('''return {recover=function(date, address, version, remaining)
    assert(address == "10.20.30.41" and version == 1.125 and remaining == 0)
    assert(host.recovery_phase() == "program" and not host.running_shutdown())
    assert(host.campaign_recovery_gate() == 1 and host.campaign_faction() == "arunmor")
    local contact = host.special_assignment_contact
    if host.record_campaign_win_code then
        assert(contact(23) == "Field Office" and contact(24) == "")
    else
        assert(contact == nil)
    end
    assert(host.special_completed(23) == 0 and host.complete_special(23, false, "org.example.flow:receipt"))
    assert(host.special_completed(23) == 1 and not host.complete_special(23, false, "org.example.flow:receipt"))
    if contact then assert(contact(23) == "") end
    host.news(host.random(100, 999), "org.example.flow:headline", "org.example.flow:details")
    if host.record_campaign_win_code then
        host.record_campaign_win_code("org.example.flow:victory", "")
    else
        host.record_campaign_victory("org.example.flow:victory", "FIELD-7")
    end
    local notice = host.notice(0, "Field Office", "org.example.flow:office", "org.example.flow:victory", "org.example.flow:award")
    if host.publish_notice then host.publish_notice(notice) end
    host.schedule_scene(date + 7, 8, 2)
    ''' + outcome + '''
end}''')
        for name, requirements, script in (
            ('tracer-legacy', ['plot-program-v3'], 'host.record_tracer(); return nil'),
            ('tracer-error', ['plot-program-v4', 'plot-tracer-install-v1'],
             'host.install_tracer(); error("late tracer failure")'),
        ):
            folder = root / name
            tracer = gameplay_pack(folder)
            tracer['requires'] += requirements
            tracer['dependencies'] = {'hacker-elite': model['version']}
            declaration = legacy_plot_program(model, 'scripts/flow.lua')
            tracer['behaviors'] = {'tracer': declaration}
            tracer['replacements'] = {'hacker-elite:world.plot-program': 'tracer'}
            write_json(folder / 'manifest.json', tracer)
            (folder / declaration['script']).write_text(f'return {{execute=function() {script} end}}')
        bad, _ = translation_fixture(root / 'bad-console', namespace='hacker-elite', locale='en',
                                     messages={'remote.console.title': message('bad\nheader')}, replaces=['remote.console.title'])
        bad['dependencies'] = {'hacker-elite': model['version']}
        write_json(root / 'bad-console/manifest.json', bad)
        entry = model["entry"]
        modules = {name: base / model["view_modules"][name]["script"] for name in entry["imports"]}
        source = (base / entry["script"]).read_text(encoding="utf-8")
        console_route = '["console.open"] = form("hacker-elite:remote-console", "none"),'
        assert source.count(console_route) == 1
        for name, route in (
            ("console-route-missing", ""),
            ("console-route-invalid", '["console.open"] = list("hacker-elite:remote-console", "logs", "none"),'),
        ):
            pack = view_pack(root, model["version"], name, "entry", modules=modules)
            (pack / "layout.lua").write_text(source.replace(console_route, route), encoding="utf-8")
        disconnect_body = 'desktop.gateway.disconnected.remote.body'
        bad, _ = translation_fixture(root / 'bad-disconnect', namespace='hacker-elite', locale='en',
                                     messages={disconnect_body: message('')}, replaces=[disconnect_body])
        bad['dependencies'] = {'hacker-elite': model['version']}
        write_json(root / 'bad-disconnect/manifest.json', bad)
        for name, outcome in [
            ('launch-custom', 'assert(not tracing and cursor == 0 and last_hop == 1); '
             'host.launch_infection(false, true); return nil'),
            ('launch-legacy-news', 'host.launch_infection(false, true); '
             'host.infection_news("hacker-elite:plot.launch.headline.first", '
             '"hacker-elite:plot.launch.details.blocked"); return nil'),
            ('launch-error', 'host.launch_infection(true, true); error("late launch failure")'),
        ]:
            folder = root / name
            launch = gameplay_pack(folder)
            launch['dependencies'] = {'hacker-elite': model['version']}
            if name == 'launch-custom':
                launch['requires'].append('plot-program-v5')
                declaration = copy.deepcopy(model['behaviors']['world.plot-program'])
                declaration['script'] = 'scripts/flow.lua'
                del declaration['exports']['execute']
                del declaration['exports']['execute_facts']['optional']
                entry = 'execute_facts=function(date, address, title, version, tracing, cursor, last_hop)'
            else:
                launch['requires'].append('plot-program-v4')
                declaration = legacy_plot_program(model, 'scripts/flow.lua')
                entry = 'execute=function()'
            launch['behaviors'] = {'launch': declaration}
            launch['replacements'] = {'hacker-elite:world.plot-program': 'launch'}
            write_json(folder / 'manifest.json', launch)
            (folder / declaration['script']).write_text(f'return {{{entry} {outcome} end}}')
        folder = root / 'scene-faith'
        faith = gameplay_pack(folder)
        faith['requires'].append('plot-program-v2')
        faith['dependencies'] = {'hacker-elite': model['version']}
        declaration = legacy_plot_program(model, 'scripts/flow.lua')
        faith['behaviors'] = {'faith': declaration}
        faith['replacements'] = {'hacker-elite:world.plot-program': 'faith'}
        write_json(folder / 'manifest.json', faith)
        (folder / declaration['script']).write_text('''return {execute=function(date, address, title, version, trace)
    assert(address == "10.20.30.41" and title == "Faith" and version == 4.25 and trace == 0)
    assert(host.infection_version() == 1.0)
    if host.random(0, 99) == 0 then host.disinfect() end
    return nil
end}''')
        folder = root / 'program-delivery'
        delivery = gameplay_pack(folder)
        delivery['requires'].extend(('plot-scene-v41', 'plot-scene-offline-delivery-v1',
                                     'repeatable-program-delivery-v1', 'repeatable-special-v1', 'messageformat-v1'))
        delivery['dependencies'] = {'hacker-elite': model['version']}
        declaration = copy.deepcopy(model['behaviors']['world.plot-scene'])
        declaration['script'] = 'scripts/flow.lua'
        delivery['behaviors'] = {'delivery': declaration}
        delivery['replacements'] = {'hacker-elite:world.plot-scene': 'delivery'}
        write_json(folder / 'manifest.json', delivery)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'sender': 'Field Operations', 'subject': 'Repair tool available', 'body': 'Collect the utility from the linked file server.',
            'briefing': {'format': 'icu-mf1', 'text': 'Collect the utility at {source}, use it on {computer} at {target}, and write to {contact}.',
                         'arguments': dict.fromkeys(('source', 'computer', 'target', 'contact'), 'string')},
            'player-briefing': {'format': 'icu-mf1', 'text': '{player}, contact {contact}.',
                                'arguments': dict.fromkeys(('player', 'contact'), 'string')},
            'contact-briefing': {'format': 'icu-mf1', 'text': 'Report to {contact}.', 'arguments': {'contact': 'string'}},
            'person-briefing': {'format': 'icu-mf1', 'text': 'Follow {person} at {home} to {computer} ({target}). Contact {contact}.',
                                'arguments': dict.fromkeys(('person', 'home', 'computer', 'target', 'contact'), 'string')},
            'credential-briefing': {'format': 'icu-mf1', 'text': 'Use {login} and {password} at {address}. Contact {contact}.',
                                    'arguments': dict.fromkeys(('address', 'login', 'password', 'contact'), 'string')},
            'data-briefing': {'format': 'icu-mf1', 'text': 'Collect the file at {computer} ({target}) and deliver to {source_computer} ({source}) as {login} with {password}. Contact {contact}.',
                              'arguments': dict.fromkeys(('computer', 'target', 'source_computer', 'source', 'login', 'password', 'contact'), 'string')}}})
        (folder / declaration['script']).write_text('''return {run=function(date, act, scene)
    assert(act == 7)
    if scene == 5 then
        assert(host.expire_special_offer(16))
        assert(not host.expire_special_offer(16))
        return nil
    end
    if scene == 8 then
        for index = 1, host.scene_computer_count() do
            if host.scene_computer_text(index, "address") == "10.20.30.41" then
                assert(host.scene_computer_type(index) == 2 and host.scene_computer_available(index))
                assert(host.scene_address_chunk("10.20.30.41", 1) == 0x2e30322e3031)
                local field = "org.example.flow:"
                host.news(0, field .. "subject", field .. "body")
                return nil
            end
        end
        error("Fixture computer missing from selected scene")
    end
    if scene == 9 then
        local address = host.delivery_server("Fixture Company")
        assert(address == host.campaign_computer_address("Fixture Company File Server"))
        host.format_delivery_bank(address)
        assert(host.try_delivery_program(address, "Offline program", 3, 1.0, 10))
        host.delivery_account(address, "offline", "field-test", 3)
        host.set_campaign_speed(2)
        return nil
    end
    if scene == 11 then
        local field = "org.example.flow:"
        host.assign_special_for_player(17, 5, 600, "internal@Fixture.net",
            field .. "sender", field .. "subject", field .. "player-briefing")
        host.assign_repeatable_special_for_player(17, 6, 750, "internal@Fixture.net",
            field .. "sender", field .. "subject", field .. "player-briefing")
        return nil
    end
    if scene == 14 then
        local field = "org.example.flow:"
        host.assign_special(23, 5, 600, "internal@Fixture.net",
            field .. "sender", field .. "subject", field .. "contact-briefing")
        host.assign_repeatable_special(23, 6, 750, "internal@Fixture.net",
            field .. "sender", field .. "subject", field .. "contact-briefing")
        return nil
    end
    local server = host.delivery_server("Fixture Company")
    if scene == 13 then
        local field = "org.example.flow:"
        host.assign_special_person_at(22, 5, 600, "internal@Fixture.net",
            field .. "sender", field .. "subject", field .. "person-briefing", 1, "10.20.30.41")
        host.assign_repeatable_special_person_at(22, 6, 750, "internal@Fixture.net",
            field .. "sender", field .. "subject", field .. "person-briefing", 1, server)
    elseif scene == 12 then
        local field = "org.example.flow:"
        host.assign_special_delivery_with_credentials(19, 5, 600, "internal@Fixture.net",
            "hacker-elite:world.company.name", field .. "subject", field .. "credential-briefing", server, "collector", "field-test")
        host.append_delivery_account(server, "collector", "repair-test", 3)
        host.assign_repeatable_special_delivery_with_credentials(19, 6, 750, "internal@Fixture.net",
            "hacker-elite:world.company.name", field .. "subject", field .. "credential-briefing", server, "collector", "repair-test")
    elseif scene == 10 then
        local field = "org.example.flow:"
        for _, maximum in ipairs({750, 850}) do
            local id = host.issue_repeatable_credentialed_delivery(16, 5, 650, "internal@Fixture.net",
                field .. "sender", field .. "subject", field .. "data-briefing", "10.20.30.41", server,
                "collector", "field-test", "", 0, 0)
            host.special_mission_contact_terms(id, maximum, field .. "body", field .. "subject", field .. "sender")
        end
    elseif scene == 7 then
        local field = "org.example.flow:"
        local target = "10.20.30.41"
        assert(not host.try_delivery_program(server, "Too large", 101, 1.0, 0))
        assert(host.try_delivery_program(server, "Second program", 4, 1.0, 0))
        host.issue_credentialed_program_delivery(21, 3, 440, "internal@Fixture.net", field .. "sender", field .. "subject",
            field .. "data-briefing", target, server, "collector", "field-test", field .. "body", 2, -1)
    elseif scene == 6 then
        local field = "org.example.flow:"
        local target = "10.20.30.41"
        host.deposit_mission_data(target, host.campaign_computer_company(target) .. " research", 4, 7)
        host.assign_special_data_delivery(20, 3, 370, "internal@Fixture.net", field .. "sender", field .. "subject",
            field .. "data-briefing", target, server, "collector", "field-test")
    elseif scene == 4 then
        local field = "org.example.flow:"
        host.issue_special_program_delivery(16, 5, 550, "internal@Fixture.net", field .. "sender", field .. "subject",
            field .. "briefing", "10.20.30.41", server, "collector", "field-test", field .. "body", 2, -1)
        host.special_contact_terms(16, 640, field .. "body", field .. "subject", field .. "sender")
    elseif scene == 2 then
        host.format_delivery_bank(server)
        host.delivery_program(server, "Faith", 3, 2.25, 10)
    else
        host.delivery_account(server, "collector", "field-test", 1)
        host.delivery_program(server, "Faith", 3, 1.5, 10)
        local mail = host.notice(0, "Field Operations", "org.example.flow:sender", "org.example.flow:subject", "org.example.flow:body")
        host.notice_link(mail, server)
        host.notice_code(mail, server, "collector", "field-test")
        host.schedule_scene(date + 5, 7, 2)
        if scene == 3 then host.delivery_program(server, "Too large", 101, 1.0, 0) end
    end
    return nil
end}''')
        result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), *selected], capture_output=True, text=True, timeout=220)
        assert result.returncode == 0, result.stderr
        assert not result.stderr, result.stderr
        print(result.stdout.strip())
