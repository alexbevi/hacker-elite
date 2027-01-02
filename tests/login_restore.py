# SPDX-License-Identifier: GPL-3.0-or-later

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from onboarding_profile import record
from session_startup import fixtures as startup_fixtures
from view_fixture import quicksave_feedback_pack, view_pack


def fixtures(root, base):
    startup_fixtures(root, base)
    shutil.copytree(root / "boot-fixtures/deferred-session-destination", root / "restore-session-destination")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/hud_header.lua", root / "hud_header.lua")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/boot_destination.lua", root / "boot_destination.lua")
    model = json.loads((base / "manifest.json").read_text())
    entry = model["entry"]
    modules = {name: base / model["view_modules"][name]["script"] for name in entry["imports"]}
    boot = view_pack(root, model["version"], "restore-boot-route", "entry", modules=modules)
    source = (base / entry["script"]).read_text(encoding="utf-8")
    standard = '    ["gateway.startup"] = sequence("hacker-elite:gateway-boot"),'
    assert source.count(standard) == 1
    alternate = standard.replace("gateway.startup", "fixture.boot")
    (boot / "layout.lua").write_text(source.replace(standard, f"{standard}\n{alternate}"), encoding="utf-8")
    manifest = json.loads((boot / "manifest.json").read_text())
    manifest["views"]["destination"] = {"script": "destination.lua", "replaces": "hacker-elite:session-destination"}
    write_json(boot / "manifest.json", manifest)
    (boot / "destination.lua").write_text('''return {handle = function(boot_complete, resuming, retrying)
  assert(not boot_complete and resuming)
  return retrying and "boot:fixture.boot" or "boot:missing.boot"
end}
''', encoding="utf-8")
    (root / "active/Agent.usr").write_bytes(record())
    for name, schema in [("changed", None), ("state", 7)]:
        target = root / ("restore-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.restore-clock"
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        manifest["requires"].append("session-clock-v2")
        manifest["behaviors"] = {"clock": {"script": "scripts/flow.lua", "state_schema": schema,
            "exports": {"advance": {"function": "advance", "arguments": ["integer"] * 4, "result": "nil"}}}}
        manifest["replacements"] = {"hacker-elite:session.clock": "clock"}
        (target / "scripts/flow.lua").write_text("-- Identity/state fixture\n" + behavior_script(base, "session.clock").read_text(), encoding="utf-8")
        write_json(target / "manifest.json", manifest)
    from navigation_fixture import translations
    translations(root, base, "restore-desktop-", [
        ("custom", {"desktop.gateway.login.body": "Écran du Gateway"}),
        ("failed", {"desktop.gateway.login.body": "\U0010ffff"}),
    ], locale="fr")


def quicksave_reload_fixture(root, base):
    tests = Path(__file__).parent
    shutil.copyfile(tests / "lua/scenarios/quicksave_reload.lua", root / "quicksave_reload.lua")
    pack = root / "reload-slots"
    shutil.copytree(tests / "fixtures/view-packs/moved-slots", pack)
    manifest = json.loads((pack / "manifest.json").read_text())
    view = manifest["views"]["moved-slots"]
    path = Path(view["script"])
    original = (base / path).read_text(encoding="utf-8")
    layout = original.replace('prefix = "hud_quicksave ", x = 632', 'prefix = "edited_slot ", x = 635')
    rejected = layout.replace('for i = 1, count do slot(i, layout, recovery) end',
                              'for i = 1, count do slot(i, layout, recovery) end\n'
                              '    host.shape("outside", "button", 1024, 3, 15, 15, "", "")')
    hidden = layout.replace("if not recovery or has_save(count) then", "if recovery and has_save(count) then")
    compact_date = layout.replace('"game_date_long"', '"game_date_short"').replace('dialog_date("long")', 'dialog_date("short")')
    invalid_date = compact_date.replace('"game_date_short"', '"game_date_missing"')
    for name, source in [("replacement", layout), ("hidden", hidden), ("invalid", rejected),
                         ("compact-date", compact_date), ("invalid-date", invalid_date)]:
        variant = path.with_name(name + ".lua")
        (pack / variant).write_text(source, encoding="utf-8")
        view["script"] = variant.as_posix()
        write_json(pack / (name + ".json"), manifest)

    recipe = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))["messages"]["calendar.short"]
    recipe["text"] = "Slot date: " + recipe["text"]
    write_json(pack / "dates.json", {"format_version": 1, "locale": "en", "messages": {"timestamp": recipe}})
    date_manifest = json.loads((pack / "replacement.json").read_text(encoding="utf-8"))
    date_manifest["requires"].append("messageformat-v1")
    date_manifest["default_locale"] = "en"
    date_manifest["catalogs"] = {"en": "dates.json"}
    for name, key in (("date-recipe", "timestamp"), ("invalid-date-recipe", "missing")):
        script = f"{name}.lua"
        date_manifest["views"]["date"] = {"script": script, "replaces": "hacker-elite:quicksave-date"}
        (pack / script).write_text(
            f'return {{compose = function() host.date_text("moved-slots:{key}", "") return nil end}}',
            encoding="utf-8",
        )
        write_json(pack / (name + ".json"), date_manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite login restore ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        if "--quicksaves" in sys.argv[4:]:
            shutil.copytree(Path(__file__).parent / "fixtures/view-packs/moved-slots", root / "restore-moved-slots")
            quicksave_reload_fixture(root, Path(base))
            quicksave_feedback_pack(root, json.loads((Path(base) / "manifest.json").read_text())["version"])
        result = subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                *sys.argv[4:],
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=360,
            check=False,
        )
        assert "restore-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--quicksaves" in sys.argv[4:]:
            shown, = [line.split("=", 1)[1] for line in result.stdout.splitlines()
                      if line.startswith("Quickload dialog reference=")]
            failure, = [line for line in result.stderr.splitlines() if f"error: ref={shown} " in line]
            assert "Quicksave slot 1 -> read quicksave" in failure and "code=session-storage.record" in failure
            rejected, = [line.split("=", 1)[1] for line in result.stdout.splitlines()
                         if line.startswith("Confirmation reference=")]
            assert any(f"error: ref={rejected} " in line and "Quicksave slot 2 -> prepare save confirmation" in line
                       for line in result.stderr.splitlines())
            assert "Quicksaves.usr" not in failure and str(root) not in failure
            sys.exit(0)
        assert "Profile loading frame could not present" not in result.stderr
        frames = result.stderr.split("Frontend presented view=profile-loading")
        assert len(frames) > 1 and "Login storage prepared" not in frames[0]
        assert any("Login storage prepared" in frame for frame in frames[1:])
        shown, = [line.split("=", 1)[1] for line in result.stdout.splitlines() if line.startswith("Load dialog reference=")]
        failures = [line.partition("] ")[2] for line in result.stderr.splitlines() if line.startswith("[saveload ")]
        failure, = [line for line in failures if line.startswith(f"error: ref={shown} ")]
        assert "code=session-storage.not-regular" in failure and "Open session -> read saved session -> read save slots" in failure
        assert "UnreadableSave" not in failure and str(root) not in failure
        for shown in (line.split("=", 1)[1] for line in result.stdout.splitlines()
                      if line.startswith("Session-open dialog reference=")):
            failure, = [line for line in failures if line.startswith(f"error: ref={shown} ")]
            assert "Open session" in failure and "code=session-storage.io" in failure
            assert "write staging record" in failure
