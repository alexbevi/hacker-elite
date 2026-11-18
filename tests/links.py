# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import returning_agent_command
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack
from hud_header import fixtures as header_fixtures
from tiff_probe import tiff


def scroll_images(root):
    for direction in ("up", "down"):
        for mode, suffix in enumerate(("", "_h", "_c")):
            (root / f"graphics/{direction}{suffix}.tif").write_bytes(
                tiff(15, 15, 3, bytes((50, 70 + 60 * mode, 90)) * 15 * 15)
            )


def fixtures(root, base):
    header_fixtures(root, base)
    native_names = root / "native-names"
    shutil.copytree(base, native_names)
    native_catalog = json.loads(
        (native_names / "locales/en.json").read_text(encoding="utf-8")
    )
    native_catalog["messages"]["session.host.test"] = "X" * 70 + "Needle"
    write_json(native_names / "locales/en.json", native_catalog)
    scroll_images(root)
    for kind, stem in enumerate(["close", "link", "add"]):
        for mode, suffix in enumerate(["", "_h", "_c"]):
            color = (30 + kind * 70, 40 + mode * 70, 50)
            (root / f"graphics/{stem}{suffix}.tif").write_bytes(
                tiff(13, 13, 3, bytes(color) * 13 * 13)
            )
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["world.link-policy"]
    sources = {
        "deny": "return {can_remove=function() return false end}",
        "error": 'return {can_remove=function() error("private-link-error") end}',
        "later-error": 'return {can_remove=function(address) if address=="458.615.48.651" then error("private-link-error") end; return true end}',
        "wrong": "return {can_remove=function() return 1 end}",
        "nil": "return {can_remove=function() return nil end}",
        "host": "return {can_remove=function() return host.remove() end}",
        "budget": "return {can_remove=function() while true do end end}",
        "module": 'error("private-link-error")',
        "feature": "return {can_remove=function() return true end}",
        "schema": "return {can_remove=function() return true end}",
        "signature": "return {can_remove=function() return true end}",
        "requires": "return {can_remove=function() return true end}",
    }
    shutil.copytree(Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.link-policy",
                    root / "links-remove-protected")
    for name, source in sources.items():
        target = root / ("links-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.links"
        manifest["dependencies"] = {"org.hackerelite.base": "0.234.0"}
        if name != "feature":
            manifest["requires"].append("world-link-policy-v1")
        if name == "requires":
            manifest["requires"].remove("behaviors-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["can_remove"]["arguments"] = ["integer"]
        manifest["behaviors"] = {"policy": behavior}
        manifest["replacements"] = {"org.hackerelite.base:world.link-policy": "policy"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/flow.lua").write_text(source, encoding="utf-8")
    for name in ["feature", "filter-feature", "target"]:
        target = root / ("links-retired-" + name)
        manifest = gameplay_pack(target)
        manifest["dependencies"] = {"org.hackerelite.base": "0.234.0"}
        if name == "target":
            manifest["replacements"] = {"org.hackerelite.base:desktop.links": "sample.flow"}
        else:
            manifest["requires"].append("desktop-links-v1" if name == "feature" else "desktop-links-filter-v1")
        write_json(target / "manifest.json", manifest)
    target = root / "names"
    key = "session.host.test"
    manifest, _ = translation_fixture(
        target,
        namespace="org.hackerelite.base",
        locale="en",
        messages={key: message("A\u0301" * 100)},
        replaces=[key],
    )
    manifest["dependencies"]["org.hackerelite.base"] = "0.234.0"
    write_json(target / "manifest.json", manifest)

    target = root / "links-byte-names"
    manifest, _ = translation_fixture(target, namespace="org.hackerelite.base", locale="en",
                                       messages={key: message("Literal[.] ÉNAME")}, replaces=[key])
    manifest["dependencies"]["org.hackerelite.base"] = "0.234.0"
    write_json(target / "manifest.json", manifest)

    target = root / "links-full-names"
    manifest, _ = translation_fixture(
        target,
        namespace="org.hackerelite.base",
        locale="en",
        messages={key: message("X" * 70 + "Needle")},
        replaces=[key],
    )
    manifest["dependencies"]["org.hackerelite.base"] = "0.234.0"
    write_json(target / "manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite Links ") as temp:
        fixtures(Path(temp), Path(base))
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                *(["--filter-only"] if "--filter-only" in sys.argv else []),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=130,
            check=False,
        )
        assert "links-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--app" in sys.argv:
            app = str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve())
            root = Path(temp)
            preferences = root / "links-preferences"
            preferences.mkdir()
            profiles = root / "active"
            before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
            command = [app, "--smoke-test", "--login", "macos", str(root), data, base,
                       "--profiles", str(profiles), "--preferences", str(preferences), ]
            for name, expected in [(None, None), ("feature", "desktop-links-v1"),
                                   ("filter-feature", "desktop-links-filter-v1"), ("target", "desktop.links")]:
                result = subprocess.run(returning_agent_command(command + (["--pack", str(root / ("links-retired-" + name))] if name else [])),
                                        cwd=root, capture_output=True, encoding="utf-8", timeout=40)
                assert result.returncode == (1 if name else 0), result.stderr
                if expected:
                    assert expected in result.stderr, result.stderr
                assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
                assert not list(preferences.iterdir())
            print("App startup and retired Links API rejection without writes passed")
