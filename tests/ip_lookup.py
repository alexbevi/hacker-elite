# SPDX-License-Identifier: GPL-3.0-or-later
"""IP addressing task transitions, checked discovery and saved reopening."""
from pathlib import Path
import copy
import json
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    model=json.loads((base/'manifest.json').read_text());folder=root/'no-offers'
    pack=gameplay_pack(folder);pack['id']='org.example.lookup-opening'
    pack['requires'].append('mission-generation-v18');pack['dependencies']={'hacker-elite':model['version']}
    rule=copy.deepcopy(model['behaviors']['missions.generate']);rule['script']='scripts/generation.lua'
    pack['behaviors']={'generation':rule};pack['replacements']={'hacker-elite:missions.generate':'generation'}
    write_json(folder/'manifest.json',pack)
    (folder/'scripts/generation.lua').write_text('return {initialize=function()return nil end,generate=function()return nil end,'
        'next_deadline=function(d,initial)return initial and d or d+43200 end,'
        'computer_hacked=function()return "declined" end,money_transferred=function()return "declined" end,'
        'file_completed=function()return "declined" end}')

    folder = root / 'probe-custom'
    pack = gameplay_pack(folder)
    pack['id'] = 'org.example.probe-custom'
    pack['dependencies'] = {'hacker-elite': model['version']}
    pack['requires'].append('ip-probe-v1')
    rule = copy.deepcopy(model['behaviors']['tools.ip-probe'])
    rule['script'] = 'scripts/probe.lua'
    pack['behaviors'] = {'probe': rule}
    pack['replacements'] = {'hacker-elite:tools.ip-probe': 'probe'}
    write_json(folder/'manifest.json', pack)
    (folder/'scripts/probe.lua').write_text('return {delay=function() return 2 end, '
        'cooldown=function() return 0 end, detail=function() return 1 end}')

    folder = root / 'probe-report-custom'
    pack = gameplay_pack(folder)
    pack['id'] = 'org.example.probe-report-custom'
    pack['dependencies'] = {'hacker-elite': model['version']}
    pack['requires'].append('ip-probe-report-v1')
    rule = copy.deepcopy(model['behaviors']['tools.ip-probe-report'])
    rule['script'] = 'scripts/report.lua'
    pack['behaviors'] = {'report': rule}
    pack['replacements'] = {'hacker-elite:tools.ip-probe-report': 'report'}
    write_json(folder/'manifest.json', pack)
    (folder/'scripts/report.lua').write_text("""
return {compose = function(detail, count, address, name)
    local prefix = "hacker-elite:ip-probe.report."
    assert(count == 1)
    host.reply("IP_Probe", prefix .. "from", "org.example.probe-report-custom:sample.text", prefix .. "body")
    host.text("body", "address", address)
    host.text("body", "name", name)
    host.text("body", "rows", host.device_name(1))
    if detail == 3 then error("ip-lookup-private-marker") end
    return nil
end}
""")

    folder = root / 'lookup-custom'
    pack = gameplay_pack(folder)
    pack['id'] = 'org.example.lookup-custom'
    pack['dependencies'] = {'hacker-elite': model['version']}
    pack['requires'].append('ip-addressing-flow-v1')
    rule = copy.deepcopy(model['behaviors']['tools.ip-addressing-flow'])
    rule['script'] = 'scripts/lookup.lua'
    pack['behaviors'] = {'lookup': rule}
    pack['replacements'] = {'hacker-elite:tools.ip-addressing-flow': 'lookup'}
    write_json(folder/'manifest.json', pack)
    (folder/'scripts/lookup.lua').write_text("""
return {
    go = function(phase, stamp)
        host.transition("pending", stamp, host.seconds() + 2)
        return nil
    end,
    poll = function(phase, stamp, wake)
        if phase == "pending" and host.seconds() >= wake then return "resolve" end
        if phase == "result" and host.seconds() > stamp then return "clear" end
        return "wait"
    end,
    complete = function(action, stamp, wake)
        if action == "clear" then
            host.transition("input", stamp, wake)
        else
            local now = host.seconds()
            host.transition("result", now, wake)
            if now >= 10 then error("ip-lookup-private-marker") end
        end
        return nil
    end
}
""")

    shutil.copyfile(Path(__file__).parent / 'lua/scenarios/ip_addressing_query.lua',
                    root / 'ip_addressing_query.lua')
    for label, effects in {
        'visibility': '''if probe then
        host.report()
    else
        host.set_display(2)
        host.located()
    end''',
        'duplicate': 'host.add_link(); host.add_link()',
        'incomplete': 'host.add_link()',
        'script-error': 'host.add_link(); error(text)',
    }.items():
        folder = root / ('query-' + label)
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.query-' + label
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['requires'].append('ip-addressing-query-v1')
        rule = copy.deepcopy(model['behaviors']['tools.ip-addressing-query'])
        rule['script'] = 'scripts/query.lua'
        pack['behaviors'] = {'query': rule}
        pack['replacements'] = {'hacker-elite:tools.ip-addressing-query': 'query'}
        write_json(folder / 'manifest.json', pack)
        (folder / 'scripts/query.lua').write_text(f"""
return {{resolve = function(text, probe)
    assert(text == "ip-lookup-private-marker")
    assert(host.locate("10.20.30.41") ~= "missing")
    {effects}
    return nil
end}}
""")


if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he lookup ') as directory:
        outputs=[]
        for name,flags in [('off',[]),('on',['--logging'])]:
            root=Path(directory)/name;root.mkdir();fixtures(root,base)
            result=subprocess.run([str(binary),str(data),str(base),str(root),*flags],capture_output=True,text=True,timeout=150)
            assert result.returncode==0,result.stderr
            assert 'ip-lookup-private-marker' not in result.stdout+result.stderr
            outputs.append(result.stdout)
            if flags:assert 'IP lookup published' in result.stderr
            restored=subprocess.run([str(binary),str(data),str(base),str(root),'--resume'],capture_output=True,text=True,timeout=90)
            assert restored.returncode==0,restored.stderr
        assert outputs[0]==outputs[1],'Diagnostics changed lookup worlds or RNG'
        print('Lookup and Probe transitions, replacements, diagnostic equality and saved reopening passed')
