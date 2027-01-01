# SPDX-License-Identifier: GPL-3.0-or-later
"""Replay a selected tutorial through the real daemon and restored frontend."""
from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from desktop import fixtures
from tiff_probe import tiff
from view_fixture import reload_fixture, view_imports, view_pack


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    examples = Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve() if "--rule-packs" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs"
    resources = []
    if "--retail" in sys.argv:
        index = sys.argv.index("--retail")
        variant, directory = sys.argv[index + 1:index + 3]
        resources = [variant, str(Path(directory).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite tutorial replay ") as directory:
        root = Path(directory)
        for script in ("hud_cpu.lua", "desktop_input.lua", "tutorial_window.lua", "tutorial_halo.lua"):
            shutil.copyfile(Path(__file__).parent / "lua/scenarios" / script, root / script)
        model = json.loads((base / "manifest.json").read_text())
        version = model["version"]
        tutorial_view = view_pack(root, version, "tutorial-layout", "tutorial-window", {
            "heading": message("Guided Tour"),
        })
        source = (base / model["views"]["tutorial-window"]["script"]).read_text(encoding="utf-8")
        (tutorial_view / "layout.lua").write_text(
            source.replace("local x, y = 200, 400", "local x, y = 260, 390")
            .replace('ui .. label, action', 'label == "title" and "tutorial-layout:heading" or ui .. label, action')
            .replace("host.reveal(duration or 3000)",
                     'host.reveal(lesson == namespace .. "desktop.welcome" and 600 or duration or 3000)'),
            encoding="utf-8",
        )
        frame_failure = view_pack(root, version, "tutorial-frame-failure", "tutorial-window")
        (frame_failure / "layout.lua").write_text(source.replace(
            "local function handle(_, lesson)\n",
            'local function handle(_, lesson)\n'
            '  if lesson == namespace .. "desktop.move" then error("Rejected tutorial frame") end\n',
        ), encoding="utf-8")
        router = "task-window-routing"
        routes = (base / model["views"][router]["script"]).read_text(encoding="utf-8")
        prefix = "local function handle(capability, phase, visible, following, running, device_kind)\n"
        ignore = '  if capability == "tutorial" and (phase == "focus" or phase == "close") then return capability end\n'
        policy = view_pack(root, version, "retain-tutorial", router,
                           modules=view_imports(base, model, router))
        (policy / "layout.lua").write_text(routes.replace(prefix, prefix + ignore), encoding="utf-8")
        keep_order = '  if phase == "foreground" then return capability end\n'
        policy = view_pack(root, version, "retain-task-order", router,
                           modules=view_imports(base, model, router))
        (policy / "layout.lua").write_text(routes.replace(prefix, prefix + keep_order), encoding="utf-8")
        replacement = view_pack(root, version, "retain-task", "desktop-input")
        (replacement / "layout.lua").write_text("""
local function empty() return "" end
local function handle(event, speed)
  assert(event == "secondary-release")
  if speed == 3 then return "invalid-action" end
  return ""
end
return { open = empty, compose = empty, handle = handle }
""")
        for name, owner in (("return-release", "tutorial"), ("renamed-capture", "guided-tour")):
            capture = view_pack(root, version, name, "desktop-pointer-capture")
            (capture / "layout.lua").write_text(f"""
return {{
  route = function(event, owner)
    assert(owner == "{owner}")
    if event == "primary-release" then return "desktop" end
    assert(event == "motion")
    return "capture"
  end,
}}
""", encoding="utf-8")
            if name == "renamed-capture":
                manifest_path = capture / "manifest.json"
                manifest = json.loads(manifest_path.read_text())
                manifest["views"]["presenter-binding"] = {
                    "script": "presenter.lua", "replaces": "hacker-elite:task-window-presenter-binding",
                }
                write_json(manifest_path, manifest)
                (capture / "presenter.lua").write_text("""
return { resolve = function(kind, requested)
  assert(kind == "tutorial" and requested == kind)
  host.command("tutorial", "guided-tour")
  return nil
end }
""", encoding="utf-8")
        rejected = view_pack(root, version, "reject-release", "desktop-pointer-capture")
        (rejected / "layout.lua").write_text("""
return { route = function(event)
  return event == "motion" and "capture" or "unavailable"
end }
""", encoding="utf-8")
        for name, order in (
            ("composer-focus-first", "composer-focus tutorial-pointer"),
            ("reject-followup-order", "composer-focus composer-focus"),
        ):
            followup = view_pack(root, version, name, "desktop-input-followup")
            (followup / "layout.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")
        for name, role in (("tutorial-pane", "hardware"), ("tutorial-pane-invalid", "unavailable")):
            pane = view_pack(root, version, name, "desktop-tutorial-pane")
            (pane / "layout.lua").write_text(f"""
local function classify(operation, snapshot)
  if operation == "hacker-elite:status-pane" and snapshot == "agent-status" then return "{role}" end
  return "none"
end
return {{classify = classify}}
""", encoding="utf-8")
        remote = view_pack(root, version, "tutorial-remote", "desktop-tutorial-remote-page")
        (remote / "layout.lua").write_text("""
local function classify(operation, observation)
  if operation == "test.welcome" and observation == "welcome" then return "user-id" end
  return observation == "" and "other" or observation
end
return {classify = classify}
""", encoding="utf-8")
        if not resources:
            fixtures(root, base)
            for name, target in (
                ("reload-capture", "desktop-pointer-capture"),
                ("reload-secondary-release", "desktop-input"),
            ):
                pack = view_pack(root, version, name, target)
                shutil.copyfile(base / model["views"][target]["script"], pack / "layout.lua")
            for name, width, height in (
                ("userid", 220, 120), ("proceed", 80, 15), ("proceed_h", 80, 15), ("proceed_c", 80, 15),
            ):
                (root / f"graphics/{name}.tif").write_bytes(
                    tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
                )
            reload_fixture(root, "compact-cpu")
            cpu = root / "compact-cpu"
            for name, width, pulse in (
                ("blue-halo", 3, ""),
                ("invalid-halo", 0, ""),
                ("delayed-halo", 3,
                 "host.pulse_point(0, 0.0) host.pulse_point(1050, 0.0) host.pulse_point(1060, 1.0) "
                 "host.pulse_point(1900, 1.0) host.pulse_point(2000, 0.0) "),
                ("invalid-pulse", 3, "host.pulse_point(0, 0.0) host.pulse_point(0, 1.0) "),
            ):
                manifest = json.loads((cpu / "original.json").read_text())
                script = f"{name}.lua"
                manifest["views"]["halo"] = {"script": script, "replaces": "hacker-elite:tutorial-halo"}
                write_json(cpu / f"{name}.json", manifest)
                (cpu / script).write_text(
                    f"return {{compose = function() host.halo({width}, 2000, 1000, 0.85, "
                    f"0.0, 0.0, 1.0, 0.0, 0.0, 0.0) {pulse}return nil end}}\n", encoding="utf-8")
            gradients = "src/ui/widgets/gradients.lua"
            replacement = json.loads((cpu / "replacement.json").read_text())
            replacement["views"]["gradients"] = {
                "script": gradients,
                "replaces": "hacker-elite:hud-cpu-gradients",
            }
            write_json(cpu / "replacement.json", replacement)
            (cpu / gradients).write_text("""
return { compose = function()
    host.gradient("scale", 1, 1, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0)
    for _, slot in ipairs({"arrow-normal", "arrow-highlighted", "arrow-pressed"}) do
        host.gradient(slot, 1, 1, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0)
    end
    return nil
end }
""", encoding="utf-8")
            cpu_view = replacement["views"]["compact-cpu"]
            meter_source = (cpu / cpu_view["script"]).read_text(encoding="utf-8")
            declaration = "  return \"form\""
            assert meter_source.count(declaration) == 1
            for name, fraction in (("carry-fill", "shown"), ("invalid-fill", "index == 1 and 1.5 or shown")):
                script = f"src/ui/widgets/{name}.lua"
                candidate = dict(replacement, views=dict(replacement["views"]))
                candidate["views"]["compact-cpu"] = dict(cpu_view, script=script)
                write_json(cpu / f"{name}.json", candidate)
                (cpu / script).write_text(
                    meter_source.replace("compose(state, index, title)", "compose(state, index, title, shown)")
                    .replace('450, y, 160, 10, 200', '450, y, 80, 10, 200')
                    .replace(declaration, f"  if host.restore_meter then host.restore_meter({fraction}) end\n{declaration}"),
                    encoding="utf-8",
                )
            for name, command in (("redirect-service", 'request == "increase" and "decrease" or request'),
                                  ("invalid-service", '"increase decrease"')):
                script = f"src/ui/widgets/{name}.lua"
                candidate = dict(replacement, views=dict(replacement["views"], service={
                    "script": script,
                    "replaces": "hacker-elite:desktop-cpu-service",
                }))
                write_json(cpu / f"{name}.json", candidate)
                (cpu / script).write_text(f"""
return {{order = function(request)
  if request == "none" then return "sync" end
  return ({command}) .. " sync"
end}}
""", encoding="utf-8")
            invalid_gradient = "src/ui/widgets/invalid_gradient.lua"
            replacement["views"]["gradients"]["script"] = invalid_gradient
            write_json(cpu / "invalid-gradient.json", replacement)
            (cpu / invalid_gradient).write_text("""
return { compose = function()
    host.gradient("scale", 1, 1, 0.0, 1.5, 0.0, 0.0, 1.0, 0.0)
    return nil
end }
""", encoding="utf-8")
            (cpu / "src/ui/widgets/failed.lua").write_text("""
return {
  open = function() return "cpu" end,
  compose = function(_, index)
    if index < 0 then
      host.scale("partial_scale", "hacker-elite:hud.cpu.scale", 450, 10, 160, 8)
    else
      host.meter("partial_task " .. index, "", 450, 20 + 12 * index, 160, 10, 200, "priority")
      if index == 1 then error("Rejected second CPU row") end
    end
    return "form"
  end,
  handle = function() return "" end,
}
""")
        result = subprocess.run([str(contract), directory, str(data), str(base),
                                 str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"), str(examples),
                                 *resources],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=120, check=False)
        assert "replay-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(f"Tutorial replay exited {result.returncode}: {result.stderr}")
