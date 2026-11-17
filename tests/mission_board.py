# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected board data and persistence without a window or retail data."""

from pathlib import Path
import json
import shutil
import subprocess
import sys
import tempfile


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent
        / "tests/fixtures/rule-packs/org.example.mission-board"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite mission board ") as directory:
        root = Path(directory)
        source = (example / "scripts/board.lua").read_text()
        changes = {
            "deletion": source.replace("2, 3, 1, 1, 25", "2, 3, 2, 1, 25"),
            "no-declaration": source.replace("host.bank()", ""),
            "duplicate": source.replace("host.bank()", "host.bank(); host.bank()"),
            "bad-host-phase": "host.bank()\n" + source,
            "bad-date": source.replace("date - offset", "0"),
            "bad-host": source.replace('"128.185.0.4"', '"absent-host"'),
            "bad-argument": source.replace(
                '"public-details", "payment", 25', '"public-details", "rank", 25'
            ),
            "bad-field": source.replace(
                '"public-details", "label"', '"assigned-details", "label"'
            ),
            "bad-reference": source.replace('own .. "rank"', 'own .. "absent"'),
            "full": source.replace(
                "for _, offset in ipairs({0, 4}) do", "for offset=0,256 do"
            ),
            "capacity": source.replace(
                "for _, offset in ipairs({0, 4}) do", "for offset=0,255 do"
            ),
            "init-error": source.replace(
                "host.bank()", 'error("board initializer failed")'
            ),
            "bad-visible": source.replace("return rank + 1 >= minimum", 'return "yes"'),
            "visible-host": source.replace(
                "return rank + 1 >= minimum", "host.bank(); return true"
            ),
            "bad-signature": source,
            "no-feature": source,
            "old-feature": source,
            "retired-v3": source,
            "admit-error": source.replace('return "accepted"', 'error("admission failed")'),
            "admit-unknown": source.replace('return "accepted"', 'return "maybe"'),
            "admit-denied-pay": source.replace('return "accepted"',
                'host.pay(1, "org.hackerelite.base:mail.payment.description"); return "denied"'),
            "admit-double-pay": source.replace('return "accepted"',
                'host.pay(1, "org.hackerelite.base:mail.payment.description"); '
                'host.pay(2, "org.hackerelite.base:mail.payment.description"); return "accepted"'),
        }
        for name, script in changes.items():
            folder = root / name
            shutil.copytree(example, folder)
            (folder / "scripts/board.lua").write_text(script)
            manifest = json.loads((folder / "manifest.json").read_text())
            if name == "bad-signature":
                manifest["behaviors"]["board"]["exports"]["visible"]["arguments"] = [
                    "integer"
                ]
            if name == "no-feature":
                manifest["requires"].remove("mission-board-v4")
            if name == "old-feature":
                manifest["requires"] = ['mission-board-v1' if x == 'mission-board-v4' else x
                                        for x in manifest["requires"]]
            if name == "retired-v3":
                manifest["requires"] = ['mission-board-v3' if x == 'mission-board-v4' else x
                                        for x in manifest["requires"]]
            (folder / "manifest.json").write_text(json.dumps(manifest))
        result = subprocess.run(
            [str(binary), directory, str(data), str(base), str(example)],
            cwd=root,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        assert "board-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        for marker in ["outcome=accepted", "outcome=insufficient-rating", "outcome=contact-required",
                       "outcome=denied", "provider=org.example.mission-board", "Mission admission published",
                       "Mission admission publication rejected", "Mission admission evaluation failed"]:
            assert marker in result.stderr, marker
