# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare recurring default/custom saves and their existing Desktop presentation."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as desktop_fixtures
from links import scroll_images


def fixtures(root, base, example):
    desktop_fixtures(root, base)
    scroll_images(root)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/loan_interest_replay.lua", root / "loan_interest_replay.lua")
    manifest = json.loads((base / "manifest.json").read_text())
    originals = json.loads((base / "locales/en.json").read_text())["messages"]
    keys = ["session.host.bank", "loan-interest.subject", "loan-interest.body"]
    messages = {key: copy.deepcopy(originals[key]) for key in keys}
    for key, entry in messages.items():
        messages[key] = replace_text(entry, "Localized " + (entry if isinstance(entry, str) else entry["text"]))
    pack, _ = translation_fixture(
        root / "translation-default",
        namespace="hacker-elite",
        locale="en",
        messages=messages,
        replaces=keys,
    )
    pack["requires"].append("messageformat-v1")
    pack["dependencies"]["hacker-elite"] = manifest["version"]
    write_json(root / "translation-default/manifest.json", pack)
    custom = json.loads((example / "locales/en.json").read_text())["messages"]
    for key, entry in custom.items():
        custom[key] = replace_text(entry, "Localized " + (entry if isinstance(entry, str) else entry["text"]))
    directory = root / "translation-custom"
    shutil.copytree(root / "translation-default", directory)
    pack = copy.deepcopy(pack)
    pack["dependencies"]["org.example.loan-interest"] = "1.0.0"
    pack["translations"].append(
        {
            "namespace": "org.example.loan-interest",
            "locale": "en",
            "path": "locales/custom.json",
            "replaces": list(custom),
        }
    )
    write_json(directory / "manifest.json", pack)
    write_json(
        directory / "locales/custom.json",
        {"format_version": 1, "locale": "en", "messages": custom},
    )
    shutil.copytree(example, root / "failing-custom")
    path = root / "failing-custom/scripts/interest.lua"
    source = path.read_text()
    path.write_text(
        source.replace(
            "    host.schedule(deadline + 30 * 24 * 60 * 60)",
            '    host.schedule(deadline + 30 * 24 * 60 * 60)\n    error("selected recurring failure")',
        )
    )


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent
        / "tests/fixtures/rule-packs/org.example.loan-interest"
    )
    with tempfile.TemporaryDirectory(
        prefix="hacker élite recurring acceptance "
    ) as directory:
        root = Path(directory)
        fixtures(root, base, example)
        command = [
            str(binary),
            str(root),
            str(data),
            str(base),
            str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            str(example),
        ]
        modes = [[]] + [
            ["--process-resume", name, str(count)]
            for name in ("default", "custom")
            for count in (5, 6)
        ]
        for mode in modes:
            result = subprocess.run(
                command + mode,
                capture_output=True,
                encoding="utf-8",
                timeout=900 if not mode else 300,
                check=False,
            )
            assert "recurring-private-key" not in result.stdout + result.stderr
            print(result.stdout, end="")
            if result.returncode:
                raise RuntimeError(result.stderr)
