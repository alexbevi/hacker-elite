# SPDX-License-Identifier: GPL-3.0-or-later

import json
import os
import shutil
import subprocess
import sys
import tempfile
from login_fixture import returning_agent_command
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import map_images
from view_fixture import registration_fixture
from public_server_about import fixtures as about_fixtures


def translation(root, entries, locale="fr"):
    root.mkdir()
    manifest, _, _ = catalog_fixture(root)
    manifest.update({
        "id": "org.example.registration-text",
        "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None,
        "catalogs": {},
        "dependencies": {"hacker-elite": "0.1.0"},
        "translations": [{"namespace": "hacker-elite", "locale": locale,
                          "path": f"locales/{locale}.json", "replaces": list(entries) if locale == "en" else []}],
    })
    write_json(root / "manifest.json", manifest)
    write_json(root / f"locales/{locale}.json", {"format_version": 1, "locale": locale,
                                               "messages": {key: message(value) for key, value in entries.items()}})


def retired_registration(root, feature=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.registration"
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    if feature:
        manifest["requires"].append("registration-v1")
    manifest["behaviors"] = {"old.form": {
        "script": "scripts/flow.lua", "state_schema": None,
        "exports": {
            "start": {"function": "start", "arguments": [], "result": "nil"},
            "submit": {"function": "submit", "arguments": ["string"] * 3, "result": "nil"},
        },
    }}
    manifest["replacements"] = {"hacker-elite:onboarding.registration": "old.form"}
    (root / "scripts/flow.lua").write_text("return {start=function() return nil end,submit=function(a,b,c) return nil end}", encoding="utf-8")
    write_json(root / "manifest.json", manifest)


def fixtures(root, base):
    about_fixtures(root)
    map_images(root)
    translation(root / "registration-translation", {
        "registration.name.placeholder": "Votre nom",
        "registration.name.label": "Nom",
        "registration.done": "Valider",
        "registration.done-tooltip": "Continuer",
        "registration.error.username": "Nom requis",
    })
    translation(root / "registration-placeholder", {"registration.name.placeholder": "n" * 62 + "e\u0301"})
    translation(root / "registration-long", {"registration.title": "X" * 5000})
    translation(root / "registration-glyph", {"registration.body": "\U0010ffff"})
    translation(root / "registration-tooltip-glyph", {"registration.done-tooltip": "\U0010ffff"})
    translation(root / "registration-feedback-glyph", {"registration.error.username": "\U0010ffff"}, "en")
    folder = root / "registration-policy"
    policy = gameplay_pack(folder)
    policy["dependencies"] = {"hacker-elite": "0.1.0"}
    policy["behaviors"] = {"admission": {
        "script": "scripts/flow.lua", "state_schema": None,
        "exports": {"reject": {"function": "reject", "arguments": ["boolean"] * 3, "result": "string"}},
    }}
    policy["replacements"] = {"hacker-elite:onboarding.draft-admission": "admission"}
    write_json(folder / "manifest.json", policy)
    (folder / "scripts/flow.lua").write_text('''
local function reject()
    if host.name_is("Fixture Reserved") then return "reserved" end
    return ""
end
return {reject = reject}
''', encoding="utf-8")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/onboarding_draft.lua", root / "onboarding_draft.lua")
    retired_registration(root / "registration-retired-feature", True)
    retired_registration(root / "registration-retired-target")
    shutil.copytree(base, root / "registration-missing-base")
    for path in (root / "registration-missing-base/locales").glob("*.json"):
        catalog = json.loads(path.read_text())
        catalog["messages"].pop("registration.confirmation.label", None)
        write_json(path, catalog)


def app_checks(app, root, data, base, env):
    fixtures_path = Path(__file__).parent.resolve() / "fixtures"
    preferences = root / "app-preferences"
    preferences.mkdir()
    args = [str(Path(app).resolve()), "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(root / "active"), "--preferences", str(preferences),
            "--fallback", str(fixtures_path / "pseudo-fallback.ttf")]
    before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    result = subprocess.run(returning_agent_command(args), cwd=root, env=env, capture_output=True, encoding="utf-8", timeout=40, check=False)
    assert result.returncode == 0 and result.stderr == "", result.stderr
    for variant, expected in [("feature", "registration-v1"), ("target", "onboarding.registration")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / f"registration-retired-{variant}")]),
                                cwd=root, env=env, capture_output=True, encoding="utf-8", timeout=40, check=False)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "active").iterdir()}
    print("Registration app startup and retired API checks passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite registration ") as temporary:
        root = Path(temporary)
        fixtures(root, Path(base))
        registration_fixture(root)
        env = os.environ.copy()
        if "--native" in sys.argv[4:]:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run([contract, str(root), data, base,
                        str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf")],
                       cwd=root, env=env, timeout=90, check=True)
        if "--app" in sys.argv[4:]:
            app_checks(sys.argv[sys.argv.index("--app") + 1], root, data, base, env)
