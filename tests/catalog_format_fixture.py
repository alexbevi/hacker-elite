# SPDX-License-Identifier: GPL-3.0-or-later

from catalog_fixture import message, write_json
from catalog_selection_fixture import owner_fixture, translation_fixture


def formatted(text, arguments=None):
    return {
        "format": "icu-mf1",
        "text": text,
        "context": "Original formatter integration fixture",
        "arguments": arguments if arguments is not None else {"count": "integer"},
    }


def format_fixture(root):
    owner = root / "owner"
    french = root / "french"
    manifest, english, own_french = owner_fixture(owner)
    manifest["requires"].append("messageformat-v1")
    english["messages"] = {
        "sample.greeting": formatted("{count,plural,one {# task} other {# tasks}}"),
        "sample.fallback": formatted("{count,plural,one {one} other {other}}"),
        "sample.literal": message("Literal {count} and L'agent %s"),
        "sample.number": formatted("{amount,number}", {"amount": "number"}),
        "sample.empty": formatted("", {}),
    }
    own_french["messages"] = {
        "sample.greeting": formatted("{count,plural,one {# tâche} other {# tâches}}"),
        "sample.number": formatted("{amount,number}", {"amount": "number"}),
    }
    contributor, translation = translation_fixture(
        french,
        messages={
            "sample.greeting": formatted(
                "{count,plural,one {# requête} other {# requêtes}}"
            )
        },
    )
    contributor["requires"].append("messageformat-v1")
    for path, value in [
        (owner / "manifest.json", manifest),
        (owner / "locales/en.json", english),
        (owner / "locales/fr.json", own_french),
        (french / "manifest.json", contributor),
        (french / "locales/fr.json", translation),
    ]:
        write_json(path, value)
    return manifest, english, own_french, contributor, translation
