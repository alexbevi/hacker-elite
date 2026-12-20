# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise additive mission packs through the existing Desktop."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_selection_fixture import translation_fixture
from catalog_fixture import write_json
from desktop import fixtures
from mission_board import mission_pack


def authored_pack(path, name, reward, progress=False):
    mission_pack(path, name)
    manifest_path = path / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    operation = "evaluate_progress" if progress else "evaluate"
    args = ["string", "string", "boolean"] + (["integer"] if progress else [])
    manifest["behaviors"]["sample.flow"]["exports"][operation] = {
        "function": operation, "arguments": args, "result": "boolean",
    }
    write_json(manifest_path, manifest)
    script = path / "scripts/flow.lua"
    source = script.read_text().rstrip().removesuffix("}").replace(
        f'"{name}.dat"', '"Uplink test data"'
    ).replace(", 1, 2, 71)", f", 1, 2, {reward})")
    evaluation = """
        if needed ~= submitted or encrypted then return false end
        if progress == 0 then host.set_progress(1); return false end
        return progress == 1
    """ if progress else "return needed == submitted and not encrypted"
    parameters = "needed, submitted, encrypted" + (", progress" if progress else "")
    script.write_text(source + f", {operation} = function({parameters}) {evaluation} end }}\n")


if __name__ == "__main__":
    binary, data, base = (Path(arg).resolve() for arg in sys.argv[1:4])
    font = Path(__file__).resolve().parent / "fixtures/calendar-fallback.ttf"
    modes = sys.argv[sys.argv.index("--case") + 1:] if "--case" in sys.argv else [
        "base", "file", "reports", "both", "restart",
    ]
    with tempfile.TemporaryDirectory(prefix="he authored missions ") as directory:
        root = Path(directory)
        fixtures(root, base)
        authored_pack(root / "file", "file", 71)
        file_manifest = root / "file/manifest.json"
        file_pack = json.loads(file_manifest.read_text())
        file_pack["catalogs"]["fr"] = "locales/fr.json"
        write_json(file_manifest, file_pack)
        write_json(root / "file/locales/fr.json", {
            "format_version": 1, "locale": "fr", "messages": {"title": "Rapport du relais"},
        })
        authored_pack(root / "reports", "reports", 113, progress=True)
        translation_fixture(
            root / "authored-translation", namespace="org.example.reports", locale="fr",
            messages={"title": "Rapport du relais", "public": "Deux rapports requis."}, replaces=[],
        )
        translation_fixture(
            root / "authored-file-translation", identity="org.example.file-fr", namespace="org.example.file",
            locale="fr", messages={"public": "Copiez le fichier du relais puis envoyez le document avec votre rapport."},
            replaces=[],
        )
        for mode in modes:
            run = subprocess.run(
                [str(binary), str(root), str(data), str(base), str(font), "authored-packs", mode],
                capture_output=True, text=True, timeout=240,
            )
            assert "authored-private-key" not in run.stdout + run.stderr
            print(run.stdout, end="")
            if run.returncode:
                raise RuntimeError(f"{mode}: {run.stderr}")
        if "both" in modes and "restart" in modes:
            assert (root / "both.result").read_bytes() == (root / "restart.result").read_bytes()
