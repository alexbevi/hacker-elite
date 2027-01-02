# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import shutil

from catalog_fixture import write_json


def view_pack(root, base_version, name, target, messages=None, *, modules=None):
    folder = root / name
    folder.mkdir()
    manifest = {
        'format_version': 1, 'id': name, 'version': '1.0.0',
        'title': name, 'default_locale': 'en' if messages else None,
        'catalogs': {'en': 'en.json'} if messages else {},
        'script_api': 1, 'lua': '5.5', 'requires': ['catalogs-v1', 'views-v1'],
        'dependencies': {'hacker-elite': base_version},
        'views': {'window': {'script': 'layout.lua', 'replaces': 'hacker-elite:' + target}},
        'provenance': {'author': 'Hacker Elite contributors', 'license': 'GPL-3.0-or-later',
                       'source': 'Original test fixture'},
    }
    if modules:
        manifest['views']['window']['imports'] = list(modules)
        manifest['view_modules'] = {}
        for module, source in modules.items():
            script = f'{module}.lua'
            shutil.copyfile(source, folder / script)
            manifest['view_modules'][module] = {'script': script}
    write_json(folder / 'manifest.json', manifest)
    if messages:
        write_json(folder / 'en.json', {'format_version': 1, 'locale': 'en', 'messages': messages})
    return folder


def view_imports(base, manifest, target):
    return {
        name: base / manifest["view_modules"][name]["script"]
        for name in manifest["views"][target].get("imports", [])
    }


def entry_aliases(base, pack, aliases):
    model = json.loads((base / "manifest.json").read_text())
    entry = model["entry"]
    manifest_file = pack / "manifest.json"
    manifest = json.loads(manifest_file.read_text())
    manifest["views"]["entry"] = dict(entry, replaces="hacker-elite:entry")
    modules = manifest.setdefault("view_modules", {})
    for name in entry["imports"]:
        modules[name] = model["view_modules"][name]
        path = Path(modules[name]["script"])
        (pack / path).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / path, pack / path)
    source = (base / entry["script"]).read_text(encoding="utf-8")
    for operation, alias in aliases.items():
        key = f'["{operation}"]'
        routes = [line for line in source.splitlines() if line.startswith(f"    {key} = ")]
        assert len(routes) == 1, operation
        route = routes[0]
        alternate = route.replace(key, f'["{alias}"]')
        source = source.replace(route, f"{route}\n{alternate}", 1)
    path = pack / entry["script"]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(source, encoding="utf-8")
    write_json(manifest_file, manifest)


def quicksave_feedback_pack(root, version):
    name = 'custom-quicksave-feedback'
    pack = view_pack(root, version, name, 'quicksave-feedback', {
        'save': 'Keep slot two', 'recover': 'Choose another recovery slot', 'body': 'Fixture slot feedback.',
    })
    (pack / 'layout.lua').write_text("""
local function handle(action, slot)
    assert((action == "save" and slot == 2) or (action == "recover" and slot == 5))
    host.notice("quicksave", "custom-quicksave-feedback:" .. action, "custom-quicksave-feedback:body")
    return nil
end
return {handle = handle}
""", encoding='utf-8')


def bank_navigation_pack(root, version, name):
    pack = view_pack(root, version, name, "bank-navigation")
    (pack / "layout.lua").write_text("""
local function handle(source, action, customer, ...)
    local available = {}
    for _, destination in ipairs({...}) do available[destination] = true end
    if source == "menu" and action == "account" then
        assert(available.account and (available.statement == true) == customer)
        return "statement"
    end
    return available[action] and action or ""
end
return {handle = handle}
""", encoding="utf-8")


