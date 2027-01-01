# SPDX-License-Identifier: GPL-3.0-or-later
"""Normal financial opening, explicit legacy preparation and changed-provider restore."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from session_startup import fixtures as startup_fixtures


def fixtures(root, base):
    startup_fixtures(root, base)
    model = json.loads((base / 'manifest.json').read_text())
    population = model["behaviors"]["world.population"]
    flow = (base / population["script"]).read_text()
    for name in ("combined-opening-companies", "opening-without-gateway", "opening-without-social-db", "social-db-first"):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"] += [
            "world-population-v3", "fixed-world-opening-v1", "record-opening-v1", "opening-registration-v1",
            "financial-opening-v1", "computer-revelation-v1", "internal-services-v1", "company-world-v1",
            "company-stock-v1", "company-mainframe-creation-v1", "company-lan-creation-v1",
        ]
        script = flow
        if name == "opening-without-gateway":
            manifest["requires"] += ["opening-fixed-services-v1", "opening-gateway-phase-v1"]
            gateway_step = "    if host.open_gateway then host.open_gateway() end\n"
            assert flow.count(gateway_step) == 1
            script = flow.replace(gateway_step, "")
        if name in ("opening-without-social-db", "social-db-first"):
            manifest["requires"] += [
                "opening-fixed-services-v1", "opening-gateway-phase-v1", "record-database-opening-v1",
            ]
            criminal_step = "        host.open_criminal_database()\n"
            social_step = "        host.open_social_security_database()\n"
            bundled_order = criminal_step + social_step
            assert flow.count(bundled_order) == 1
            script = flow.replace(bundled_order, criminal_step if name == "opening-without-social-db" else social_step + criminal_step)
        manifest["behaviors"] = {"population": dict(population, script="scripts/flow.lua")}
        manifest["replacements"] = {"hacker-elite:world.population": "population"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script)
    for name, x in (("opening-localhost-custom", 285), ("opening-localhost-invalid", 594)):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("opening-localhost-v1")
        target = "world.opening-localhost"
        manifest["behaviors"] = {"position": dict(model["behaviors"][target], script="scripts/position.lua")}
        manifest["replacements"] = {f"hacker-elite:{target}": "position"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/position.lua").write_text(
            f'return {{coordinate = function(defcon, axis) assert(defcon); return axis == "x" and {x} or 74 end}}',
            encoding="utf-8")
    for name in ('ordered_fixed_locations.txt', 'opening_government_services.txt',
                 'opening_protovision.txt', 'opening_late_fixed_sites.txt',
                 'opening_ordinary_companies.txt', 'opening_bank_companies.txt', 'opening_population.txt'):
        shutil.copyfile(Path(__file__).with_name('fixtures') / name, root / name)
    shutil.copyfile(Path(__file__).parent / 'lua/scenarios/fixed_site_company.lua', root / 'fixed_site_company.lua')
    ordered = root / 'ordered'
    manifest = gameplay_pack(ordered)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'] += ['initialized-computers-v3', 'fixed-world-opening-v1', 'fixed-gateway-opening-v1',
                             'fixed-site-opening-v1', 'ordered-fixed-locations-v1', 'opening-registration-v1',
                             'computer-revelation-v1']
    declaration = copy.deepcopy(model['behaviors']['world.initialized-computers'])
    declaration['script'] = 'scripts/ordered.lua'
    manifest['behaviors'] = {'initialized': declaration}
    manifest['replacements'] = {'hacker-elite:world.initialized-computers': 'initialized'}
    write_json(ordered / 'manifest.json', manifest)
    initialized = (base / model['behaviors']['world.initialized-computers']['script']).read_text()
    (ordered / declaration['script']).write_text(initialized.replace(
        'host.service_location(x, y, address, "hacker-elite:session.host.bank"',
        'host.service_location(7, 19, address, "hacker-elite:session.host.bank"'))
    names = root / 'shared-names'
    manifest = gameplay_pack(names)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'] += ['company-world-v1', 'computer-revelation-v1', 'company-mainframe-creation-v1',
                             'company-lan-creation-v1', 'company-access-terminal-v1', 'company-stock-v1',
                             'internal-services-v1', 'fixed-world-opening-v1', 'opening-company-name-pools-v1',
                             'public-bank-v1', 'financial-record-v1', 'financial-record-bank-index-v1',
                             'company-factory-v1', 'site-company-selection-v1']
    company = copy.deepcopy(model['behaviors']['world.companies'])
    source = (base / company['script']).read_text()
    company['script'] = 'scripts/company.lua'
    public_bank = copy.deepcopy(model['behaviors']['world.public-bank'])
    public_bank['script'] = 'scripts/opening-bank.lua'
    internal_services = copy.deepcopy(model['behaviors']['world.internal-services'])
    internal_services['script'] = 'scripts/opening-internal.lua'
    site_company = copy.deepcopy(model['behaviors']['world.company-factory'])
    site_company['script'] = 'scripts/opening-site-company.lua'
    records = copy.deepcopy(model['behaviors']['records.financial'])
    records['script'] = 'scripts/opening-records.lua'
    manifest['behaviors'] = {'companies': company, 'public_bank': public_bank, 'internal_services': internal_services,
                             'records': records, 'site_company': site_company}
    selector = 'world.site-company-selector'
    manifest['behaviors']['site_selector'] = dict(model['behaviors'][selector], script='scripts/select-site-company.lua')
    manifest['replacements'] = {'hacker-elite:world.companies': 'companies',
                                'hacker-elite:world.public-bank': 'public_bank',
                                'hacker-elite:world.internal-services': 'internal_services',
                                f'hacker-elite:{selector}': 'site_selector',
                                'hacker-elite:records.financial': 'records'}
    write_json(names / 'manifest.json', manifest)
    (names / 'scripts/select-site-company.lua').write_text("""
