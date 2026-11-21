# SPDX-License-Identifier: GPL-3.0-or-later
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from decrypter import fixtures as rule_fixtures
from desktop import fixtures
from tiff_probe import tiff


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
        manifest, _ = translation_fixture(root / 'bad-caption', namespace='org.hackerelite.base', locale='en',
            messages={'decrypter.ui.status.finished': message('\U0010ffff')}, replaces=['decrypter.ui.status.finished'])
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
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
