# SPDX-License-Identifier: GPL-3.0-or-later
"""Check preference transport and replacement through independent probe processes."""

import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def contract(probe):
    with tempfile.TemporaryDirectory(prefix="hacker élite preferences ") as temp:
        root = Path(temp)
        selected = root / "preferences.json"
        unrelated = root / "retail-options"
        unrelated.write_bytes(b"game_firsttime = 1\n")

        def snapshot():
            return {
                p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                for p in root.iterdir()
                if p.is_file()
            }

        def run(value=None, expected=None, **kwargs):
            args = [probe, str(root)]
            if value is not None:
                args = [probe, "--first-time", str(root), value]
            result = subprocess.run(
                args,
                capture_output=True,
                encoding="utf-8",
                timeout=10,
                check=False,
                **kwargs,
            )
            data = json.loads(result.stdout)
            assert result.returncode == (1 if "error" in data else 0), result
            if expected is not None:
                assert data == expected, (data, expected)
            return data

        before = snapshot()
        run(expected={"first_time": None})
        assert snapshot() == before
        run("true", {"first_time": True, "changed": True, "cleanup": False})
        assert json.loads(selected.read_text()) == {
            "format": "hacker-elite.preferences.v1",
            "game_firsttime": True,
        }
        before = snapshot()
        run(expected={"first_time": True})
        run("true", {"first_time": True, "changed": False, "cleanup": False})
        assert snapshot() == before
        run("false", {"first_time": False, "changed": True, "cleanup": False})
        before = snapshot()
        run(expected={"first_time": False})
        run("false", {"first_time": False, "changed": False, "cleanup": False})
        assert snapshot() == before
        # A partial staging write cannot replace the selected preference.
        if os.name == "posix":
            import resource
            import signal

            def limit():
                signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
                resource.setrlimit(resource.RLIMIT_FSIZE, (8, 8))

            run("true", {"error": "io"}, preexec_fn=limit)
            assert snapshot() == before
            assert not list(root.glob(".he-preferences-*"))
            run(expected={"first_time": False})
            run("true", {"first_time": True, "changed": True, "cleanup": False})
        if os.name == "posix" and os.geteuid() != 0:
            before = snapshot()
            root.chmod(0o500)
            try:
                run("true", {"first_time": True, "changed": False, "cleanup": False})
                run("false", {"error": "io"})
                assert snapshot() == before
            finally:
                root.chmod(0o700)
        valid = selected.read_bytes()
        bad = [
            b"",
            b"{}",
            b"[]",
            b"\xff",
            b"{",
            b"x" * 4097,
            b'{"format":"hacker-elite.preferences.v2","game_firsttime":true}',
            b'{"format":"hacker-elite.preferences.v1","game_firsttime":1}',
            b'{"format":"hacker-elite.preferences.v1","game_firsttime":null}',
            b'{"format":"hacker-elite.preferences.v1","game_firsttime":true,"extra":0}',
            b'{"format":"hacker-elite.preferences.v1","game_firsttime":true,"game_firsttime":false}',
        ]
        for data in bad:
            selected.write_bytes(data)
            before = snapshot()
            run(expected={"error": "invalid"})
            run("false", {"error": "invalid"})
            assert snapshot() == before
        selected.unlink()
        selected.mkdir()
        before = snapshot()
        run(expected={"error": "not-regular"})
        run("true", {"error": "not-regular"})
        assert snapshot() == before and selected.is_dir()
        selected.rmdir()
        target = root / "aliased.json"
        target.write_bytes(valid)
        os.link(target, selected)
        before = snapshot()
        run(expected={"error": "aliased"})
        run("false", {"error": "aliased"})
        assert snapshot() == before
        selected.unlink()
        target.unlink()
        # Windows symlink privileges vary; do not report an unexecuted branch.
        if os.name == "posix":
            selected.symlink_to(unrelated)
            before = snapshot()
            run(expected={"error": "not-regular"})
            run("true", {"error": "not-regular"})
            assert snapshot() == before
            selected.unlink()
        selected.write_bytes(valid)
        run(expected={"first_time": json.loads(valid)["game_firsttime"]})
        assert unrelated.read_bytes() == b"game_firsttime = 1\n"
        assert not list(root.glob(".he-preferences-*"))
        missing = root / "absent"
        result = subprocess.run(
            [probe, str(missing)],
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=10,
        )
        assert result.returncode == 1 and json.loads(result.stdout) == {"error": "io"}
        assert not missing.exists()
        for invalid_root in [str(unrelated), ""]:
            for args in [
                [probe, invalid_root],
                [probe, "--first-time", invalid_root, "true"],
            ]:
                result = subprocess.run(
                    args, capture_output=True, encoding="utf-8", timeout=10, check=False
                )
                assert result.returncode == 1 and json.loads(result.stdout) == {
                    "error": "io"
                }
        assert unrelated.read_bytes() == b"game_firsttime = 1\n"
        result = subprocess.run(
            [probe, "--first-time", str(root), "yes"],
            check=False,
            capture_output=True,
            timeout=10,
        )
        assert result.returncode == 2
    print(
        "Preference missing/read/write/restart/no-op, rejection, preserved write failure and retry passed"
    )


if __name__ == "__main__":
    contract(str(Path(sys.argv[1]).resolve()))
