# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent archive bytes for retained dataset-reader lifetime checks."""
from pathlib import Path
import subprocess
import sys
import tempfile

from archive_probe import archive

if __name__ == '__main__':
    binary = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix='hacker élite mounts ') as directory:
        root = Path(directory)
        for name, value in [('native', b'native-pool'), ('later', b'later-pool'),
                            ('different', b'different-dataset')]:
            (root / f'{name}.dat').write_bytes(archive([('data/pool.txt', value)]))
        subprocess.run([str(binary), str(root)], check=True, timeout=5)
