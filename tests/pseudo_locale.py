# SPDX-License-Identifier: GPL-3.0-or-later

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


FIXTURES = Path(__file__).resolve().parent / "fixtures"


def run(catalog, text_probe, app, data):
    with tempfile.TemporaryDirectory(
        prefix="hacker élite pseudo pipeline "
    ) as directory:
        root = Path(directory)
        pack = root / "original pack"
        shutil.copytree(FIXTURES / "pseudo-pack", pack)
        arguments = root / "arguments.json"
        source = root / "formatted écran.txt"

        def invoke(command, success=True):
            result = subprocess.run(
                command,
                cwd=root,
                capture_output=True,
                text=True,
                encoding="utf-8",
                timeout=20,
            )
            assert result.returncode == (0 if success else 1), result.stderr
            if success:
                assert not result.stderr, result.stderr
            else:
                assert not result.stdout, result.stdout
            return result

        def select(locale, key, values):
            arguments.write_text(
                json.dumps(values, ensure_ascii=False), encoding="utf-8"
            )
            return json.loads(
                invoke(
                    [
                        catalog,
                        "--format",
                        data,
                        str(arguments),
                        locale,
                        "org.example.pseudo:" + key,
                        str(pack),
                    ]
                ).stdout
            )

        def present(value, locale, fallback=True):
            source.write_text(value, encoding="utf-8")
            command = [
                app,
                "--smoke-test",
                "--unicode-preview",
                data,
                str(FIXTURES / "pseudo-primary.ttf"),
                "12",
                "auto-ltr",
                locale,
                "80",
                str(source),
            ]
            if fallback:
                command.extend(["--fallback", str(FIXTURES / "pseudo-fallback.ttf")])
            return invoke(command, success=fallback)

        for locale in ("en", "en-xa"):
            selected = select(locale, "sample.queue", {"user": "AV", "count": 2})
            assert selected["locale"] == locale and not selected["fallback"], selected
            assert selected["provider"] == "org.example.pseudo", selected
            present(selected["text"], selected["locale"])
            if locale == "en-xa":
                assert (
                    "missing glyph"
                    in present(selected["text"], locale, fallback=False).stderr
                )

        selected = select("en-xa", "sample.default", {"user": "AV", "count": 0})
        assert (
            selected["locale"] == "en"
            and selected["fallback"]
            and selected["text"] == "Default: AV, 0 tasks"
        ), selected
        present(selected["text"], selected["locale"])

        selected = select("en-xa", "sample.reveal", {"letter": "A\u0301"})
        source.write_text(selected["text"], encoding="utf-8")
        result = json.loads(
            invoke(
                [
                    text_probe,
                    data,
                    str(source),
                    "--reveal",
                    "0",
                    "--reveal",
                    "1",
                    "--reveal",
                    "2",
                    "--reveal",
                    "3",
                ]
            ).stdout
        )
        assert result["graphemes"] == 3, result
        prefixes = [entry["text"] for entry in result["reveals"]]
        assert prefixes == ["", "⟦", "⟦A\u0301", "⟦A\u0301⟧"], prefixes
        for prefix in prefixes:
            present(prefix, selected["locale"])
        print("Pseudo-locale catalog/format/reveal/window pipeline passed")


if __name__ == "__main__":
    run(*(str(Path(value).resolve()) for value in sys.argv[1:]))
