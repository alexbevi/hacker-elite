# SPDX-License-Identifier: GPL-3.0-or-later
"""Replay one saved update after editing the source pack in place."""

import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from catalog_fixture import write_json
from desktop_connection import fixtures
from links import scroll_images


def snapshot(home):
    return {p.name: (p.stat().st_mtime_ns, p.read_bytes()) for p in home.iterdir() if p.is_file()}


def run(root, binary, data, source):
    base = shutil.copytree(source, root / "editable")
    fixtures(root, base)
    scroll_images(root)
    assets = Path(__file__).resolve().parent / "fixtures"
    command = [binary, root, data, base, assets / "calendar-fallback.ttf", "--editable-pack"]
    digest = hashlib.sha256(binary.read_bytes()).hexdigest()
    print(f"Driver {digest}, source {base}")
    subprocess.run([*command, "live"], check=True, timeout=120)
    saved = snapshot(root / "checkpoint")

    def replay(label, malformed=False):
        start = time.perf_counter()
        result = subprocess.run([*command, "resume"], capture_output=True, text=True, timeout=60)
        elapsed = time.perf_counter() - start
        assert saved and snapshot(root / "checkpoint") == saved, "Replay wrote the checkpoint"
        assert hashlib.sha256(binary.read_bytes()).hexdigest() == digest, "Driver changed between runs"
        if malformed:
            assert result.returncode and "activation" in result.stderr, result.stderr
            assert f"provider '{manifest['id']}:bank.loan-terms'" in result.stderr, result.stderr
            assert f"{script}:1:" in result.stderr, result.stderr
            print("Malformed rule rejected at activation")
            return
        if result.returncode:
            raise RuntimeError(result.stderr)
        observed = json.loads(result.stdout)
        print(f"{label}: {elapsed:.3f}s including restore and presentation, loan {observed['loan']}")
        return observed

    manifest = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    script = manifest["behaviors"]["bank.loan-terms"]["script"]
    baseline = replay("Baseline")
    assert baseline["original"] and not baseline["edited"] and baseline["loan"] == 3050

    path = base / manifest["catalogs"]["en"]
    catalog = json.loads(path.read_text(encoding="utf-8"))
    catalog["messages"]["loan-interest.subject"] = "Monthly charge"
    write_json(path, catalog)
    caption = replay("Caption edit")
    assert caption == {**baseline, "original": False, "edited": True}

    custom = assets / "rule-packs/org.example.loan-terms"
    provider = json.loads((custom / "manifest.json").read_text(encoding="utf-8"))
    shutil.copyfile(custom / provider["behaviors"]["loan-terms"]["script"], base / script)
    rule = replay("Lua edit")
    assert rule["gameplay"] != baseline["gameplay"]
    assert rule["edited"] and not rule["original"] and rule["loan"] == 3042

    (base / script).write_text("return {", encoding="utf-8")
    replay("Syntax error", malformed=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="editable pack ") as directory:
        run(Path(directory), *(Path(arg).resolve() for arg in sys.argv[1:]))
