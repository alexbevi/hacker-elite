# SPDX-License-Identifier: GPL-3.0-or-later
"""Company contacts, checked phone discovery and saved-link continuation."""
from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile
from public_service_entry import prepare
from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from tiff_probe import tiff
from view_fixture import links_scenario, reload_fixture

if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    font = Path(__file__).resolve().parent / 'fixtures/calendar-fallback.ttf'
    with tempfile.TemporaryDirectory(prefix='hacker élite contacts ') as temporary:
        root = Path(temporary); prepare(root, base)
        links_scenario(root)
        discovery = Path(__file__).resolve().parent / "fixtures/rule-packs/org.example.link-discovery"
        shutil.copytree(discovery, root / "discovery-custom")
        reload_fixture(root, "addressbook", routing=True)
        pack = root / "addressbook"
        invalid = json.loads((pack / "routing.json").read_text())
        invalid["views"]["routes"]["script"] = "src/app/invalid.lua"
        write_json(pack / "bad-source.json", invalid)
        replacement = json.loads((pack / "original.json").read_text())
        replacement["views"]["contact-actions"] = {
            "script": "src/app/contact_actions.lua", "replaces": "hacker-elite:company-contact-actions",
        }
        write_json(pack / "contact-routing.json", replacement)
        (pack / "src/app/contact_actions.lua").write_text("""
local function handle(bank, action, argument, director, administrator)
    assert(bank and action == "add" and argument == "administrator" and administrator)
    return "director"
end
return {handle = handle}
""", encoding="utf-8")
        reload_fixture(root, "reception", routing=True)
        reception = root / "reception"
        invalid_route = json.loads((reception / "routing.json").read_text())
        invalid_route["views"]["welcome-navigation"] = {
            "script": "src/app/welcome_navigation.lua", "replaces": "hacker-elite:public-menu-navigation",
        }
        write_json(reception / "invalid-welcome-navigation.json", invalid_route)
        (reception / "src/app/welcome_navigation.lua").write_text("""
local function handle(site, requested, ...)
    local destination, extra = ...
    assert(site == "company" and requested == "company.contacts")
    assert(destination == requested and extra == nil)
    return "bank.contacts"
end
return {handle = handle}
""", encoding="utf-8")
        reload_fixture(root, "directory", routing=True)
        for i, name in enumerate(['add', 'add_h', 'add_c']):
            (root / f'graphics/{name}.tif').write_bytes(tiff(13, 13, 3, bytes([50, 80 + 50*i, 30])*169))
        shutil.copyfile(root / "graphics/add_h.tif", root / "valid.tif")
        (root / "broken.tif").write_bytes(b"invalid")
        model = json.loads((base / 'manifest.json').read_text())
        for name, text in [('custom', 'Directory é'), ('bad', 'invalid\nsubtitle'), ('public-bad-contact', 'invalid\nsubtitle')]:
            manifest, _ = translation_fixture(root / name, identity='org.example.contact-text',
                namespace='hacker-elite', locale='en',
                messages={'remote.company-contact.subtitle': message(text)},
                replaces=['remote.company-contact.subtitle'])
            manifest['dependencies']['hacker-elite'] = model['version']
            write_json(root / name / 'manifest.json', manifest)
        for name, text in [('directory-custom', 'Selected directory é'), ('directory-bad', 'invalid\nsubtitle')]:
            key='links.directory.subtitle'
            manifest, _ = translation_fixture(root / name, identity='org.example.directory-text',
                namespace='hacker-elite', locale='en', messages={key:message(text)}, replaces=[key])
            manifest['dependencies']['hacker-elite']=model['version']
            write_json(root / name / 'manifest.json', manifest)
        for name, messages in [
            ('public-custom', {
                'public-service.company.title': {'text': 'Selected {company}', 'format': 'icu-mf1', 'arguments': {'company': 'string'}},
                'public-service.company.welcome.body': {'text': 'Selected {server}', 'format': 'icu-mf1', 'arguments': {'server': 'string'}}}),
            ('public-bad-welcome', {'public-service.company.welcome.subtitle': message('invalid\nsubtitle')})]:
            manifest, _ = translation_fixture(root / name, identity='org.example.public-contact-text',
                namespace='hacker-elite', locale='en', messages=messages, replaces=list(messages))
            if name == 'public-custom': manifest['requires'].append('messageformat-v1')
            manifest['dependencies']['hacker-elite'] = model['version']
            write_json(root / name / 'manifest.json', manifest)
        script = Path(__file__).resolve().parent / "lua/scenarios/company_contacts.lua"
        selected = sys.argv[sys.argv.index("--case") + 1] if "--case" in sys.argv else ""
        command = [binary, root, data, base, font, script, selected]
        for suffix in [[], ['restore']]:
            before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in root.rglob('*-profiles/*') if p.is_file()}
            result = subprocess.run([*command, *suffix], capture_output=True, text=True, timeout=180)
            print(result.stdout, end='', flush=True)
            assert 'contact-private-marker' not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            if suffix: assert before == {p:(p.read_bytes(),p.stat().st_mtime_ns) for p in before}, 'Restore rewrote contact state'
        if '--capture' in sys.argv:
            target = Path(sys.argv[sys.argv.index('--capture') + 1]).resolve();target.mkdir(parents=True,exist_ok=True)
            for p in root.glob('*.bmp'):shutil.copy2(p,target/p.name)
