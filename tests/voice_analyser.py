# SPDX-License-Identifier: GPL-3.0-or-later
"""Live analyser acquisition, native deadlines, file targets and C++ controls."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from desktop import fixtures
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff
from view_fixture import view_pack


def packs(root, base):
    model = json.loads((base / "manifest.json").read_text())
    view = "voice-analyser-window"
    source = (base / model["views"][view]["script"]).read_text(encoding="utf-8")
    folder = view_pack(root, model["version"], "voice-layout", view, {"title": message("Sample studio")})
    layout = (source.replace("200, 400, 275, 13", "219, 400, 256, 13")
                    .replace('return text .. suffix', 'if suffix == "title" then return "voice-layout:title" end\n  return text .. suffix')
                    .replace('"close", key("close.tooltip")', '"dismiss", key("close.tooltip")')
                    .replace('  if action == "close"', '  if action == "dismiss" then action = "close" end\n  if action == "close"'))
    (folder / "layout.lua").write_text(layout, encoding="utf-8")
    folder = view_pack(root, model["version"], "voice-incomplete", view)
    (folder / "layout.lua").write_text(source.replace('    host.caption_template(phase, key("status." .. phase))',
                                                       '    if phase ~= "played" then host.caption_template(phase, key("status." .. phase)) end'),
                                       encoding="utf-8")
    legacy_motion = view_pack(root, model["version"], "voice-legacy-motion", view)
    legacy = (source.replace('  host.source_motion("float-rate")\n', '')
                    .replace('  host.window_origin()\n', '')
                    .replace('  host.play_control()\n', '')
                    .replace('  host.control_order("title close status waveform play")\n', '')
                    .replace('host.caption_template(', 'host.caption(')
                    .replace('  host.caption_argument("downloading", "percentage", "percentage")\n', ''))
    (legacy_motion / "layout.lua").write_text(legacy, encoding="utf-8")
    anchors = view_pack(root, model["version"], "voice-custom-anchors", view)
    anchors_manifest = json.loads((anchors / "manifest.json").read_text(encoding="utf-8"))
    anchors_manifest["views"]["order"] = {
        "script": "order.lua", "replaces": "hacker-elite:voice-analyser-input-order",
    }
    write_json(anchors / "manifest.json", anchors_manifest)
    (anchors / "order.lua").write_text("""local function empty() return "" end
