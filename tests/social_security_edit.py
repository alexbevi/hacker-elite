# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected edit permissions, atomic publication and fresh-process retention."""
from pathlib import Path
import subprocess
import sys
import tempfile

from record_edit_fixture import fixtures


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite social-security edit ') as temporary:
        root = Path(temporary)
        fixtures(root, base, target="records.social-security-access", feature="social-security-access-v1",
                 private_marker="social-security-edit-private-marker")
        command = [str(binary), str(data), str(base), str(root)]
        result = subprocess.run(command, capture_output=True, text=True, timeout=120)
        print(result.stdout, end='')
        assert 'social-security-edit-private-marker' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        def snapshot():
            return {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                    for name in ['saved', 'custom'] for p in (root / name).rglob('*') if p.is_file()}
        before = snapshot()
        subprocess.run(command + ['restart'], check=True, timeout=120)
        assert before == snapshot(), 'Read-only edit restoration wrote files'
