# SPDX-License-Identifier: GPL-3.0-or-later

"""Pack-selected boot presentation, translations and retired API checks."""
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import returning_agent_command
from pathlib import Path
from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack


def translation(root, entries, locale="en"):
    root.mkdir(parents=True)
    manifest, _, _ = catalog_fixture(root)
    manifest.update({"id":"org.example.boot-text", "requires":["catalogs-v1","translations-v1"],
        "default_locale":None,"catalogs":{},"dependencies":{"hacker-elite":"0.1.0"},
        "translations":[{"namespace":"hacker-elite","locale":locale,"path":f"locales/{locale}.json",
                         "replaces":list(entries) if locale=="en" else []}]})
    write_json(root / "manifest.json",manifest)
    write_json(root / f"locales/{locale}.json",{"format_version":1,"locale":locale,"messages":{key:message(value) for key,value in entries.items()}})


def fixtures(root):
    root.mkdir(parents=True,exist_ok=True)
    shutil.copytree(Path(__file__).parent / "fixtures/view-packs/relay", root / "boot-relay")
    translation(root/"bad-start",{"boot.download":"\U0010ffff"})
    translation(root/"bad-package",{"boot.package.core":"\U0010ffff"})
    translation(root/"bad-check",{"boot.check.modem":"\U0010ffff"})
    translation(root/"custom",{"boot.download":"Écran","boot.check.cpu":"Vérification"},"fr")
    french=root/"custom"
    catalog=json.loads((french/"locales/fr.json").read_text())
    catalog["messages"]["boot.percent"]={"format":"icu-mf1","text":"{percent}%","arguments":{"percent":"integer"}}
    write_json(french/"locales/fr.json",catalog)
    manifest=json.loads((french/"manifest.json").read_text());manifest["requires"].append("messageformat-v1")
    write_json(french/"manifest.json",manifest)
    for name,feature in [("feature","gateway-boot-v1"),("sounds","gateway-boot-sounds-v1"),("target",None)]:
        target=root/("retired-"+name);manifest=gameplay_pack(target)
        manifest["dependencies"]={"hacker-elite":"0.1.0"}
        if feature:manifest["requires"].append(feature)
        manifest["behaviors"]={"old.boot":{"script":"scripts/flow.lua","state_schema":None,
            "exports":{name:{"function":name,"arguments":[],"result":"nil"} for name in ("start","advance")}}}
        manifest["replacements"]={"hacker-elite:session.boot":"old.boot"}
        write_json(target/"manifest.json",manifest)
        (target/"scripts/flow.lua").write_text("return {start=function() return nil end,advance=function() return nil end}",encoding="utf-8")


def verify_native_strings(base):
    messages = json.loads((Path(base) / "locales/en.json").read_text())["messages"]
    inventory = json.loads((Path(__file__).parent / "fixtures/gateway-boot-strings.json").read_text())
    for key, native in inventory["strings"].items():
        assert messages[key] == native, key


def app_checks(app, root, data, base):
    from login_fixture import login_dataset
    login_dataset(root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes())
    profiles = root / "active"
    preferences = root / "preferences"
    profiles.mkdir()
    preferences.mkdir()
    (profiles / "Agent.usr").write_bytes(b"opaque\x00\xff")
    args = returning_agent_command([
        app, "--smoke-test", "--login", "macos", str(root), data, base,
        "--profiles", str(profiles), "--preferences", str(preferences),
        "--fallback", str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
    ])

    def snapshot():
        return {p: (p.read_bytes(), p.stat().st_mtime_ns)
                for folder in (profiles, preferences) for p in folder.iterdir()}

    before = snapshot()
    result = subprocess.run(args, cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    assert snapshot() == before
    for name, expected in [("feature", "gateway-boot-v1"), ("sounds", "gateway-boot-sounds-v1"), ("target", "session.boot")]:
        result = subprocess.run(args + ["--pack", str(root / ("retired-" + name))],
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
        assert snapshot() == before
    print("App login startup/close and retired boot API rejection passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    verify_native_strings(base)
    with tempfile.TemporaryDirectory(prefix="hacker élite boot ") as temp:
        root = Path(temp)
        fixtures(root)
        subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
            ],
            cwd=root,
            timeout=120,
            check=True,
        )
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app")+1]).resolve()),root,data,base)
