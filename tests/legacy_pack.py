# SPDX-License-Identifier: GPL-3.0-or-later
"""Restore the synthetic pre-rename profile, both generations and a quicksave."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile

from navigation_fixture import translations


def snapshot(home):
    return {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.rglob("*") if p.is_file()}


def run(root, contract, probe, data, base):
    fixtures = Path(__file__).resolve().parent / "fixtures"
    home = root / "profile"
    with ZipFile(fixtures / "legacy-pack.zip") as archive:
        archive.extractall(home)
    original = snapshot(home)
    expected = json.loads(original["Agent.state0"][0][8:-4])
    state = expected["state"]
    assert state["generation"] == 3 and state["world_schedule"]["events"]
    assert "org.hackerelite.base" in expected["profile"]["releases"]
    subprocess.run([contract, data, base, home, "--legacy-pack"], check=True, timeout=30)
    assert snapshot(home) == original

    def inspect(*packs, save=False):
        args = ["--save-current", home, "Agent", "3"] if save else ["--load", home, "Agent"]
        return json.loads(subprocess.check_output([probe, *args, data, base, *packs], timeout=30))

    first = inspect()
    assert first["messages"][0]["subject"]["rendered"] == "Welcome to Uplink"
    assert first["gameplay_sha256"] == expected["profile"]["gameplay_sha256"]
    translations(root, base, "", [("translation", {"session.mail.welcome.subject": "Restored welcome"})])
    custom = inspect(fixtures / "rule-packs/org.example.loan-terms", root / "translation")
    assert custom["messages"][0]["subject"]["rendered"] == "Restored welcome"
    assert snapshot(home) == original

    published = inspect(save=True)
    assert published["generation"] == 4 and published["storage"]["slot"] == 1
    saved = snapshot(home)
    assert {k for k in original if original[k] != saved[k]} == {"Agent.state1"}
    state["generation"] = 4
    for group, fields in [("hosts", ("name", "owner")), ("messages", ("from", "subject", "body")),
                          ("missions", ("employer", "description", "details"))]:
        for entry in state[group]:
            for field in fields:
                for key in ("behavior", "key"):
                    ref = entry[field][key]
                    assert ref.startswith("org.hackerelite.base:")
                    entry[field][key] = "hacker-elite:" + ref.split(":", 1)[1]
    assert expected["version"] == 62
    expected["version"] = 148
    special_missions = state["progress"].pop("special_missions")
    assert special_missions == 0
    state["progress"]["completed_objectives"] = []
    for event in state["world_schedule"]["events"]:
        kind = event["kind"]
        if kind in {"loan-interest", "security-reset", "mission-due-check", "offer-expiry"}:
            event["kind"] = "pack-stateless"
            event["pack"] = {"owner": "hacker-elite", "name": kind, "payload": ""}
    assert json.loads(saved["Agent.state1"][0][8:-4]) == expected
    assert inspect() == published
    assert snapshot(home) == saved


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="legacy pack ") as directory:
        run(Path(directory), *(Path(arg).resolve() for arg in sys.argv[1:]))
