# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise hardware orders with authored gateway limits and disposable saves."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile

from catalog_fixture import message, write_json
from desktop import connection_analysis_assets, fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from gateway_layout_fixture import layout_images
from tiff_probe import tiff
from view_fixture import view_imports, view_pack


def fixture(root, base):
    fixtures(root, base)
    connection_analysis_assets(root)
    layout_images(root, width=200, height=140)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/gateway_devices.lua", root / "gateway_devices.lua")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/gateway_loss.lua", root / "gateway_loss.lua")
    for name in ("hardware_checkout.lua", "hardware_delivery.lua"):
        shutil.copyfile(Path(__file__).parent / "lua/scenarios" / name, root / name)
    model = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    ending = view_pack(root, model["version"], "gateway-ending-route", "live-ending-destination")
    (ending / "layout.lua").write_text("""return {handle = function(kind, reason)
  assert(kind == "gateway-loss" and reason == "")
  return "ending"
end}
""", encoding="utf-8")
    for name, choice in (("stay-after-gateway-loss", "desktop"),
                         ("reject-gateway-loss-destination", "invalid")):
        route = view_pack(root, model["version"], name, "gateway-loss-destination")
        (route / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(ending_available)
    assert(ending_available, "Expected the Frontend ending presenter")
    return "{choice}"
end}}
""", encoding="utf-8")
    toolbar = view_pack(root, model["version"], "rejected-loss-toolbar", "hud-toolbar-upgrades")
    shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/rejected_loss_toolbar.lua",
                    toolbar / "layout.lua")
    pane = view_pack(root, model["version"], "gateway-loss-pane", "gateway-loss-pane")
    shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/gateway_loss_pane.lua", pane / "layout.lua")
    for name, choice in (("reopen-loss-overlays", "reopen"), ("reject-loss-overlay", "invalid")):
        overlay = view_pack(root, model["version"], name, "gateway-loss-overlay")
        (overlay / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(snapshot, operation)
    assert(snapshot == "gateway-layout" or snapshot == "installed-software")
    assert(operation ~= "")
    return "{choice}"
end}}
""", encoding="utf-8")
    sensor = view_pack(root, model["version"], "sensor-view", "motion-sensor-window",
                       {"busy": message("Movement detected")})
    shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/motion_sensor.lua", sensor / "layout.lua")
    confirmation = view_pack(root, model["version"], "confirmation-view", "gateway-confirmation-window", {
        "title": message("Confirm?"),
        "armed": message("Continue?"),
        "missing": message("Device absent"),
    })
    shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/gateway_confirmation.lua",
                    confirmation / "layout.lua")
    reload_pack = view_pack(root, model["version"], "device-reload", "motion-sensor-window")
    reload_manifest = json.loads((reload_pack / "manifest.json").read_text(encoding="utf-8"))
    motion = (base / model["views"]["motion-sensor-window"]["script"]).read_text(encoding="utf-8")
    (reload_pack / "layout.lua").write_text(
        motion.replace("280, 20, 40", "300, 20, 40").replace("0xff4d4d", "0x4080c0"),
        encoding="utf-8")
    confirm_target = "gateway-confirmation-window"
    confirm = (base / model["views"][confirm_target]["script"]).read_text(encoding="utf-8")
    moved = (confirm.replace("compose(_, instance)", "compose(state, instance)")
             .replace("40, 20, 107", '(state == "armed" and 65 or 55), 20, 107')
             .replace('"cancel", key .. "no.tooltip"', '"dismiss-gateway", key .. "no.tooltip"')
             .replace('if event == "cancel" then', 'if event == "dismiss-gateway" and state == "armed" then'))
    for name, source in (
        ("moved", moved),
        ("bad", moved.replace('  host.caption_reveal("armed", title, key .. "confirm", 50)\n', "")),
        ("reserved-action", moved.replace('"confirm", key .. "yes.tooltip"',
                                          '"device-unavailable", key .. "yes.tooltip"')),
    ):
        reload_manifest["views"]["confirmation"] = {
            "script": name + ".lua", "replaces": "hacker-elite:" + confirm_target,
        }
        write_json(reload_pack / (name + ".json"), reload_manifest)
        (reload_pack / (name + ".lua")).write_text(source, encoding="utf-8")
    shutil.copyfile(reload_pack / "moved.json", reload_pack / "manifest.json")
    hold_close = json.loads((reload_pack / "moved.json").read_text(encoding="utf-8"))
    hold_close["views"]["task-routing"] = {
        "script": "hold-close.lua", "replaces": "hacker-elite:task-window-routing",
    }
    write_json(reload_pack / "hold-close.json", hold_close)
    (reload_pack / "hold-close.lua").write_text("""
local function empty() return "" end
local function handle(capability, phase, visible)
    assert(capability == "gateway.device" and visible)
    if phase == "focus" then host.command("select", "") end
    return capability
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")

    feedback = view_pack(root, model["version"], "campaign-feedback", "campaign-task-feedback", {
        "title": message("Purge utility"),
        "absent": message("No active release."),
        "purged": message("Local release retired."),
    })
    shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/campaign_feedback.lua", feedback / "layout.lua")
    routing = "tasks.campaign-routing"
    for name, version, source in (
        ("campaign-router", 2, """
local function allow(kind, world_pending, terminal, after_tick)
    return not (world_pending or terminal or (after_tick and kind == "revelation"))
end

local function select_effect(kind, world_pending, terminal, after_tick)
    if not allow(kind, world_pending, terminal, after_tick) then return "" end
    return kind == "faith" and "apply-faith" or "replace-gateway"
end

return {allow = allow, select = select_effect}
"""),
        ("defer-both", 1, """
return {allow = function(_, world_pending, terminal, after_tick)
    return not (world_pending or terminal or after_tick)
end}
"""),
        ("wrong-campaign-effect", 2, """
return {allow = function() return true end, select = function() return "apply-faith" end}
"""),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = "org.example." + name
        pack["requires"].append(f"campaign-task-routing-v{version}")
        pack["dependencies"] = {"hacker-elite": model["version"]}
        declaration = dict(model["behaviors"][routing], script="scripts/flow.lua")
        exports = {"allow": declaration["exports"]["allow"]}
        if version == 2:
            exports["select"] = {key: value for key, value in declaration["exports"]["select"].items()
                                 if key != "optional"}
        declaration["exports"] = exports
        pack["behaviors"] = {"routing": declaration}
        pack["replacements"] = {"hacker-elite:" + routing: "routing"}
        write_json(folder / "manifest.json", pack)
        (folder / declaration["script"]).write_text(source, encoding="utf-8")
    order_target = "tasks.campaign-deferred"
    for name, last_slot in (("faith-first", 1), ("duplicate-deferred", 2)):
        folder = root / name
        order = gameplay_pack(folder)
        order["id"] = "org.example." + name
        order["requires"].append("campaign-deferred-v1")
        order["dependencies"] = {"hacker-elite": model["version"]}
        declaration = dict(model["behaviors"][order_target], script="scripts/flow.lua")
        order["behaviors"] = {"dispatch": declaration}
        order["replacements"] = {"hacker-elite:" + order_target: "dispatch"}
        write_json(folder / "manifest.json", order)
        (folder / declaration["script"]).write_text(f"""
return {{dispatch = function(count)
    if count == 2 then
        assert(host.kind(1) == "revelation" and host.kind(2) == "faith")
        host.visit(2)
        host.visit({last_slot})
    else
        assert(count == 1)
        host.visit(1)
    end
    return nil
end}}
""", encoding="utf-8")
    router_id = "task-window-routing"
    routes = (base / model["views"][router_id]["script"]).read_text(encoding="utf-8")
    router = view_pack(root, model["version"], "device-router", router_id,
                       modules=view_imports(base, model, router_id))
    manifest = json.loads((router / "manifest.json").read_text())
    for folder in (sensor, confirmation):
        view_manifest = json.loads((folder / "manifest.json").read_text())
        del view_manifest["views"]["window"]["replaces"]
        write_json(folder / "manifest.json", view_manifest)
        manifest["dependencies"][folder.name] = view_manifest["version"]
    registry_id = "task-window-registration"
    registered = (base / model["views"][registry_id]["script"]).read_text(encoding="utf-8")
    manifest["views"]["registration"] = {
        "script": "registration.lua",
        "replaces": "hacker-elite:" + registry_id,
        "imports": model["views"][registry_id]["imports"],
    }
    write_json(router / "manifest.json", manifest)
    (router / "registration.lua").write_text(
        registered.replace('"hacker-elite:motion-sensor-window"', '"sensor-view:window"')
        .replace('"hacker-elite:gateway-confirmation-window"', '"confirmation-view:window"'),
        encoding="utf-8",
    )
    (router / "layout.lua").write_text(
        routes.replace('  if phase == "focus" and visible then',
                 '  if phase == "launch" and device_kind == "motion-sensor" then return capability end\n'
                 '  if phase == "focus" and visible then'),
        encoding="utf-8",
    )
    with ZipFile(root / "graphics.dat", "a") as archive:
        theme = archive.read("graphics/theme.txt").decode()
        for icon, name in enumerate(("cpu", "memory", "modem", "security", "exit")):
            for state, suffix in enumerate(("", "_h", "_c")):
                color = bytes((50 + 30 * icon, 70 + 55 * state, 210 - 16 * icon))
                archive.writestr(f"graphics/upgrades/{name}{suffix}.tif", tiff(32, 32, 3, color * 1024))
    (root / "graphics/theme.txt").write_text(
        theme + "\nPanelBorder 0 1 1\nPanelHighlightBorder 1 1 0\nMenuText 1 0.5 0.5\n"
        "ButtonNormalA 0.125 0.25 0.5\nButtonNormalB 0.125 0.25 0.5\n"
        "ButtonHighlightedA 0.5 0.25 0.125\nButtonHighlightedB 0.5 0.25 0.125\n"
    )
    (root / "data/gatewaydefs.txt").write_text(
        "Authored hardware limits\n"
        "numgateways 1\n"
        "Gateway ALPHA       \n"
        "3000 1 4 0 2 2 200 140 Hardware fixture\n"
        "cpu 1 2\n"
        "mem 1 2 1 2 1 2 1 2\n"
        "sec 1 2 3 4\n"
        "modem 1 2\n"
        "power 1 2\n"
    )
    gateway_addons = root / "data/gateways"
    gateway_addons.mkdir(exist_ok=True)
    (gateway_addons / "spare.txt").write_text(
        "Gateway SPARE       \n"
        "4321 1 4 0 2 2 200 140 Spare fixture\n"
        "cpu 1 2\n"
        "mem 1 2 1 2 1 2 1 2\n"
        "sec 1 2 3 4\n"
        "modem 1 2\n"
        "power 1 2\n", encoding="utf-8"
    )
    for name, width, height in (
        ("userid", 220, 120),
        ("proceed", 80, 15),
        ("proceed_h", 80, 15),
        ("proceed_c", 80, 15),
    ):
        (root / f"graphics/{name}.tif").write_bytes(
            tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
        )
    (root / "graphics/mainmenu").mkdir(exist_ok=True)
    for suffix in ("", "_h", "_c"):
        (root / f"graphics/mainmenu/exitgame{suffix}.tif").write_bytes(tiff(40, 40, 3, bytes([30, 60, 90]) * 1600))
    parts = root / "parts"
    shutil.copytree(Path(__file__).parent / "fixtures/view-packs/parts", parts)
    replacement = parts / "manifest.json"
    shutil.copyfile(replacement, root / "replacement.json")
    views = json.loads(replacement.read_text())
    del views["views"]["parts"]["replaces"]
    write_json(replacement, views)
    shutil.copyfile(replacement, root / "original.json")
    write_json(parts / "original.json", views)
    for name, second_offer in (
        ("direct-purchase", "if second and second ~= last then host.include_offer(second) end"),
        ("duplicate-rows", "if last then host.include_offer(last) end"),
    ):
        row_views = dict(views["views"], rows={
            "script": f"src/ui/screens/{name}.lua", "replaces": "hacker-elite:hardware-market-rows",
        })
        write_json(parts / f"{name}.json", dict(views, views=row_views))
        (parts / row_views["rows"]["script"]).write_text(f"""
return {{select = function(category, count)
  local second, last
  local matches = 0
  for index = 1, count do
    if host.offer_category(index) == category then
      matches = matches + 1
      if matches == 2 then second = index end
      last = index
    end
  end
  if last then host.include_offer(last) end
  {second_offer}
  return "rows"
end}}
""", encoding="utf-8")

    manifest_path = parts / "direct-purchase.json"
    direct = json.loads(manifest_path.read_text(encoding="utf-8"))
    script = "src/ui/screens/direct-checkout.lua"
    direct["views"]["direct"] = {"script": script, "replaces": "hacker-elite:hardware-market"}
    market_view = (base / model["views"]["hardware-market"]["script"]).read_text(encoding="utf-8")
    inspect = 'host.command("inspect", tostring(index))\n    return position(offset, index, count)'
    purchase = 'elseif action == "order" and selected > 0 then\n    host.command("purchase", tostring(selected))'
    assert market_view.count(inspect) == 1 and market_view.count(purchase) == 1
    (parts / script).write_text(
        market_view.replace(inspect, 'host.command("purchase", tostring(index))\n    return state')
        .replace(purchase, 'elseif action == "order" then\n    host.command("purchase", "3")'), encoding="utf-8")
    write_json(manifest_path, direct)

    custom = root / "custom"
    manifest = gameplay_pack(custom)
    manifest["id"] = "org.example.hardware-market"
    manifest["requires"].extend(("hardware-market-v2", "hardware-order-effects-v1",
                                 "hardware-order-scheduling-v1",
                                 "gateway-devices-v1", "gateway-revelation-v1",
                                 "faith-local-v1", "faith-target-v1", "software-launch-v1", "hardware-warning-notice-v1",
                                 "hardware-install-notice-v1", "revelation-clock-v1"))
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    base_manifest = json.loads((base / "manifest.json").read_text())
    manifest["behaviors"] = {
        "market": base_manifest["behaviors"]["hardware.market"],
        "install": dict(base_manifest["behaviors"]["events.hardware-install"]),
        "warning": dict(base_manifest["behaviors"]["events.hardware-warning"]),
        "devices": base_manifest["behaviors"]["gateway.devices"],
        "drivers": base_manifest["behaviors"]["software.gateway-drivers"],
        "campaign": base_manifest["behaviors"]["software.campaign-programs"],
        "faith": base_manifest["behaviors"]["tasks.faith"],
        "faith-target": base_manifest["behaviors"]["tasks.faith-target"],
        "release-clock": base_manifest["behaviors"]["tasks.revelation-clock"],
    }
    for name, declaration in manifest["behaviors"].items():
        declaration["script"] = f"scripts/{name}.lua"
    for name in ("install", "warning"):
        manifest["behaviors"][name].pop("imports")
    manifest["replacements"] = {
        "hacker-elite:hardware.market": "market",
        "hacker-elite:events.hardware-install": "install",
        "hacker-elite:events.hardware-warning": "warning",
        "hacker-elite:gateway.devices": "devices",
        "hacker-elite:software.gateway-drivers": "drivers",
        "hacker-elite:software.campaign-programs": "campaign",
        "hacker-elite:tasks.faith": "faith",
        "hacker-elite:tasks.faith-target": "faith-target",
        "hacker-elite:tasks.revelation-clock": "release-clock",
    }
    write_json(custom / "manifest.json", manifest)
    shutil.copyfile(Path(__file__).parent / "fixtures/rule-packs/gateway_driver_launch.lua",
                    behavior_script(custom, "drivers"))
    shutil.copyfile(Path(__file__).parent / "fixtures/rule-packs/campaign_program_launch.lua",
                    behavior_script(custom, "campaign"))
    stock_market = behavior_script(base, "hardware.market").read_text()
    refund_selection = '        host.select_hardware_refund("hardware.delivery-refund")\n'
    assert stock_market.count(refund_selection) == 1
    stock_market = stock_market.replace(refund_selection, "")
    driver_selection = 'host.select_security_driver("hardware.security-driver")'
    assert stock_market.count(driver_selection) == 1
    stock_market = stock_market.replace(f"        {driver_selection}\n", "")
    slot_selection = 'host.select_driver_placement("hardware.driver-slot", false)'
    assert stock_market.count(slot_selection) == 1
    stock_market = stock_market.replace(f"        {slot_selection}\n", "")
    required_driver = root / "hardware-required-driver"
    required = gameplay_pack(required_driver)
    required["requires"].extend([
        "hardware-market-v2", "hardware-order-effects-v1", "hardware-delivery-refund-v1",
        "hardware-delivery-driver-v1", "hardware-default-driver-v1", "hardware-driver-placement-v1",
        "hardware-default-refund-v1", "hardware-refund-select-v1",
    ])
    required["dependencies"] = {"hacker-elite": base_manifest["version"]}
    required["behaviors"] = {"market": dict(base_manifest["behaviors"]["hardware.market"], script="scripts/market.lua")}
    required["replacements"] = {"hacker-elite:hardware.market": "market"}
    write_json(required_driver / "manifest.json", required)
    source = behavior_script(base, "hardware.market").read_text(encoding="utf-8")
    scheduling = "    schedule_delivery(date + 810 * 60, date + 840 * 60)"
    legacy_schedule = "    host.schedule(date + 810 * 60, date + 840 * 60)"
    assert source.count(scheduling) == 1
    assert source.count(slot_selection) == 1
    (required_driver / "scripts/market.lua").write_text(
        source.replace(scheduling, legacy_schedule)
        .replace(driver_selection, "host.default_security_driver()")
        .replace(slot_selection, "host.require_driver_placement(true)"), encoding="utf-8")
    legacy = root / "legacy-order"
    older = gameplay_pack(legacy)
    older["requires"].append("hardware-market-v2")
    older["dependencies"] = {"hacker-elite": base_manifest["version"]}
    older["behaviors"] = {"market": dict(manifest["behaviors"]["market"])}
    older["replacements"] = {"hacker-elite:hardware.market": "market"}
    write_json(legacy / "manifest.json", older)
    charge = '    host.charge_hardware_order("hacker-elite:hardware.market.charge")\n'
    assert stock_market.count(charge) == 1
    (legacy / older["behaviors"]["market"]["script"]).write_text(
        stock_market.replace(charge, "").replace(scheduling, legacy_schedule))

    script = stock_market.replace("{60, 1000}", "{60, 777}")
    script = script.replace(scheduling,
        '    if category == "cpu" and amount == 308 then\n'
        '        host.queue_hardware_event("hardware-warning", date + 60)\n'
        '        return "ordered"\n'
        '    end\n'
        '    schedule_delivery(date + 60, date + 90)')
    script = script.replace(
        "    return nil\nend\n\nlocal function order",
        '    for i = 301, 309 do host.offer("cpu", i, 100) end\n'
        "    return nil\nend\n\nlocal function order",
    )
    ordered = '\n    return "ordered"'
    assert script.count(ordered) == 1
    script = script.replace(ordered,
        '\n    if category == "cpu" and amount == 309 then error("Hardware order interrupted after scheduling") end' + ordered)
    behavior_script(custom, "market").write_text(script)
    custom_catalog = custom / "locales/en.json"
    catalog = json.loads(custom_catalog.read_text())
    catalog["messages"]["warning.subject"] = {"text": "Technician on the way"}
    catalog["messages"]["installed.subject"] = {"text": "Upgrade ready"}
    write_json(custom_catalog, catalog)
    behavior_script(custom, "warning").write_text('''return {
        accepts = function(payload) return #payload > 0 end,
        dispatch = function()
            local kind = host.order_kind()
            host.warning_notice("hacker-elite:hardware.market.sender", "org.example.hardware-market:warning.subject",
                "hacker-elite:hardware.market.warning.body", "hacker-elite:hardware.market." .. kind)
            host.warn_hardware_order(kind, host.order_amount(), host.order_price())
            return nil
        end
    }''', encoding="utf-8")
    behavior_script(custom, "install").write_text('''return {
        accepts = function(payload) return #payload > 0 end,
        dispatch = function(_, deadline, now)
            local kind = host.order_kind()
            assert(not host.install_hardware_order(kind, host.order_amount(), host.order_price()))
            host.installation_notice("hacker-elite:hardware.market.sender", "org.example.hardware-market:installed.subject",
                "hacker-elite:hardware.market.installed.body", "hacker-elite:hardware.market." .. kind)
            if now == deadline + 2 then error("Installation interrupted") end
            return nil
        end
    }''', encoding="utf-8")
    for name, body in {
        "install-handler-legacy": "assert(host.reschedule == nil); host.apply()",
        "install-handler-recur": "host.apply(); host.reschedule(deadline + 60)",
        "install-handler-price": "host.install_hardware_order(host.order_kind(), host.order_amount(), host.order_price() + 1)",
        "install-handler-phase": "host.warn_hardware_order(host.order_kind(), host.order_amount(), host.order_price())",
        "install-handler-incomplete": (
            "local kind = host.order_kind(); "
            "host.prepare_hardware_delivery(kind, host.order_amount(), host.order_price()); "
            'host.installation_notice("hacker-elite:hardware.market.sender", "hacker-elite:hardware.market.installed.subject", '
            '"hacker-elite:hardware.market.installed.body", "hacker-elite:hardware.market." .. kind)'
        ),
        "install-handler-missing-notice": (
            "host.install_hardware_order(host.order_kind(), host.order_amount(), host.order_price())"
        ),
    }.items():
        pack = root / name
        replacement = gameplay_pack(pack)
        replacement["dependencies"] = {"hacker-elite": base_manifest["version"]}
        if name == "install-handler-missing-notice":
            replacement["requires"].append("hardware-install-notice-v1")
        if name == "install-handler-incomplete":
            replacement["requires"].extend(["hardware-warning-notice-v1", "hardware-install-notice-v1",
                                              "hardware-delivery-effects-v1"])
        event = "events.hardware-install"
        declaration = dict(base_manifest["behaviors"][event], script="scripts/flow.lua")
        declaration.pop("one_shot", None)
        declaration.pop("event_effect", None)
        declaration.pop("imports")
        replacement["behaviors"] = {"event": declaration}
        replacement["replacements"] = {f"hacker-elite:{event}": "event"}
        if name == "install-handler-legacy":
            warning = "events.hardware-warning"
            replacement["behaviors"]["warning"] = dict(base_manifest["behaviors"][warning], script="scripts/flow.lua")
            replacement["behaviors"]["warning"].pop("imports")
            replacement["behaviors"]["warning"].pop("event_effect", None)
            replacement["replacements"][f"hacker-elite:{warning}"] = "warning"
            replacement["behaviors"]["events.copied-hardware-order"] = dict(declaration, event_effect="hardware-delivery")
        write_json(pack / "manifest.json", replacement)
        (pack / declaration["script"]).write_text(
            'return {accepts=function(payload) return #payload > 0 end,'
            f'dispatch=function(_, deadline) {body}; return nil end}}', encoding="utf-8")
    for name in ("hardware-notice-override", "hardware-legacy-notice-override", "hardware-invalid-notice",
                 "hardware-authored-sender", "hardware-invalid-sender"):
        pack = root / name
        if name == "hardware-legacy-notice-override":
            shutil.copytree(root / "install-handler-legacy", pack)
            manifest = json.loads((pack / "manifest.json").read_text(encoding="utf-8"))
        else:
            manifest = gameplay_pack(pack)
            manifest["dependencies"] = {"hacker-elite": base_manifest["version"]}
        manifest["requires"].extend(["hardware-default-notice-v1", "hardware-delivery-v1",
                                     "hardware-delivery-refund-v1", "hardware-delivery-refund-v2"])
        if name != "hardware-legacy-notice-override":
            manifest["requires"].append("hardware-notice-sender-v1")
        target = "hardware.delivery-notice"
        manifest["behaviors"]["notice"] = dict(base_manifest["behaviors"][target], script="scripts/notice.lua")
        manifest["replacements"][f"hacker-elite:{target}"] = "notice"
        write_json(pack / "manifest.json", manifest)
        if name == "hardware-invalid-notice":
            source = "return {describe = function() return nil end}"
        else:
            sender = {
                "hardware-authored-sender": "Pack Hardware Service",
                "hardware-invalid-sender": "PLAYER",
            }.get(name, "Uplink Corporation")
            sender_arg = "" if name == "hardware-legacy-notice-override" else json.dumps(sender) + ", "
            subject = '"installed"' if name.endswith("-override") else "outcome"
            source = f'''
local market = "hacker-elite:hardware.market."
local function describe(kind, warning, refunded)
    local outcome = warning and "warning" or "installed"
    if refunded then outcome = kind == "security" and "security-refunded" or "refunded" end
    host.notice({sender_arg}market .. "sender", market .. {subject} .. ".subject",
                market .. outcome .. ".body", market .. kind)
    return nil
end
return {{describe = describe}}
'''
        behavior_script(pack, "notice").write_text(source, encoding="utf-8")
    for name, notice_rule in (
        ("hardware-selected-notice", "org.example.hardware-selected-notice:notice"),
        ("hardware-foreign-notice", "org.example.unrelated:notice"),
    ):
        pack = root / name
        shutil.copytree(root / "hardware-authored-sender", pack)
        manifest = json.loads((pack / "manifest.json").read_text(encoding="utf-8"))
        manifest["id"] = f"org.example.{name}"
        manifest["requires"].extend((
            "world-event-handlers-v1", "hardware-warning-notice-v1", "hardware-install-notice-v1",
            "hardware-delivery-effects-v1", "pack-hardware-delivery-rule-v1", "pack-hardware-delivery-notice-v1",
        ))
        manifest["replacements"].clear()
        for stage in ("warning", "install"):
            event = f"events.hardware-{stage}"
            declaration = dict(base_manifest["behaviors"][event], script="scripts/event.lua")
            declaration.pop("imports")
            declaration.pop("event_effect")
            manifest["behaviors"][stage] = declaration
            manifest["replacements"][f"hacker-elite:{event}"] = stage
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/event.lua").write_text(f"""
return {{
  accepts = function(payload) return #payload > 0 end,
  dispatch = function()
    assert(host.default_hardware_notice == nil)
    host.select_hardware_delivery("hardware.market")
    host.select_hardware_notice({json.dumps(notice_rule)})
    host.complete_hardware_delivery()
    return nil
  end,
}}
""", encoding="utf-8")
    refund_key = '"hacker-elite:hardware.market.refund"'
    compatibility_handlers = {
        "hardware-compat-apply": "host.apply()",
        "hardware-compat-immediate": """
            local kind, amount, price = host.order_kind(), host.order_amount(), host.order_price()
            if host.hardware_warning() then
                host.warn_hardware_order(kind, amount, price)
            else
                assert(host.install_hardware_order(kind, amount, price))
                local market = "hacker-elite:hardware.market."
                local outcome = kind == "security" and "security-refunded" or "refunded"
                host.installation_notice(market .. "sender", market .. outcome .. ".subject",
                                         market .. outcome .. ".body", market .. kind)
            end
        """,
        "hardware-compat-staged": """
            host.prepare_hardware_delivery(host.order_kind(), host.order_amount(), host.order_price())
            host.default_hardware_notice()
            host.complete_hardware_delivery()
        """,
    }
    compatibility_handlers["hardware-compat-invalid"] = compatibility_handlers["hardware-compat-staged"]
    for name, fault, refund in (
        ("hardware-selected-delivery", "", f"host.refund_hardware_order(host.order_price(), {refund_key})"),
        ("hardware-legacy-refund", "", ""),
        ("hardware-partial-refund", "", f"host.refund_hardware_order(host.order_price() - 1, {refund_key})"),
        ("hardware-partial-overcharge", "",
         f'host.refund_hardware_order(host.order_price() + (kind == "security" and 1 or -1), {refund_key})'),
        ("hardware-compat-apply", "", ""),
        ("hardware-compat-immediate", "", ""),
        ("hardware-compat-staged", "", f"host.refund_hardware_order(host.order_price(), {refund_key})"),
        ("hardware-compat-invalid", "",
         f'host.refund_hardware_order(host.order_price() + (kind == "security" and 1 or 0), {refund_key})'),
        ("hardware-invalid-delivery", 'if kind == "modem" then action = "cpu" end', ""),
        ("hardware-invalid-refund", "",
         f'host.refund_hardware_order(host.order_price() + (kind == "security" and 1 or 0), {refund_key})'),
        ("hardware-driver-delivery", "", ""),
        ("hardware-default-driver-delivery", "", ""),
        ("hardware-legacy-driver-delivery", "", ""),
    ):
        pack = root / name
        manifest = gameplay_pack(pack)
        manifest["dependencies"] = {"hacker-elite": base_manifest["version"]}
        compatibility = name in compatibility_handlers
        staged = name in {"hardware-compat-staged", "hardware-compat-invalid"}
        manifest["requires"].extend(["world-event-handlers-v1", "hardware-delivery-v1"])
        if not compatibility or staged:
            manifest["requires"].extend(["hardware-warning-notice-v1", "hardware-install-notice-v1",
                                          "hardware-delivery-effects-v1", "hardware-default-notice-v1"])
        if name == "hardware-compat-immediate":
            manifest["requires"].append("hardware-install-notice-v1")
        manifest["requires"].append("hardware-delivery-selector-v1" if compatibility else "pack-hardware-delivery-rule-v1")
        if refund:
            manifest["requires"].append("hardware-delivery-refund-v1")
        if name.startswith("hardware-partial-"):
            manifest["requires"].append("hardware-delivery-refund-v2")
        custom_devices = name == "hardware-driver-delivery"
        driver_command = {
            "hardware-driver-delivery":
                'host.security_driver(amount == 1 and "Pack_Release_Driver" or "Pack_Motion_Driver", 2, 1.5)',
            "hardware-default-driver-delivery": "host.default_security_driver()",
            "hardware-legacy-driver-delivery": "",
        }.get(name)
        if driver_command:
            manifest["requires"].append("hardware-delivery-driver-v1")
        if custom_devices:
            manifest["requires"].extend(["gateway-device-identity-v1", "software-launch-v1"])
        if name == "hardware-default-driver-delivery":
            manifest["requires"].append("hardware-default-driver-v1")
        install_driver = ""
        if driver_command is not None:
            install_driver = f"""
    if kind == "security" and host.has_security_slot() then
        host.complete("security", 0, math.max(0, proximity - 2))
        {driver_command}
        return nil
    end"""
        warning, install = "events.hardware-warning", "events.hardware-install"
        declaration = dict(base_manifest["behaviors"]["hardware.market"]["exports"]["deliver"])
        manifest["behaviors"] = {
            "warning": dict(base_manifest["behaviors"][warning], script="scripts/flow.lua"),
            "install": dict(base_manifest["behaviors"][install], script="scripts/flow.lua"),
            "proximity": {"script": "scripts/proximity.lua", "state_schema": None, "exports": {"deliver": declaration}},
            "delivery": {"script": "scripts/delivery.lua", "state_schema": None, "exports": {"deliver": declaration}},
        }
        manifest["replacements"] = {f"hacker-elite:{warning}": "warning", f"hacker-elite:{install}": "install"}
        for key in ("warning", "install"):
            manifest["behaviors"][key].pop("event_effect", None)
            manifest["behaviors"][key].pop("imports")
        if compatibility:
            selector = "hardware.delivery-compatibility"
            manifest["behaviors"]["selector"] = dict(base_manifest["behaviors"][selector], script="scripts/select.lua")
            manifest["replacements"][f"hacker-elite:{selector}"] = "selector"
            (pack / "scripts/select.lua").write_text("""
return {select = function(warning)
    host.bind(warning and "org.example.flow:proximity" or "org.example.flow:delivery")
    return nil
end}
""", encoding="utf-8")
        if custom_devices:
            for target, behavior in (
                ("gateway.device-identity", "identity"),
                ("software.gateway-drivers", "driver-launch"),
            ):
                manifest["behaviors"][behavior] = dict(base_manifest["behaviors"][target],
                                                       script=f"scripts/{behavior}.lua")
                manifest["replacements"][f"hacker-elite:{target}"] = behavior
            (pack / "scripts/identity.lua").write_text("""
return {name = function(kind)
    return ({["self-destruct"] = "Pack Explosives", ["motion-sensor"] = "Pack Sensor"})[kind]
end}
""", encoding="utf-8")
            (pack / "scripts/driver-launch.lua").write_text("""
return {select = function(title, version, category)
    if title == "Pack_Release_Driver" and version == 1.5 and category == 2 then return "self-destruct" end
    return "legacy"
end}
""", encoding="utf-8")
        write_json(pack / "manifest.json", manifest)
        if compatibility:
            handler = compatibility_handlers[name]
            source = f'return {{accepts=function(payload) return #payload > 0 end, dispatch=function() {handler}; return nil end}}'
        else:
            source = """
return {
  accepts = function(payload) return #payload > 0 end,
  dispatch = function()
    host.select_hardware_delivery(host.hardware_warning() and "org.example.flow:proximity" or "org.example.flow:delivery")
    host.default_hardware_notice()
    host.complete_hardware_delivery()
    return nil
  end,
}
"""
        (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")
        (pack / "scripts/proximity.lua").write_text("""
return {deliver = function(_, _, _, _, _, _, warning, proximity)
    assert(warning)
    host.complete("warning", 0, proximity + 2)
    return nil
end}
""", encoding="utf-8")
        (pack / "scripts/delivery.lua").write_text(f"""
return {{deliver = function(kind, amount, _, _, _, _, warning, proximity)
    assert(not warning)
    {install_driver}
    local action = "refund"
    {fault}
    host.complete(action, 0, math.max(0, proximity - 2))
    {refund}
    return nil
end}}
""", encoding="utf-8")
    for name, legacy, amount, rule in (
        ("hardware-refund-policy", False, "paid - 1", None),
        ("hardware-refund-policy-legacy", True, "paid - 1", None),
        ("hardware-refund-policy-invalid", True, "paid + 1", None),
        ("hardware-selected-refund-policy", False, "paid - 1", "org.example.flow:refund"),
        ("hardware-foreign-refund-policy", False, "paid - 1", "org.example.unrelated:refund"),
    ):
        pack = root / name
        delivery = "hardware-legacy-refund" if legacy else "hardware-selected-delivery"
        shutil.copytree(root / delivery, pack)
        manifest = json.loads((pack / "manifest.json").read_text(encoding="utf-8"))
        if not legacy:
            script = pack / manifest["behaviors"]["delivery"]["script"]
            source = script.read_text(encoding="utf-8")
            direct_refund = f"host.refund_hardware_order(host.order_price(), {refund_key})"
            assert source.count(direct_refund) == 1
            operation = "host.default_hardware_refund()"
            if rule:
                operation = f"host.select_hardware_refund({json.dumps(rule)})"
            script.write_text(source.replace(direct_refund, operation), encoding="utf-8")
        target = "hardware.delivery-refund"
        manifest["requires"].append("hardware-default-refund-v1")
        manifest["behaviors"]["refund"] = dict(base_manifest["behaviors"][target], script="scripts/refund.lua")
        if rule:
            manifest["requires"].append("hardware-refund-select-v1")
        else:
            manifest["replacements"][f"hacker-elite:{target}"] = "refund"
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/refund.lua").write_text(f"""
return {{describe = function(paid)
    host.refund_hardware_order({amount}, "hacker-elite:hardware.market.refund")
    return nil
end}}
""", encoding="utf-8")
    for name, body in {
        "hardware-legacy-flow-omitted": "host.prepare_hardware_delivery()",
        "hardware-legacy-flow-late": """
            host.prepare_hardware_delivery()
            host.default_hardware_notice()
            host.complete_hardware_delivery()
            error("Hardware delivery interrupted")
        """,
    }.items():
        pack = shutil.copytree(root / "hardware-compat-apply", root / name)
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        target = "hardware.delivery-legacy-effects"
        declaration = dict(base_manifest["behaviors"][target], script="scripts/legacy.lua")
        declaration.pop("imports")
        manifest["requires"].append("legacy-hardware-delivery-v1")
        manifest["behaviors"]["legacy"] = declaration
        manifest["replacements"][f"hacker-elite:{target}"] = "legacy"
        (pack / declaration["script"]).write_text(f"return {{run=function() {body}; return nil end}}", encoding="utf-8")
        write_json(manifest_path, manifest)
    for path in ("hardware-default-driver-delivery", "hardware-legacy-driver-delivery"):
        descriptor_pack = root / f"{path}-with-descriptor"
        shutil.copytree(root / path, descriptor_pack)
        manifest_path = descriptor_pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        feature = "hardware-default-driver-v1"
        if feature not in manifest["requires"]:
            manifest["requires"].append(feature)
        target = "hardware.security-driver"
        manifest["behaviors"]["descriptor"] = dict(base_manifest["behaviors"][target],
                                                   script="scripts/descriptor.lua")
        manifest["replacements"][f"hacker-elite:{target}"] = "descriptor"
        write_json(manifest_path, manifest)
        (descriptor_pack / "scripts/descriptor.lua").write_text("""
return {describe = function(kind)
    host.driver(kind == 1 and "Selected_Release" or "Selected_Sensor", 2, 1.5)
    return nil
end}
""", encoding="utf-8")
    for name, descriptor in (
        ("hardware-selected-driver-descriptor", "org.example.flow:descriptor"),
        ("hardware-foreign-driver-descriptor", "org.example.unrelated:descriptor"),
    ):
        pack = root / name
        shutil.copytree(root / "hardware-default-driver-delivery-with-descriptor", pack)
        path = pack / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        manifest["requires"].append("hardware-driver-select-v1")
        del manifest["replacements"]["hacker-elite:hardware.security-driver"]
        write_json(path, manifest)
        script = behavior_script(pack, "delivery")
        source = script.read_text(encoding="utf-8")
        old = "host.default_security_driver()"
        assert source.count(old) == 1
        script.write_text(source.replace(old, f"host.select_security_driver({json.dumps(descriptor)})"), encoding="utf-8")
    invalid_identity = root / "hardware-duplicate-identity"
    shutil.copytree(root / "hardware-driver-delivery", invalid_identity)
    last_slot = '''
        local free, free_slot = 0, string.byte(".")
        for slot = #layout, 1, -1 do
            free = layout:byte(slot) == free_slot and free + 1 or 0
            if free == size then return slot - 1 end
        end
        return -1
    '''
    for name, choice in (
        ("hardware-last-driver-slot", last_slot),
        ("hardware-selected-driver-slot", last_slot),
        ("hardware-invalid-driver-slot", "return #layout"),
    ):
        folder = shutil.copytree(root / "hardware-default-driver-delivery", root / name)
        path = folder / "manifest.json"
        manifest = json.loads(path.read_text(encoding="utf-8"))
        target = "hardware.driver-slot"
        manifest["requires"].append("hardware-driver-slot-v1")
        manifest["behaviors"]["placement"] = dict(base_manifest["behaviors"][target], script="scripts/slot.lua")
        if name == "hardware-selected-driver-slot":
            manifest["requires"].extend(["hardware-driver-placement-v1", "hardware-slot-select-v1"])
            script = folder / manifest["behaviors"]["delivery"]["script"]
            source = script.read_text(encoding="utf-8")
            driver = "host.default_security_driver()"
            assert source.count(driver) == 1
            script.write_text(source.replace(driver, driver + '\n        host.select_driver_placement("org.example.flow:placement", true)'),
                              encoding="utf-8")
        else:
            manifest["replacements"][f"hacker-elite:{target}"] = "placement"
        write_json(path, manifest)
        (folder / "scripts/slot.lua").write_text(
            f"return {{select = function(size, layout) {choice} end}}\n", encoding="utf-8")
    for name, selected_index in (("replacement-spare", 2), ("replacement-invalid", 3)):
        folder = root / name
        shutil.copytree(root / "hardware-default-driver-delivery", folder)
        path = folder / "manifest.json"
        manifest = json.loads(path.read_text())
        target = "gateway.replacement-definition"
        manifest["requires"].append("gateway-replacement-select-v1")
        manifest["behaviors"]["replacement"] = dict(base_manifest["behaviors"][target], script="scripts/replacement.lua")
        manifest["replacements"]["hacker-elite:" + target] = "replacement"
        write_json(path, manifest)
        (folder / "scripts/replacement.lua").write_text(f"""
return {{select = function(preferred)
    assert(preferred == "Gateway ALPHA       ")
    assert(host.definition_count() == 2)
    assert(host.definition_name(2) == "Gateway SPARE       ")
    return {selected_index}
end}}
""", encoding="utf-8")
    (invalid_identity / "scripts/identity.lua").write_text(
        'return {name = function() return "Pack Device" end}', encoding="utf-8")
    device_script = behavior_script(base, "gateway.devices").read_text()
    behavior_script(custom, "devices").write_text(
        device_script.replace("return 1", "return 2")
        .replace(", 60, 1, 24", ", 80, 1, 24")
        .replace("elapsed > 10", "elapsed > 12")
    )
    faith = behavior_script(base, "tasks.faith").read_text()
    behavior_script(custom, "faith").write_text(faith.replace("version < revelation_version", "version + 0.5 < revelation_version"))

    behavior_script(custom, "faith-target").write_text("""
return {select = function(_, count)
    local newest = 0
    local highest = 0
    for slot = 1, count do
        local version = host.revelation_version(slot)
        if version >= highest then
            highest = version
            newest = slot
        end
    end
    return newest
end}
""", encoding="utf-8")

    release_clock = behavior_script(base, "tasks.revelation-clock").read_text()
    behavior_script(custom, "release-clock").write_text(release_clock.replace("return elapsed", "return elapsed + 1"))


if __name__ == "__main__":
    binary, data, base = (Path(arg).resolve() for arg in sys.argv[1:4])
    font = Path(__file__).resolve().parent / "fixtures/calendar-fallback.ttf"
    with tempfile.TemporaryDirectory(prefix="he hardware market ") as directory:
        root = Path(directory)
        fixture(root, base)
        subprocess.run([binary, root, data, base, font], cwd=root, check=True, timeout=120)
