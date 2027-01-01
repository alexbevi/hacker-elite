# SPDX-License-Identifier: GPL-3.0-or-later
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from desktop import fixtures as desktop_fixtures
from view_fixture import view_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    tests = Path(__file__).parent
    shutil.copytree(tests / "fixtures/view-packs/startup-form", root / "startup-form")
    shutil.copyfile(tests / "lua/scenarios/startup_forms.lua", root / "startup_forms.lua")
    arrival = Path(__file__).parent / "fixtures/view-packs/arrival"
    shutil.copytree(arrival, root / "startup-arrival")
    rejected = shutil.copytree(arrival, root / "startup-rejected")
    manifest = json.loads((rejected / "manifest.json").read_text())
    manifest["views"]["entry"]["script"] = "src/app/rejected.lua"
    write_json(rejected / "manifest.json", manifest)

    for name, declaration in (
        ("custom", 'host.window("window-custom:title", 920, 620)'),
        ("invalid", 'host.window("window-invalid:title", 0, 620)'),
        ("duplicate", 'host.window("window-duplicate:title", 920, 620)\n'
                      'host.window("window-duplicate:title", 900, 600)'),
    ):
        pack = view_pack(root, "0.1.0", "window-" + name, "application-window",
                         {"title": "Fenêtre du pack"})
        (pack / "layout.lua").write_text(
            "return {compose = function()\n" + declaration + "\nreturn nil\nend}\n", encoding="utf-8",
        )

    for mode, adapter in (("selected", "loading"), ("invalid", "desktop"), ("unavailable", "loading")):
        name = f"startup-adapter-{mode}"
        pack = view_pack(root, "0.1.0", name, "startup-screen-adapter")
        (pack / "layout.lua").write_text(f"""
local function handle(operation)
    if operation == "login" then return "login" end
    assert(operation == "alternate.connect")
    return "{adapter}"
end
return {{handle = handle}}
""", encoding="utf-8")
        entry = json.loads((pack / "manifest.json").read_text())
        entry["views"]["entry"] = {"script": "entry.lua", "replaces": "hacker-elite:entry"}
        entry["views"]["sequence"] = {"script": "sequence.lua"}
        entry["views"]["new-user"] = {"script": "new_user.lua", "replaces": "hacker-elite:login-new-user-loading"}
        (pack / "new_user.lua").write_text('return {select=function() return "alternate.connect" end}\n',
                                           encoding="utf-8")
        write_json(pack / "manifest.json", entry)
        sequence = '""' if mode == "unavailable" else f'"{name}:sequence"'
        (pack / "entry.lua").write_text(f"""
local function open(operation)
    if operation == "login" then return "hacker-elite:login" end
    if operation == "loading.controls" then return "hacker-elite:loading-controls" end
    if operation == "alternate.connect" then return {sequence} end
    return ""
end
local function handle(operation, kind, key)
    if operation == "alternate.connect" and kind == "sequence" then return "login" end
    if kind == "action" then return key end
    assert(operation == "startup")
    if kind == "roster" then return key == "empty" and "alternate.connect" or "login" end
    if kind == "saved" then return key == "first-time" and "alternate.connect" or "login" end
    if kind == "published" then return key == "new-user" and "first-time" or "returning" end
    return ""
end
return {{open = open, handle = handle, compose = function() return "none" end}}
""", encoding="utf-8")
        (pack / "sequence.lua").write_text("""
local function open() return "start" end
local function compose()
    host.wait(10)
    return "done"
end
local function handle(state)
    assert(state == "done")
    host.finish()
    return ""
end
return {open = open, compose = compose, handle = handle}
""", encoding="utf-8")

    for name, order in (
        ("foreground-login", "login menu terminal desktop boot connection loading public"),
        ("bad-foreground", "menu terminal desktop boot connection loading public public"),
    ):
        pack = view_pack(root, "0.1.0", "startup-" + name, "frontend-foreground")
        (pack / "layout.lua").write_text(f'return {{ order = function() return "{order}" end }}\n')
        manifest = json.loads((pack / "manifest.json").read_text())
        for key in ("wake", "redraw"):
            manifest["views"][key] = {"script": key + ".lua", "replaces": "hacker-elite:frontend-" + key}
        write_json(pack / "manifest.json", manifest)
        (pack / "wake.lua").write_text('''return { wake = function(now, animation, opening, music, saving, autosave, held, audio, screen)
            return screen == "login" and 7 or 11
        end }
''')
        (pack / "redraw.lua").write_text('return { redraw = function(screen) return screen == "menu" end }\n')

    pack = view_pack(root, "0.1.0", "startup-bad-update", "frontend-update")
    (pack / "layout.lua").write_text(
        'return { update = function() return "startup clock screen music autosave screen" end }',
        encoding="utf-8",
    )

    pack = view_pack(root, "0.1.0", "startup-form-update", "frontend-update")
    (pack / "layout.lua").write_text("""local plans = {
        welcome = {category = "menu", next = "notice", order = "startup clock screen music autosave preferences"},
        notice = {category = "menu", next = "login", order = "preferences music startup clock screen autosave"},
        login = {category = "login", order = "startup clock screen music autosave preferences"},
    }
    local expected = "welcome"
    local function update(screen, operation)
        assert(operation == expected, "Unexpected update plan request")
        local plan = assert(plans[operation])
        assert(screen == plan.category)
        expected = plan.next
        return plan.order
    end
    return {update = update}
""", encoding="utf-8")

    for mode, plan in (
        ("default", "advance transition"),
        ("reverse", "transition advance"),
        ("unavailable", "advance transition login"),
        ("duplicate", "advance transition transition"),
    ):
        pack = view_pack(root, "0.1.0", f"startup-screen-{mode}", "initial-loading")
        (pack / "layout.lua").write_text("""
local function open() return "waiting" end
local function compose()
    host.wait(10)
    return "waited"
end
local function handle(state)
    assert(state == "waited")
    host.label("sequence_update_marker", "", 10, 738, 1004, 20)
    host.finish()
    return ""
end
return {open = open, compose = compose, handle = handle}
""", encoding="utf-8")
        if mode != "default":
            manifest = json.loads((pack / "manifest.json").read_text())
            manifest["views"]["screen-plan"] = {
                "script": "screen_plan.lua",
                "replaces": "hacker-elite:frontend-screen-update",
            }
            write_json(pack / "manifest.json", manifest)
            (pack / "screen_plan.lua").write_text(f"""
local function update(screen, operation, has_transition)
    assert(has_transition)
    if screen == "loading" then
        assert(operation == "onboarding.connect")
        return "{plan}"
    end
    assert(screen == "public" and operation == "public-server.about")
    return "advance transition"
end
return {{update = update}}
""", encoding="utf-8")

    for name, source in [
        ("startup-input-shortcut", """return { handle = function(event, screen, _, key)
            if event == "close-request" or (event == "function-key" and key == "F12") then
                return "ignore"
            end
            return screen
        end }"""),
        ("startup-bad-input", 'return { handle = function() return "desktop" end }'),
        ("startup-form-input", """return { handle = function(event, screen, operation, key, repeated)
            assert(screen == "menu" and (operation == "welcome" or operation == "notice"))
            if event == "close-request" then return "ignore" end
            if event == "function-key" and key == "F12" then
                return operation == "notice" and not repeated and "close" or "ignore"
            end
            return operation == "notice" and "ignore" or screen
        end }"""),
    ]:
        pack = view_pack(root, "0.1.0", name, "frontend-input")
        (pack / "layout.lua").write_text(source, encoding="utf-8")

    for name, source in (
        ("startup-wake", """return { wake = function(now, animation, opening, music)
            assert(music)
            return now == 100 and 7 or 200
        end }"""),
        ("startup-bad-wake", "return { wake = function(now) return now == 100 and 0 or 1 end }"),
    ):
        pack = view_pack(root, "0.1.0", name, "frontend-wake")
        (pack / "layout.lua").write_text(source, encoding="utf-8")

    for name, source in (
        ("startup-redraw", """return { redraw = function(screen, animation)
            if screen == "loading" then
                assert(animation)
                return false
            end
            return screen == "menu"
        end }"""),
        ("startup-form-redraw", """return { redraw = function(screen, animation, live, connected, phone,
                                                             inspection, task_windows, operation)
            assert(screen == "menu" and (operation == "welcome" or operation == "notice"))
            assert(not (live or connected or phone or inspection or task_windows))
            return animation or operation == "notice"
        end }"""),
        ("startup-bad-redraw", """local called = false
        return { redraw = function()
            if called then return false end
            called = true
            return "invalid"
        end }"""),
    ):
        pack = view_pack(root, "0.1.0", name, "frontend-redraw")
        (pack / "layout.lua").write_text(source, encoding="utf-8")

    input_redraw = root / "startup-form-redraw"
    manifest = json.loads((input_redraw / "manifest.json").read_text())
    manifest["views"]["input-redraw"] = {
        "script": "input_redraw.lua", "replaces": "hacker-elite:frontend-input-redraw",
    }
    write_json(input_redraw / "manifest.json", manifest)
    (input_redraw / "input_redraw.lua").write_text('''
return {redraw = function(screen, _, live, connected, phone, inspection, task_windows, operation, pending, completed)
  assert(screen == "menu" and (operation == "welcome" or operation == "notice"))
  assert(not (live or connected or phone or inspection or task_windows or pending or completed))
  return operation == "welcome"
end}
''', encoding="utf-8")

    failed_input = view_pack(root, "0.1.0", "startup-bad-input-redraw", "frontend-input-redraw")
    (failed_input / "layout.lua").write_text('return {redraw = function() return "invalid" end}', encoding="utf-8")
    manifest = json.loads((failed_input / "manifest.json").read_text())
    manifest["views"]["timeout-redraw"] = {"script": "timeout.lua", "replaces": "hacker-elite:frontend-redraw"}
    write_json(failed_input / "manifest.json", manifest)
    (failed_input / "timeout.lua").write_text('return {redraw = function() return false end}', encoding="utf-8")

    for name, handler in [
        ("desktop-setup", 'return "gateway.setup"'),
        ("desktop-bad-form", 'return "gateway.exchange"'),
        ("desktop-bad-reconnect", 'host.reconnect("234.773.0.666"); return "gateway.restore"'),
    ]:
        pack = view_pack(root, "0.1.0", "startup-" + name, "desktop-entry")
        (pack / "layout.lua").write_text(
            'local function empty() return "" end\n'
            f'return {{ open = empty, compose = empty, handle = function() {handler} end }}\n',
            encoding="utf-8",
        )

    quiet = view_pack(root, "0.1.0", "startup-desktop-quiet-redraw", "desktop-frame-activity")
    (quiet / "layout.lua").write_text(
        'return { sources = function() host.select_redraw_sources(""); return nil end }\n', encoding="utf-8"
    )
    manifest = json.loads((quiet / "manifest.json").read_text())
    manifest["views"]["wake"] = {"script": "wake.lua", "replaces": "hacker-elite:frontend-wake"}
    write_json(quiet / "manifest.json", manifest)
    (quiet / "wake.lua").write_text('return { wake = function() return 500 end }\n', encoding="utf-8")
    for name, delay in [("desktop-worker-cadence", 37), ("desktop-bad-worker-cadence", 0)]:
        pack = root / ("startup-" + name)
        shutil.copytree(quiet, pack)
        worker = json.loads((pack / "manifest.json").read_text())
        worker["id"] = "startup-" + name
        worker["views"]["worker-wake"] = {"script": "worker.lua", "replaces": "hacker-elite:frontend-worker-wake"}
        write_json(pack / "manifest.json", worker)
        (pack / "worker.lua").write_text(f"return {{ wake = function() return {delay} end }}\n", encoding="utf-8")
    shutil.copyfile(tests / "lua/scenarios/desktop_activity.lua", root / "desktop_activity.lua")

    broken_feedback = root / "bad-feedback-base"
    shutil.copytree(base, broken_feedback)
    catalog_path = broken_feedback / "locales/en.json"
    catalog = json.loads(catalog_path.read_text())
    catalog["messages"]["preferences.update.failed"] = "\U0010ffff"
    write_json(catalog_path, catalog)

    for name, feature in [("retired-feature", True), ("retired-target", False)]:
        pack = root / name
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.startup"
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            manifest["requires"].append("onboarding-startup-v1")
        manifest["behaviors"] = {"old.startup": {"script": "scripts/flow.lua", "state_schema": None,
            "exports": {"choose": {"function": "choose", "arguments": ["integer", "integer"], "result": "boolean"},
                        "after": {"function": "after", "arguments": ["string"], "result": "boolean"}}}}
        manifest["replacements"] = {"hacker-elite:onboarding.startup": "old.startup"}
        (pack / "scripts/flow.lua").write_text("return {choose=function() return true end,after=function() return false end}", encoding="utf-8")
        write_json(pack / "manifest.json", manifest)

    broken_loading = root / "startup-loading-failed"
    shutil.copytree(base, broken_loading)
    path = broken_loading / "locales/en.json"
    catalog = json.loads(path.read_text())
    catalog["messages"]["onboarding.return.label"] = "\U0010ffff"
    write_json(path, catalog)



