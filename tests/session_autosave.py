# SPDX-License-Identifier: GPL-3.0-or-later

import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path
import json
import shutil

from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from login_restore import fixtures as restore_fixtures
from view_fixture import view_pack


def fixtures(root, base):
    restore_fixtures(root, base)
    tests = Path(__file__).resolve().parent
    shutil.copyfile(tests / "lua/scenarios/autosave_wake.lua", root / "autosave_wake.lua")
    for name, delay in [("default", None), ("replacement", 43), ("invalid", 0)]:
        pack = view_pack(root, "0.1.0", f"autosave-wake-{name}", "frontend-wake")
        (pack / "layout.lua").write_text('return { wake = function() return 500 end }\n', encoding="utf-8")
        manifest = json.loads((pack / "manifest.json").read_text())
        manifest["views"]["music"] = {"script": "music.lua", "replaces": "hacker-elite:frontend-music-request"}
        (pack / "music.lua").write_text('return { request = function() return false end }\n', encoding="utf-8")
        if delay is not None:
            manifest["views"]["save-wake"] = {"script": "save.lua", "replaces": "hacker-elite:frontend-save-wake"}
            (pack / "save.lua").write_text(f'return {{ wake = function() return {delay} end }}\n', encoding="utf-8")
        if name == "replacement":
            manifest["views"]["redraw"] = {"script": "redraw.lua", "replaces": "hacker-elite:frontend-redraw"}
            (pack / "redraw.lua").write_text("""
return { redraw = function(_, _, _, _, _, _, _, _, save_pending, save_completed)
    assert(not (save_pending and save_completed))
    return save_completed
end }
""", encoding="utf-8")
        write_json(pack / "manifest.json", manifest)
    pack = view_pack(root, "0.1.0", "autosave-first", "frontend-update")
    (pack / "layout.lua").write_text("""local previous
    return { update = function(screen)
        assert(screen ~= previous)
        local from = previous
        previous = screen
        if screen == "desktop" then
            assert(from == "login")
            return "startup autosave clock screen music preferences"
        end
        return "startup clock screen music autosave preferences"
    end }
""", encoding="utf-8")
    overrides = {
        "title": message("Save report"),
        "autosave": message("Autosave is pending another attempt."),
        "exit": message("Exit is pending another attempt."),
    }
    pack = view_pack(root, "0.1.0", "autosave-feedback-first", "session-save-feedback", overrides)
    (pack / "layout.lua").write_text("""
return { handle = function(exit_failed, autosave)
    local title = "autosave-feedback-first:title"
    if autosave == "failed" then
        host.notice("autosave", title, "autosave-feedback-first:autosave")
    elseif exit_failed then
        host.notice("exit", title, "autosave-feedback-first:exit")
    end
    return nil
end }
""", encoding="utf-8")
    pack = view_pack(root, "0.1.0", "invalid-save-feedback", "session-save-feedback")
    (pack / "layout.lua").write_text("""
return { handle = function(exit_failed)
    assert(exit_failed)
    host.notice("exit", "hacker-elite:ui.action.failed.title", "hacker-elite:session.exit.failed")
    error("Discard staged feedback")
end }
""", encoding="utf-8")
    for name, interval in (("autosave-interval-fast", 3), ("autosave-interval-invalid", 0)):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        manifest["requires"].append("session-autosave-interval-v1")
        manifest["behaviors"] = {
            "interval": {"script": "scripts/interval.lua", "state_schema": None, "exports": {
                "interval": {"function": "interval", "arguments": [], "result": "integer"},
            }},
        }
        manifest["replacements"] = {"hacker-elite:session.autosave-interval": "interval"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/interval.lua").write_text(
            f"return {{interval = function() return {interval} end}}", encoding="utf-8")

    for name in ["feature", "target"]:
        target = root / ("autosave-retired-" + name)
        manifest = gameplay_pack(target)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if name == "feature":
            manifest["requires"].append("session-autosave-v1")
        else:
            manifest["replacements"] = {"hacker-elite:session.autosave": "sample.flow"}
        write_json(target / "manifest.json", manifest)


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
    preferences = root / "autosave-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "session-autosave-v1"), ("target", "session.autosave")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("autosave-retired-" + name))]),
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
    assert_returning_agent_preferences(preferences)
    print("App startup/close and retired autosave API rejection passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite autosave ") as temp:
        fixtures(Path(temp), Path(base))
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=180,
            check=False,
        )
        assert "autosave-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        shown, = [line.split("=", 1)[1] for line in result.stdout.splitlines()
                  if line.startswith("Autosave dialog reference=")]
        failure, = [line for line in result.stderr.splitlines()
                    if line.startswith("[saveload ") and line.partition("] ")[2].startswith(f"error: ref={shown} ")]
        assert "code=session-storage.not-regular" in failure and "Autosave -> background save -> read save slots" in failure
        assert "live-generation=1" in failure
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(temp), data, base)
