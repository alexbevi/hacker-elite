# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the authenticated board with disposable worlds and synthetic input."""

from pathlib import Path
import json
import copy
import shutil
import subprocess
import sys
import tempfile

from mission_expiry import expiry_script, remove_old_offers
from mission_board import mission_pack
from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from tiff_probe import tiff


def variants(root, base, examples):
    for name, entries in {
        "translated": {"mission.board.ui.exit.label": message("Retour é" * 8)},
        "bad-entry": {"mission.board.ui.date.label": message("\U0010ffff")},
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
    for name in ("locked", "scroll", "bad-details", "rule-error", "expiry", "expiry-error"):
        folder = root / name
        shutil.copytree(examples / "org.example.mission-board", folder)
        script = (folder / "scripts/board.lua").read_text()
        if name == "locked":
            script = script.replace("rank + 1 >= minimum", "rank >= minimum")
        if name == "scroll":
            script = script.replace(
                "for _, offset in ipairs({0, 4}) do", "for offset=0,39 do"
            )
        if name == "rule-error":
            script = script.replace(
                "return rank + 1 >= minimum", 'error("board visibility failed")'
            )
        if name == "bad-details":
            path = folder / "locales/en.json"
            catalog = json.loads(path.read_text())
            catalog["messages"]["public"]["text"] += "\U0010ffff"
            write_json(path, catalog)
        if name.startswith('expiry'):
            model = json.loads((base / 'manifest.json').read_text())
            manifest = json.loads((folder / 'manifest.json').read_text())
            declaration = copy.deepcopy(model['behaviors']['missions.expire'])
            declaration['script'] = 'scripts/expiry.lua'
            manifest['behaviors']['expiry'] = declaration
            manifest['requires'].extend(['mission-expiry-v1', 'pack-board-housekeeping-v1', 'pack-event-cadence-v1'])
            cadence = "initial and date or date + 5"
            manifest['behaviors']['expiry-clock'] = dict(declaration, script='scripts/expiry-clock.lua')
            manifest['replacements']['hacker-elite:missions.expire'] = 'expiry-clock'
            (folder / 'scripts/expiry-clock.lua').write_text(
                expiry_script('error("The cadence rule must not remove offers")', cadence), encoding='utf-8')
            event = 'events.offer-expiry'
            manifest['behaviors']['expiry-event'] = dict(model['behaviors'][event], script='scripts/expiry-event.lua')
            manifest['behaviors']['expiry-event'].pop('imports', None)
            manifest['replacements']['hacker-elite:' + event] = 'expiry-event'
            (folder / 'scripts/expiry-event.lua').write_text(f'''
return {{
    accepts = function(payload) return payload == "" end,
    dispatch = function()
        host.apply_board_housekeeping("{manifest['id']}:expiry")
        host.reschedule(host.event_deadline("missions.expire"))
        return nil
    end,
}}
''', encoding='utf-8')
            finish = 'error("expiry failure after removal")' if name == 'expiry-error' else 'return nil'
            source = expiry_script(remove_old_offers(5) + finish, cadence)
            (folder / declaration['script']).write_text(source)
            write_json(folder / 'manifest.json', manifest)
        (folder / "scripts/board.lua").write_text(script)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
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
    with tempfile.TemporaryDirectory(
        prefix="hacker élite mission board page "
    ) as directory:
        root = Path(directory)
        variants(root, base, examples)
        mission_pack(root / "contribution", "relay")
        if not retail:
            jobs = root / "jobs"
            shutil.copytree(repository / "tests/fixtures/view-packs/jobs", jobs)
            manifest = jobs / "manifest.json"
            shutil.copyfile(manifest, root / "replacement.json")
            original = json.loads(manifest.read_text())
            del original["views"]["jobs"]["replaces"]
            write_json(manifest, original)
            shutil.copyfile(manifest, root / "original.json")
            fixtures(root, base)
            for name, width, height in [
                ("userid", 220, 120),
                ("proceed", 80, 15),
                ("proceed_h", 80, 15),
                ("proceed_c", 80, 15),
            ]:
                (root / f"graphics/{name}.tif").write_bytes(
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
                str(repository / "tests/lua/scenarios/mission_board.lua"),
                *retail,
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=150,
            check=False,
        )
        assert "scenario-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        capture = root / "mission-board-accepted.bmp"
        if not capture.exists():
            capture = root / "mission-board.bmp"
        if "--capture" in sys.argv and capture.exists():
            shutil.copy2(
                capture, sys.argv[sys.argv.index("--capture") + 1]
            )
        if result.returncode:
            raise RuntimeError(result.stderr)
