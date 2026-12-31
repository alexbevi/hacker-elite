# SPDX-License-Identifier: GPL-3.0-or-later
"""Replay one saved update after editing the source pack in place."""

import hashlib
import json
import os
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

    def replay(label, malformed=False, edit_ns=None):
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
        presented = observed.pop("presented_ns")
        if edit_ns is not None:
            assert presented > edit_ns
            print(f"{label} to frame {(presented - edit_ns) / 1e6:.3f} ms")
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
    replacement = custom / provider["behaviors"]["loan-terms"]["script"]
    if os.getenv("HE_BENCHMARK_EDITS"):
        for trial in range(6):
            shutil.copyfile(source / script, base / script)
            start = time.time_ns()
            shutil.copyfile(replacement, base / script)
            result = replay(f"Rule edit {trial}", edit_ns=start)
            assert result["gameplay"] != baseline["gameplay"] and result["loan"] == 3042
        return

    shutil.copyfile(replacement, base / script)
    rule = replay("Lua edit")
    assert rule["gameplay"] != baseline["gameplay"]
    assert rule["edited"] and not rule["original"] and rule["loan"] == 3042

    shutil.copyfile(source / script, base / script)
    catalog["messages"]["loan-interest.subject"] = "Interest charged"
    body = catalog["messages"]["loan-interest.body"]
    body["text"] = body["text"].replace("{loan,", "{balance,")
    body["arguments"]["balance"] = body["arguments"].pop("loan")
    write_json(path, catalog)
    notice = base / manifest["behaviors"]["bank.loan-interest"]["script"]
    notice.write_text(
        notice.read_text(encoding="utf-8").replace('notice_integer("loan", balance)', 'notice_integer("balance", balance)'),
        encoding="utf-8",
    )
    composed = replay("Lua notice edit")
    assert composed["gameplay"] != baseline["gameplay"]
    assert composed["original"] and not composed["edited"] and composed["loan"] == baseline["loan"]

    notice_source = notice.read_text(encoding="utf-8")
    principal = "((loan + interest + 0x80000000) & 0xffffffff) - 0x80000000"
    assert notice_source.count(principal) == 1
    notice.write_text(notice_source.replace(principal, "math.min(loan + interest, 3025)"), encoding="utf-8")
    capped = replay("Lua principal cap")
    assert capped["gameplay"] != composed["gameplay"] and capped["loan"] == 3025
    notice.write_text(notice_source, encoding="utf-8")

    (base / script).write_text("return {", encoding="utf-8")
    replay("Syntax error", malformed=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="editable pack ") as directory:
        run(Path(directory), *(Path(arg).resolve() for arg in sys.argv[1:]))