return {select = function(name)
    assert(name == "Protovision")
    host.bind("org.example.flow:site_company")
    return nil
end}
""", encoding='utf-8')
    site_call = 'build_company(name, kind, size, growth, alignment, passwords)'
    assert source.count(site_call) == 1
    (names / site_company['script']).write_text(source.replace(site_call,
        'assert(kind == 2 and size == 20 and growth == 10 and alignment == 0)\n    '
        'build_company(name, kind, size, growth, 6, passwords)'))
    shutil.copyfile(Path(__file__).with_name('fixtures') / 'opening_financial_index.lua', names / records['script'])
    capture = 'host.capture_company_naming_pools(table.concat(a, "\\n"), table.concat(b, "\\n"))'
    assert capture in source
    (names / company['script']).write_text(source.replace(capture, '''assert(#a == 4 and #b == 2)
        host.capture_company_naming_pools("Handoff1\\nHandoff2\\nHandoff3\\nHandoff4", "SharedSuffix")'''))

    password = 'host.password_challenge(address, complex_password(tokens("data/wordlist.txt", false)), 300)'
    assert password in source
    bank_name = 'company .. " International Bank"'
    assert bank_name in source
    # Give the first bank (Handoff4) a name between Handoff3 and later banks
    # so preorder differs from declaration and alphabetical order.
    (names / public_bank['script']).write_text(source.replace(password,
        'host.password_challenge(address, "Fixture-" .. complex_password(tokens("data/wordlist.txt", false)), 300)')
        .replace(bank_name, '"~Fixture " .. (({Handoff4="Y ", Handoff3="Z "})[company:sub(1, 8)] or "A ") .. company', 1))
    background_file = 'host.file(address, title, kind, bytes, encryption, compression, 1.0, 0)'
    assert background_file in source
    (names / internal_services['script']).write_text(source.replace(background_file,
        'host.file(address, "Fixture-" .. title, kind, bytes, encryption, compression, 1.0, 0)'))

    for name, tail in {
        "registration": "return nil",
        "registration-error": "error('financial-opening-private-marker')",
        "registration-record-budget": "return nil",
    }.items():
        directory = root / name
        manifest = gameplay_pack(directory)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("opening-registration-v1")
        declaration = copy.deepcopy(model["behaviors"]["session.registration"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"registration": declaration}
        manifest["replacements"] = {"hacker-elite:session.registration": "registration"}
        if name == "registration-record-budget":
            manifest["requires"].append("academic-record-v1")
            academic = copy.deepcopy(model["behaviors"]["records.academic"])
            academic["script"] = "scripts/academic.lua"
            manifest["behaviors"]["academic"] = academic
            manifest["replacements"]["hacker-elite:records.academic"] = "academic"
            (directory / academic["script"]).write_text("""
return {
    generate = function() return nil end,
    registered = function() while true do end end,
}
""")
        write_json(directory / "manifest.json", manifest)
        (directory / "scripts/flow.lua").write_text(f"""