if __name__ == "__main__":
    contract, data, base, app = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(prefix="hacker élite startup routing ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        font = str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")
        result = subprocess.run(
            [contract, temp, data, base, font],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=240,
            check=False,
        )
        assert "private-startup-rule" not in result.stdout + result.stderr
        assert "startup-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        saved = {
            folder: {
                p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                for p in (root / folder).iterdir()
            }
            for folder in [
                "restart-selected-active",
                "restart-booted-active",
                "restart-booted-config",
            ]
        }
        result = subprocess.run(
            [contract, temp, data, base, font, "--resume"],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=120,
            check=False,
        )
        assert "private-startup-rule" not in result.stdout + result.stderr
        assert "startup-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        for folder, before in saved.items():
            assert before == {
                p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                for p in (root / folder).iterdir()
            }
        profiles = root / "cli-active"
        settings = root / "cli-settings"
        profiles.mkdir()
        settings.mkdir()
        args = [
            app,
            "-vv",
            "--debug=graphics",
            "--smoke-test",
            "--login",
            "macos",
            temp,
            data,
            base,
            "--profiles",
            str(profiles),
            "--preferences",
            str(settings),
            "--fallback",
            font,
        ]
        result = subprocess.run(
            args,
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=30,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        assert "Window title=Hacker Elite size=1024x768" in result.stderr, result.stderr
        assert "Logical canvas=1024x768" in result.stderr, result.stderr
        assert (
            json.loads((settings / "preferences.json").read_text())["game_firsttime"]
            is True
        )
        assert not list(profiles.iterdir())
        print(
            "Application startup persists first-time"
        )

        custom = subprocess.run(
            args + ["--pack", str(root / "window-custom"), "--pack", str(root / "startup-arrival")],
            cwd=temp, capture_output=True, encoding="utf-8", timeout=30, check=False,
        )
        assert custom.returncode == 0, custom.stderr
        assert "Window title=Fenêtre du pack size=920x620" in custom.stderr, custom.stderr
        assert "Logical canvas=1024x768" in custom.stderr, custom.stderr

        for name, error in (
            ("invalid", "View value outside supported range"),
            ("duplicate", "Duplicate application window declaration"),
        ):
            rejected = subprocess.run(
                args + ["--pack", str(root / ("window-" + name))],
                cwd=temp, capture_output=True, encoding="utf-8", timeout=30, check=False,
            )
            assert rejected.returncode == 1 and error in rejected.stderr, rejected.stderr
            assert "Window title=" not in rejected.stderr, rejected.stderr
