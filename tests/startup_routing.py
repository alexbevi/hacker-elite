# SPDX-License-Identifier: GPL-3.0-or-later
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop import behavior_pack
from desktop import fixtures as desktop_fixtures


def fixtures(root, base):
    desktop_fixtures(root, base)
    broken_feedback = root / "bad-feedback-base"
    shutil.copytree(base, broken_feedback)
    catalog_path = broken_feedback / "locales/en.json"
    catalog = json.loads(catalog_path.read_text())
    catalog["messages"]["preferences.update.failed"]["text"] = "\U0010ffff"
    write_json(catalog_path, catalog)

    for name, choose, after in [
        ("invert", "return saved~=1", 'return event~="new-user"'),
        ("wrong", "return 1", "return false"),
        ("error", 'error("private-startup-rule")', "return false"),
        ("after-error", "return false", 'error("private-startup-rule")'),
        ("budget", "while true do end", "return false"),
        ("host", "host.read_file()", "return false"),
        ("feature", "return true", "return false"),
        ("signature", "return true", "return false"),
        ("state", "return true", "return false"),
    ]:
        pack = root / ("startup-" + name)
        manifest = behavior_pack(
            pack,
            "org.hackerelite.base:onboarding.startup",
            "onboarding-startup-v1",
            {"choose": ["integer", "integer"], "after": ["string"]},
            "return {choose=function(saved,count) "
            + choose
            + " end,after=function(event) "
            + after
            + " end}",
        )
        manifest["id"] = "org.example.startup"
        for export in manifest["behaviors"]["flow"]["exports"].values():
            export["result"] = "boolean"
        if name == "feature":
            manifest["requires"].remove("onboarding-startup-v1")
        if name == "signature":
            manifest["behaviors"]["flow"]["exports"]["choose"]["arguments"] = []
        if name == "state":
            manifest["behaviors"]["flow"]["state_schema"] = 1
        write_json(pack / "manifest.json", manifest)

    behavior_pack(
        root / "startup-loading-failed",
        "org.hackerelite.base:onboarding.initial-loading",
        "initial-loading-v1",
        {"start": [], "advance": []},
        'error("private-startup-rule")',
    )


if __name__ == "__main__":
    contract, data, base, app = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(prefix="hacker élite startup routing ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        font = str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")
        result = subprocess.run(
            [contract, temp, data, base, font],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=240,
            check=False,
        )
        assert "private-startup-rule" not in result.stdout + result.stderr
        assert "startup-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        saved = {
            folder: {
                p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                for p in (root / folder).iterdir()
            }
            for folder in [
                "restart-selected-active",
                "restart-booted-active",
                "restart-booted-config",
            ]
        }
        result = subprocess.run(
            [contract, temp, data, base, font, "--resume"],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=120,
            check=False,
        )
        assert "private-startup-rule" not in result.stdout + result.stderr
        assert "startup-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        for folder, before in saved.items():
            assert before == {
                p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                for p in (root / folder).iterdir()
            }
        profiles = root / "cli-active"
        settings = root / "cli-settings"
        profiles.mkdir()
        settings.mkdir()
        args = [
            app,
            "--smoke-test",
            "--login",
            "macos",
            temp,
            data,
            base,
            "--profiles",
            str(profiles),
            "--preferences",
            str(settings),
            "--fallback",
            font,
        ]
        result = subprocess.run(
            args,
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=30,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        assert (
            json.loads((settings / "preferences.json").read_text())["game_firsttime"]
            is True
        )
        before = {
            p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in settings.iterdir()
        }
        result = subprocess.run(
            [*args, "--startup", "login"],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=30,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        assert before == {
            p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in settings.iterdir()
        }
        assert not list(profiles.iterdir())
        print(
            "Application startup persists first-time; explicit login override preserves it"
        )
