# SPDX-License-Identifier: GPL-3.0-or-later
"""Check map dialling and prepared public-server routing with authored data."""

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from initial_loading import dialler_images
from map_handoff import fixtures as map_fixtures
from public_server_menu_fixture import menu_images
from view_fixture import registration_fixture, reload_fixture, view_pack


def fixtures(root, base):
    map_fixtures(root, base)
    dialler_images(root)
    menu_images(root)
    dial_site = view_pack(root, "0.1.0", "selected-dial-site", "desktop-dial-site")
    (dial_site / "layout.lua").write_text('''
local function empty() return "" end
local function handle(gateway, phone, server, remote, service)
  if remote == "internal" then return "bank" end
  if server ~= "" then return server end
  return gateway
end
return {open = empty, compose = empty, handle = handle}
''', encoding="utf-8")
    for name, result, available in (
        ("declined-map-dial", "", "true"),
        ("invalid-map-dial", "account", "true"),
        ("unavailable-map-dial", "dial", "false"),
    ):
        request = view_pack(root, "0.1.0", name, "desktop-dialler-request")
        (request / "layout.lua").write_text(f"""
return {{handle = function(source, available)
  if source == "saved-link" and available then return "dial" end
  assert(source == "map" and available == {available})
  return "{result}"
end}}
""", encoding="utf-8")
    map_site = view_pack(root, "0.1.0", "unavailable-map-site", "desktop-dial-site")
    (map_site / "layout.lua").write_text("""
local function empty() return "" end
local function handle(gateway, _, server)
  return gateway ~= "" and gateway or server
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    for name, operation in [
        ("rejected-routed", "gateway.restore"),
        ("rejected-bad-form", "gateway.exchange"),
    ]:
        pack = view_pack(root, "0.1.0", name, "rejected-dial")
        (pack / "layout.lua").write_text(f'''local function empty() return "" end
        local function handle(outcome)
          assert(outcome == "offline", "Expected the offline outcome")
          return "{operation}"
        end
        return {{open = empty, compose = empty, handle = handle}}
        ''', encoding="utf-8")
    legacy = view_pack(root, "0.1.0", "legacy-menu-entry", "entry")
    source = Path(__file__).parent / "fixtures/view-packs/alternate-arrival/src/app/main.lua"
    (legacy / "layout.lua").write_text(
        source.read_text(encoding="utf-8").replace('return "public-server.menu"', 'return "menu"'),
        encoding="utf-8",
    )
    legacy = view_pack(root, "0.1.0", "legacy-gateway-entry", "entry")
    (legacy / "layout.lua").write_text(
        source.read_text(encoding="utf-8").replace('    assert(key == "public-server" or key == "gateway")',
                                                   '    if key == "gateway" then return "links" end'),
        encoding="utf-8",
    )
    for name, operation in (("legacy-directory", "public-menu"), ("cross-site-menu", "bank.public-menu")):
        pack = view_pack(root, "0.1.0", name, "entry")
        (pack / "layout.lua").write_text(
            source.read_text(encoding="utf-8").replace('return "internic.public-menu"', f'return "{operation}"'),
            encoding="utf-8",
        )
    for name, site, requested, adapter, operation, audio in (
        ("pack-landing-menu", "public-server", "public-server.about", "public-server", "public-server.menu", "menu"),
        ("pack-landing-cross-site", "public-server", "public-server.about", "public-service", "bank.public-menu", "public-menu"),
        ("pack-landing-directory", "internic", "internic.public-welcome", "public-service", "internic.public-menu", "public-menu"),
        ("pack-landing-foreign-menu", "internic", "internic.public-welcome", "public-service", "bank.public-menu", "public-menu"),
        ("pack-landing-private-menu", "internic", "internic.public-welcome", "public-service", "internic.public-admin", "public-menu"),
    ):
        pack = view_pack(root, "0.1.0", name, "remote-landing")
        (pack / "layout.lua").write_text(f"""
local function select_landing(site, requested, legacy)
  assert(site == "{site}" and requested == "{requested}" and not legacy)
  host.present("{adapter}", "{operation}", "{audio}")
  return ""
end
return {{handle = select_landing}}
""", encoding="utf-8")
    for name, site, landing, invalid in (
        ("arrival-audio", "public-server", "about", False),
        ("arrival-bad-audio", "public-server", "about", True),
        ("arrival-menu-audio", "public-server", "menu", False),
        ("arrival-directory-audio", "internic", "public-menu", False),
    ):
        pack = view_pack(root, "0.1.0", name, "remote-landing-audio")
        invalid_cache = 'host.cache("../fixture-arrival.wav")' if invalid else ""
        (pack / "layout.lua").write_text(f'''local function empty() return "" end
        local function handle(site, landing)
          assert(site == "{site}" and landing == "{landing}", "Expected the admitted landing")
          host.cache("fixture-arrival.wav")
          {invalid_cache}
          return ""
        end
        return {{open = empty, compose = empty, handle = handle}}
        ''', encoding="utf-8")
    for name, ready in (
        ("hold-dial", 'if not running or modal then return "wait" end; return "complete"'),
        ("bad-dial-flow", 'return "unavailable"'),
    ):
        pack = view_pack(root, "0.1.0", name, "desktop-dialler-completion")
        (pack / "layout.lua").write_text(f"""
local function handle(status, running, modal)
    if status == "failed" then return "report-error" end
    {ready}
end
return {{handle = handle}}
""", encoding="utf-8")
    for name, result in (("keep-map-on-dial", "keep"), ("bad-dial-launch", "unavailable")):
        pack = view_pack(root, "0.1.0", name, "desktop-dialler-launch")
        (pack / "layout.lua").write_text(f"""
local function handle(source, expanded)
    if source == "map" and expanded then return "{result}" end
    return "keep"
end
return {{handle = handle}}
""", encoding="utf-8")
    selected = view_pack(root, "0.1.0", "selected-dial-form", "desktop-dialler-form")
    (selected / "layout.lua").write_text("""return {select = function(source, expanded)
      assert(source == "map" and expanded)
      return "desktop.fixture-dial"
    end}
    """, encoding="utf-8")
    manifest_path = selected / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["views"]["entry"] = {"script": "entry.lua", "replaces": "hacker-elite:entry"}
    manifest["views"]["dial"] = {"script": "dial.lua"}
    manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
    entry = source.read_text(encoding="utf-8").replace(
        '  ["desktop.dial"]', '  ["desktop.fixture-dial"] = "selected-dial-form:dial",\n  ["desktop.dial"]'
    )
    (selected / "entry.lua").write_text(entry, encoding="utf-8")
    relay = Path(__file__).parent / "fixtures/view-packs/relay/src/ui/screens/dial.lua"
    shutil.copyfile(relay, selected / "dial.lua")

    rejected = view_pack(root, "0.1.0", "rejected-dial-form", "desktop-dialler-form")
    (rejected / "layout.lua").write_text("""return {select = function(source)
      return source == "saved-link" and "desktop.dial" or "desktop.missing-dial"
    end}
    """, encoding="utf-8")
    handoff = view_pack(root, "0.1.0", "selected-dial-handoff", "desktop-dialler-handoff", {
        "title": "Dial held at arrival",
        "body": "The selected route is ready for review.",
    })
    handoff_manifest = handoff / "manifest.json"
    manifest = json.loads(handoff_manifest.read_text())
    manifest["views"]["hold"] = {"script": "hold.lua"}
    manifest["views"]["review"] = {"script": "review.lua"}
    handoff_manifest.write_text(json.dumps(manifest), encoding="utf-8")
    (handoff / "layout.lua").write_text("""local function select(source, expanded)
      local completion, arrival = "hacker-elite:desktop-dialler-completion", "hacker-elite:desktop-dialler-arrival"
      if source == "saved-link" then completion = "selected-dial-handoff:hold" end
      if source == "map" and expanded then arrival = "selected-dial-handoff:review" end
      host.bind(completion, arrival)
      return nil
    end
    return {select = select}
    """, encoding="utf-8")
    (handoff / "hold.lua").write_text('return {handle = function() return "wait" end}', encoding="utf-8")
    (handoff / "review.lua").write_text("""return {handle = function(source, available)
      assert(source == "map" and available)
      host.notice("selected-dial-handoff:title", "selected-dial-handoff:body")
      return "notice"
    end}
    """, encoding="utf-8")

    missing = view_pack(root, "0.1.0", "missing-dial-handoff", "desktop-dialler-handoff")
    (missing / "layout.lua").write_text("""return {select = function(source)
      local arrival = source == "map" and "missing-dial-handoff:absent" or "hacker-elite:desktop-dialler-arrival"
      host.bind("hacker-elite:desktop-dialler-completion", arrival)
      return nil
    end}
    """, encoding="utf-8")
    held = view_pack(root, "0.1.0", "held-arrival", "desktop-dialler-arrival", {
        "title": "Route held",
        "body": "Review the destination before connecting.",
    })
    (held / "layout.lua").write_text("""
local function handle(source, available)
    assert(source == "saved-link" and available)
    host.notice("held-arrival:title", "held-arrival:body")
    return "notice"
end
return {handle = handle}
""", encoding="utf-8")
    invalid = view_pack(root, "0.1.0", "invalid-arrival-operation", "desktop-dialler-arrival")
    (invalid / "layout.lua").write_text("""
return {handle = function(source, available)
    assert(source == "map" and available)
    return "account"
end}
""", encoding="utf-8")
    ordinary_entry = source.read_text(encoding="utf-8").replace(
        '  ["internic.public-menu"]', '  ["internal.userid"] = "hacker-elite:remote-userid",\n  ["internic.public-menu"]',
    ).replace(
        'local function open(operation)', 'local function open(operation)\n'
        '  if operation == "internal.userid" then host.collection("codes") end',
    )
    for name, operation in (("legacy-userid", "userid"), ("cross-site-userid", "company.userid")):
        pack = view_pack(root, "0.1.0", name, "entry")
        (pack / "layout.lua").write_text(
            ordinary_entry.replace('    if key == "internic"', f'    if key == "internal" then return "{operation}" end\n'
                                                                   '    if key == "internic"'),
            encoding="utf-8",
        )
    from navigation_fixture import translations
    translations(root, base, "connect-", [
        ("public-glyph", {"public-server.about.body": "\U0010ffff"}),
        ("menu-glyph", {"public-server.menu.subtitle": "\U0010ffff"}),
    ])


def upgrade_fixtures(root, tests):
    reload_fixture(root, "upgrade")
    broken = shutil.copytree(root / "upgrade", root / "broken-upgrade")
    shutil.copyfile(broken / "invalid.json", broken / "manifest.json")
    replacement = view_pack(root, "0.1.0", "entry-reason", "desktop-entry-reason")
    shutil.copyfile(tests / "fixtures/desktop-entry-reason.lua", replacement / "layout.lua")


if __name__ == "__main__":
    contract, data, base, runner = (Path(arg).resolve() for arg in sys.argv[1:])
    tests = Path(__file__).parent.resolve()
    font = tests / "fixtures/calendar-fallback.ttf"
    with tempfile.TemporaryDirectory(
        prefix="hacker élite live connection "
    ) as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run(
            [
                contract,
                directory,
                data,
                base,
                font,
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            check=False,
            timeout=280,
        )
        assert "connection-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        subprocess.run([runner, root, data, base, font, tests / "fixtures/view-packs",
                        tests / "lua/scenarios/arrival.lua"], cwd=root, check=True, timeout=120)
        upgrade_fixtures(root, tests)
        registration_fixture(root)
        for name in ("about", "server-menu", "membership"):
            reload_fixture(root, name)
        for scenario in ("gateway_upgrade", "public_server"):
            subprocess.run([runner, root, data, base, font, root, tests / f"lua/scenarios/{scenario}.lua"],
                           cwd=root, check=True, timeout=120)
