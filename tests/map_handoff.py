# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise map mode publication with authored resources and selected providers."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from expanded_map import fixtures as map_fixtures


def fixtures(root, base):
    map_fixtures(root, base)
    target = root / "map-handoff-expanded-invalid"
    target.mkdir()
    manifest, _, _ = catalog_fixture(target)
    key = "map.expanded.save.label"
    manifest.update({
        "id": "org.example.handoff-text", "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None, "catalogs": {}, "dependencies": {"hacker-elite": "0.1.0"},
        "translations": [{"namespace": "hacker-elite", "locale": "en", "path": "locales/en.json", "replaces": [key]}],
    })
    write_json(target / "manifest.json", manifest)
    write_json(target / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {key: message("\U0010ffff")}})


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite map handoff ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        tests = Path(__file__).parent.resolve()
        shutil.copyfile(tests / "lua/scenarios/expanded_map.lua", root / "expanded_map.lua")
        shutil.copytree(tests / "fixtures/view-packs/alternate-map", root / "map-handoff-alternate")
        pack = shutil.copytree(tests / "fixtures/view-packs/alternate-map", root / "map-reload")
        replacement = json.loads((pack / "manifest.json").read_text())
        del replacement["views"]["alternate-map"]["replaces"]
        original = copy.deepcopy(replacement)
        del original["views"]["expanded"]["replaces"]
        widgets = Path(base) / "src/ui/widgets"
        locations = (widgets / "map_locations.lua").read_text(encoding="utf-8")
        combined = "host.mail_link(index) or host.mission_link(index)"
        remote_action = '"address", action, id)'
        local_action = '"", "", localhost_id)'
        local_id = 'local localhost_id = "worldmap 127.0.0.1"'
        saved_id = '"worldmap " .. host.address(i)'
        temporary_id = '"worldmaptempcon " .. temporary_count'
        for target in (combined, remote_action, local_action, local_id, saved_id, temporary_id):
            assert locations.count(target) == 1
        renamed_markers = (locations.replace(local_id, 'local localhost_id = "atlas-anchor"')
                           .replace(saved_id, '"contact:" .. host.address(i)')
                           .replace(temporary_id, '"hop:" .. host.address(i)'))
        shutil.copyfile(widgets / "map_controls.lua", pack / "bundled_map_controls.lua")
        shutil.copyfile(widgets / "expanded_map.lua", pack / "bundled_expanded_map.lua")
        for name, source in (
            ("mission-emphasis", locations.replace(combined, "host.mission_link(index)")),
            ("legacy-emphasis", locations.replace(combined, "host.referenced(index)")),
            ("marker-actions", locations.replace(remote_action, '"address", visible and "save" or "", id)')
             .replace(local_action, '"", "zoom-in", localhost_id)')),
            ("bad-marker-action", locations.replace(remote_action, '"address", string.rep("x", 129), id)')),
            ("renamed-markers", renamed_markers),
            ("duplicate-marker-id", locations.replace(remote_action, '"address", action, "duplicate")')),
            ("occupied-marker-id", locations.replace(saved_id, '"worldmap_largemap"')),
        ):
            manifest = copy.deepcopy(original)
            module = f"{name}.lua"
            manifest["view_modules"].update({
                "map_controls": {"script": "bundled_map_controls.lua"},
                "map_locations": {"script": module},
            })
            manifest["views"]["expanded"] = {
                "script": "bundled_expanded_map.lua", "imports": ["map_controls", "map_locations"],
                "replaces": "hacker-elite:expanded-map",
            }
            (pack / module).write_text(source, encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, result in (("poll-paused", 'elapsed >= interval and "due" or false'),
                             ("poll-invalid", '"invalid"')):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["account-poll"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-account-poll",
            }
            (pack / script).write_text(f"""
return {{ready = function(speed, elapsed, interval)
  assert(speed == 0 and elapsed >= 1900 and interval == 5000, "Changed map poll deadline")
  return {result}
end}}
""", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, body in (
            ("select-account-level", """
  assert(count == 2 and host.level(1) == 0 and host.level(2) == 1)
  return 2
"""),
            ("bad-account-level", "return count + 1"),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["account-level"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-account-level",
            }
            (pack / script).write_text(
                f"return {{select = function(count) {body} end}}\n",
                encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, result in (("motion", "not running and has_pointer and 2 or 0"), ("bad-motion", "2")):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["motion"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-motion",
            }
            (pack / script).write_text(
                f"return {{select = function(running, has_pointer) return {result} end}}\n", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, inset in (("inset-surface", 40), ("bad-surface-clip", -1)):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["surface"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-surface",
            }
            (pack / script).write_text(f"""
return {{compose = function(w, h)
  host.image_clip({inset}, 24, w - 80, h - 48)
  host.border(40, 24, w - 80, h - 48, 0xff00aa)
  return nil
end}}
""", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, world_width, zoom_min, zoom_max in (
            ("limited-camera", 640, "1.5", "2.0"),
            ("camera-too-small", 150, "1.5", "2.0"),
            ("camera-too-large", 640, "1.5", "10.0"),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["camera"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-camera",
            }
            (pack / script).write_text(
                f"return {{compose = function() host.camera({world_width}, 350, {zoom_min}, {zoom_max}) return nil end}}\n",
                encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, body in (
            ("reverse-pan", "if elapsed > 20 and x >= w - 1 then host.scroll(-0.01, 0.0) end"),
            ("bad-pan", "host.scroll(2.0, 0.0)"),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["edge-pan"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-edge-pan",
            }
            (pack / script).write_text(
                f"return {{select = function(x, _, w, _, elapsed) {body} return nil end}}\n", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, body in (("reverse-markers", "for i = count, 1, -1 do host.include(i) end"),
                           ("bad-markers", "host.include(1) host.include(1)")):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["marker-order"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-marker-order",
            }
            (pack / script).write_text(
                f'return {{select = function(count) {body} return "ordered" end}}\n', encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, body in (
            ("reverse-load", 'assert(action == "load") host.keep(1) for i = count, 2, -1 do host.keep(i) end'),
            ("bad-route-edit", 'assert(action == "remove") host.keep(1) host.keep(1)'),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["route-edit"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-route-edit",
            }
            (pack / script).write_text(
                f'return {{plan = function(action, count) {body} return "route" end}}\n', encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, source in (
            ("map-zoom", 'return {select = function(action) if action == "zoom-in" then return 1 end return nil end}'),
            ("missing-zoom", 'return {select = false}'),
            ("bad-zoom", 'return {select = function() return "invalid" end}'),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["zoom"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-zoom",
            }
            (pack / script).write_text(source + "\n", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        common_failure_phases = ("action", "route-drawing", "update")
        write_json(pack / "failure-en.json", {
            "format_version": 1, "locale": "en", "messages": {
                "test.map-action": message("Map action rejected"),
                "test.compact-action": message("Compact map action rejected"),
            },
        })

        def write_feedback(name, base_manifest, mode, phases, title):
            manifest = copy.deepcopy(base_manifest)
            manifest.update({"default_locale": "en", "catalogs": {"en": "failure-en.json"}})
            script = f"{name}.lua"
            manifest["views"]["failure"] = {"script": script, "replaces": f"hacker-elite:{mode}-map-failure"}
            rows = []
            for phase in phases:
                key = f"alternate-map:{title}" if phase == "action" else "hacker-elite:ui.action.failed.title"
                rows.append(f'  host.feedback("{phase}", "{key}", "hacker-elite:ui.action.failed.body")')
            source = ["return {compose = function()", *rows, "  return nil", "end}"]
            (pack / script).write_text("\n".join(source) + "\n", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)

        bad_zoom = json.loads((pack / "bad-zoom.json").read_text(encoding="utf-8"))
        write_feedback("custom-failure", bad_zoom, "expanded", (*common_failure_phases, "hover", "request"),
                       "test.map-action")
        write_feedback("incomplete-failure", bad_zoom, "expanded", (*common_failure_phases, "hover"),
                       "test.map-action")
        for name, layers in (("surface-over-markers", "labels markers surface route details controls"),
                             ("duplicate-layer", "surface labels markers route details controls surface")):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["layers"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-layers",
            }
            names = ", ".join(json.dumps(layer) for layer in layers.split())
            (pack / script).write_text(
                f'return {{order = function() for _, layer in ipairs({{{names}}}) do host.layer(layer) end '
                'return nil end}\n', encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, paint in (
            ("custom-slider", 'assert(zoom == 2.5) host.rect(0, 0, width, 1, 0xff00aa)'),
            ("bad-slider", 'host.rect(zoom == 2.5 and 0 or -1, 0, width, 1, 0xff00aa)'),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["slider"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-slider",
            }
            (pack / script).write_text(
                f'return {{paint = function(_, width, _, zoom) {paint} return nil end}}\n', encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, place in (
            ("move-hover", 'assert(not placed) placed = true host.place(map_x + 10, map_y + 10)'),
            ("bad-hover", 'host.place(65536, map_y)'),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["hover"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-hover",
            }
            (pack / script).write_text(
                'local placed = false\n'
                f'return {{place = function(_, _, _, _, _, _, map_x, map_y) {place} return nil end}}\n',
                encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, decision in (
            ("edge-hover", "left >= 0 and top >= 0 and right >= 0 and bottom >= 0"),
            ("invalid-hover-visibility", "nil"),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["hover-visibility"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-hover-visibility",
            }
            (pack / script).write_text(
                f"return {{visible = function(left, top, right, bottom) return {decision} end}}",
                encoding="utf-8",
            )
            write_json(pack / f"{name}.json", manifest)
        for name, paint in (
            ("paint-hover", "host.gradient(i, 0x123456, 0x123456)"),
            ("bad-hover-paint", "host.border(i, 0, 0, host.width(i) + 2, 1, 0xffffff)"),
        ):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["hover-paint"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-hover-paint",
            }
            (pack / script).write_text(
                f'return {{paint = function(first, last) for i = first, last do {paint} end return nil end}}\n',
                encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        invalid = copy.deepcopy(replacement)
        script = Path(invalid["views"]["expanded"]["script"])
        invalid["views"]["expanded"]["script"] = script.with_name("rejected.lua").as_posix()
        expanded = pack / script
        source = expanded.read_text()
        duplicate = """      if not host.routed(i) then
        host.marker(i, true, 0, "", "", key .. "load.tooltip", "")
      end
"""
        assert source.count(duplicate) == 1
        source = source.replace(duplicate, "")
        expanded.write_text(source)
        marker_batch = "  if first then return locations(first, last) end"
        assert source.count(marker_batch) == 1
        (pack / invalid["views"]["expanded"]["script"]).write_text(
            source.replace(marker_batch, '  if first then error("Rejected marker batch") end'))
        observe_order = copy.deepcopy(replacement)
        order_script = script.with_name("observe_order.lua")
        observe_order["views"]["expanded"]["script"] = order_script.as_posix()
        begin = source.index("local function locations(")
        end = source.index("local function compose(", begin)
        (pack / order_script).write_text(source[:begin] + """
local function locations(first, last)
  for i = first, last do
    host.marker(i, not host.localhost(i), 0xffffff, "", "", key .. "load.tooltip", "")
  end
  return "form"
end

""" + source[end:], encoding="utf-8")
        write_json(pack / "observe-order.json", observe_order)
        reverse_order = copy.deepcopy(observe_order)
        reverse_order["views"]["order"] = {
            "script": "reverse_order.lua", "replaces": "hacker-elite:expanded-map-location-order",
        }
        (pack / "reverse_order.lua").write_text("""
return {select = function(route_count, link_count)
  local seen = {}
  local function add(address)
    if address ~= "" and not seen[address] then
      host.include(address)
      seen[address] = true
    end
  end
  for i = 1, route_count do add(host.route(i)) end
  for i = link_count, 1, -1 do add(host.link(i)) end
  return "ordered"
end}
""", encoding="utf-8")
        write_json(pack / "reverse-order.json", reverse_order)
        bad_order = copy.deepcopy(reverse_order)
        bad_order["views"]["order"]["script"] = "bad_order.lua"
        (pack / "bad_order.lua").write_text("""
return {select = function()
  host.include(host.route(1))
  host.include(host.route(1))
  return "ordered"
end}
""", encoding="utf-8")
        write_json(pack / "bad-order.json", bad_order)
        outline_markers = copy.deepcopy(observe_order)
        outline_script = order_script.with_name("outline_markers.lua")
        outline_markers["views"]["expanded"]["script"] = outline_script.as_posix()
        (pack / outline_script).write_text(
            (pack / order_script).read_text(encoding="utf-8").replace(
                '0xffffff, "", "", key', '0xffffff, host.localhost(i) and "" or "solid", "", key'),
            encoding="utf-8")
        write_json(pack / "outline-markers.json", outline_markers)
        for name, body in (
            ("move-outline", "host.point(0, h + 2) host.point(w - 1, h + 2) host.stroke(0xff00aa, false)"),
            ("bad-outline", "host.point(500, 0)"),
        ):
            manifest = copy.deepcopy(outline_markers)
            script = f"{name}.lua"
            manifest["views"]["outline"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-outline",
            }
            (pack / script).write_text(
                f'return {{compose = function(_, w, h) {body} return nil end}}\n', encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, fill_width in (("wide-markers", 9), ("bad-marker-geometry", 0)):
            manifest = copy.deepcopy(original)
            script = f"{name}.lua"
            manifest["views"]["marker-geometry"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-marker-geometry",
            }
            (pack / script).write_text(f"""
return {{compose = function()
  host.hit_bounds(-4, -3, 13, 9)
  host.fill(2, 1, {fill_width}, 4)
  host.hover_margin(0, 0)
  return nil
end}}
""", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, blocked_y, height in (
            ("label-clearance-above", -32, 13),
            ("label-clearance-below", 28, 13),
            ("bad-label-clearance", 28, 0),
        ):
            manifest = copy.deepcopy(original)
            manifest["views"]["label-candidates"] = {
                "script": "two_label_candidates.lua", "replaces": "hacker-elite:expanded-map-label-candidates",
            }
            script = f"{name}.lua"
            manifest["views"]["label-clearance"] = {
                "script": script, "replaces": "hacker-elite:expanded-map-label-clearance",
            }
            (pack / script).write_text(
                f"return {{compose = function() host.reserve(35, {blocked_y}, 70, {height}) return nil end}}\n",
                encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        (pack / "two_label_candidates.lua").write_text(
            "return {candidates = function() host.candidate(35, 28) host.candidate(35, -32) return nil end}\n",
            encoding="utf-8")
        bad_labels = copy.deepcopy(original)
        bad_labels["views"]["label-candidates"] = {
            "script": "bad_label_candidates.lua", "replaces": "hacker-elite:expanded-map-label-candidates",
        }
        (pack / "bad_label_candidates.lua").write_text(
            "return {candidates = function() host.candidate(2147483648, 0) return nil end}\n",
            encoding="utf-8")
        write_json(pack / "bad-label-candidates.json", bad_labels)
        compact = copy.deepcopy(original)
        compact["views"]["alternate-map"]["replaces"] = "hacker-elite:compact-map"
        bad_compact = copy.deepcopy(compact)
        script = Path(compact["views"]["alternate-map"]["script"])
        bad_compact["views"]["alternate-map"]["script"] = script.with_name("rejected_compact.lua").as_posix()
        compact_script = pack / script
        source = compact_script.read_text()
        strip = 'host.region("toggle", 20, 4,'
        assert source.count(strip) == 1
        source = source.replace(strip, 'host.region("toggle", 728, 3,')
        compact_script.write_text(source)
        normal_route = "compose = route.wrap(compose)"
        assert source.count(normal_route) == 1
        (pack / bad_compact["views"]["alternate-map"]["script"]).write_text(source.replace(normal_route, """
compose = function(state, part, ...)
  if part == "route" then error("Rejected compact route style") end
  return compose(state, part, ...)
end"""))
        for name, choice in (("restart-animation", "host.restore_animation(false)"),
                             ("bad-restore-animation", "host.restore_animation(false) host.restore_animation(true)")):
            manifest = copy.deepcopy(compact)
            script = f"{name}.lua"
            manifest["views"]["alternate-map"]["script"] = script
            assert source.count('return "form"') == 1
            (pack / script).write_text(source.replace('return "form"', f'{choice}\n  return "form"'),
                                       encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, extra in (("compact-surface", ""), ("bad-compact-surface", "host.route()")):
            manifest = copy.deepcopy(compact)
            script = f"{name}.lua"
            manifest["views"]["compact-surface"] = {"script": script, "replaces": "hacker-elite:compact-map-surface"}
            (pack / script).write_text(
                "return {compose = function(w, h) host.route() host.image_clip(0, 0, w, h) "
                f"host.border(0, 0, w, h, 0x996633, 0x996633) {extra} return nil end}}\n", encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        for name, width in (("compact-projection", "w * 2"), ("bad-compact-projection", "w - 1")):
            manifest = copy.deepcopy(compact)
            script = f"{name}.lua"
            manifest["views"]["compact-projection"] = {
                "script": script, "replaces": "hacker-elite:compact-map-projection",
            }
            (pack / script).write_text(
                f"return {{compose = function(w, h) host.extent({width}, h) return nil end}}\n",
                encoding="utf-8")
            write_json(pack / f"{name}.json", manifest)
        animation = copy.deepcopy(compact)
        animation["views"]["animation"] = {
            "script": "src/ui/widgets/animation.lua", "replaces": "hacker-elite:map-route-animation"
        }
        (pack / animation["views"]["animation"]["script"]).write_text(
            "return { advance = function(_, _, _, running) return running and 2 or -1 end }\n")
        bad_animation = copy.deepcopy(animation)
        bad_animation["views"]["animation"]["script"] = "src/ui/widgets/bad_animation.lua"
        (pack / bad_animation["views"]["animation"]["script"]).write_text(
            "return { advance = function() return 999 end }\n")
        compact_fault = copy.deepcopy(compact)
        compact_fault["view_modules"]["compact_base"] = {
            "script": compact["views"]["alternate-map"]["script"], "imports": ["route"],
        }
        compact_fault["views"]["alternate-map"] = {
            "script": "compact_fault.lua", "imports": ["compact_base"], "replaces": "hacker-elite:compact-map",
        }
        (pack / "compact_fault.lua").write_text("""
local map = (...).compact_base
local function handle(state, action, connected)
  if action == "zoom" then
    host.command("unknown", "")
    return state
  end
  return map.handle(state, action, connected)
end
return { open = map.open, compose = map.compose, handle = handle }
""", encoding="utf-8")
        write_feedback("custom-compact-failure", compact_fault, "compact", common_failure_phases,
                       "test.compact-action")
        write_feedback("incomplete-compact-failure", compact_fault, "compact", ("action", "update"),
                       "test.compact-action")
        manifests = (("manifest", original), ("original", original), ("replacement", replacement),
                     ("invalid", invalid), ("compact", compact), ("bad-compact", bad_compact),
                     ("animation", animation), ("bad-animation", bad_animation))
        for name, manifest in manifests:
            write_json(pack / (name + ".json"), manifest)
        font = tests / "fixtures/calendar-fallback.ttf"
        result = subprocess.run(
            [contract, str(root), data, base, str(font)],
            cwd=root,
            capture_output=True,
            text=True,
            encoding="utf-8",
            check=False,
            timeout=280,
        )
        assert "handoff-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
