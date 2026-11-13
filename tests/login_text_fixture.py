# SPDX-License-Identifier: GPL-3.0-or-later

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture


def help_translation(root, text="A\u0301V", identity="org.example.help"):
    manifest, _ = translation_fixture(
        root,
        identity=identity,
        namespace="org.hackerelite.base",
        locale="en",
        messages={"login.help.body": message(text)},
        replaces=["login.help.body"],
    )
    manifest["dependencies"]["org.hackerelite.base"] = "0.123.0"
    write_json(root / "manifest.json", manifest)
    return manifest


def quiet_help(root):
    return help_translation(root, "")
