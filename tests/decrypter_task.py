# SPDX-License-Identifier: GPL-3.0-or-later
import json
import copy
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from decrypter import fixtures as rule_fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from desktop import fixtures
from tiff_probe import tiff
from view_fixture import view_pack


def assert_task_diagnostics(stderr):
    assert "Task target completed" not in stderr
    records = [line.partition("] ")[2] for line in stderr.splitlines() if line.startswith("[tasks ")]
    ignored, = [record for record in records if record.endswith("reason=work-in-progress")]
    identity = re.search(r"owner=\d+ instance=\d+", ignored)[0]
    task = [record for record in records if f"{identity} " in record]
    assert task[0].startswith(f"Task launched {identity} title=Decrypter ")
    assert sum(record == f"Decrypter target ignored {identity} bank=128.185.0.4 memory-start=0 reason=work-in-progress"
               for record in task) == 1
    bound, = [record for record in task if record.startswith(f"Decrypter target bound {identity} ")]
    assert "bank=128.185.0.4 file-id=" in bound and "memory-start=0 work-required=540" in bound
    finished, = [record for record in task if record.startswith(f"Decrypter finished {identity} ")]
    assert "outcome=decrypted reason=encryption-cleared work=540/540" in finished
    assert task.index(bound) < task.index(ignored) < task.index(finished)
    for reason in ("source-missing", "rule-failed", "already-plain"):
        assert any(record.startswith("Decrypter finished ") and f"reason={reason} " in record for record in records)
    for reason in ("closed", "disconnected", "failed"):
        assert any(record.startswith("Task retired ") and f"title=Decrypter reason={reason} " in record for record in records)
    assert any(record.startswith("Task tick failed ") and "work-units=" in record and "cpu-policy=" in record
               for record in records)
    assert all(secret not in stderr for secret in ("Victim", "Local encrypted", "rosebud"))


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite decryption task ') as directory:
        root = Path(directory)
        fixtures(root, base)
        rule_fixtures(root, base)
        for name, width, height in [('userid', 220, 120), ('proceed', 80, 15),
                                    ('proceed_h', 80, 15), ('proceed_c', 80, 15)]:
            (root / f'graphics/{name}.tif').write_bytes(tiff(width, height, 3, bytes([30, 60, 90]) * width * height))
        (root / 'graphics/software/dec.tif').write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
        model = json.loads((base / 'manifest.json').read_text())
        target = "tasks.decrypter-flow"
        source = behavior_script(base, target).read_text()
        for name, script in [
            ("decline-pickup", source.replace("if eligible then host.pickup() end", "return")),
            ("unguarded-finish", source.replace("if host.advance() then", "if available then")),
        ]:
            folder = root / name
            pack = gameplay_pack(folder)
            pack["requires"].append("decrypter-flow-v1")
            pack["dependencies"] = {"hacker-elite": model["version"]}
            rule = copy.deepcopy(model["behaviors"][target])
            rule["script"] = "scripts/tick.lua"
            pack["behaviors"] = {"flow": rule}
            pack["replacements"] = {f"hacker-elite:{target}": "flow"}
            write_json(folder / "manifest.json", pack)
            (folder / "scripts/tick.lua").write_text(script)
        target = "decrypter-window"
        view = view_pack(root, model["version"], "decrypter-view", target, {
            "progress": message("Work indicator"), "finished": message("Work ready"),
        }, modules={
            name: base / model["view_modules"][name]["script"]
            for name in model["views"][target]["imports"]
        })
        source = (base / model["views"][target]["script"]).read_text()
        (view / "layout.lua").write_text(
            source.replace('"software/dec.tif"', '"software/dec-alternate.tif"')
            .replace('    window.targetControls()',
                     '    window.targetControls()\n    host.tooltip("progress", "decrypter-view:progress")')
            .replace('host.caption("status.finished", ui .. "status.finished", 50)',
                     'host.caption("status.ready", "decrypter-view:finished", 20)')
            .replace('return captions.decrypt(version, previous, phase, outcome)',
                     'local recipe = captions.decrypt(version, previous, phase, outcome)\n'
                     '    return recipe == "status.finished" and "status.ready" or recipe')
            .replace('progress.decrypt(sourceMissing, worked)',
                     'progress.decrypt(sourceMissing, worked and phase ~= "finished")')
        )
        widget = view / "file_tool_window.lua"
        widget.write_text(widget.read_text().replace('120, 15, "select"', '150, 15, "select"')
                          .replace('120, 13, "select"', '150, 13, "select"')
                          .replace('405, 450, 13, 13', '435, 450, 13, 13').replace('"close", 140, 1', '"close", 170, 1'))
        (root / "graphics/software/dec-alternate.tif").write_bytes(tiff(20, 15, 3, bytes((57, 91, 167)) * 20 * 15))
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/decrypter_window.lua", root / "decrypter_window.lua")
        manifest, _ = translation_fixture(root / 'bad-caption', namespace='hacker-elite', locale='en',
            messages={'decrypter.ui.status.finished': message('\U0010ffff')}, replaces=['decrypter.ui.status.finished'])
        manifest['dependencies'] = {'hacker-elite': model['version']}
        write_json(root / 'bad-caption/manifest.json', manifest)
        for resume in [[], ['default'], ['custom']]:
            result = subprocess.run([str(binary), str(root), str(data), str(base),
                str(Path(__file__).parent / 'fixtures/calendar-fallback.ttf'), str(root), 'macos', *resume],
                cwd=root, capture_output=True, text=True, timeout=180)
            assert 'decrypter-private-marker' not in result.stdout + result.stderr
            assert 'decryption-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='')
            assert result.returncode == 0, result.stderr
            if not resume:
                assert_task_diagnostics(result.stderr)
