# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the real market and failed publication with disposable profiles."""

from pathlib import Path
import copy
import json
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def variants(root, base):
    values = {
        "translated": {
            "software.market.product.password-breaker.description.v1": message(
                "PASSWORD BREAKER V1.0\nDébloqueur e\u0301, texte localisé."
            ),
            "software.market.product.password-breaker.name": message(
                "Débloqueur e\u0301"
            ),
            "software.market.ui.purchase.label": message("Acheter " + "é" * 70),
        },
        "bad-entry": {"software.market.ui.header.name": message("\U0010ffff")},
        "bad-feedback": {
            "software.market.ui.feedback.purchased": message("\U0010ffff")
        },
        "bad-fine-row": {
            "missions.fine.description": {"format": "icu-mf1", "text": "\U0010ffff {amount}", "arguments": {"amount": "integer"}}
        },
    }
    for name, entries in values.items():
        manifest, _ = translation_fixture(
            root / name,
            namespace="hacker-elite",
            locale="en",
            messages=entries,
            replaces=list(entries),
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        if name == "bad-fine-row":
            manifest["requires"].append("messageformat-v1")
        write_json(root / name / "manifest.json", manifest)
    folder = root / "rule-error"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("software-market-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    behavior = copy.deepcopy(
        json.loads((base / "manifest.json").read_text())["behaviors"]["software.market"]
    )
    del behavior["exports"]["quote"]
    del behavior["exports"]["purchase"]["optional"]
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"market": behavior}
    manifest["replacements"] = {"hacker-elite:software.market": "market"}
    write_json(folder / "manifest.json", manifest)
    source = behavior_script(base, "software.market").read_text()
    source = (
        source[: source.index("  purchase = function(")]
        + '  purchase=function() error("market test failure") end,\n}\n'
    )
    (folder / "scripts/flow.lua").write_text(source)

    for name in ["overdraft", "bad-fine-row"]:
        folder = root / name
        manifest = (json.loads((folder / "manifest.json").read_text()) if name == "bad-fine-row"
                    else gameplay_pack(folder))
        manifest["requires"].extend(["behaviors-v1", "software-market-v1"])
        manifest["requires"] = list(dict.fromkeys(manifest["requires"]))
        manifest["script_api"], manifest["lua"] = 1, "5.5"
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        behavior = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["software.market"])
        del behavior["exports"]["quote"]
        del behavior["exports"]["purchase"]["optional"]
        behavior["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"market": behavior}
        manifest["replacements"] = {"hacker-elite:software.market": "market"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts").mkdir(exist_ok=True)
        (folder / "scripts/flow.lua").write_text(behavior_script(base, "software.market").read_text()
            .replace("if price <= balance then", "if true then"))

    folder = root / "bypass-custom"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("security-bypass-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    behavior = json.loads((base / "manifest.json").read_text())["behaviors"]["tasks.security-bypass"]
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"bypass": behavior}
    manifest["replacements"] = {"hacker-elite:tasks.security-bypass": "bypass"}
    write_json(folder / "manifest.json", manifest)
    (folder / behavior["script"]).write_text(
        "return {target=function(kind, device) if kind == device then return 1 end return 0 end}"
    )

    folder = root / "discount"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("software-market-price-v1")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    behavior = json.loads((base / "manifest.json").read_text())["behaviors"]["software.market-price"]
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"price": behavior}
    manifest["replacements"] = {"hacker-elite:software.market-price": "price"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text("""
return {price = function(id, version, listed)
    if id == "password-breaker" and host.owns_upgrade("HUD_MapShowTrace") then return 700 end
    return listed
end}
""")


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    repository = Path(__file__).resolve().parent.parent
    examples = (
        Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve()
        if "--rule-packs" in sys.argv
        else repository / "tests/fixtures/rule-packs"
    )
    retail = []
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        retail = [sys.argv[i + 1], str(Path(sys.argv[i + 2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite market page ") as directory:
        root = Path(directory)
        variants(root, base)
        shop = root / "shop"
        shutil.copytree(repository / "tests/fixtures/view-packs/shop", shop)
        manifest = json.loads((shop / "manifest.json").read_text())
        shutil.copyfile(shop / "manifest.json", root / "replacement.json")
        del manifest["views"]["offer"]["replaces"]
        write_json(shop / "manifest.json", manifest)
        if not retail:
            fixtures(root, base)
            analyser = root / "graphics/analyser"
            analyser.mkdir(exist_ok=True)
            for name, size, blue in [
                ("localhost", 40, 150), ("remotehost", 40, 180), ("unknown", 32, 110),
                ("secure", 32, 230), ("nonsecure", 32, 75),
            ]:
                pixels = bytearray(bytes((30, 60, blue)) * size * size)
                if size == 32:
                    # The fixture theme uses RGB (0.1, 0.2, 0.3) as its background key.
                    key = bytes((26, 51, 77))
                    for y in range(size):
                        for x in range(size):
                            if x < 2 or y < 2 or x >= size - 2 or y >= size - 2 or (x, y) == (6, 6):
                                offset = (y * size + x) * 3
                                pixels[offset:offset + 3] = key
                suffixes = ("",) if name == "unknown" else ("", "_h", "_c")
                for suffix in suffixes:
                    (analyser / f"{name}{suffix}.tif").write_bytes(tiff(size, size, 3, bytes(pixels)))
            software = root / "graphics/software"
            software.mkdir(exist_ok=True)
            for name, size in [
                ("proxybypass", 32), ("proxy", 12), ("greenlight", 12), ("redlight", 12),
                ("pause", 12), ("pause_h", 12), ("pause_c", 12),
            ]:
                (software / f"{name}.tif").write_bytes(tiff(size, size, 3, bytes([30, 60, 90]) * size * size))
            for suffix in ("", "_h", "_c"):
                (root / f"graphics/close{suffix}.tif").write_bytes(tiff(24, 24, 3, bytes([30, 60, 90]) * 24 * 24))
            for name, width, height in [
                ("userid", 220, 120),
                ("proceed", 80, 15),
                ("proceed_h", 80, 15),
                ("proceed_c", 80, 15),
            ]:
                (root / f"graphics/{name}.tif").write_bytes(
                    tiff(width, height, 3, bytes([30, 60, 90]) * width * height)
                )
        result = subprocess.run(
            [
                str(binary),
                directory,
                str(data),
                str(base),
                str(repository / "tests/fixtures/calendar-fallback.ttf"),
                str(examples),
                *retail,
            ],
            cwd=directory,
            capture_output=True,
            encoding="utf-8",
            timeout=150,
            check=False,
        )
        assert "market-page-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if "--capture" in sys.argv and (root / "software-market.bmp").exists():
            shutil.copy2(
                root / "software-market.bmp", sys.argv[sys.argv.index("--capture") + 1]
            )
        if result.returncode:
            raise RuntimeError(result.stderr)
