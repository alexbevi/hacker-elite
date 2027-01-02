# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the authenticated catalogue using disposable profiles and authored images."""

from pathlib import Path
import copy
import json
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def variants(root, base):
    model = json.loads((base / "manifest.json").read_text())

    def copy_notice_module(folder, manifest):
        name = "gateway_exchange_notices"
        path = "scripts/gateway_exchange_notices.lua"
        shutil.copyfile(base / model["behavior_modules"][name]["script"], folder / path)
        manifest["behavior_modules"] = {name: {"script": path}}

    for name, version in (("exchange-custom", 1), ("exchange-retry", 2), ("exchange-install-error", 1),
                          ("exchange-order-authored", 2), ("exchange-order-invalid", 2),
                          ("exchange-order-interrupted", 2),
                          ("exchange-install-incomplete", 2), ("exchange-install-notice-legacy", 2),
                          ("exchange-install-notice-silent", 2), ("exchange-install-notice-error", 2),
                          ("exchange-install-proximity", 2), ("exchange-install-proximity-invalid", 2)):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["requires"].append(f"gateway-exchange-v{version}")
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        declaration = dict(model["behaviors"]["gateway.exchange"])
        declaration["exports"] = {key: dict(value) for key, value in declaration["exports"].items()}
        declaration["script"] = "scripts/flow.lua"
        if version == 1:
            declaration.pop("imports")
            declaration["exports"].pop("deliver")
            install = 'error("Installation interrupted")' if name == "exchange-install-error" else "return nil"
            script = f"return {{order=function() return -2 end, install=function() {install} end}}"
        else:
            copy_notice_module(folder, manifest)
            declaration["exports"]["deliver"].pop("optional")
            script = behavior_script(base, "gateway.exchange").read_text()
            if name in ("exchange-order-invalid", "exchange-order-interrupted"):
                manifest["requires"].append("gateway-order-effects-v1")
            else:
                script = script.replace('    charge_and_queue(deadline)\n    host.order_notice', '    host.order_notice')
            if name == "exchange-order-interrupted":
                script = script.replace("    return deadline", '    error("Gateway confirmation interrupted")')
            install_steps = []
            if name.startswith("exchange-install-"):
                manifest["requires"].append("gateway-install-effects-v1")
                install_steps.append("    host.prepare_gateway_removal_notice()")
                if name.startswith("exchange-install-proximity"):
                    manifest["requires"].extend(["gateway-install-proximity-v1", "gateway-install-notice-v1"])
                    install_steps.append("    assert(host.gateway_proximity_known())")
                    addition = 7 if name == "exchange-install-proximity" else 0x80000000
                    install_steps.extend([
                        f"    host.complete_gateway_install_with_proximity(host.gateway_proximity() + {addition})",
                        "    host.send_gateway_removal_notice()",
                    ])
                elif name != "exchange-install-incomplete":
                    install_steps.append("    host.complete_gateway_install()")
            if name in ("exchange-install-notice-silent", "exchange-install-notice-error"):
                manifest["requires"].append("gateway-install-notice-v1")
            if name == "exchange-install-notice-error":
                install_steps.extend(["    host.send_gateway_removal_notice()", '    error("Removal notice interrupted")'])
            install_steps.append("    return nil")
            install = "    return finish_install(false, prepare_removal_notice, host.complete_gateway_install_with_proximity, 0)"
            assert script.count(install) == 1
            script = script.replace(install, "\n".join(install_steps))
            if name == "exchange-retry":
                script = script.replace(
                    "local function deliver()\n    return true",
                    "local function deliver(date, deadline)\n    return date > deadline + 1",
                )
                script = "\n".join(line for line in script.splitlines() if "host.order_notice(" not in line) + "\n"
            else:
                manifest["requires"].append("gateway-order-notice-v1")
                catalog = folder / "locales/en.json"
                entries = json.loads(catalog.read_text())
                entries["messages"]["exchange.ordered.subject"] = message("Your gateway purchase is confirmed")
                write_json(catalog, entries)
                if name in ("exchange-order-authored", "exchange-order-invalid"):
                    owner = "org.example.flow" if name == "exchange-order-authored" else "undeclared"
                    script = script.replace('host.order_notice(notices.recipe("ordered"))',
                        f'host.order_notice("hacker-elite:gateway.exchange.sender", "{owner}:exchange.ordered.subject", '
                        '"hacker-elite:gateway.exchange.ordered.body")')
        manifest["behaviors"] = {"exchange": declaration}
        manifest["replacements"] = {"hacker-elite:gateway.exchange": "exchange"}
        write_json(folder / "manifest.json", manifest)
        (folder / declaration["script"]).write_text(script)
    for name, composer in (("exchange-install-removal-rule", "org.example.flow:removals"),
                           ("exchange-install-removal-foreign", "foreign:removals")):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].extend(["optional-exports-v1", "gateway-exchange-v1", "gateway-exchange-v2",
                                     "gateway-install-effects-v1", "gateway-install-proximity-v1",
                                     "gateway-install-notice-v1", "gateway-install-removal-rule-v1",
                                     "gateway-removal-notice-v1"])
        copy_notice_module(folder, manifest)
        manifest["behaviors"] = {
            "exchange": dict(model["behaviors"]["gateway.exchange"], script="scripts/flow.lua"),
            "removals": {
                "script": "scripts/removals.lua", "state_schema": None,
                "exports": {"compose_notice": {"function": "compose_notice", "arguments": ["integer"], "result": "nil"}},
            },
        }
        manifest["replacements"] = {"hacker-elite:gateway.exchange": "exchange"}
        write_json(folder / "manifest.json", manifest)
        source = behavior_script(base, "gateway.exchange").read_text()
        selected = '"gateway.exchange-removals"'
        assert source.count(selected) == 1
        (folder / "scripts/flow.lua").write_text(source.replace(selected, f'"{composer}"'), encoding="utf-8")
        (folder / "scripts/removals.lua").write_text('''
local function compose_notice(count)
    local kinds = {}
    for index = 1, count do kinds[index] = host.item_kind(index) end
    local key = "hacker-elite:gateway.exchange."
    host.removal_notice(key .. "sender", key .. "removed.subject", key .. "removed.body", table.concat(kinds, ","))
    return nil
end
return {compose_notice = compose_notice}
''', encoding="utf-8")
    folder = shutil.copytree(root / "exchange-order-authored", root / "exchange-legacy-order-interrupted")
    path = folder / "manifest.json"
    manifest = json.loads(path.read_text())
    target = "gateway.order-legacy-effects"
    declaration = dict(model["behaviors"][target], script="scripts/order.lua")
    declaration.pop("imports")
    manifest["requires"].append("gateway-order-legacy-v1")
    manifest["behaviors"]["completion"] = declaration
    manifest["replacements"][f"hacker-elite:{target}"] = "completion"
    write_json(path, manifest)
    (folder / declaration["script"]).write_text(
        """return {finish_order = function(deadline)
    host.charge_gateway()
    host.queue_gateway_exchange(deadline)
    host.send_gateway_order_notice()
    error("Legacy gateway confirmation interrupted")
end}""", encoding="utf-8"
    )
    for name, steps in (
        ("exchange-legacy-install-incomplete", "host.prepare_gateway_removal_notice()"),
        ("exchange-legacy-install-late-error",
         'host.prepare_gateway_removal_notice(); host.complete_gateway_install(); '
         'host.send_gateway_removal_notice(); error("Legacy install interrupted")'),
    ):
        folder = shutil.copytree(root / "exchange-retry", root / name)
        path = folder / "manifest.json"
        manifest = json.loads(path.read_text())
        target = "gateway.install-legacy-effects"
        declaration = dict(model["behaviors"][target], script="scripts/install.lua")
        declaration.pop("imports")
        manifest["requires"].append("gateway-install-legacy-v1")
        manifest["behaviors"]["completion"] = declaration
        manifest["replacements"][f"hacker-elite:{target}"] = "completion"
        write_json(path, manifest)
        (folder / declaration["script"]).write_text(
            f"return {{finish_install = function(completed) assert(not completed); {steps}\nreturn nil end}}",
            encoding="utf-8"
        )
    for name, body in {
        "gateway-restore-invalid": 'return "exchange"',
        "gateway-restore-recover": 'assert(restored and ready and destroyed); return "recover"',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("gateway-restore-v1")
        rule = "gateway.restore"
        manifest["behaviors"] = {"restore": dict(model["behaviors"][rule], script="scripts/flow.lua")}
        manifest["replacements"] = {f"hacker-elite:{rule}": "restore"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(
            f"return {{restore = function(restored, ready, destroyed) {body} end}}", encoding="utf-8")
    removal_rule = "gateway.exchange-removals"
    authored_removals = """function(count)
        assert(count == 6)
        host.removal_notice("hacker-elite:gateway.exchange.sender", "org.example.flow:exchange.removed.subject",
            "hacker-elite:gateway.exchange.removed.body", host.item_label(1, "hacker-elite:gateway.exchange.removed.cpu"))
        return nil
    end"""
    for name, compose in {
        "exchange-removals-reverse": """function(count)
            local labels = {}
            for index = count, 1, -1 do
                local kind = host.item_kind(index)
                local key = ""
                if kind ~= "security" then
                    key = "hacker-elite:gateway.exchange.removed." .. kind
                end
                labels[#labels + 1] = host.item_label(index, key)
            end
            return table.concat(labels, " / ")
        end""",
        "exchange-removals-invalid": 'function(count) return host.item_label(count + 1, "") end',
        "exchange-removals-empty": 'function(count) assert(count == 6); return "" end',
        "exchange-removals-authored": authored_removals,
        "exchange-removals-foreign": authored_removals.replace("org.example.flow:", "undeclared:"),
        "exchange-removals-silent": "function(count) assert(count == 6); return nil end",
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("gateway-exchange-v1")
        authored = name in ("exchange-removals-authored", "exchange-removals-foreign", "exchange-removals-silent")
        if authored:
            manifest["requires"].append("gateway-removal-notice-v1")
            catalog = folder / "locales/en.json"
            entries = json.loads(catalog.read_text())
            entries["messages"]["exchange.removed.subject"] = message("Hardware removed from your previous gateway")
            write_json(catalog, entries)
        declaration = dict(model["behaviors"][removal_rule], script="scripts/flow.lua")
        declaration.pop("imports")
        export = "compose_notice" if authored else "compose"
        signature = dict(declaration["exports"][export])
        signature.pop("optional")
        declaration["exports"] = {export: signature}
        manifest["behaviors"] = {"removals": declaration}
        manifest["replacements"] = {f"hacker-elite:{removal_rule}": "removals"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(f"return {{{export} = {compose}}}", encoding="utf-8")
    for name, decision in (
        ("removal-admission-silent", "return false"),
        ("removal-admission-error", 'error("Removal admission failed")'),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example." + name
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("gateway-removal-admission-v1")
        target = "gateway.exchange-removal-admission"
        declaration = dict(model["behaviors"][target], script="scripts/flow.lua")
        declaration.pop("imports")
        manifest["behaviors"] = {"admission": declaration}
        manifest["replacements"] = {"hacker-elite:" + target: "admission"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(f"""
return {{admits_removal = function(items)
    assert(items ~= "")
    {decision}
end}}
""", encoding="utf-8")
    authored_delivery = (
        'host.deliver_gateway_exchange(host.exchange_definition(), "hacker-elite:gateway.exchange.sender", '
        '"org.example.flow:exchange.ready.subject", "hacker-elite:gateway.exchange.ready.body")'
    )
    deliver = "host.deliver_gateway_exchange(host.exchange_definition())"
    for name, body in {
        "exchange-handler-legacy": "host.apply()",
        "exchange-handler-observe": "assert(host.exchange_cpu_limit() == 3 and host.exchange_memory_limit() == 40 "
                                    "and host.exchange_security_limit() == 2 and host.exchange_value() == 19000); " + deliver,
        "exchange-handler-mismatch": 'host.deliver_gateway_exchange(host.exchange_definition() .. " different")',
        "exchange-handler-recur": deliver + "; host.reschedule(deadline + 60)",
        "exchange-handler-incomplete": "",
        "exchange-handler-missing-ready-notice": "host.stage_gateway_exchange(host.exchange_definition())",
        "exchange-handler-error": deliver + '; error("Ready interrupted")',
        "exchange-handler-authored": authored_delivery,
        "exchange-handler-foreign": authored_delivery.replace("org.example.flow:", "undeclared:"),
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        if name == "exchange-handler-missing-ready-notice":
            manifest["requires"].extend(["gateway-ready-notice-v1", "gateway-ready-effects-v1"])
        if name in ("exchange-handler-authored", "exchange-handler-foreign"):
            manifest["requires"].append("gateway-ready-notice-v1")
            catalog = folder / "locales/en.json"
            entries = json.loads(catalog.read_text())
            entries["messages"]["exchange.ready.subject"] = message("Your gateway is ready to exchange")
            write_json(catalog, entries)
        event = "events.gateway-exchange"
        declaration = dict(model["behaviors"][event], script="scripts/flow.lua")
        declaration.pop("one_shot", None)
        declaration.pop("event_effect", None)
        declaration.pop("imports")
        manifest["behaviors"] = {"event": declaration}
        manifest["replacements"] = {f"hacker-elite:{event}": "event"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(
            'return {accepts=function(payload) return #payload > 0 end,'
            f'dispatch=function(_, deadline)\n{body}\nreturn nil end}}', encoding="utf-8")
    missing_notice = root / "exchange-handler-missing-legacy-recipe"
    shutil.copytree(root / "exchange-handler-legacy", missing_notice)
    manifest_path = missing_notice / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    manifest["requires"].append("gateway-legacy-notice-v1")
    rule = "gateway.exchange-legacy-notice"
    declaration = dict(model["behaviors"][rule], script="scripts/missing.lua")
    declaration.pop("imports")
    manifest["behaviors"]["missing"] = declaration
    manifest["replacements"][f"hacker-elite:{rule}"] = "missing"
    write_json(manifest_path, manifest)
    (missing_notice / declaration["script"]).write_text(
        "return {describe = function() return nil end}", encoding="utf-8")
    for name, body in {
        "exchange-legacy-flow-no-notice": "host.stage_gateway_exchange()",
        "exchange-legacy-flow-early-notice": "host.send_legacy_gateway_ready_notice()",
        "exchange-legacy-flow-late-error": (
            'host.stage_gateway_exchange(); host.send_legacy_gateway_ready_notice(); error("Ready interrupted")'
        ),
    }.items():
        folder = shutil.copytree(root / "exchange-handler-legacy", root / name)
        manifest_path = folder / "manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        target = "gateway.delivery-legacy-effects"
        declaration = dict(model["behaviors"][target], script="scripts/effects.lua")
        declaration.pop("imports")
        manifest["requires"].append("legacy-gateway-ready-effects-v1")
        manifest["behaviors"]["effects"] = declaration
        manifest["replacements"][f"hacker-elite:{target}"] = "effects"
        (folder / declaration["script"]).write_text(
            f'return {{run=function(authored) assert(not authored); {body}; return nil end}}', encoding="utf-8")
        write_json(manifest_path, manifest)
    legacy_delivery = {
        "exchange-compat-apply": "host.apply()",
        "exchange-compat-immediate": deliver,
        "exchange-compat-authored": 'host.deliver_gateway_exchange(host.exchange_definition(), notices.recipe("ready"))',
        "exchange-compat-staged": 'host.stage_gateway_exchange(host.exchange_definition()); host.send_gateway_ready_notice(notices.recipe("ready"))',
        "exchange-compat-policy-sender": deliver,
        "exchange-compat-invalid-policy-sender": deliver,
    }
    for name, rule in {
        "exchange-selected-delivery": "org.example.flow:delivery",
        "exchange-custom-sender": "org.example.flow:delivery",
        "exchange-invalid-sender": "org.example.flow:delivery",
        "exchange-policy-sender": "org.example.flow:delivery",
        "exchange-selected-sender": "org.example.flow:delivery",
        "exchange-foreign-sender": "org.example.flow:delivery",
        "exchange-foreign-delivery": "unrelated:delivery",
        "exchange-invalid-delivery": "org.example.flow:event",
        **dict.fromkeys(legacy_delivery, "org.example.flow:delivery"),
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        compatibility = name in legacy_delivery
        staged = name == "exchange-compat-staged"
        authored = not compatibility or staged or name == "exchange-compat-authored"
        manifest["requires"].extend(["world-event-handlers-v1", "gateway-delivery-v1"])
        if authored:
            manifest["requires"].append("gateway-ready-notice-v1")
            copy_notice_module(folder, manifest)
        if staged or not compatibility:
            manifest["requires"].append("gateway-ready-effects-v1")
        if not compatibility:
            manifest["requires"].extend(["gateway-ready-sender-v1", "gateway-exchange-sender-v1"])
        manifest["requires"].append("gateway-delivery-selector-v1" if compatibility else "pack-gateway-delivery-rule-v1")
        event = "events.gateway-exchange"
        declaration = dict(model["behaviors"][event], script="scripts/flow.lua")
        declaration.pop("event_effect", None)
        if not authored:
            declaration.pop("imports")
        manifest["behaviors"] = {
            "event": declaration,
            "delivery": {
                "script": "scripts/delivery.lua",
                "state_schema": None,
                "exports": dict(deliver={"function": "deliver", "arguments": ["integer", "integer"], "result": "boolean"}),
            },
        }
        manifest["replacements"] = {f"hacker-elite:{event}": "event"}
        if name == "exchange-selected-delivery":
            manifest["behaviors"]["events.copied-exchange"] = dict(declaration, event_effect="gateway-exchange")
        if compatibility:
            selector = "gateway.delivery-compatibility"
            manifest["behaviors"]["selector"] = dict(model["behaviors"][selector], script="scripts/select.lua")
            manifest["replacements"][f"hacker-elite:{selector}"] = "selector"
            (folder / "scripts/select.lua").write_text(
                f'return {{select=function() host.bind({json.dumps(rule)}); return nil end}}', encoding="utf-8")
            imports = "local notices = (...).gateway_exchange_notices\n" if authored else ""
            source = imports + ('return {accepts=function(payload) return #payload > 0 end,'
                                f'dispatch=function() {legacy_delivery[name]}; return nil end}}')
        else:
            sender = {
                "exchange-custom-sender": '"Gateway Service"',
                "exchange-invalid-sender": '"PLAYER"',
                "exchange-policy-sender": "host.gateway_exchange_sender()",
                "exchange-selected-sender": 'host.select_gateway_ready_sender("org.example.flow:sender")',
                "exchange-foreign-sender": 'host.select_gateway_ready_sender("unrelated:sender")',
            }.get(name, 'host.select_gateway_ready_sender("gateway.exchange-sender")')
            source = f"""
local notices = (...).gateway_exchange_notices
return {{
    accepts = function(payload) return #payload > 0 end,
    dispatch = function()
        notices.ready(function()
            host.select_gateway_delivery({json.dumps(rule)})
        end, function()
            host.send_gateway_ready_notice({sender}, notices.recipe("ready"))
        end)
        return nil
    end,
}}
"""
        if name in ("exchange-policy-sender", "exchange-selected-sender", "exchange-compat-policy-sender",
                    "exchange-compat-invalid-policy-sender"):
            target = "gateway.exchange-sender"
            if compatibility:
                manifest["requires"].append("gateway-exchange-sender-v1")
            manifest["behaviors"]["sender"] = dict(model["behaviors"][target], script="scripts/sender.lua")
            if name != "exchange-selected-sender":
                manifest["replacements"][f"hacker-elite:{target}"] = "sender"
            identity = "PLAYER" if name == "exchange-compat-invalid-policy-sender" else "Gateway Service"
            (folder / "scripts/sender.lua").write_text(
                f"return {{sender = function() return {json.dumps(identity)} end}}", encoding="utf-8")
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")
        (folder / "scripts/delivery.lua").write_text(
            "return {deliver = function(date, deadline) return date > deadline + 1 end}", encoding="utf-8")
    for name, entries in {
        "translated": {"gateway.catalogue.ui.close.label": message("Retour é")},
        "bad-entry": {"gateway.catalogue.ui.title": message("\U0010ffff")},
        "bad-details": {
            "gateway.catalogue.definition.trinity.description": message("\U0010ffff")
        },
    }.items():
        manifest, _ = translation_fixture(
            root / name,
            namespace="hacker-elite",
            locale="en",
            messages=entries,
            replaces=list(entries),
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(root / name / "manifest.json", manifest)
    for name in ("single", "empty", "scroll", "rule-error", "dynamic-custom"):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.gateway-page"
        manifest["requires"].append("gateway-catalogue-v1")
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        declaration = json.loads((base / "manifest.json").read_text())["behaviors"][
            "gateway.catalogue"
        ]
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"gateway": declaration}
        manifest["replacements"] = {"hacker-elite:gateway.catalogue": "gateway"}
        write_json(folder / "manifest.json", manifest)
        script = behavior_script(base, "gateway.catalogue").read_text()
        if name == "rule-error":
            start = script.index("  quote = function(")
            script = (
                script[:start]
                + '  quote = function() error("catalogue quote failed") end,\n}\n'
            )
        elif name == "dynamic-custom":
            script = """
return {
  catalogue = function()
    for i = 1, host.count() do
      if host.value(i, "dynamic") == 1 then
        host.offer(i, "", "")
      end
    end
    return nil
  end,
  quote = function(candidate, current)
    if host.value(current, "cost") == 19000 then
      assert(current == host.count() and current ~= candidate)
      assert(host.name(current) == host.name(candidate))
      assert(host.value(current, "dynamic") == 1 and host.value(candidate, "cost") == 29000)
      return host.value(current, "bandwidth")
    end
    return 17
  end,
}
"""
        elif name == "scroll":
            script = script.replace(
                'assert(text[name], "Gateway definition needs a content text mapping")',
                '(text[name] or "alpha")',
            )
        else:
            offer = (
                'host.offer(1,"hacker-elite:gateway.catalogue.definition.alpha.name",'
                '"hacker-elite:gateway.catalogue.definition.alpha.description")'
                if name == "single"
                else ""
            )
            script = (
                "return {catalogue=function() "
                + offer
                + "; return nil end,quote=function() return 0 end}"
            )
        (folder / declaration["script"]).write_text(script)


def resources(root, ledger, extra=0):
    definitions = list(ledger["definitions"])
    if extra:
        for i in range(10, 10 + extra):
            definitions.append(
                dict(
                    definitions[0],
                    source_index=i,
                    name=f"Authored extra {i}",
                    cost=200000 + i,
                )
            )
    lines = ["Authored coordinate fixture", f"numgateways {len(definitions)}"]
    for d in definitions:
        lines += [
            d["name"],
            f"{d['cost']} {d['max_cpus']} {d['memory_slots']} {d['max_upgrades']} "
            f"{d['max_security']} {d['bandwidth']} {d['width']} {d['height']} Fixture description",
        ]
        for label, count in (
            ("cpu", d["max_cpus"]),
            ("mem", d["memory_slots"]),
            ("upg", d["max_upgrades"]),
            ("sec", d["max_security"]),
            ("modem", 1),
            ("power", 1),
        ):
            if count:
                lines.append(label + " " + " ".join("1 2" for _ in range(count)))
    (root / "data/gatewaydefs.txt").write_text("\n".join(lines) + "\n")
    folder = root / "graphics/gateway"
    folder.mkdir(exist_ok=True)
    for i in range(len(definitions)):
        if i == 9:
            # Transparent excess pixels expose accidental scaling or alpha blending.
            pixels = b"".join(
                bytes([130, 80, 120, 0] if x < 200 and y < 140 else [0, 255, 0, 0])
                for y in range(160)
                for x in range(220)
            )
            image = tiff(220, 160, 4, pixels)
        else:
            image = tiff(200, 140, 3, bytes([40 + i * 10, 80, 120]) * 200 * 140)
        (folder / f"gateway_t{i}.tif").write_bytes(image)


def dynamic_resources(root, base, ledger):
    fixtures(root, base)
    resources(root, ledger)
    folder = root / "data/gateways"
    folder.mkdir()
    record = (
        b"Authored Gateway \xe9  \n19000 3 5 0 2 12 200 140 Authored gateway description.\n"
        b"cpu 1 2 3 4 5 6\nmem 1 2 3 4 5 6 7 8 9 10\nsec 1 2 3 4\n"
        b"modem 1 2\npower 3 4\n"
    )
    (folder / "custom.extra.txt").write_bytes(record)
    (folder / "broken.txt").write_bytes(b"Broken")
    (folder / "duplicate.txt").write_bytes(record.replace(b"Authored Gateway \xe9  ", ledger["definitions"][0]["name"].encode()))
    graphics = root / "graphics/gateway"
    (graphics / "custom_t.tif").write_bytes(tiff(200, 140, 3, bytes([17, 64, 134]) * 200 * 140))
    (graphics / "custom.tif").write_bytes(tiff(200, 140, 3, bytes([43, 85, 147]) * 200 * 140))


def thumbnail_reloads(root, pack, original):
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/gateway_catalogue_artwork.lua",
                    root / "gateway_catalogue_artwork.lua")
    write_json(pack / "thumbnail-original.json", original)
    for name, stem in (("replacement", "alternate-preview"), ("invalid", "../alternate-preview")):
        script = f"thumbnail-{name}.lua"
        (pack / script).write_text(f'''return {{select = function(key, selected)
  if key == "source:1" then
    assert(host.image_index("source", 1) == 0)
    return "gateway_t0"
  end
  assert(key == "offer:" .. selected and host.artwork_stem("offer", selected) == "")
  return "{stem}"
end}}
''', encoding="utf-8")
        manifest = copy.deepcopy(original)
        manifest["views"]["thumbnail-artwork"] = {
            "script": script, "replaces": "hacker-elite:gateway-thumbnail-artwork",
        }
        write_json(pack / f"thumbnail-{name}.json", manifest)
    artwork = root / "graphics/gateway/alternate-preview.tif"
    artwork.write_bytes(tiff(200, 140, 3, bytes([155, 35, 89]) * 200 * 140))


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    examples = (
        Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve()
        if "--rule-packs" in sys.argv
        else repository / "tests/fixtures/rule-packs"
    )
    retail = []
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        retail = [sys.argv[i + 1], str(Path(sys.argv[i + 2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite gateway page ") as directory:
        root = Path(directory)
        variants(root, base)
        if not retail:
            shutil.copyfile(repository / "tests/lua/scenarios/gateway_exchange_delivery.lua",
                            root / "gateway_exchange_delivery.lua")
            exchange = root / "exchange"
            shutil.copytree(repository / "tests/fixtures/view-packs/exchange", exchange)
            manifest = exchange / "manifest.json"
            shutil.copyfile(manifest, root / "replacement.json")
            invalid = json.loads(manifest.read_text())
            invalid["views"]["exchange"]["script"] = "src/ui/screens/bad_selection.lua"
            screens = exchange / "src/ui/screens"
            source = (screens / "exchange.lua").read_text()
            selection = 'host.command("select-initial", "2")'
            assert source.count(selection) == 1
            (screens / "bad_selection.lua").write_text(source.replace(
                selection, 'host.command("select-initial", tostring(count + 1))'))
            write_json(root / "bad-selection.json", invalid)
            original = json.loads(manifest.read_text())
            del original["views"]["exchange"]["replaces"]
            write_json(manifest, original)
            shutil.copyfile(manifest, root / "original.json")
            fixtures(root, base)
            ledger = json.loads(
                (repository / "tests/fixtures/gateway-catalogue.json").read_text()
            )
            resources(root, ledger)
            thumbnail_reloads(root, exchange, original)
            for name, extra in (("scroll", 2), ("short", 1)):
                folder = root / (name + "-resources")
                folder.mkdir()
                fixtures(folder, base)
                resources(folder, ledger, extra)
            missing = root / "missing-resources"
            missing.mkdir()
            fixtures(missing, base)
            resources(missing, {"definitions": list(reversed(ledger["definitions"]))})
            (missing / "graphics/gateway/gateway_t0.tif").unlink()
            dynamic_root = root / "dynamic-resources"
            dynamic_root.mkdir()
            dynamic_resources(dynamic_root, base, ledger)
            for name, width, height in (
                ("userid", 220, 120),
                ("proceed", 80, 15),
                ("proceed_h", 80, 15),
                ("proceed_c", 80, 15),
            ):
                for target in (root, *root.glob("*-resources")):
                    (target / f"graphics/{name}.tif").write_bytes(
                        tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
                    )
        result = subprocess.run(
            [
                str(binary),
                directory,
                str(data),
                str(base),
                str(repository / "tests/fixtures/calendar-fallback.ttf"),
                str(examples),
                *retail,
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=240,
            check=False,
        )
        assert "gateway-page-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if "--capture" in sys.argv and (root / "gateway-catalogue.bmp").exists():
            shutil.copy2(
                root / "gateway-catalogue.bmp",
                sys.argv[sys.argv.index("--capture") + 1],
            )
        if result.returncode:
            raise RuntimeError(result.stderr)