def lan_preview_fixture(root):
    reload_fixture(root, "reception")
    pack = root / "reception"
    manifest = json.loads((pack / "original.json").read_text())
    screens = pack / "src/ui/screens"
    source = (screens / "lan_preview.lua").read_text()
    regions = source.replace('"lan_node_preview"', '"inspection_title"').replace(
        '    host.preview_text(i, "lan_node_detail", "detail " .. i)',
        '    host.text("note " .. i, prefix .. "detail." .. kind, "clipped-body", 64, 353, 393, 17, "", "")\n'
        '    host.reveal(2000)\n'
        '    host.preview_text(i, "inspection_note", "note " .. i)\n'
        '    host.preview_text(i, "lan_node_detail", "detail " .. i)'
    )
    (screens / "preview_regions.lua").write_text(regions)
    (screens / "preview_conflict.lua").write_text(regions.replace('"inspection_note"', '"lan_overlay"'))
    notices = source.replace('host.pursuit_text(phase, "lan_pursuit_status", phase)',
                             'host.pursuit_text(phase, "pursuit_" .. phase, phase)').replace(
        '  host.text("unknown"',
        '  host.text("trace-note", prefix .. "pursuit-following", "center", 72, 93, 399, 16, "", "")\n'
        '  host.pursuit_text("following", "pursuit_note", "trace-note")\n'
        '  host.text("unknown"'
    )
    (screens / "pursuit_notices.lua").write_text(notices)
    (screens / "invalid_notice.lua").write_text(notices.replace('("following", "pursuit_note"', '("invalid", "pursuit_note"'))
    (screens / "front_links.lua").write_text(
        source.replace('"links", "nodes"', '"nodes", "links"')
        .replace('"background", "caption", "markers"', '"markers", "background", "caption"')
    )
    (screens / "duplicate_layer.lua").write_text(source.replace('"links", "nodes"', '"links", "links"'))
    styles = source.replace('selected and "pressed"', 'selected and "normal"').replace(
        'administrator and "administrator"', 'administrator and "related"').replace(
        'local underline = subnet and', 'local underline = (administrator or subnet) and')
    (screens / "node_styles.lua").write_text(styles)
    (screens / "invalid_node_styles.lua").write_text(styles.replace('administrator and "related"',
                                                                     'administrator and "missing-ink"'))
    wires = source.replace('"", "partial-link")', '"", "related")').replace(
        'role, anchored and role or "")',
        'role == "followed-link" and "partial-link" or role, anchored and "subnet" or "")')
    (screens / "wire_styles.lua").write_text(wires)
    (screens / "invalid_wire_styles.lua").write_text(wires.replace('"", "related")', '"related", "related")'))
    opening = source.replace('local function open_map(current, selected)',
                             'local function open_map(current, selected, inspected, entry, tail)').replace(
        'host.open_map(current, known and current or selected, current, known and not host.node_in_path(current))',
        'host.open_map(entry, tail, entry, false)'
    )
    (screens / "map_opening.lua").write_text(opening)
    (screens / "invalid_map_opening.lua").write_text(opening.replace(
        'host.open_map(entry, tail, entry, false)', 'host.open_map(entry, tail, entry, false)\n  error("Fixture rejected opening")'))
    viewport = source.replace('local current = ...\n    host.viewport(action == "full-size", current, 0, 0)',
                              'local _, _, _, entry = ...\n    host.viewport(action == "full-size", entry, 0, 0)').replace(
        'host.viewport(true, -1, 25, 0)', 'host.viewport(true, -1, 37, 19)')
    (screens / "map_viewport.lua").write_text(viewport)
    (screens / "invalid_map_viewport.lua").write_text(viewport.replace(
        'host.viewport(action == "full-size", entry, 0, 0)',
        'host.viewport(action == "full-size", entry, 0, 0)\n    error("Fixture rejected viewport")'))
    retract = 'host.retract_path(keep, host.path_node(keep))'
    (screens / "route_selection.lua").write_text(source.replace(retract, 'host.retract_path(keep, host.path_node(1))'))
    short_route = source.replace(retract, 'host.retract_path(1, host.path_node(1))')
    (screens / "route_retraction.lua").write_text(short_route)
    (screens / "invalid_route_retraction.lua").write_text(short_route.replace(
        'host.retract_path(1, host.path_node(1))',
        'host.retract_path(1, host.path_node(1))\n    error("Fixture rejected route retraction")'))
    destination = source.replace("host.connect_path(index)", "host.connect_path(2)")
    (screens / "connect_hub.lua").write_text(destination)
    (screens / "invalid_connect_hub.lua").write_text(destination.replace(
        "host.connect_path(2)", 'host.connect_path(2)\n      error("Fixture rejected LAN destination")'))
    node_edit = "    host.node_edit(selects, selects and not in_path, false, 0, 0)"
    assert source.count(node_edit) == 1
    probe_placement = "    host.node_edit(selects, selects and not in_path, true, 45, 6)"
    (screens / "probe_placement.lua").write_text(source.replace(node_edit, probe_placement))
    (screens / "invalid_node_edit.lua").write_text(source.replace(
        node_edit, probe_placement + '\n    error("Fixture rejected node edit")'))
    palette = source.replace("0x74808a", "0xcc8844").replace("0x7b949f", "0x3cb4d2")
    palette = palette.replace("0x5cd394", "0x44bb88").replace("0xe14b3b", "0xaa44cc")
    palette = palette.replace("administrator = 0xaa44cc", "administrator = 0xf1a049")
    (screens / "map_palette.lua").write_text(palette)
    (screens / "invalid_palette.lua").write_text(palette.replace("0xaa44cc", "0x1000000"))
    frame = "  host.frame_nodes(0)"
    assert source.count(frame) == 1
    (screens / "discovered_frame.lua").write_text(source.replace(frame, "  host.frame_nodes(1)"))
    (screens / "duplicate_frame.lua").write_text(source.replace(frame, frame + "\n  host.frame_nodes(1)"))
    for name, script in (
        ("discovered-frame", "discovered_frame"), ("duplicate-frame", "duplicate_frame"),
        ("preview", "lan_preview"), ("bad-preview", "incomplete"), ("bad-area", "invalid_viewport"),
        ("preview-regions", "preview_regions"), ("preview-conflict", "preview_conflict"),
        ("pursuit-notices", "pursuit_notices"), ("bad-notice", "invalid_notice"),
        ("front-links", "front_links"), ("duplicate-layer", "duplicate_layer"),
        ("node-styles", "node_styles"), ("bad-node-styles", "invalid_node_styles"),
        ("probe-placement", "probe_placement"), ("bad-node-edit", "invalid_node_edit"),
        ("connect-hub", "connect_hub"), ("bad-connect-hub", "invalid_connect_hub"),
        ("route-selection", "route_selection"), ("route-retraction", "route_retraction"),
        ("bad-route-retraction", "invalid_route_retraction"),
        ("map-viewport", "map_viewport"), ("bad-map-viewport", "invalid_map_viewport"),
        ("map-opening", "map_opening"), ("bad-map-opening", "invalid_map_opening"),
        ("wire-styles", "wire_styles"), ("bad-wire-styles", "invalid_wire_styles"),
        ("map-palette", "map_palette"), ("bad-palette", "invalid_palette"),
    ):
        manifest["views"]["preview"] = {"script": f"src/ui/screens/{script}.lua", "replaces": "hacker-elite:lan-preview"}
        write_json(pack / f"{name}.json", manifest)


