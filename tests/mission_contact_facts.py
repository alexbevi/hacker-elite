# SPDX-License-Identifier: GPL-3.0-or-later
import copy
from gameplay_pack_fixture import behavior_script
from fractions import Fraction
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    source = behavior_script(base, 'missions.contact-facts').read_text()
    custom = '''return {
convictions=function() return "Accès\\nTamper\\r\\n" end,
mission=function()
    host.terms(-17,"org.example.contact:money","org.example.contact:target","org.example.contact:empty")
    host.answer_integer("money","payment",host.mission_integer("payment"))
    host.answer_reference("money","reason","org.example.contact:reason")
    host.answer_text("target","address",host.mission_text("target"))
    return true
end}'''
    def with_selection(prepare, facts=custom):
        return facts.replace("return {", "return {\nprepare=function(count, history_available)\n"
                             + prepare + "\nreturn nil\nend,", 1)

    selection = {
        'offer-only': with_selection("""
    for index = 1, count do
        if host.candidate_source(index) == "offer" and host.candidate_integer(index, "payment") == 2500 then
            host.prepare_mission(index)
        end
    end
"""),
        'assigned-only': with_selection("""
    if history_available then host.prepare_convictions() end
    for index = 1, count do
        if host.candidate_source(index) == "assigned" then
            assert(host.candidate_text(index, "description") == "hacker-elite:session.mission.test.description")
            host.prepare_mission(index)
        end
    end
""", custom.replace("host.terms(-17,", "host.terms(-42,")),
        'duplicate-candidate': with_selection('host.prepare_mission(1); host.prepare_mission(1)'),
        'invalid-candidate': with_selection('host.prepare_mission(count + 1)'),
        'selection-failure': with_selection('host.prepare_convictions(); host.prepare_mission(1); error("selection failed")'),
    }
    variants = {
        'custom': custom,
        'history-error': source.replace('convictions = function() return "None" end', 'convictions = function() error("Canonical history must skip legacy initialization") end'),
        'decline': 'return {convictions=function() return "None" end,mission=function() return false end}',
        'module-error': 'error("broken contact provider")',
        'module-host': 'host.mission_text("file")\n' + source,
        'late-error': custom.replace('return true', 'error("late fact failure")'),
        'duplicate': custom.replace('return true', 'host.terms(1,"","",""); return true'),
        'missing': 'return {convictions=function() return "None" end,mission=function() return true end}',
        'false-terms': custom.replace('return true', 'return false'),
        'overflow': custom.replace('host.terms(-17,', 'host.terms(2147483648,'),
        'absent-answer': source.replace('return true', 'host.answer_text("target","x","y"); return true'),
        'duplicate-argument': custom.replace('return true', 'host.answer_integer("money","payment",0); return true'),
        'foreign-text': custom.replace('org.example.contact:empty', 'org.missing:empty'),
        'bad-record': custom.replace('return "Accès\\nTamper\\r\\n"', 'return string.rep("x",32769)'),
        'wrong-result': custom.replace('return true', 'return 1'),
        'budget': custom.replace('return true', 'while true do end'),
        'stale-math': '''local saved
return {convictions=function() return "None" end,mission=function()
    if saved then host.ext_truncate(saved) end
    saved = host.ext_integer(1)
    host.terms(0,"","","")
    return true
end}''',
        'feature': source, 'signature': source, 'schema': source,
    }
    for name, script in (variants | selection).items():
        folder = root / name
        (folder / 'scripts').mkdir(parents=True)
        (folder / 'locales').mkdir()
        declaration = copy.deepcopy(model['behaviors']['missions.contact-facts'])
        declaration['script'] = 'scripts/facts.lua'
        requires = ['catalogs-v1','messageformat-v1','behaviors-v1']
        if name in selection:
            requires.extend(['mission-contact-facts-v2', 'optional-exports-v1'])
        else:
            del declaration['exports']['prepare'], declaration['limits']
            if name != 'feature': requires.append('mission-contact-facts-v1')
        if name == 'signature': declaration['exports']['mission']['arguments'] = ['integer']
        if name == 'schema': declaration['state_schema'] = 1
        manifest = {'format_version':1,'id':'org.example.contact','version':'1.0.0','title':'Synthetic Contact facts',
            'requires':requires,'default_locale':'en','catalogs':{'en':'locales/en.json'},
            'dependencies':{'hacker-elite':model['version']},'script_api':1,'lua':'5.5',
            'behaviors':{'facts':declaration},'replacements':{'hacker-elite:missions.contact-facts':'facts'},
            'provenance':{'author':'Hacker Elite contributors','license':'GPL-3.0-or-later','source':'Synthetic rule checks'}}
        (folder / 'manifest.json').write_text(json.dumps(manifest))
        (folder / 'scripts/facts.lua').write_text(script)
        (folder / 'locales/en.json').write_text(json.dumps({'format_version':1,'locale':'en','messages':{
            'money':{'format':'icu-mf1','text':'Budget {payment,number,::precision-integer group-off}: {reason}',
                     'arguments':{'payment':'integer','reason':'string'}},
            'target':{'format':'icu-mf1','text':'Target {address}','arguments':{'address':'string'}},
            'empty':'','reason':'original'}}))
    # Independent rational model of the binary64 1.1 constant and signed truncation.
    payments = [-1952257861,-1000000000,-2500,-1,0,1,9,99,100,101,2500,1000000000,1952257861]
    vectors = [{'payment':p,'difficulty':d,'maximum':int(Fraction(p)*Fraction(1.1)),'explanation':d > 3}
               for p in payments for d in [1,3,4,20]]
    (root / 'vectors.json').write_text(json.dumps(vectors))


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite Contact ') as temporary:
        root = Path(temporary)
        fixtures(root,base)
        (root / 'profiles').mkdir()
        for mode in ['prepare','resume']:
            before = {str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for folder in ['profiles','canonical-profiles','selective-profiles'] for p in (root/folder).glob('*')}
            result = subprocess.run([str(binary),str(data),str(base),str(root),mode],capture_output=True,text=True,timeout=90)
            assert 'contact-private-key' not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            if mode == 'resume':
                assert before == {str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for folder in ['profiles','canonical-profiles','selective-profiles'] for p in (root/folder).glob('*')}
            print(result.stdout,end='')
