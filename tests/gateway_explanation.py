# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import hashlib
import os
import shutil
import json
import subprocess
import tempfile
from login_fixture import returning_agent_command
from pathlib import Path

from catalog_fixture import write_json
from gateway_selection import fixtures as gateway_fixtures
from gameplay_pack_fixture import gameplay_pack
from registration import translation
from view_fixture import reload_fixture, view_pack

def fixtures(root, base):
    gateway_fixtures(root, base)
    pack = view_pack(root, "0.1.0", "controlled-gateway", "public-onboarding")
    (pack / "layout.lua").write_text("""local choices = 0
local operations = {
    page = "open-page", register = "stage-registration", ["draft-ready"] = "select-gateway",
    login = "login", connect = "connect"
}
return { handle = function(event, pending, modal, checkpoint)
    if event ~= "gateway-choice" then return assert(operations[event]) end
    assert(not checkpoint and not modal)
    choices = choices + 1
    if choices == 1 then return "stay" end
    if choices == 2 then return "connect" end
    return "publish-gateway"
end }
""", encoding="utf-8")
    route = view_pack(root, "0.1.0", "gateway-destination", "onboarding-destination")
    (route / "layout.lua").write_text("""return {handle = function(entry, checkpoint)
  assert(checkpoint == "selected")
  if entry == "published" then return "session" end
  if entry == "retry" then return "connection:fixture.connect" end
  assert(entry == "resume")
  return "explanation:fixture.explanation"
end}
""", encoding="utf-8")
    model = json.loads((base / "manifest.json").read_text())
    entry = model["entry"]
    manifest = json.loads((route / "manifest.json").read_text())
    manifest["views"]["entry"] = dict(entry, replaces="hacker-elite:entry")
    manifest["view_modules"] = {name: model["view_modules"][name] for name in entry["imports"]}
    for module in manifest["view_modules"].values():
        path = route / module["script"]
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / module["script"], path)
    source = (base / entry["script"]).read_text(encoding="utf-8")
    standard = '    ["gateway.connect"] = sequence("hacker-elite:gateway-connection"),'
    assert source.count(standard) == 1
    alternate = standard.replace('["gateway.connect"]', '["fixture.connect"]')
    source = source.replace(standard, f"{standard}\n{alternate}")
    standard = '    ["gateway.selected"] = form("hacker-elite:gateway-explanation", "none", nil, acknowledge),'
    assert source.count(standard) == 1
    alternate = standard.replace('["gateway.selected"]', '["fixture.explanation"]')
    (route / entry["script"]).write_text(source.replace(standard, f"{standard}\n{alternate}"), encoding="utf-8")
    write_json(route / "manifest.json", manifest)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/gateway_explanation_route.lua", root / "gateway_explanation_route.lua")
    reload_fixture(root, "allocation")
    translation(root / "explanation-translation", {
        "gateway.explanation.title": "Page FR", "gateway.explanation.subtitle": "Votre passerelle",
        "gateway.explanation.body": "A\u0301V", "gateway.explanation.done": "Continuer",
        "gateway.explanation.done-tooltip": "Connexion",
    })
    for name, entries in {
        "layout": {"gateway.explanation.body": "X" * 5000},
        "glyph": {"gateway.explanation.body": "\U0010ffff"},
        "tooltip-glyph": {"gateway.explanation.done-tooltip": "\U0010ffff"},
    }.items():
        translation(root / ("explanation-" + name), entries)
    shutil.copytree(base, root / "explanation-missing-base")
    for path in (root / "explanation-missing-base/locales").glob("*.json"):
        catalog = json.loads(path.read_text())
        catalog["messages"].pop("gateway.explanation.done", None)
        write_json(path, catalog)
    for variant in ("feature", "target"):
        target = root / ("explanation-retired-" + variant)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.explanation"
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if variant == "feature":
            manifest["requires"].append("gateway-explanation-v1")
        manifest["behaviors"] = {"old.page": {
            "script": "scripts/flow.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": [], "result": "nil"} for name in ("start", "activate")},
        }}
        manifest["replacements"] = {"hacker-elite:onboarding.gateway-explanation": "old.page"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/flow.lua").write_text('return {start=function() return nil end,activate=function() return nil end}', encoding="utf-8")


def app_checks(app, root, data, base, env, timeout=40):
    preferences = root / "explanation-app-preferences"
    preferences.mkdir()
    args = [str(Path(app).resolve()), "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(root / "active"), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf")]
    before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    result = subprocess.run(returning_agent_command(args), cwd=root, env=env, capture_output=True, encoding="utf-8", timeout=timeout, check=False)
    assert result.returncode == 0 and result.stderr == "", result.stderr
    for variant, expected in [("feature", "gateway-explanation-v1"), ("target", "onboarding.gateway-explanation")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / f"explanation-retired-{variant}")]),
                                cwd=root, env=env, capture_output=True, encoding="utf-8", timeout=timeout, check=False)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    print("Explanation app startup and retired API checks passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Check pack gateway explanation and optional app startup.")
    parser.add_argument("contract", type=Path)
    parser.add_argument("data", type=Path)
    parser.add_argument("base", type=Path)
    parser.add_argument("--native", action="store_true")
    parser.add_argument("--app", type=Path)
    args = parser.parse_args()
    contract, data, base = [str(path.resolve()) for path in (args.contract, args.data, args.base)]
    body = json.loads((Path(base) / "locales/en.json").read_text())["messages"][
        "gateway.explanation.body"
    ]
    assert len(body.encode()) == 601
    assert hashlib.sha256(body.encode()).hexdigest() == (
        "88668083cc1d93727cf8a72d19f2d0813830535fad096a4b5d05e9388f85d8fa"
    )
    with tempfile.TemporaryDirectory(
        prefix="hacker élite gateway explanation "
    ) as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        env = os.environ.copy()
        if args.native:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
            ],
            cwd=root,
            env=env,
            timeout=120,
            check=True,
        )

        if args.app:
            app_checks(str(args.app), root, data, base, env)