def notice_scenario(root):
    reload_fixture(root, "notice")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/disconnected.lua", root / "disconnected.lua")


def links_scenario(root):
    reload_fixture(root, "atlas", routing=True)
    pack = root / "atlas"
    compact = json.loads((pack / "replacement.json").read_text())
    compact["views"]["atlas"]["script"] = "src/ui/screens/compact.lua"
    write_json(pack / "compact.json", compact)
    source = (pack / compact["views"]["atlas"]["script"]).read_text(encoding="utf-8")
    for mode, keys in (
        ("filter-key", 'host.filter_key("F4", false)'),
        ("bad-filter-key", 'host.filter_key("F4", false)\n    host.filter_key("F4", true)'),
    ):
        script = f"src/ui/screens/{mode}.lua"
        compact["views"]["atlas"]["script"] = script
        (pack / script).write_text(source.replace('    host.rows(', f'    {keys}\n    host.rows(', 1), encoding="utf-8")
        write_json(pack / f"{mode}.json", compact)
    for mode, opening, closing in (
        ("keep", "keep", "keep"),
        ("invalid", "unknown", "stay"),
        ("collapse", "collapse", "collapse"),
        ("invalid-return", "collapse", "unknown"),
    ):
        handoff = view_pack(root, "0.1.0", "remote-links-map-" + mode, "remote-links-map-handoff")
        (handoff / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(operation, action)
    assert(operation == "internic.directory" or operation == "links.list")
    assert(action == "open" or action == "close")
    return action == "open" and "{opening}" or "{closing}"
end}}
""", encoding="utf-8")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/remote_links.lua", root / "remote_links.lua")


def record_scenario(root):
    reload_fixture(root, "ledger", routing=True)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/host_records.lua", root / "host_records.lua")


def bank_scenario(root):
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/bank_menu.lua", root / "bank_menu.lua")


def reload_fixture(root, name, *, routing=False):
    pack = shutil.copytree(Path(__file__).parent / "fixtures/view-packs" / name, root / name)
    manifest = json.loads((pack / "manifest.json").read_text())
    write_json(pack / "replacement.json", manifest)
    original = copy.deepcopy(manifest)
    del original["views"][name]["replaces"]
    write_json(pack / "manifest.json", original)
    write_json(pack / "original.json", original)
    if routing:
        original["views"]["routes"] = {"script": "src/app/main.lua", "replaces": "hacker-elite:entry"}
        write_json(pack / "routing.json", original)
    failure = Path(manifest["views"][name]["script"]).with_name("failed.lua")
    manifest["views"][name]["script"] = failure.as_posix()
    write_json(pack / "invalid.json", manifest)
    (pack / failure).write_text("""
return {
  open = function() return "invalid" end,
  handle = function() return "" end,
  compose = function()
    host.shape("partial", "panel", 100, 110, 160, 40, "", "")
    error("Rejected layout")
  end
}
""")


def reader_field_fixture(root, name, *, field, wrong_field, key, argument, reply_field, reply_prefills=()):
    pack = root / name
    replacement = json.loads((pack / "replacement.json").read_text())
    script = """