return {open = empty, compose = empty, handle = function()
  return "close header listen body waveform badge"
end}
""", encoding="utf-8")
    custom_anchors = (source.replace('host.anchor("title"', 'host.anchor("header"')
                            .replace('host.anchor("status"', 'host.anchor("body"')
                            .replace('host.anchor("play"', 'host.anchor("listen"')
                            .replace("200, 400, 275, 13", "219, 400, 256, 13")
                            .replace("200, 413, 188, 50", "230, 413, 178, 50")
                            .replace('  host.control_order("title close status waveform play")',
                                     '  host.gradient(id("badge"), 250, 400, 12, 8, 0, 0, 0, "", "")\n'
                                     '  host.anchor("badge", 32, 1)\n'
                                     '  host.control_order("header close body waveform listen badge")'))
    (anchors / "layout.lua").write_text(custom_anchors, encoding="utf-8")
    folder = view_pack(root, model["version"], "voice-reload", view, {
        "title": message("Reloaded analyser"),
        "recording": {
            "format": "icu-mf1",
            "text": "Recording {progress,number,::precision-integer group-off}%",
            "arguments": {"progress": "integer"},
        },
    })
    reload_manifest = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
    reload_manifest["requires"].append("messageformat-v1")
    moved = (source.replace("200, 400, 275, 13", "219, 400, 256, 13")
                   .replace("200, 413, 188, 50", "230, 413, 178, 50")
                   .replace("host.timing(50, 1000)", "host.timing(10, 400)")
                   .replace('host.source_motion("float-rate")', 'host.source_motion("absolute")')
                   .replace('return text .. suffix',
                            'if suffix == "title" then return "voice-reload:title" end\n'
                            '  return text .. suffix')
                   .replace('host.caption_argument("downloading", "percentage", "percentage")',
                            'host.caption_argument("downloading", "percentage", "percentage")\n'
                            '  host.caption_template("transfer-status", "voice-reload:recording")\n'
                            '  host.caption_argument("transfer-status", "progress", "percentage")\n'
                            '  host.caption_timing("transfer-status", 20)\n'
                            '  host.caption_timing("playing", 0)\n'
                            '  host.caption_timing("recording", 0)'))
    rejected = source.replace('"software/play_h.tif"', '"software/missing-reload.tif"')
    bad_timing = moved.replace("host.timing(10, 400)", "host.timing(0, 400)")
    bad_motion = moved.replace('host.source_motion("absolute")', 'host.source_motion("invalid")')
    bad_caption = moved.replace('host.caption_argument("transfer-status", "progress", "percentage")',
                                'host.caption_argument("transfer-status", "wrong_progress", "percentage")')
    bad_caption_timing = moved.replace('host.caption_timing("transfer-status", 20)',
                                       'host.caption_timing("playing", 20)')
    for variant, script in (("moved", moved), ("rejected", rejected), ("bad-timing", bad_timing),
                            ("bad-motion", bad_motion), ("bad-caption-argument", bad_caption),
                            ("bad-caption-timing", bad_caption_timing)):
        reload_manifest["views"]["window"]["script"] = variant + ".lua"
        write_json(folder / (variant + ".json"), reload_manifest)
        (folder / (variant + ".lua")).write_text(script, encoding="utf-8")
    for name, x in (("paused-follow", -7), ("invalid-follow", 1025)):
        follow = json.loads((folder / "moved.json").read_text(encoding="utf-8"))
        follow["views"]["follow"] = {
            "script": name + ".lua", "replaces": "hacker-elite:voice-analyser-pointer-follow",
        }
        source_follow = (base / model["view_modules"]["pointer_follow"]["script"]).read_text(encoding="utf-8")
        (folder / (name + ".lua")).write_text(
            source_follow.replace('host.follow_when("running", "selected", 3, 0, true)', f'host.follow("paused", {x}, 11)'),
            encoding="utf-8")
        write_json(folder / (name + ".json"), follow)
    raise_focus = json.loads((folder / "moved.json").read_text(encoding="utf-8"))
    raise_focus["views"]["routing"] = {
        "script": "raise-focus.lua", "replaces": "hacker-elite:task-window-routing",
    }
    (folder / "raise-focus.lua").write_text("""local function empty() return "" end
