# SPDX-License-Identifier: GPL-3.0-or-later

import json


def message(text):
    return {"text": text}


def replace_text(entry, text):
    return {**entry, "text": text} if isinstance(entry, dict) else text


def catalog_fixture(root):
    manifest = {
        "format_version": 1,
        "requires": ["catalogs-v1"],
        "id": "org.example.fixture",
        "version": "1.0.0",
        "title": "Synthetic catalog fixture",
        "default_locale": "en",
        "catalogs": {"en": "locales/en.json", "fr": "locales/fr.json"},
        "provenance": {
            "author": "Hacker Elite contributors",
            "license": "GPL-3.0-or-later",
            "source": "Original synthetic test content",
        },
    }
    english = {
        "format_version": 1,
        "locale": "en",
        "messages": {
            "sample.greeting": message("Hello, pilot!"),
            "sample.fallback": message("Default text"),
            "sample.empty": message("Visible default"),
            "sample.literal": message("Literal {name} and %s"),
            "sample.combining": message("e\u0301"),
        },
    }
    french = {
        "format_version": 1,
        "locale": "fr",
        "messages": {
            "sample.greeting": message("Salut, opérateur 👩🏽‍💻"),
            "sample.empty": message(""),
        },
    }
    (root / "locales").mkdir(parents=True)
    for name, data in [
        ("manifest.json", manifest),
        ("locales/en.json", english),
        ("locales/fr.json", french),
    ]:
        write_json(root / name, data)
    return manifest, english, french


def write_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