return {
    open = function()
        host.named_fields()
        host.compose_reply()
        return "single-field"
    end,
    compose = function(_, phase, _, _, _, _, ...)
        if phase == "reply" then
            if recipient then host.reply_prefill(recipient, claim) end
            if reply_field then host.reply_text("Selected reply", host.field_text(reply_field)) end
            return "reply"
        end
        assert(select("#", ...) == 0, "Named reader received positional text")
        host.string_arg(argument, host.field_text(field))
        host.text("selected_text", host.format(template), "clipped-row", 730, 230, 274, 45, "", "")
        host.text("selected_reply", "hacker-elite:desktop.mail.reply", "button", 730, 280, 100, 20, "reply", "")
        return "form"
    end,
    handle = function(state, action)
        if action ~= "reply" then return "" end
        host.command("reply", "")
        return state
    end,
}
"""
    variants = [("named-field", field, reply_field, None, None), ("wrong-field", wrong_field, reply_field, None, None),
                ("incomplete-reply", field, None, None, None)]
    variants.extend((variant, field, reply_field, recipient, claim) for variant, recipient, claim in reply_prefills)
    for variant, requested, source, recipient, claim in variants:
        manifest = copy.deepcopy(replacement)
        path = f"{variant}.lua"
        reply_value = json.dumps(source) if source else "nil"
        values = (f"local field, argument, template, reply_field = {json.dumps(requested)}, "
                  f"{json.dumps(argument)}, {json.dumps(key)}, {reply_value}\n")
        if recipient is not None:
            values += f"local recipient, claim = {json.dumps(recipient)}, {json.dumps(claim)}\n"
        else:
            values += "local recipient, claim\n"
        (pack / path).write_text(values + script, encoding="utf-8")
        manifest["views"][name]["script"] = path
        write_json(pack / f"{variant}.json", manifest)


def registration_fixture(root):
    reload_fixture(root, "signup")
    pack = root / "signup"
    manifest = json.loads((pack / "replacement.json").read_text())
    manifest["views"]["signup"]["script"] = "src/ui/screens/unmasked.lua"
    write_json(pack / "unmasked.json", manifest)


def entry_fixture(root, name):
    reload_fixture(root, name, routing=True)
    shutil.copyfile(root / name / "routing.json", root / name / "manifest.json")


def challenge_child_routes(root, base, site, adapter):
    model = json.loads((base / "manifest.json").read_text())
    folder = view_pack(root, model["version"], "child-routes", "high-security-child-route")
    manifest = json.loads((folder / "manifest.json").read_text())
    operation = f"{site}.{adapter}.preview"
    incompatible = "userid" if adapter == "password" else "password"
    (folder / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(site, requested, ...)
    assert(site == "{site}")
    local offered = {{}}
    for _, adapter in ipairs({{...}}) do offered[adapter] = true end
    assert(offered["{adapter}"] and not offered["{incompatible}"])
    if requested == "voice" then return "{incompatible}" end
    if requested == "password" then return "{adapter} {operation}" end
    return requested
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")

    modules = manifest["view_modules"] = {}

    def copy_module(name, module):
        script = Path(module["script"])
        destination = folder / script
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / script, destination)
        modules[name] = module
        for child in module.get("imports", []):
            if child not in modules:
                copy_module(child, model["view_modules"][child])

    copy_module("base_entry", model["entry"])
    for variant, declared in (("original", adapter), ("wrong-adapter", incompatible)):
        target = "remote-password" if adapter == "password" else "remote-userid"
        script = f"{variant}.lua"
        (folder / script).write_text(f"""
local base = (...).base_entry
local operation = "{operation}"
local canonical = "{site}.{adapter}"

local function open(request)
    if request ~= operation then return base.open(request) end
    host.collection("codes")
    host.adapter("{declared}")
    return "hacker-elite:{target}"
end

local function handle(request, ...)
    return base.handle(request == operation and canonical or request, ...)
end

local function compose(request, role)
    return base.compose(request == operation and canonical or request, role)
end

return {{open = open, handle = handle, compose = compose}}
""", encoding="utf-8")
        manifest["views"]["entry"] = {
            "script": script, "replaces": "hacker-elite:entry", "imports": ["base_entry"],
        }
        write_json(folder / (variant + ".json"), manifest)
    shutil.copyfile(folder / "original.json", folder / "manifest.json")
    scenario = Path(__file__).parent / "lua/scenarios/high_security_child_routes.lua"
    shutil.copyfile(scenario, root / scenario.name)