local function handle(capability, phase)
  if capability == "voice-analyser" and phase == "focus" then host.command("raise", "") end
  return capability
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    write_json(folder / "raise-focus.json", raise_focus)
    shutil.copyfile(folder / "moved.json", folder / "manifest.json")
    scenario = Path(__file__).parent / "lua/scenarios/voice_analyser_reload.lua"
    shutil.copyfile(scenario, root / "voice_analyser_reload.lua")
    input_target = "voice-analyser-input-order"
    input_source = (base / model["views"][input_target]["script"]).read_text(encoding="utf-8")
    for name, sequence in (
        ("voice-play-first", "play close title status waveform"),
        ("voice-invalid-input-order", "play play title status waveform"),
    ):
        input_pack = view_pack(root, model["version"], name, input_target)
        (input_pack / "layout.lua").write_text(
            input_source.replace("close title play status waveform", sequence), encoding="utf-8")
    play_target = "voice-analyser-play"
    play_source = (base / model["views"][play_target]["script"]).read_text(encoding="utf-8")
    for name, result in (("voice-play-hidden", '"hide"'), ("voice-play-invalid", '"invalid"')):
        play_pack = view_pack(root, model["version"], name, play_target)
        (play_pack / "layout.lua").write_text(
            play_source.replace('phase == "ready" and "show" or "hide"', result), encoding="utf-8")
    audio_target = "voice-analyser-audio"
    audio = (base / model["views"][audio_target]["script"]).read_text(encoding="utf-8")
    for name, script in (
        ("voice-audio-custom", audio.replace("local function handle()", "local function handle(legacy_voice)").replace(
            'host.play("analyser/verifyme" .. voice .. ".wav", 100)',
            'assert(voice == 2 and legacy_voice == voice)\n'
            '  assert(host.previous_phase() == "ready" and host.phase() == "playing")\n'
            '  assert(host.playback_event() == "start" and not host.source_move_pending())\n'
            '  assert(host.sample_count() == 25 and host.sample_height(25) >= 0)\n'
            '  host.play("ringout.wav", 75)',
        )),
        ("voice-audio-rejected", audio.replace('return ""', 'host.sample_height(0)\n  return ""', 1)),
        ("voice-audio-duplicate", audio.replace('return ""', 'host.play("ringout.wav", 75)\n  return ""', 1)),
    ):
        audio_pack = view_pack(root, model["version"], name, audio_target)
        (audio_pack / "layout.lua").write_text(script, encoding="utf-8")
    caption_target = "voice-analyser-captions"
    captions = (base / model["views"][caption_target]["script"]).read_text(encoding="utf-8")
    for name, script in (
        ("voice-captions-custom", captions.replace(
            'if phase == "downloading" and (previous ~= phase or work_units > 0) then\n    return "downloading"',
            'if previous == "awaiting" and phase == previous then return "recording" end\n'
            '  if phase == "downloading" and previous ~= phase then\n'
            '    assert(host.sample_count() == 25 and host.sample_height(1) >= 0)\n'
            '    assert(host.voice_index() == -1 and host.playback_event() == "none")\n'
            '    assert(host.percentage() == 0 and not host.source_move_pending())\n'
            '    return "transfer-status"',
        ).replace('"playing", "played", "downloading", "downloaded",',
                  '"playing", "played", "downloading", "downloaded", "transfer-status",')),
        ("voice-captions-rejected", captions.replace(
            '  if phase == previous then return "" end',
            '  if phase == "download-start" then return "undeclared" end\n  if phase == previous then return "" end',
        )),
    ):
        caption_pack = view_pack(root, model["version"], name, caption_target)
        (caption_pack / "layout.lua").write_text(script, encoding="utf-8")
    indicator_target = "voice-analysis-indicator"
    for name, script in (
        ("voice-indicator-custom", """
local function empty() return "" end
return {open = empty, compose = empty, handle = function(phase)
    return phase == "granted" and "off" or "on"
end}
"""),
        ("voice-indicator-rejected", """
local function empty() return "" end
return {open = empty, compose = empty, handle = function(phase)
    if phase == "playing" then return "invalid" end
    return phase == "granted" and "on" or "off"
end}
"""),
        ("voice-presentation-custom", """
local function empty() return "" end
return {open = empty, compose = empty, handle = function(phase, event, previous)
    if event == "reload" then
        assert(phase == "granted" and previous == "granted")
        host.waveform("denied")
    elseif event == "start" then
        assert(phase == "playing" and previous == "denied")
        host.waveform("awaiting")
    else
        assert(event == "finish")
        host.waveform("playing")
    end
    return phase == "granted" and "off" or "on"
end}
"""),
        ("voice-presentation-rejected", """
local function empty() return "" end
return {open = empty, compose = empty, handle = function()
    host.waveform("unregistered")
    return "on"
end}
"""),
    ):
        indicator_pack = view_pack(root, model["version"], name, indicator_target)
        (indicator_pack / "layout.lua").write_text(script, encoding="utf-8")
    scenario = Path(__file__).parent / "lua/scenarios/voice_playback_presentation.lua"
    shutil.copyfile(scenario, root / scenario.name)
    folder = root / "voice-launch"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("software-launch-v1")
    declaration = copy.deepcopy(model["behaviors"]["software.launch"])
    declaration["script"] = "scripts/launch.lua"
    manifest["behaviors"] = {"launch": declaration}
    manifest["replacements"] = {"hacker-elite:software.launch": "launch"}
    write_json(folder / "manifest.json", manifest)
    (folder / declaration["script"]).write_text(
        'return {select=function(title) return title=="Voice_Studio" and "voice-analyser" or "legacy" end}',
        encoding="utf-8",
    )
    metadata_target = "voice.analyser-file"
    for name, proposal in (
        ("voice-recording-metadata", 'phone .. " " .. string.rep("x", 50) .. "é", 1, 2, 3, 4, 2.5, 0'),
        ("voice-invalid-metadata", 'phone .. " " .. name, 1, 65537, 0, 0, 1.0, 0'),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["requires"].append("voice-analyser-file-v1")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        rule = copy.deepcopy(model["behaviors"][metadata_target])
        rule["script"] = "scripts/metadata.lua"
        manifest["behaviors"] = {"metadata": rule}
        manifest["replacements"] = {f"hacker-elite:{metadata_target}": "metadata"}
        write_json(folder / "manifest.json", manifest)
        (folder / rule["script"]).write_text(
            f'return {{compose = function(phone, name) host.recording({proposal}); return nil end}}',
            encoding="utf-8")

    target_behavior = "voice.analyser-file-target"
    for name, source in (
        ("voice-legacy-file-target", """return {choose = function(version, phase, loadable, storable)
  assert(version == 1)
  if phase == "awaiting" and loadable then return "load" end
  if phase == "ready" and storable then return "store" end
  return "ignore"
end}"""),
        ("voice-invalid-file-target", 'return {choose = function() return "store" end}'),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["requires"].append("voice-analyser-file-target-v1")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        declaration = copy.deepcopy(model["behaviors"][target_behavior])
        declaration["script"] = "scripts/target.lua"
        manifest["behaviors"] = {"target": declaration}
        manifest["replacements"] = {f"hacker-elite:{target_behavior}": "target"}
        write_json(folder / "manifest.json", manifest)
        (folder / declaration["script"]).write_text(source, encoding="utf-8")

    download_target = "voice.analyser-download"
    for name, source in (
        ("voice-download-hold", """local reached = false
return {update = function(required, completed)
  if completed >= math.max(1, required) then
    if reached then return true end
    reached = true
  end
  host.report_percentage(73)
  return false
end}"""),
        ("voice-invalid-download", "return {update = function() host.report_percentage(42); return true end}"),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["requires"].append("voice-analyser-download-v1")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        rule = copy.deepcopy(model["behaviors"][download_target])
        rule["script"] = "scripts/download.lua"
        manifest["behaviors"] = {"download": rule}
        manifest["replacements"] = {f"hacker-elite:{download_target}": "download"}
        write_json(folder / "manifest.json", manifest)
        (folder / rule["script"]).write_text(source, encoding="utf-8")

    source_target = "voice.analyser-download-source"
    folder = root / "voice-download-hold-disconnected"
    manifest = gameplay_pack(folder)
    manifest["id"] = folder.name
    manifest["requires"].append("voice-download-source-v1")
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    rule = copy.deepcopy(model["behaviors"][source_target])
    rule["script"] = "scripts/source.lua"
    manifest["behaviors"] = {"source": rule}
    manifest["replacements"] = {f"hacker-elite:{source_target}": "source"}
    write_json(folder / "manifest.json", manifest)
    (folder / rule["script"]).write_text("""return {choose = function(phase, source, connected, present)
  assert(source == "remote")
  if phase == "download-start" then return "begin" end
  if not connected then return "hold" end
  return present and "transfer" or "retire"
end}
""", encoding="utf-8")

    recording_target = "voice.analyser-recording"
    for name, source in (
        ("voice-recording-flow", """return {choose = function(phase, observation)
  if phase == "awaiting" and observation == "other" then return "record" end
  if phase == "recording" and observation == "speaking" then return "analyse" end
  return "hold"
end}"""),
        ("voice-invalid-recording", 'return {choose = function() return "record" end}'),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["requires"].append("voice-analyser-recording-v1")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        rule = copy.deepcopy(model["behaviors"][recording_target])
        rule["script"] = "scripts/recording.lua"
        manifest["behaviors"] = {"recording": rule}
        manifest["replacements"] = {f"hacker-elite:{recording_target}": "recording"}
        write_json(folder / "manifest.json", manifest)
        (folder / rule["script"]).write_text(source, encoding="utf-8")

    timing_target = "voice.analyser-timing"
    for name, deadline in (
        ("voice-phase-timing", 'math.floor(now + (phase == "analysing" and 1200 or 3400))'),
        ("voice-invalid-analysis", 'phase == "analysing" and -1 or math.floor(now + 8000)'),
        ("voice-invalid-playback", 'phase == "playing" and -1 or math.floor(now + 5000)'),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["requires"].append("voice-analyser-timing-v1")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        rule = copy.deepcopy(model["behaviors"][timing_target])
        rule["script"] = "scripts/timing.lua"
        manifest["behaviors"] = {"timing": rule}
        manifest["replacements"] = {f"hacker-elite:{timing_target}": "timing"}
        write_json(folder / "manifest.json", manifest)
        (folder / rule["script"]).write_text(
            f'return {{deadline = function(phase, now) return {deadline} end}}', encoding="utf-8")

    completion_target = "voice.analyser-completion"
    folder = root / "voice-complete-at-deadline"
    manifest = gameplay_pack(folder)
    manifest["id"] = folder.name
    manifest["requires"].append("voice-analyser-completion-v1")
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    rule = copy.deepcopy(model["behaviors"][completion_target])
    rule["script"] = "scripts/completion.lua"
    manifest["behaviors"] = {"completion": rule}
    manifest["replacements"] = {f"hacker-elite:{completion_target}": "completion"}
    write_json(folder / "manifest.json", manifest)
    (folder / rule["script"]).write_text("""return {choose = function(phase, now, deadline)
  if phase == "playing" and deadline > 0 and now >= deadline then return "complete" end
  return deadline > 0 and now > deadline and "complete" or "hold"
end}
""", encoding="utf-8")

    tick_target = "voice.analyser-tick"
    folder = root / "voice-tick-hold-stored"
    manifest = gameplay_pack(folder)
    manifest["id"] = folder.name
    manifest["requires"].append("voice-analyser-tick-v1")
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    rule = copy.deepcopy(model["behaviors"][tick_target])
    rule["script"] = "scripts/tick.lua"
    manifest["behaviors"] = {"tick": rule}
    manifest["replacements"] = {f"hacker-elite:{tick_target}": "tick"}
    write_json(folder / "manifest.json", manifest)
    script = (base / model["behaviors"][tick_target]["script"]).read_text(encoding="utf-8")
    script = script.replace("local function choose(phase)", """local stored_observed = false
local function choose(phase)
  if phase == "stored" and not stored_observed then
    stored_observed = true
    return "idle"
  end""")
    (folder / rule["script"]).write_text(script, encoding="utf-8")

    waveform_target = "voice.waveform"
    waveform = """return {observe = function(phase, now, previous, count)
  if phase == "initial" then
    for index = 1, count do host.sample(index, 5) end
    return true
  end
  if now <= previous + 125 then return false end
  for index = 1, count do host.sample(index, 17) end
  return true
end}
"""
    for name, script in (
        ("voice-waveform", waveform),
        ("voice-visual-waveform", """
local heights = {initial = 5, awaiting = 8, playing = 18, granted = 12, denied = 24}
return {observe = function(phase, now, previous, count)
    for index = 1, count do host.sample(index, assert(heights[phase])) end
    return true
end}
"""),
        ("voice-waveform-incomplete", waveform.replace(
            "for index = 1, count do host.sample(index, 17) end", "host.sample(1, host.draw(0))")),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = name
        manifest["requires"].append("voice-waveform-v1")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        rule = copy.deepcopy(model["behaviors"][waveform_target])
        rule["script"] = "scripts/wave.lua"
        manifest["behaviors"] = {"waveform": rule}
        manifest["replacements"] = {f"hacker-elite:{waveform_target}": "waveform"}
        write_json(folder / "manifest.json", manifest)
        (folder / rule["script"]).write_text(script, encoding="utf-8")

    for name, source in {
        "voice-custom": 'return {authenticate=function(name)if name=="Speaker" then host.grant("Lua voice",7) else host.deny() end;return nil end}',
        "voice-error": 'return {authenticate=function()error("analyser-private-marker")end}',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("voice-identification-v1")
        declaration = copy.deepcopy(model["behaviors"]["world.voice-identification"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"identity": declaration}
        manifest["replacements"] = {"hacker-elite:world.voice-identification": "identity"}
        if name == "voice-custom":
            manifest["requires"].append("translations-v1")
            manifest["translations"] = [{"namespace": "hacker-elite", "locale": "en",
                                         "path": "locales/override.json", "replaces": ["remote.voice.granted"]}]
            write_json(folder / "locales/override.json", {"format_version": 1, "locale": "en",
                       "messages": {"remote.voice.granted": message("Voix acceptée")}})
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)
    for name, values in {
        "text": {"status.recording": "Capture de voix é..."},
        "bad-text": {"status.played": "\U0010ffff"},
    }.items():
        folder = root / name
        m = gameplay_pack(folder)
        m["dependencies"] = {"hacker-elite": model["version"]}
        m["requires"].append("translations-v1")
        messages = {"voice-analyser.ui." + k: message(v) for k, v in values.items()}
        m["translations"] = [{"namespace": "hacker-elite", "locale": "en",
                              "path": "locales/override.json", "replaces": list(messages)}]
        write_json(folder / "manifest.json", m)
        write_json(folder / "locales/override.json", {"format_version": 1, "locale": "en", "messages": messages})
    folder = root / "voice-bad-text"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("translations-v1")
    manifest["translations"] = [{"namespace": "hacker-elite", "locale": "en",
                                "path": "locales/override.json", "replaces": ["remote.voice.sentence"]}]
    write_json(folder / "manifest.json", manifest)
    write_json(folder / "locales/override.json", {"format_version": 1, "locale": "en",
               "messages": {"remote.voice.sentence": message("\U0010ffff")}})
    for name, source in {
        "custom": "return {required=function()return 3 end,advance=function(r,c,u)return math.min(r,c+2*u) end}",
        "error": 'return {required=function()error("analyser-private-marker")end,advance=function()return 0 end}',
        "bad-work": 'return {required=function()return 3 end,advance=function()error("analyser-private-marker")end}',
    }.items():
        folder = root / name
        m = gameplay_pack(folder)
        m["dependencies"] = {"hacker-elite": model["version"]}
        m["requires"].append("voice-transfer-v1")
        declaration = copy.deepcopy(model["behaviors"]["tasks.voice-transfer"])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"transfer": declaration}
        m["replacements"] = {"hacker-elite:tasks.voice-transfer": "transfer"}
        write_json(folder / "manifest.json", m)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite analyser ") as directory:
        root = Path(directory)
        fixtures(root, base)
        packs(root, base)
        for index, suffix in enumerate(("", "_h", "_c")):
            (root / f"graphics/software/play{suffix}.tif").write_bytes(
                tiff(15, 15, 3, bytes([50 + index * 40, 120, 50]) * 225))
            (root / f"graphics/close{suffix}.tif").write_bytes(
                tiff(13, 13, 3, bytes([60, 70 + index * 40, 120]) * 169))
        for name, color in (("accessdenied", [150, 0, 0]), ("accessgranted", [0, 150, 0])):
            (root / f"graphics/{name}.tif").write_bytes(tiff(100, 20, 3, bytes(color) * 2000))
        font = Path(__file__).parent / "fixtures/calendar-fallback.ttf"
        result = subprocess.run([str(binary), str(root), str(data), str(base), str(font)],
                                capture_output=True, text=True, timeout=240)
        print(result.stdout, end="")
        assert "analyser-private-marker" not in result.stdout + result.stderr
        assert result.returncode == 0, (result.returncode, result.stderr)
        matches = [line for line in result.stderr.splitlines()
                   if "VM ready " in line and "behavior=hacker-elite:world.voice-identification " in line]
        assert len(matches) == 2, matches
        for provider in ("hacker-elite:world.voice-identification", "org.example.flow:identity"):
            assert sum(f"provider={provider} " in line for line in matches) == 1, matches
        restored = subprocess.run([str(binary), str(root), str(data), str(base), str(font), "restore"],
                                  capture_output=True, text=True, timeout=120)
        assert restored.returncode == 0, (restored.returncode, restored.stderr)
        if "--capture" in sys.argv:
            out = Path(sys.argv[sys.argv.index("--capture") + 1])
            out.mkdir(parents=True, exist_ok=True)
            for path in root.glob("*.bmp"):
                shutil.copyfile(path, out / path.name)
