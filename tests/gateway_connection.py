# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import json
import os
import shutil
import subprocess
import tempfile
from login_fixture import returning_agent_command
from pathlib import Path

from catalog_fixture import write_json
from gateway_explanation import fixtures as explanation_fixtures
from gameplay_pack_fixture import gameplay_pack
from registration import translation
from view_fixture import view_pack


def fixtures(root, base):
    explanation_fixtures(root, base)
    flow = view_pack(root, "0.1.0", "gated-connection", "gateway-connection-flow")
    (flow / "layout.lua").write_text('''return {
      handle = function(event, checkpoint)
        if event == "return" then return "return" end
        if event == "complete" then return "enter-session" end
        if checkpoint == "selected" then return "publish" end
        return "stay"
      end,
      failure = function() return "gateway_failed" end,
    }
    ''', encoding="utf-8")
    for pack in ("relay", "lobby"):
        shutil.copytree(Path(__file__).parent / "fixtures/view-packs" / pack, root / pack)
    previous = root / "base-before-completion"
    shutil.copytree(base, previous)
    manifest = json.loads((previous / "manifest.json").read_text())
    manifest["version"] = "0.18.0"
    write_json(previous / "manifest.json", manifest)
    for locale in manifest["catalogs"]:
        path = previous / f"locales/{locale}.json"
        catalog = json.loads(path.read_text())
        catalog["messages"] = {key: value for key, value in catalog["messages"].items()
                               if not key.startswith("gateway.completion.")}
        write_json(path, catalog)
    translation(root / "connection-translation", {
        "gateway.connection.establishing": "Connexion en cours",
        "gateway.connection.acknowledging": "Reprise",
    })
    for phase in ("establishing", "acknowledging"):
        translation(root / ("connection-failed-" + phase), {"gateway.connection." + phase: "\U0010ffff"}, "en")
    for variant, feature in {
        "feature": "gateway-connection-v1", "dialler": "gateway-connection-dialler-v1",
        "sounds": "gateway-connection-sounds-v1", "target": None,
    }.items():
        target = root / ("connection-retired-" + variant)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.connection"
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            manifest["requires"].append(feature)
        manifest["behaviors"] = {"old.sequence": {"script": "scripts/flow.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": [], "result": "nil"} for name in ("start", "advance")}}}
        manifest["replacements"] = {"hacker-elite:onboarding.gateway-connection": "old.sequence"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/flow.lua").write_text('return {start=function() return nil end,advance=function() return nil end}', encoding="utf-8")


def app_checks(app, root, data, base, env):
    preferences = root / "connection-app-preferences"
    preferences.mkdir()
    args = [str(Path(app).resolve()), "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(root / "active"), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf")]
    before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    result = subprocess.run(returning_agent_command(args), cwd=root, env=env, capture_output=True, text=True, timeout=40, check=False)
    assert result.returncode == 0 and result.stderr == "", result.stderr
    for variant, expected in [("feature", "gateway-connection-v1"), ("target", "onboarding.gateway-connection")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / f"connection-retired-{variant}")]),
                                cwd=root, env=env, capture_output=True, text=True, timeout=40, check=False)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    print("Connection app startup and retired API checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Check pack gateway connection and optional app startup.")
    parser.add_argument("contract", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument("base", type=Path)
    parser.add_argument("--native", action="store_true")
    parser.add_argument("--app", type=Path)
    args = parser.parse_args()
    contract, data, base = [str(path.resolve()) for path in (args.contract, args.data, args.base)]
    with tempfile.TemporaryDirectory(prefix="hacker élite gateway connection ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        env = os.environ.copy()
        if args.native:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run([contract, str(root), data, base,
                        str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf")],
                       cwd=root, env=env, timeout=120, check=True)
        if args.app:
            app_checks(str(args.app), root, data, base, env)
