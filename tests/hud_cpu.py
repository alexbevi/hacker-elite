# SPDX-License-Identifier: GPL-3.0-or-later
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from hud_header import fixtures as header_fixtures


def fixtures(root, base):
    header_fixtures(root, base)
    for variant, title, scale in [
        ("empty", "", ""),
        ("localized", "é" * 60, "0 ... 50 ... 100"),
        ("multiline", "Bad\ncaption", "0 ... 100"),
    ]:
        target = root / ("cpu-" + variant)
        values = {"hud.cpu.title": message(title), "hud.cpu.scale": message(scale)}
        manifest, _ = translation_fixture(
            target,
            namespace="hacker-elite",
            locale="en",
            messages=values,
            replaces=list(values),
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(target / "manifest.json", manifest)
    for variant, caption in [("localized", "école"), ("multiline", "Bad\ncaption")]:
        target = root / ("cpu-task-" + variant)
        values = {"tutorial.ui.task.title": message(caption)}
        manifest, _ = translation_fixture(
            target, namespace="hacker-elite", locale="en", messages=values, replaces=list(values)
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(target / "manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite CPU ") as temp:
        fixtures(Path(temp), Path(base))
        shutil.copytree(Path(__file__).parent / "fixtures/view-packs/compact-cpu", Path(temp) / "compact-cpu")
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=70,
            check=False,
        )
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
