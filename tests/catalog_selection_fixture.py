# SPDX-License-Identifier: GPL-3.0-or-later

from catalog_fixture import catalog_fixture, message, write_json


def owner_fixture(root, identity="org.example.fixture"):
    root.mkdir()
    manifest, english, french = catalog_fixture(root)
    manifest["id"] = identity
    write_json(root / "manifest.json", manifest)
    return manifest, english, french


def translation_fixture(
    root,
    identity="org.example.french",
    namespace="org.example.fixture",
    locale="fr",
    messages=None,
    replaces=None,
):
    (root / "locales").mkdir(parents=True)
    manifest = {
        "format_version": 1,
        "requires": ["catalogs-v1", "translations-v1"],
        "id": identity,
        "version": "1.0.0",
        "title": "Synthetic translation contributor",
        "default_locale": None,
        "catalogs": {},
        "dependencies": {namespace: "1.0.0"},
        "translations": [
            {
                "namespace": namespace,
                "locale": locale,
                "path": f"locales/{locale}.json",
                "replaces": replaces if replaces is not None else ["sample.greeting"],
            }
        ],
        "provenance": {
            "author": "Hacker Elite contributors",
            "license": "GPL-3.0-or-later",
            "source": "Original synthetic translation fixture",
        },
    }
    catalog = {
        "format_version": 1,
        "locale": locale,
        "messages": messages
        if messages is not None
        else {"sample.greeting": message("Traduction externe é 👩🏽‍💻")},
    }
    write_json(root / "manifest.json", manifest)
    write_json(root / f"locales/{locale}.json", catalog)
    return manifest, catalog
