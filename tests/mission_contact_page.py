# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from mission_contact import negotiation_rule
from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from tiff_probe import tiff


def packs(root, base):
    view = root / "negotiator"
    shutil.copytree(Path(__file__).parent / "fixtures/view-packs/negotiator", view)
    manifest = view / "manifest.json"
    shutil.copyfile(manifest, root / "replacement.json")
    initial = json.loads(manifest.read_text())
    del initial["views"]["negotiator"]["replaces"]
    write_json(manifest, initial)
    shutil.copyfile(manifest, root / "original.json")

    model=json.loads((base/'manifest.json').read_text())
    for name in ['custom','reply-error','provider-error','insufficient-rating','denied','unsupported']:
        folder=root/name;(folder/'scripts').mkdir(parents=True);(folder/'locales').mkdir()
        declaration=copy.deepcopy(model['behaviors']['missions.contact']);declaration['script']='scripts/contact.lua'
        if name == 'custom':
            source = negotiation_rule(7, 17, "org.example.contact-ui:changed")
        elif name == 'reply-error':
            source = """
return {eligible = function() return "eligible" end, question = function()
    assert(not host.mission_flag("money-requested"))
    local maximum = host.mission_integer("maximum")
    if maximum == 0 then
        host.reply("hacker-elite:missions.contact.money.refused")
    else
        host.reply("org.example.contact-ui:bad")
        host.reply_integer("payment", maximum)
        host.terms(maximum, 0, true, false)
    end
    return "answered"
end}
"""
        elif name == 'provider-error':
            source = """
return {eligible = function() return "eligible" end, question = function()
    host.terms(111, 0, true, false)
    error("late Contact failure")
end}
"""
        else:
            source = f'return {{eligible=function() return "{name}" end, question=function() error("unexpected") end}}'
        manifest={'format_version':1,'id':'org.example.contact-ui','version':'1.0.0','title':'Synthetic Contact UI checks',
            'requires':['catalogs-v1','messageformat-v1','behaviors-v1','mission-contact-v2'],
            'default_locale':'en','catalogs':{'en':'locales/en.json'},'dependencies':{'hacker-elite':model['version']},
            'script_api':1,'lua':'5.5','behaviors':{'contact':declaration},'replacements':{'hacker-elite:missions.contact':'contact'},
            'provenance':{'author':'Hacker Elite contributors','license':'GPL-3.0-or-later','source':'Synthetic controller and selected outcome checks'}}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/contact.lua').write_text(source)
        write_json(folder/'locales/en.json',{'format_version':1,'locale':'en','messages':{
            'changed':{'format':'icu-mf1','text':'Renégocié {payment,number,::precision-integer group-off}','arguments':{'payment':'integer'}},
            'bad':{'format':'icu-mf1','text':'Bad \U0010ffff {payment}','arguments':{'payment':'integer'}}}})
    messages=json.loads((base/'locales/en.json').read_text())['messages']
    bad=copy.deepcopy(messages['remote.contact.speaker']);bad['text']+='\U0010ffff'
    manifest,_=translation_fixture(root/'entry-error',namespace='hacker-elite',locale='en',
        messages={'remote.contact.speaker':bad},replaces=['remote.contact.speaker'])
    manifest['requires'].append('messageformat-v1');manifest['dependencies']['hacker-elite']=model['version']
    write_json(root/'entry-error/manifest.json',manifest)


def setup(root, base):
    fixtures(root, base)
    packs(root, base)
    for name,width,height in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15)]:
        (root/f'graphics/{name}.tif').write_bytes(tiff(width,height,3,bytes([30,60,90])*width*height))
    for name,color in [('menuscreenoption',(40,60,80)),('menuscreenoption_h',(80,120,160)),
                       ('menuscreenoption_c',(160,60,40))]:
        (root/f'graphics/{name}.tif').write_bytes(tiff(16,16,4,bytes([*color,0])*16*16))


def report_backtrace(command, base):
    with tempfile.TemporaryDirectory(prefix="hacker élite Contact backtrace ") as directory:
        root = Path(directory)
        setup(root, base)
        try:
            trace = subprocess.run(
                ["xcrun", "lldb", "--batch", "-o", "settings set target.disable-aslr false",
                 "-o", "run", "-k", "bt", "--", command[0], root, *command[2:]],
                cwd=root, capture_output=True, encoding="utf-8", errors="replace", timeout=45,
            )
        except (OSError, subprocess.TimeoutExpired) as error:
            print(f"Could not collect Contact backtrace: {type(error).__name__}")
            return
        output = trace.stdout + trace.stderr
        assert "scenario-private-key" not in output
        print(output, end="")


if __name__=='__main__':
    binary,data,base=(Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite Contact UI ') as directory:
        root = Path(directory)
        setup(root, base)
        tests = Path(__file__).resolve().parent
        command = [binary, root, data, base, tests / "fixtures/calendar-fallback.ttf",
                   tests / "fixtures/rule-packs", tests / "lua/scenarios/mission_contact.lua"]
        if retail := os.environ.get("HE_CONTACT_UI_RETAIL_ROOT"):
            command.extend([os.environ.get("HE_CONTACT_UI_RETAIL_LAYOUT", "macos"), retail])

        def run(*extra):
            result = subprocess.run([*command, *extra], cwd=root, capture_output=True,
                                    encoding="utf-8", timeout=180, check=False)
            assert "scenario-private-key" not in result.stdout + result.stderr
            print(result.stdout, end="")
            if result.returncode:
                if result.returncode < 0 and not extra and sys.platform == "darwin" and os.environ.get("GITHUB_ACTIONS") == "true":
                    report_backtrace(command, base)
                raise RuntimeError(f"Contact scenario exited with {result.returncode}\n{result.stderr}")

        run()
        for checkpoint in sorted(root.glob("*.expected")):
            run("--resume", checkpoint.stem)
        if "--capture" in sys.argv:
            target = Path(sys.argv[sys.argv.index("--capture") + 1])
            target.mkdir(exist_ok=True)
            for image in root.glob("*.bmp"):
                shutil.copy2(image, target)