return {{register = function()
    host.open_account(42, 900, 700, 3)
    host.register_services(5, "Fixture registration")
    host.register_record("social")
    host.register_record("criminal")
    host.register_record("academic")
    {tail}
end}}
""")
    custom = '''local function f(n,initial)
host.world();host.reference_current()
local t="hacker-elite:world.population.identity"
host.company("Lua Opening Finance","","lua-opening-bank",3,2,-1,7,false)
host.computer("lua-opening-bank","Lua Opening Bank","Lua Opening Finance",t,t,20,30,true,1,true,8,5,9,100,true,true)
host.financial_bank("lua-opening-bank",99)
for i=0,host.person_count()-1 do
 local id=host.person_id(i)
 host.financial_account("lua-opening-bank",id,100+i,"lua-opening-secret",3,700,100)
 host.financial_person(id,initial and 13 or 17,0)
end
host.random(7,7);return nil end
return {initialize=f}'''
    for name, source in {
        'custom': custom,
        'empty': 'return {initialize=function(n,i) host.world();return nil end}',
        'module-error': 'error("financial-opening-private-marker")',
        'late-error': custom.replace('host.random(7,7);return nil', 'host.random(7,7);error("financial-opening-private-marker")'),
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('financial-world-v1')
        declaration = copy.deepcopy(model['behaviors']['world.financial'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'financial': declaration}
        manifest['replacements'] = {'hacker-elite:world.financial': 'financial'}
        if name in ['custom', 'module-error']:
            manifest['requires'].append('company-administrators-v2')
            administrators = copy.deepcopy(model['behaviors']['world.company-administrators'])
            administrators['script'] = 'scripts/administrators.lua'
            manifest['behaviors']['administrators'] = administrators
            manifest['replacements']['hacker-elite:world.company-administrators'] = 'administrators'
            (folder / 'scripts/administrators.lua').write_text(
                'error("financial-opening-private-marker")' if name == 'module-error' else '''return {initialize=function()
for i=0,host.company_count()-1 do
 if not host.administrator_known(i) then
  if not host.managing_director_known(i) then host.capture_managing_director(i,'Lua director') end
  host.capture_administrator(i,'Lua administrator')
 end
end
return nil end}''')
        if name == 'custom':
            manifest['requires'] += ['company-world-v1', 'computer-revelation-v1', 'company-mainframe-creation-v1',
                                     'company-lan-creation-v1', 'company-access-terminal-v1', 'company-stock-v1']
            companies = copy.deepcopy(model['behaviors']['world.companies'])
            source_path = base / companies['script']
            companies['script'] = 'scripts/companies.lua'
            manifest['behaviors']['companies'] = companies
            manifest['replacements']['hacker-elite:world.companies'] = 'companies'
            (folder / companies['script']).write_text(source_path.read_text())
        if name == 'empty':
            manifest['requires'] += ['initialized-computers-v3', 'fixed-world-opening-v1', 'computer-revelation-v1',
                                     'mission-generation-v17']
            # Initial offers can create banks independently of the financial initializer.
            generation = copy.deepcopy(model['behaviors']['missions.generate'])
            mission_source = (base / generation['script']).read_text()
            generation['script'] = 'scripts/mission-generation.lua'
            manifest['behaviors']['generation'] = generation
            manifest['replacements']['hacker-elite:missions.generate'] = 'generation'
            initialize = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
            assert mission_source.count(initialize) == 1
            (folder / generation['script']).write_text(
                mission_source.replace(initialize, 'initialize=function() return nil end'))
            computers = copy.deepcopy(model['behaviors']['world.initialized-computers'])
            initialized = (base / computers['script']).read_text()
            computers['script'] = 'scripts/initialized.lua'
            manifest['behaviors']['initialized'] = computers
            manifest['replacements']['hacker-elite:world.initialized-computers'] = 'initialized'
            (folder / computers['script']).write_text(initialized.replace(
                'local phase = host.opening_phase and host.opening_phase()', 'local phase; assert(not host.opening_phase)'))
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)

    early_record = '''return {generate=function(_,id,initial)
assert(initial and host.person_count()==id and host.person_id(id-1)==id)
host.world()
host.financial_account("lua-opening-bank",id,99+id,"lua-opening-secret",3,700,100)
host.financial_person(id,13,0)
return nil end}'''
    start = custom.index('for i=0,host.person_count()')
    end = custom.index('host.random(7,7);return nil')
    early_banks = custom[:start] + 'assert(initial and host.person_count()==0)\n' + custom[end:]
    for name, records in {
        'custom-early': early_record,
        'early-record-error': early_record.replace('host.world()',
            'host.world();if id==3 then error("financial-opening-private-marker") end'),
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'] += ['financial-world-v1', 'financial-opening-v1', 'financial-record-v1']
        manifest['behaviors'], manifest['replacements'] = {}, {}
        providers = [('world.financial', 'banks', early_banks), ('records.financial', 'records', records)]
        if name == 'custom-early':
            manifest['requires'] += ['record-opening-v1', 'criminal-world-v1', 'computer-revelation-v1',
                                     'social-security-record-v1', 'criminal-record-v1', 'academic-record-v1',
                                     'initialized-computers-v3', 'fixed-world-opening-v1', 'fixed-gateway-opening-v1',
                                     'company-stock-v1', 'fixed-site-opening-v1']
            stock = (base / model['behaviors']['world.company-stock']['script']).read_text()
            stock = stock.replace('local function grow(month, days, size, growth)', '''local function grow(month, days, size, growth)
    if days == 0 and size == 5 and growth == 10 then
        host.quote(month, 501)
        return size
    end''')
            providers.append(('world.company-stock', 'stock', stock))
            initialized = (base / model['behaviors']['world.initialized-computers']['script']).read_text()
            initialized = initialized.replace('local phase = host.opening_phase and host.opening_phase()', '''local phase = host.opening_phase()
    if phase == "gateway" then
        assert(new_world and not host.has_company("Government") and not host.has_computer("127.0.0.1"))
    else
        assert(new_world and phase == "services" and host.has_company("Government") and host.has_computer("127.0.0.1"))
    end''').replace('"Gateway", "Player", 0, 0, 0, 0', '"Gateway", "Player", 0, 11, 0, 0')
            initialized = initialized.replace('market_name, "Government", 20, 9, 120',
                                              'market_name, "Government", 21, 9, 120')
            providers.append(('world.initialized-computers', 'initialized', initialized))
            criminal_world = (base / model['behaviors']['world.criminal']['script']).read_text()
            providers.append(('world.criminal', 'criminal_world',
                              criminal_world.replace('host.world()', 'host.world(); assert(host.person_count()==0)', 1)))
            for key, fields in {
                'social-security': {'Social Security': 'Fixture', 'Personal Status': 'Employed'},
                'criminal': {'Convictions': 'None'},
                'academic': {'IQ': '100', 'College': 'None', 'University': 'None', 'Other': 'None'},
            }.items():
                fields_lua = '\n'.join(f'    host.field("{field}", "{value}")' for field, value in fields.items())
                providers.append((f'records.{key}', key, f'''local function fields(name)
    host.field("Name", name)
{fields_lua}
end
return {{generate = function(name)
    fields(name)
    host.field("Draw", tostring(host.random(-2147483648, 2147483647)))
    return nil
end, registered = function(name) fields(name); return nil end}}'''))
        for target, script, body in providers:
            behavior = copy.deepcopy(model['behaviors'][target])
            behavior['script'] = f'scripts/{script}.lua'
            manifest['behaviors'][script] = behavior
            manifest['replacements']['hacker-elite:' + target] = script
            (folder / behavior['script']).write_text(body)
        write_json(folder / 'manifest.json', manifest)

    folder = root / 'admin-error'; manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].append('company-administrators-v2')
    declaration = copy.deepcopy(model['behaviors']['world.company-administrators']); declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'administrators': declaration}
    manifest['replacements'] = {'hacker-elite:world.company-administrators': 'administrators'}
    write_json(folder / 'manifest.json', manifest)
    (folder / 'scripts/flow.lua').write_text('''return {initialize=function()
for i=0,host.company_count()-1 do
 if not host.administrator_known(i) then host.capture_administrator(i,'Pending administrator');break end
end
error('financial-opening-private-marker') end}''')

    for name, source in {
        'custom-repair': '''return {replace=function(n,s)return nil end,repair=function()
for i=0,host.company_count()-1 do host.set_administrator(i,'Lua repair '..tostring(i)) end
return nil end}''',
        'repair-error': 'error("financial-opening-private-marker")',
    }.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('company-admin-replacement-v1')
        declaration = copy.deepcopy(model['behaviors']['world.company-admin-replacement']); declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'replacement': declaration}
        manifest['replacements'] = {'hacker-elite:world.company-admin-replacement': 'replacement'}
        if name == 'repair-error':
            # This case tests load-only repair, without generating another initial board.
            manifest['requires'].append('mission-generation-v17')
            generation = copy.deepcopy(model['behaviors']['missions.generate'])
            generation['script'] = 'scripts/generation.lua'
            manifest['behaviors']['generation'] = generation
            manifest['replacements']['hacker-elite:missions.generate'] = 'generation'
            (folder / generation['script']).write_text('return {initialize=function()return nil end,generate=function()return nil end,'
                'next_deadline=function(d,initial)return initial and d or d+43200 end,'
                'computer_hacked=function()return "declined" end,money_transferred=function()return "declined" end,'
                'file_completed=function()return "declined" end}')
        write_json(folder / 'manifest.json', manifest); (folder / 'scripts/flow.lua').write_text(source)

    live = gameplay_pack(root / "live-transfer")
    live["id"] = "org.example.financial-opening-live"
    live["dependencies"] = {"hacker-elite": model["version"]}
    live["requires"] += ["mission-generation-v15", "messageformat-v1"]
    declaration = copy.deepcopy(model["behaviors"]["missions.generate"])
    declaration["script"] = "scripts/flow.lua"
    live["behaviors"] = {"generate": declaration}
    live["replacements"] = {"hacker-elite:missions.generate": "generate"}
    write_json(root / "live-transfer/manifest.json", live)
    (root / "live-transfer/scripts/flow.lua").write_text('''return {
      file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function()return "declined" end,
      initialize=function()return nil end,
      generate=function(date)
        local bank,employer
        for i=1,host.computer_count() do if host.computer_text(i,"address")=="lua-opening-bank" then bank=i end end
        for i=1,host.company_count() do if host.company_type(i)==2 then employer=i;break end end
        assert(bank and employer)
        host.financial_credit(bank,100,1000)
        assert(host.financial_transfer(bank,100,bank,101,500,host.financial_person(bank,100))=="transferred")
        host.random(7,7)
        local p="hacker-elite:missions.financial."
        local id=host.financial_trace_offer(employer,bank,100,host.financial_owner(bank,101),5,500,0,0,date,
          "hacker-elite:world.company.name",p.."description.trace",p.."public",p.."details.trace")
        host.offer_text(id,"employer","company",host.company_name(employer))
        host.offer_integer(id,"public-details","payment",500)
        host.offer_integer(id,"public-details","difficulty",5)
        host.offer_reference(id,"public-details","rank","hacker-elite:desktop.status.rating.uplink.unregistered")
        host.offer_text(id,"details","location",host.computer_text(bank,"name"))
        host.offer_text(id,"details","address","lua-opening-bank")
        host.offer_text(id,"details","person",host.financial_owner(bank,100))
        host.offer_integer(id,"details","account",100)
        host.offer_contact(id,550,p.."money_reason",p.."target","")
        return nil
      end,
      next_deadline=function(date,initial)return date+(initial and 60 or 43200) end
    }''')
    for name,source in {
        "budget": 'return {evaluate=function()while true do end end}',
        "failure": 'return {evaluate=function()error("financial-opening-private-marker") end}',
    }.items():
        folder=root/("transfer-"+name)
        pack=gameplay_pack(folder)
        pack["id"]="org.example.financial-opening-transfer"
        pack["dependencies"]={"hacker-elite":model["version"]}
        pack["requires"].append("bank-transfer-v1")
        entry=copy.deepcopy(model["behaviors"]["bank.transfer"])
        entry["script"]="scripts/flow.lua"
        pack["behaviors"]={"transfer":entry}
        pack["replacements"]={"hacker-elite:bank.transfer":"transfer"}
        write_json(folder/"manifest.json",pack)
        (folder/"scripts/flow.lua").write_text(source)


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite financial opening ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        for mode in ['prepare', 'restart']:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                      for home in root.glob('saved-*')
                      for p in home.rglob('*') if p.is_file()}
            result = subprocess.run([str(binary), str(data), str(base), str(root), mode],
                                    capture_output=True, text=True, timeout=300)
            print(result.stdout, end='', flush=True)
            assert 'financial-opening-private-marker' not in result.stdout + result.stderr
            assert result.returncode == 0, (mode, result.returncode, result.stderr)
            if mode == 'restart':
                assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                                  for home in root.glob('saved-*')
                                  for p in home.rglob('*') if p.is_file()}, 'Financial opening restore wrote profiles'
